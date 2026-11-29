# Disk Analyzer

一个**零依赖**的磁盘占用可视化工具。把目录树画成树状图（squarified treemap），一眼看出空间到底被什么吃掉了；点击色块即可逐层下钻。

同一种界面提供两种形态：

| 形态 | 运行环境 | 入口 |
|---|---|---|
| **Web 版** | Linux / macOS，只需 Python 3.8+ 标准库 | `python3 server.py` |
| **Windows 原生版** | Windows 10/11 + Edge WebView2 运行时，单个 exe | `native/DiskAnalyzer.exe` |

![界面截图](docs/screenshot.png)

移动端（≤880px）自动切换为上下布局，磁盘条默认收起：

<p align="center"><img src="docs/screenshot-mobile.png" width="300" alt="移动端截图"></p>

## 特性

- **树状图可视化**：自带的 squarified 算法，块面积严格正比于占用大小，不会出现极端长条
- **逐层下钻**：点色块 / 文件列表 / 面包屑都能进目录，`Esc`、`Backspace` 返回上一级
- **磁盘总览**：顶部展示各文件系统的已用/总量与使用率，点击可跳到对应挂载点
- **实时计时**：扫描耗时、当前扫描路径实时更新，可随时取消
- **中文友好**：目录名按真实字宽截断，中文标签不会溢出到相邻色块
- **零依赖**：前端是普通 HTML + 原生 SVG，没有构建步骤、没有 npm
- **两种宿主共用一份前端**：`index.html` 检测到 `chrome.webview` 就走 Windows 消息桥，否则走 HTTP

## 快速开始（Web 版）

```bash
git clone https://github.com/aaa33839917/disk-analyzer.git
cd disk-analyzer
python3 server.py                 # 默认 127.0.0.1:8765
```

浏览器打开 <http://127.0.0.1:8765/>，在右上角输入要分析的绝对路径（默认分析 `/`）。

指定端口 / 换监听地址：

```bash
python3 server.py 9000
python3 server.py --host 0.0.0.0 --token my-secret
```

> 依赖系统的 `du`、`df`（GNU coreutils）。Debian/Ubuntu 自带，容器镜像（如 alpine 用 BusyBox）可能不兼容。

## 命令行参数

| 参数 | 默认 | 说明 |
|---|---|---|
| `port`（位置参数） | `8765` | 监听端口 |
| `--host` | `127.0.0.1` | 监听地址。局域网访问用 `0.0.0.0`，**请务必同时设 `--token`** |
| `--token` | 空 | 访问令牌。设置后请求需带 `?token=...` 或 `X-Auth-Token` 头 |
| `--root PATH` | 不限制 | 允许扫描的根目录，可重复。越界请求返回 403 |
| `--max-scans N` | `2` | 同时进行的扫描数上限，超出的请求返回 429 |
| `--verbose` | 关 | 打印访问日志 |
| `--version` | — | 打印版本号 |

## 安全说明

0.1 的默认配置是**只监听 `127.0.0.1`**——早期版本默认 `0.0.0.0` 且无鉴权，等于把整台机器的文件名清单和目录结构暴露给同网段任何人，扫描还能被反复触发打满磁盘 I/O。

如果要给局域网用，请至少做一个：

```bash
# 方案一：开令牌
python3 server.py --host 0.0.0.0 --token "$(python3 -c 'import secrets;print(secrets.token_urlsafe(24))')"

# 方案二：限制可扫描范围（推荐和令牌一起用）
python3 server.py --host 0.0.0.0 --token <token> --root /vol1 --root /home
```

另外建议用非 root 用户运行，这样越权读取会被系统权限拦住。

## HTTP API

| 路径 | 说明 |
|---|---|
| `GET /` | 页面 |
| `GET /api/scan?path=/abs/path` | 扫描目录，返回 `{path,total,entries,scan_time}` |
| `GET /api/df` | 文件系统列表（已过滤 tmpfs/overlay 等伪文件系统并按设备去重） |
| `GET /api/version` | 版本号 |

`entries[]` 的每项是 `{name, path, size, type, navigable}`，`type` 为 `dir` / `file` / `link`。

```bash
curl -s 'http://127.0.0.1:8765/api/scan?path=/var/log' | python3 -m json.tool | head -30
```

## Windows 原生版

`native/` 是 C++ + WebView2 的单文件实现，扫描由内置多线程引擎完成（不依赖 `du`），发布页附有编译好的 `DiskAnalyzer.exe`。

- 需要系统已安装 **Microsoft Edge WebView2 运行时**（Windows 11 自带；Win10 可从微软官网安装）
- 扫描用多线程遍历，比 Web 版单进程 `du` 快很多
- 双击文件列表中的文件项会在资源管理器中定位；不支持 UNC 路径，请填 `C:\...` 形式的绝对路径

### 自行构建

Windows（MinGW-w64，必须是 **posix 线程模型**）：

```bat
set MINGW64=C:\mingw64
native\build.bat
```

Linux 交叉编译：

```bash
sudo apt install g++-mingw-w64-x86-64
native/build.sh
```

两者都会先调用 `native/make_header.py`，把仓库根目录的 `index.html` 生成 `native/index_html.h` 再编译——**改前端后不需要手工同步 C++**。

仓库里 `native/wv2sdk/` 是微软官方 WebView2 SDK（NuGet 包解包），构建脚本不链接其中任何库：运行时通过 `LoadLibrary` 定位系统安装的 WebView2，所以克隆下来即可构建，无需额外下载（SDK 的使用受其自带的 `LICENSE.txt` 约束）。

## 已知限制

- 扫描是单线程 `du -x -d 1`，大目录（几十万文件）会慢；**没有缓存**，每次进/退目录都会重新扫描
- 单次扫描上限 600 秒，超时返回 504
- 符号链接不跟随：显示为 `link` 类型、0 字节，但可以点击下钻（下钻时会解析到真实路径）
- `df` 解析依赖 GNU coreutils 的 `--output`，BusyBox / macOS 上不可用
- 文件名含制表符或换行时 `du` 输出会错位（极少数情况）
- 硬链接只统计一次（总大小正确，但可能落在“第一个遇到”的子目录）
- Windows 版不跟随 junction / 符号链接（避免循环），磁盘条只在启动时读取一次

## 版本

当前 **0.1.0**。发布说明见 [Releases](https://github.com/aaa33839917/disk-analyzer/releases)。

## 许可证

[MIT](LICENSE) © 2026 aaa33839917
