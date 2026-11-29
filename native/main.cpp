// ============================================================
// 磁盘分析器 (Disk Analyzer) — Windows 原生版
// C++ + WebView2 重写自原 Python 版 (server.py / index.html)
//
// 功能: 多线程扫描目录树大小, 树图可视化, 磁盘占用总览
// WebView2 加载方式参考 webview 库 (MIT, Serge Zaitsev 等):
//   注册表定位运行时 -> 直接加载 EmbeddedBrowserWebView.dll
// ============================================================

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>

#include "WebView2.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "index_html.h"

// MinGW 下 MIDL_INTERFACE 不含 __declspec(uuid), 手动定义所需 IID
// (取自官方 WebView2.h, 与 webview 库一致)
static const IID IID_WV2_EnvCompleted = {
    0x4E8A3389, 0xC9D8, 0x4BD2, {0xB6, 0xB5, 0x12, 0x4F, 0xEE, 0x6C, 0xC1, 0x4D}};
static const IID IID_WV2_ControllerCompleted = {
    0x6C4819F3, 0xC9B7, 0x4260, {0x81, 0x27, 0xC9, 0xF5, 0xBD, 0xE7, 0xF6, 0x8C}};
static const IID IID_WV2_MessageReceived = {
    0x57213F19, 0x00E6, 0x49FA, {0x8E, 0x07, 0x89, 0x8E, 0xA0, 0x1E, 0xCB, 0xD2}};
static const IID IID_WV2_IUnknown = {
    0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

// ============================================================
// 字符串工具
// ============================================================

static std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

static std::string narrow(const std::wstring& w) {
    if (w.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

// 宽字符串 -> 带转义的 UTF-8 JSON 字符串字面量（不含引号）
static std::string jsonEscape(const std::wstring& w) {
    std::string u = narrow(w);
    std::string out;
    out.reserve(u.size() + 8);
    char buf[8];
    for (size_t i = 0; i < u.size(); i++) {
        unsigned char c = (unsigned char)u[i];
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            } else {
                out += (char)c;
            }
        }
    }
    return out;
}

static std::wstring joinDisplay(const std::wstring& parent, const std::wstring& name) {
    if (!parent.empty() && parent.back() == L'\\') return parent + name;
    return parent + L"\\" + name;
}

// 路径规范化: 去引号/空格, / -> \, 去尾部 \, "C:" -> "C:\"
static std::wstring normalizePath(std::wstring p) {
    while (!p.empty() && (p.front() == L'"' || p.front() == L' ')) p.erase(p.begin());
    while (!p.empty() && (p.back() == L'"' || p.back() == L' ')) p.pop_back();
    for (auto& ch : p) if (ch == L'/') ch = L'\\';
    bool isDriveRoot = p.size() == 3 && p[1] == L':' && p[2] == L'\\';
    while (!p.empty() && p.back() == L'\\' && !isDriveRoot) {
        p.pop_back();
        isDriveRoot = p.size() == 3 && p[1] == L':' && p[2] == L'\\';
    }
    if (p.size() == 2 && p[1] == L':') p += L'\\';
    return p;
}

// ============================================================
// 扫描引擎 — 多线程并行目录树统计
// ============================================================

struct ScanNode {
    std::wstring name;      // 显示名
    std::wstring dispPath;  // 显示路径 (C:\a\b)
    std::wstring ntPath;    // API 路径 (\\?\C:\a\b), 支持长路径
    bool isDir = true;
    bool denied = false;
    ScanNode* parent = nullptr;
    std::vector<std::unique_ptr<ScanNode>> children;
    std::atomic<unsigned long long> size{0};
    std::atomic<int> pending{1}; // 1=自身枚举未完成, 每个子目录 +1

    ScanNode() = default;
    ScanNode(const ScanNode&) = delete;
    ScanNode& operator=(const ScanNode&) = delete;
};

struct ScanJob : public std::enable_shared_from_this<ScanJob> {
    std::atomic<bool> cancelled{false};
    std::atomic<bool> finished{false};
    std::atomic<unsigned long long> files{0}, dirs{0}, bytes{0}, deniedDirs{0};
    ULONGLONG t0 = GetTickCount64();
    std::unique_ptr<ScanNode> root;
    std::mutex qm;
    std::condition_variable cv;
    std::deque<ScanNode*> queue;
    std::mutex pm;
    std::wstring currentPath;     // 进度: 当前正在扫描的目录
    std::string resultJson;
    std::wstring errorMessage;
    HWND hwnd = nullptr;          // 完成后向该窗口投递 WM_APP_DONE (CLI 为 null)
};

static void buildResultJson(const std::shared_ptr<ScanJob>& job) {
    if (!job->errorMessage.empty()) return;
    std::vector<ScanNode*> v;
    v.reserve(job->root->children.size());
    for (auto& c : job->root->children) v.push_back(c.get());
    std::stable_sort(v.begin(), v.end(), [](const ScanNode* a, const ScanNode* b) {
        return a->size.load(std::memory_order_relaxed) > b->size.load(std::memory_order_relaxed);
    });
    unsigned long long total = job->root->size.load();
    double secs = (GetTickCount64() - job->t0) / 1000.0;
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "%.2f", secs);

    std::string js;
    js.reserve(v.size() * 96 + 256);
    js += "{\"type\":\"scan\",\"path\":\"" + jsonEscape(job->root->dispPath) + "\"";
    js += ",\"total\":" + std::to_string(total);
    js += ",\"files\":" + std::to_string(job->files.load());
    js += ",\"dirs\":" + std::to_string(job->dirs.load());
    js += ",\"denied\":" + std::to_string(job->deniedDirs.load());
    js += ",\"time\":\"" + std::string(tbuf) + "\"";
    js += ",\"entries\":[";
    bool first = true;
    for (ScanNode* n : v) {
        if (!first) js += ',';
        first = false;
        js += "{\"name\":\"" + jsonEscape(n->name);
        js += "\",\"path\":\"" + jsonEscape(n->dispPath);
        js += "\",\"size\":" + std::to_string(n->size.load());
        js += ",\"type\":\"" + (n->isDir ? std::string("dir") : std::string("file"));
        js += std::string("\",\"denied\":") + (n->denied ? "true" : "false") + "}";
    }
    js += "]}";
    job->resultJson = std::move(js);
}

// 节点完成协议:
//   pending 初值 1(自身), 每创建一个子目录 +1
//   自身枚举结束 -> selfDone: pending-1
//   子节点完成   -> nodeComplete: 把大小冒泡给父节点, 父 pending-1
//   谁把 pending 减到 0, 谁就"完成"并触发父节点的 nodeComplete
static void nodeComplete(const std::shared_ptr<ScanJob>& job, ScanNode* node);

static void selfDone(const std::shared_ptr<ScanJob>& job, ScanNode* node) {
    if (node->pending.fetch_sub(1, std::memory_order_acq_rel) == 1) {
        nodeComplete(job, node);
    }
}

static void nodeComplete(const std::shared_ptr<ScanJob>& job, ScanNode* node) {
    ScanNode* p = node->parent;
    if (!p) {
        // 根节点完成 => 整个扫描结束
        job->finished.store(true);
        job->cv.notify_all();
        if (!job->cancelled.load()) buildResultJson(job);
        if (job->hwnd) {
            auto* sp = new std::shared_ptr<ScanJob>(job);
            PostMessageW(job->hwnd, WM_APP + 1, 0, (LPARAM)sp);
        }
        return;
    }
    p->size.fetch_add(node->size.load(std::memory_order_relaxed), std::memory_order_relaxed);
    // 子树已汇总, 释放深层节点 (该节点自身元数据保留在父节点的 children 中)
    node->children.clear();
    node->children.shrink_to_fit();
    if (p->pending.fetch_sub(1, std::memory_order_acq_rel) == 1) {
        nodeComplete(job, p);
    }
}

static void enumerateDir(const std::shared_ptr<ScanJob>& job, ScanNode* node) {
    {
        std::lock_guard<std::mutex> lk(job->pm);
        job->currentPath = node->dispPath;
    }
    std::wstring pattern = node->ntPath + L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &fd,
                                FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) {
        node->denied = true;
        job->deniedDirs.fetch_add(1, std::memory_order_relaxed);
        if (!node->parent) job->errorMessage = L"无法访问该文件夹（权限不足）";
        selfDone(job, node);
        return;
    }
    do {
        if (job->cancelled.load(std::memory_order_relaxed)) break;
        const wchar_t* fn = fd.cFileName;
        if (fn[0] == L'.' && (fn[1] == 0 || (fn[1] == L'.' && fn[2] == 0))) continue;
        bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        bool isReparse = (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
        ULARGE_INTEGER sz;
        sz.LowPart = fd.nFileSizeLow;
        sz.HighPart = fd.nFileSizeHigh;
        auto c = std::make_unique<ScanNode>();
        c->name = fn;
        c->isDir = isDir;
        c->parent = node;
        c->dispPath = joinDisplay(node->dispPath, fn);
        c->ntPath = node->ntPath + L"\\" + fn;
        if (isDir && !isReparse) {
            // 真实子目录: 入队递归统计 (junction/符号链接不跟随, 避免循环)
            c->pending.store(1, std::memory_order_relaxed);
            node->pending.fetch_add(1, std::memory_order_relaxed);
            job->dirs.fetch_add(1, std::memory_order_relaxed);
            ScanNode* raw = c.get();
            {
                std::lock_guard<std::mutex> lk(job->qm);
                job->queue.push_back(raw);
            }
            job->cv.notify_one();
        } else {
            // 文件 / 重解析点: 叶子节点, 不入队
            c->size.store(sz.QuadPart, std::memory_order_relaxed);
            node->size.fetch_add(sz.QuadPart, std::memory_order_relaxed);
            job->files.fetch_add(1, std::memory_order_relaxed);
            job->bytes.fetch_add(sz.QuadPart, std::memory_order_relaxed);
        }
        node->children.push_back(std::move(c));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    selfDone(job, node);
}

static void worker(std::shared_ptr<ScanJob> job) {
    for (;;) {
        ScanNode* node;
        {
            std::unique_lock<std::mutex> lk(job->qm);
            job->cv.wait(lk, [&] {
                return job->cancelled.load() || job->finished.load() || !job->queue.empty();
            });
            if (job->cancelled.load() || job->finished.load()) return;
            node = job->queue.front();
            job->queue.pop_front();
        }
        enumerateDir(job, node);
    }
}

static std::shared_ptr<ScanJob> startScanJob(const std::wstring& displayPath, HWND hwnd, int threadCount) {
    auto job = std::make_shared<ScanJob>();
    job->hwnd = hwnd;
    job->root = std::make_unique<ScanNode>();
    job->root->name = displayPath;
    job->root->dispPath = displayPath;
    job->root->ntPath = L"\\\\?\\" + displayPath;
    {
        std::lock_guard<std::mutex> lk(job->qm);
        job->queue.push_back(job->root.get());
    }
    job->cv.notify_one();
    for (int i = 0; i < threadCount; i++) {
        std::thread(worker, job).detach();
    }
    return job;
}

// ============================================================
// 磁盘总览 (等价于原 /api/df)
// ============================================================

static std::string buildDisksJson() {
    DWORD mask = GetLogicalDrives();
    std::string js = "{\"type\":\"disks\",\"drives\":[";
    bool first = true;
    for (int i = 0; i < 26; i++) {
        if (!(mask & (1u << i))) continue;
        wchar_t root[4] = {(wchar_t)(L'A' + i), L':', L'\\', 0};
        UINT t = GetDriveTypeW(root);
        if (t == DRIVE_NO_ROOT_DIR) continue;
        const char* type = t == DRIVE_FIXED ? "fixed" : t == DRIVE_REMOVABLE ? "removable"
                          : t == DRIVE_CDROM ? "cdrom" : t == DRIVE_REMOTE ? "network" : "ramdisk";
        ULARGE_INTEGER total{}, freeb{}, caller{};
        unsigned long long tot = 0, used = 0;
        if (GetDiskFreeSpaceExW(root, &caller, &total, &freeb)) {
            tot = total.QuadPart;
            used = total.QuadPart - freeb.QuadPart;
        }
        wchar_t label[64] = {};
        GetVolumeInformationW(root, label, 64, nullptr, nullptr, nullptr, nullptr, 0);
        if (!first) js += ',';
        first = false;
        js += "{\"letter\":\"";
        js += (char)('A' + i);
        js += ":\",\"label\":\"" + jsonEscape(label);
        js += "\",\"type\":\"" + std::string(type);
        js += "\",\"total\":" + std::to_string(tot);
        js += ",\"used\":" + std::to_string(used) + "}";
    }
    js += "]}";
    return js;
}

// ============================================================
// WebView2 宿主
// ============================================================

static HWND g_hwnd = nullptr;
static ICoreWebView2* g_webview = nullptr;
static ICoreWebView2Controller* g_controller = nullptr;
static std::shared_ptr<ScanJob> g_job;
static std::atomic<bool> g_webviewReady{false};
static std::atomic<bool> g_webviewFailed{false};
static std::atomic<int> g_attempts{0};

// 运行时内部导出: CreateWebViewEnvironmentWithOptionsInternal
// 签名参考 webview 库: (bool, runtime_type(0=installed), user_data, options, handler)
using CreateEnvInternal_t = HRESULT(STDMETHODCALLTYPE*)(BOOL, INT, PCWSTR, IUnknown*,
                                                        ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
static CreateEnvInternal_t g_envFnInternal = nullptr;
using CreateEnvLoader_t = HRESULT(STDMETHODCALLTYPE*)(PCWSTR, PCWSTR, IUnknown*,
                                                      ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
static CreateEnvLoader_t g_envFnLoader = nullptr;
static std::wstring g_userDataFolder;
static HMODULE g_rtModule = nullptr;

static void postJson(const std::string& utf8Json) {
    if (!g_webview) return;
    std::wstring w = widen(utf8Json);
    g_webview->PostWebMessageAsJson(w.c_str());
}

static void postScanError(const std::wstring& path, const std::wstring& message) {
    std::string js = "{\"type\":\"scanError\",\"path\":\"" + jsonEscape(path) +
                     "\",\"message\":\"" + jsonEscape(message) + "\"}";
    postJson(js);
}

static void uiStartScan(std::wstring path);
static void revealPath(const std::wstring& p);

class ComHandler final
    : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
      public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
      public ICoreWebView2WebMessageReceivedEventHandler {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_ref; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = --m_ref;
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_WV2_EnvCompleted))
            *ppv = static_cast<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*>(this);
        else if (IsEqualIID(riid, IID_WV2_ControllerCompleted))
            *ppv = static_cast<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler*>(this);
        else if (IsEqualIID(riid, IID_WV2_MessageReceived))
            *ppv = static_cast<ICoreWebView2WebMessageReceivedEventHandler*>(this);
        else if (IsEqualIID(riid, IID_WV2_IUnknown))
            *ppv = static_cast<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*>(this);
        else { *ppv = nullptr; return E_NOINTERFACE; }
        AddRef();
        return S_OK;
    }

    HRESULT createEnvAttempt() {
        if (g_envFnInternal)
            return g_envFnInternal(TRUE, 0, g_userDataFolder.c_str(), nullptr, this);
        if (g_envFnLoader)
            return g_envFnLoader(nullptr, g_userDataFolder.c_str(), nullptr, this);
        return E_FAIL;
    }

    // 环境创建完成 -> 创建控制器
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT errorCode, ICoreWebView2Environment* env) override {
        if (SUCCEEDED(errorCode) && env) {
            HRESULT r = env->CreateCoreWebView2Controller(g_hwnd, this);
            if (SUCCEEDED(r)) return S_OK;
        }
        if (g_attempts.fetch_add(1) < 4) {
            Sleep(150);
            return createEnvAttempt();
        }
        g_webviewFailed = true;
        return S_OK;
    }

    // 控制器创建完成 -> 绑定 webview, 加载页面
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT errorCode, ICoreWebView2Controller* controller) override {
        if (SUCCEEDED(errorCode) && controller) {
            controller->AddRef();
            g_controller = controller;
            ICoreWebView2* wv = nullptr;
            if (SUCCEEDED(controller->get_CoreWebView2(&wv)) && wv) {
                wv->AddRef();
                g_webview = wv;
                EventRegistrationToken tok;
                wv->add_WebMessageReceived(this, &tok);
                ICoreWebView2Settings* st = nullptr;
                if (SUCCEEDED(wv->get_Settings(&st)) && st) {
                    st->put_AreDevToolsEnabled(GetEnvironmentVariableW(L"DISKANALYZER_DEV", nullptr, 0) > 0 ? TRUE : FALSE);
                    st->put_IsStatusBarEnabled(FALSE);
                    st->Release();
                }
                RECT r;
                GetClientRect(g_hwnd, &r);
                controller->put_Bounds(r);
                controller->put_IsVisible(TRUE);
                wv->NavigateToString(widen(INDEX_HTML).c_str());
                g_webviewReady = true;
                return S_OK;
            }
        }
        if (g_attempts.fetch_add(1) < 4) {
            Sleep(150);
            return createEnvAttempt();
        }
        g_webviewFailed = true;
        return S_OK;
    }

    // 页面消息: "disks" / "scan|path" / "cancel" / "open|path"
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) override {
        LPWSTR raw = nullptr;
        if (SUCCEEDED(args->TryGetWebMessageAsString(&raw)) && raw) {
            std::wstring msg = raw;
            CoTaskMemFree(raw);
            if (msg == L"disks") {
                postJson(buildDisksJson());
            } else if (msg.compare(0, 5, L"scan|") == 0) {
                uiStartScan(msg.substr(5));
            } else if (msg == L"cancel") {
                if (g_job) g_job->cancelled = true;
            } else if (msg.compare(0, 5, L"open|") == 0) {
                revealPath(msg.substr(5));
            }
        }
        return S_OK;
    }

private:
    std::atomic<ULONG> m_ref{1};
};

static void uiStartScan(std::wstring path) {
    path = normalizePath(std::move(path));
    if (path.size() < 3 || path[1] != L':') {
        postScanError(path, L"请输入绝对路径，例如 C:\\");
        return;
    }
    DWORD attr = GetFileAttributesW((L"\\\\?\\" + path).c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        postScanError(path, L"路径不存在: " + path);
        return;
    }
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        postScanError(path, L"不是文件夹: " + path);
        return;
    }
    if (g_job) g_job->cancelled = true;
    int n = (int)std::thread::hardware_concurrency();
    n = std::clamp(n, 2, 8);
    g_job = startScanJob(path, g_hwnd, n);
}

static void revealPath(const std::wstring& p) {
    std::wstring np = normalizePath(p);
    if (np.empty()) return;
    DWORD attr = GetFileAttributesW((L"\\\\?\\" + np).c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) return;
    if (attr & FILE_ATTRIBUTE_DIRECTORY) {
        ShellExecuteW(nullptr, L"open", L"explorer.exe", np.c_str(), nullptr, SW_SHOWNORMAL);
    } else {
        std::wstring args = L"/select,\"" + np + L"\"";
        ShellExecuteW(nullptr, nullptr, L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
    }
}

// 注册表读取 EdgeUpdate ClientState 的 EBWebView 值 (运行时目录)
static std::wstring queryRuntimeDir(HKEY root) {
    const wchar_t* subkey =
        L"SOFTWARE\\Microsoft\\EdgeUpdate\\ClientState\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
    HKEY k = nullptr;
    std::wstring v;
    if (RegOpenKeyExW(root, subkey, 0, KEY_READ | KEY_WOW64_32KEY, &k) == ERROR_SUCCESS) {
        wchar_t buf[512];
        DWORD size = sizeof(buf);
        DWORD type = 0;
        if (RegQueryValueExW(k, L"EBWebView", nullptr, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS
            && type == REG_SZ && size >= sizeof(wchar_t)) {
            size_t len = size / sizeof(wchar_t);
            if (len > 0 && buf[len - 1] == 0) len--;
            v.assign(buf, len);
        }
        RegCloseKey(k);
    }
    return v;
}

static std::wstring lastPathComponent(const std::wstring& p) {
    size_t i = p.find_last_of(L'\\');
    return i == std::wstring::npos ? p : p.substr(i + 1);
}

// 版本第三段 >= 1150 (参考 webview 库的最低 API 版本检查)
static bool versionOk(const std::wstring& versionDir) {
    std::wstring ver = lastPathComponent(versionDir);
    int parts[4] = {0, 0, 0, 0};
    int idx = 0;
    for (wchar_t c : ver) {
        if (c == L'.') { if (++idx >= 4) break; }
        else if (c >= L'0' && c <= L'9') parts[idx] = parts[idx] * 10 + (c - L'0');
        else return false;
    }
    return parts[0] >= 1 && parts[2] >= 1150;
}

// 定位并加载 WebView2 运行时, 返回导出函数
static bool loadWebView2Runtime() {
    // 优先: 应用目录旁的 WebView2Loader.dll
    HMODULE loader = LoadLibraryW(L"WebView2Loader.dll");
    if (loader) {
        g_envFnLoader = (CreateEnvLoader_t)GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions");
        if (g_envFnLoader) return true;
    }
    // 注册表定位系统运行时 -> EmbeddedBrowserWebView.dll
    std::wstring dir = queryRuntimeDir(HKEY_LOCAL_MACHINE);
    if (dir.empty()) dir = queryRuntimeDir(HKEY_CURRENT_USER);
    if (dir.empty()) return false;
    if (!versionOk(dir)) return false;
    std::wstring dll = dir;
    if (!dll.empty() && dll.back() != L'\\') dll += L'\\';
    dll += L"EBWebView\\x64\\EmbeddedBrowserWebView.dll";
    g_rtModule = LoadLibraryW(dll.c_str());
    if (!g_rtModule) return false;
    g_envFnInternal = (CreateEnvInternal_t)GetProcAddress(g_rtModule, "CreateWebViewEnvironmentWithOptionsInternal");
    return g_envFnInternal != nullptr;
}

// ============================================================
// 主窗口
// ============================================================

static const UINT WM_SCAN_DONE = WM_APP + 1;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        if (g_controller) {
            RECT r;
            GetClientRect(hwnd, &r);
            g_controller->put_Bounds(r);
        }
        return 0;
    case WM_SETFOCUS:
        if (g_controller) g_controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        return 0;
    case WM_TIMER:
        if (wParam == 1 && g_job && !g_job->finished.load() && !g_job->cancelled.load()) {
            std::wstring cur;
            {
                std::lock_guard<std::mutex> lk(g_job->pm);
                cur = g_job->currentPath;
            }
            double secs = (GetTickCount64() - g_job->t0) / 1000.0;
            char tbuf[32];
            snprintf(tbuf, sizeof(tbuf), "%.1f", secs);
            std::string js = "{\"type\":\"progress\",\"path\":\"" + jsonEscape(cur) +
                             "\",\"files\":" + std::to_string(g_job->files.load()) +
                             ",\"dirs\":" + std::to_string(g_job->dirs.load()) +
                             ",\"bytes\":" + std::to_string(g_job->bytes.load()) +
                             ",\"elapsed\":\"" + std::string(tbuf) + "\"}";
            postJson(js);
        }
        return 0;
    case WM_SCAN_DONE: {
        auto* sp = (std::shared_ptr<ScanJob>*)lParam;
        std::shared_ptr<ScanJob> job = *sp;
        delete sp;
        if (job == g_job) {
            if (!job->errorMessage.empty()) {
                postScanError(job->root->dispPath, job->errorMessage);
            } else {
                postJson(job->resultJson);
            }
            g_job.reset();
        }
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = (MINMAXINFO*)lParam;
        mmi->ptMinTrackSize.x = 640;
        mmi->ptMinTrackSize.y = 480;
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CLOSE:
        if (g_job) g_job->cancelled = true;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void enableDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        typedef BOOL(WINAPI * SetCtxFn)(HANDLE);
        SetCtxFn fn = (SetCtxFn)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = ((HANDLE)-4)
        if (fn && fn((HANDLE)-4)) return;
    }
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        typedef HRESULT(WINAPI * SetDpiFn)(int);
        SetDpiFn fn = (SetDpiFn)GetProcAddress(shcore, "SetProcessDpiAwareness");
        if (fn) fn(2); // PER_MONITOR_DPI_AWARE
    }
}

static void applyDarkTitleBar(HWND hwnd) {
    typedef HRESULT(WINAPI * DwmSetAttrFn)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return;
    DwmSetAttrFn fn = (DwmSetAttrFn)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (fn) {
        BOOL dark = TRUE;
        // DWMWA_USE_IMMERSIVE_DARK_MODE: 20 (Win10 2004+) / 19 (旧预览版)
        if (FAILED(fn(hwnd, 20, &dark, sizeof(dark)))) fn(hwnd, 19, &dark, sizeof(dark));
    }
}

// ============================================================
// CLI 模式 (测试用): DiskAnalyzer.exe --scan "C:\some\dir" / --disks
// ============================================================

// CLI 输出: 优先写入继承的标准输出句柄 (支持管道/重定向/ConPTY),
// 无句柄时附加父进程控制台
static bool cliPrint(const char* s) {
    DWORD written = 0;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) {
        WriteFile(h, s, (DWORD)strlen(s), &written, nullptr);
        WriteFile(h, "\n", 1, &written, nullptr);
        return true;
    }
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        h = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h && h != INVALID_HANDLE_VALUE) {
            WriteFile(h, s, (DWORD)strlen(s), &written, nullptr);
            WriteFile(h, "\n", 1, &written, nullptr);
            CloseHandle(h);
            return true;
        }
    }
    return false;
}

static int runCli(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    std::wstring cmd = argv[1];
    if (cmd == L"--disks") {
        cliPrint(buildDisksJson().c_str());
        return 0;
    }
    if (cmd == L"--scan" && argc > 2) {
        std::wstring path = normalizePath(argv[2]);
        DWORD attr = path.size() >= 3 ? GetFileAttributesW((L"\\\\?\\" + path).c_str()) : INVALID_FILE_ATTRIBUTES;
        if (attr == INVALID_FILE_ATTRIBUTES) {
            cliPrint(("{\"error\":\"path not found: " + narrow(path) + "\"}").c_str());
            return 1;
        }
        if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            cliPrint("{\"error\":\"not a directory\"}");
            return 1;
        }
        int n = (int)std::thread::hardware_concurrency();
        n = std::clamp(n, 2, 8);
        auto job = startScanJob(path, nullptr, n);
        while (!job->finished.load() && !job->cancelled.load()) Sleep(50);
        if (!job->errorMessage.empty()) {
            cliPrint(("{\"error\":\"" + narrow(job->errorMessage) + "\"}").c_str());
            return 1;
        }
        cliPrint(job->resultJson.c_str());
        return 0;
    }
    cliPrint("usage: DiskAnalyzer.exe [--scan <path> | --disks]");
    return 0;
}

// ============================================================
// 入口
// ============================================================

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc > 1 && argv && (wcscmp(argv[1], L"--scan") == 0 || wcscmp(argv[1], L"--disks") == 0)) {
        int r = runCli(argc, argv);
        LocalFree(argv);
        return r;
    }
    if (argv) LocalFree(argv);

    enableDpiAwareness();

    // 用户数据目录: %LOCALAPPDATA%\DiskAnalyzer\WebView2
    wchar_t base[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, base))) {
        g_userDataFolder = std::wstring(base) + L"\\DiskAnalyzer\\WebView2";
    } else {
        g_userDataFolder = L"DiskAnalyzer\\WebView2";
    }

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.lpszClassName = L"DiskAnalyzerWnd";
    wc.lpfnWndProc = WndProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(0, L"DiskAnalyzerWnd", L"磁盘分析器",
                             WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 800,
                             nullptr, nullptr, hInst, nullptr);
    if (!g_hwnd) return 1;
    applyDarkTitleBar(g_hwnd);

    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;

    if (!loadWebView2Runtime()) {
        MessageBoxW(g_hwnd,
                    L"未找到 WebView2 运行时。\n\n请安装 Microsoft Edge WebView2 Runtime 后重试:\n"
                    L"https://developer.microsoft.com/microsoft-edge/webview2/",
                    L"磁盘分析器", MB_ICONERROR | MB_OK);
        return 1;
    }

    auto* handler = new ComHandler();
    g_attempts = 0;
    HRESULT hr = handler->createEnvAttempt();
    if (FAILED(hr)) {
        MessageBoxW(g_hwnd, L"创建 WebView2 环境失败。", L"磁盘分析器", MB_ICONERROR | MB_OK);
        return 1;
    }

    // 泵消息直到 WebView2 初始化完成
    MSG msg;
    while (!g_webviewReady.load() && !g_webviewFailed.load()) {
        BOOL r = GetMessageW(&msg, nullptr, 0, 0);
        if (r <= 0) break;
        if (msg.message == WM_QUIT) return 0;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (!g_webviewReady.load()) {
        MessageBoxW(g_hwnd, L"WebView2 初始化失败，请确认 Edge WebView2 运行时已正确安装。",
                    L"磁盘分析器", MB_ICONERROR | MB_OK);
        return 1;
    }

    SetTimer(g_hwnd, 1, 150, nullptr);
    ShowWindow(g_hwnd, nCmdShow ? nCmdShow : SW_SHOW);
    UpdateWindow(g_hwnd);

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_job) g_job->cancelled = true;
    return 0;
}
