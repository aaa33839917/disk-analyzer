#!/usr/bin/env python3
"""
Disk Analyzer —— 单文件 Linux 磁盘占用可视化工具（Web 版）

用法:
    python3 server.py                              # 默认监听 127.0.0.1:8765
    python3 server.py 9000                         # 指定端口
    python3 server.py --host 0.0.0.0 --token s3cret # 局域网访问（强烈建议同时带 token）
    python3 server.py --root /vol1 --root /home     # 只允许扫描这些根目录

依赖: 只有 Python 3.8+ 标准库，以及系统的 du / df（GNU coreutils）。
"""

import argparse
import http.server
import json
import os
import secrets
import select
import socket
import stat
import subprocess
import sys
import threading
import time
import urllib.parse
from pathlib import Path
from socketserver import ThreadingMixIn

__version__ = "0.1.0"

BASE_DIR = Path(__file__).resolve().parent
SCAN_TIMEOUT = 600        # 单次扫描最长秒数
POLL_INTERVAL = 0.2       # 轮询 du 输出的间隔，用于及时发现客户端断连
DEFAULT_MAX_SCANS = 2     # 同时进行的扫描数上限

# 伪文件系统 / 容器分层挂载，不代表真实磁盘容量，显示在顶部只会造成噪音
PSEUDO_FSTYPES = frozenset({
    "devtmpfs", "tmpfs", "efivarfs", "efivars", "overlay", "proc", "sysfs",
    "cgroup", "cgroup2", "squashfs", "ramfs", "autofs", "debugfs",
    "securityfs", "pstore", "bpf", "tracefs", "configfs", "fusectl",
    "mqueue", "hugetlbfs", "nsfs", "binfmt_misc", "devpts",
})

DF_FIELDS = "source,fstype,size,used,avail,pcent,target"


class HttpError(Exception):
    """带 HTTP 状态码的内部错误。"""

    def __init__(self, status, message):
        super().__init__(message)
        self.status = status
        self.message = message


class Handler(http.server.BaseHTTPRequestHandler):

    server_version = "DiskAnalyzer/" + __version__

    # ------------------------------------------------------------------ 路由
    def do_GET(self):
        self._dispatch(head_only=False)

    def do_HEAD(self):
        self._dispatch(head_only=True)

    def _dispatch(self, head_only):
        self._head_only = head_only
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path
        query = urllib.parse.parse_qs(parsed.query)
        try:
            self._authorize(query)
            if path in ("/", "/index.html"):
                self._serve_index()
            elif path == "/api/scan":
                self._handle_scan(query.get("path", ["/"])[0])
            elif path == "/api/df":
                self._handle_df()
            elif path == "/api/version":
                self._send_json(200, {"version": __version__})
            elif path == "/favicon.ico":
                self._send_bytes(204, b"", "image/x-icon")
            else:
                raise HttpError(404, "Not found: " + path)
        except HttpError as exc:
            self._send_json(exc.status, {"error": exc.message})
        except (BrokenPipeError, ConnectionResetError):
            pass

    # ------------------------------------------------------------------ 鉴权
    def _authorize(self, query):
        token = self.server.args.token
        if not token:
            return
        supplied = query.get("token", [""])[0] or self.headers.get("X-Auth-Token", "")
        if not supplied or not secrets.compare_digest(supplied, token):
            raise HttpError(401, "token 缺失或不正确")

    # ------------------------------------------------------------------ 静态文件
    def _serve_index(self):
        filepath = BASE_DIR / "index.html"
        try:
            content = filepath.read_bytes()
        except FileNotFoundError:
            raise HttpError(404, "index.html 不存在")
        self._send_bytes(200, content, "text/html; charset=utf-8")

    # ------------------------------------------------------------------ 扫描
    def _handle_scan(self, raw_path):
        if not raw_path:
            raise HttpError(400, "缺少 path 参数")
        # 根路径先解析符号链接：否则 du 不跟随，总量会显示成 0
        path = os.path.realpath(os.path.abspath(urllib.parse.unquote(raw_path)))
        self._check_allowed(path)
        if not os.path.exists(path):
            raise HttpError(404, "路径不存在: " + path)
        if not os.path.isdir(path):
            raise HttpError(400, "不是目录: " + path)

        if not self.server.scan_sem.acquire(timeout=1.0):
            raise HttpError(429, "已有扫描正在进行，请稍后重试")

        try:
            t0 = time.time()
            lines = self._run_du(path)
            if lines is None:      # 客户端已断开，du 已被杀掉，无需再写响应
                return
            payload = self._build_payload(path, lines, t0)
            self._send_json(200, payload)
        finally:
            self.server.scan_sem.release()

    def _check_allowed(self, path):
        roots = self.server.args.roots
        if not roots:
            return
        for root in roots:
            try:
                if os.path.commonpath([path, root]) == root:
                    return
            except ValueError:
                continue
        raise HttpError(403, "路径不在允许范围内（--root）: " + path)

    def _run_du(self, path):
        """执行 du 并增量收集输出。返回行列表；客户端断开时返回 None。"""
        try:
            proc = subprocess.Popen(
                ["du", "-x", "-d", "1", "-B", "1", "--", path],
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                text=True,
                encoding="utf-8",
                errors="replace",
                bufsize=1,
            )
        except FileNotFoundError:
            raise HttpError(500, "系统缺少 du 命令（需要 GNU coreutils）")

        lines = []
        deadline = time.monotonic() + SCAN_TIMEOUT
        timed_out = False
        try:
            while True:
                if not self._client_alive():
                    proc.kill()
                    return None
                if time.monotonic() > deadline:
                    timed_out = True
                    proc.kill()
                    break
                ready, _, _ = select.select([proc.stdout], [], [], POLL_INTERVAL)
                if ready:
                    line = proc.stdout.readline()
                    if not line:
                        break
                    lines.append(line.rstrip("\n"))
        finally:
            try:
                proc.stdout.close()
            except OSError:
                pass
            proc.wait()
        if timed_out:
            raise HttpError(504, "扫描超时（超过 %d 秒），请换一个更小的目录" % SCAN_TIMEOUT)
        return lines

    def _client_alive(self):
        """探测客户端连接是否仍在（MSG_PEEK 不会消费数据）。"""
        try:
            ready, _, _ = select.select([self.connection], [], [], 0)
            if not ready:
                return True
            return bool(self.connection.recv(1, socket.MSG_PEEK))
        except (OSError, ValueError):
            return False

    def _build_payload(self, path, lines, t0):
        sizes = {}
        total = 0
        norm = path.rstrip("/") or "/"
        for line in lines:
            size_s, sep, p = line.partition("\t")
            if not sep:
                continue
            try:
                size = int(size_s)
            except ValueError:
                continue
            name_path = p.rstrip("/") or "/"
            if name_path == norm:
                total = size
            else:
                # du -d 1 只会列出直接子目录，取 basename 即与 listdir 对应
                sizes[os.path.basename(name_path)] = size

        try:
            names = os.listdir(path)
        except PermissionError:
            raise HttpError(403, "没有权限读取: " + path)
        except OSError as exc:
            raise HttpError(500, "读取目录失败: %s" % exc)

        entries = []
        for name in names:
            full = os.path.join(path, name)
            try:
                st = os.lstat(full)
            except OSError:
                continue
            is_link = stat.S_ISLNK(st.st_mode)
            is_dir = stat.S_ISDIR(st.st_mode)
            if is_link:
                kind = "link"
            elif is_dir:
                kind = "dir"
            else:
                kind = "file"

            size = sizes.get(name)
            if size is None:
                # du 的 -d 1 输出不含普通文件与符号链接，这里单独取
                size = 0 if (is_link or is_dir) else st.st_size

            entries.append({
                "name": name,
                "path": full,
                "size": size,
                "type": kind,
                # 符号链接指向目录时也可下钻（服务端会 realpath 后再扫描）
                "navigable": bool(is_dir or (is_link and os.path.isdir(full))),
            })

        entries.sort(key=lambda e: e["size"], reverse=True)
        return {
            "path": path,
            "total": total,
            "entries": entries,
            "scan_time": round(time.time() - t0, 2),
        }

    # ------------------------------------------------------------------ 文件系统
    def _handle_df(self):
        try:
            proc = subprocess.run(
                ["df", "-B", "1", "--output=" + DF_FIELDS],
                capture_output=True, text=True, timeout=10,
            )
        except FileNotFoundError:
            raise HttpError(500, "系统缺少 df 命令（需要 GNU coreutils）")
        except subprocess.TimeoutExpired:
            raise HttpError(504, "df 执行超时")
        if proc.returncode != 0 and not proc.stdout.strip():
            raise HttpError(500, "df 执行失败: " + (proc.stderr or "").strip()[:200])

        filesystems = []
        seen = set()
        for line in proc.stdout.splitlines()[1:]:
            parts = line.split(None, 6)
            if len(parts) < 7:
                continue
            source, fstype, size_s, used_s, avail_s, pcent, target = parts
            if fstype in PSEUDO_FSTYPES:
                continue
            try:
                size, used, avail = int(size_s), int(used_s), int(avail_s)
            except ValueError:
                continue
            # 同一设备被挂载多次（容器 overlay、bind mount）只保留第一条
            key = (source, size, used)
            if key in seen:
                continue
            seen.add(key)
            filesystems.append({
                "source": source,
                "fstype": fstype,
                "size": size,
                "used": used,
                "avail": avail,
                "pcent": pcent,
                "target": target,
            })

        filesystems.sort(key=lambda f: f["size"], reverse=True)
        self._send_json(200, {"filesystems": filesystems})

    # ------------------------------------------------------------------ 响应
    def _send_bytes(self, status, body, content_type, length=None):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body) if length is None else length))
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        if not getattr(self, "_head_only", False) and body:
            self.wfile.write(body)

    def _send_json(self, status, data):
        body = json.dumps(data).encode("utf-8")
        self._send_bytes(status, body, "application/json; charset=utf-8")

    def log_message(self, fmt, *args):
        if getattr(self.server.args, "verbose", False):
            sys.stderr.write("%s - %s\n" % (self.address_string(), fmt % args))


class DiskAnalyzerServer(ThreadingMixIn, http.server.HTTPServer):

    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, address, handler, args):
        super().__init__(address, handler)
        self.args = args
        limit = args.max_scans if args.max_scans > 0 else 999
        self.scan_sem = threading.Semaphore(limit)


def lan_addresses():
    """尽力找出本机对外可用的 IPv4 地址，用于启动时打印提示。"""
    found = set()
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            found.add(info[4][0])
    except OSError:
        pass
    try:
        probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            probe.connect(("8.8.8.8", 80))
            found.add(probe.getsockname()[0])
        finally:
            probe.close()
    except OSError:
        pass
    usable = []
    for addr in sorted(found):
        if addr.startswith("127.") or addr.startswith("169.254."):
            continue
        usable.append(addr)
    return usable


def build_parser():
    parser = argparse.ArgumentParser(
        prog="server.py",
        description="Disk Analyzer —— 单文件 Linux 磁盘占用可视化工具（Web 版）",
    )
    parser.add_argument("port", nargs="?", type=int, default=8765, help="监听端口，默认 8765")
    parser.add_argument("--host", default="127.0.0.1",
                        help="监听地址，默认 127.0.0.1；局域网访问用 0.0.0.0")
    parser.add_argument("--token", default="",
                        help="访问令牌；设置后所有请求需带 ?token= 或 X-Auth-Token 头")
    parser.add_argument("--root", action="append", default=[], metavar="PATH",
                        help="允许扫描的根目录，可重复；不填表示不限制")
    parser.add_argument("--max-scans", type=int, default=DEFAULT_MAX_SCANS,
                        help="并发扫描数上限，默认 %d" % DEFAULT_MAX_SCANS)
    parser.add_argument("--verbose", action="store_true", help="打印访问日志")
    parser.add_argument("--version", action="version", version="%(prog)s " + __version__)
    return parser


def main(argv=None):
    args = build_parser().parse_args(argv)
    args.roots = [os.path.realpath(os.path.abspath(r)) for r in args.root]

    try:
        server = DiskAnalyzerServer((args.host, args.port), Handler, args)
    except OSError as exc:
        sys.stderr.write("无法监听 %s:%d —— %s\n" % (args.host, args.port, exc))
        return 1

    printable_host = "127.0.0.1" if args.host in ("", "0.0.0.0") else args.host
    print("Disk Analyzer %s" % __version__)
    print("  本地:   http://%s:%d" % (printable_host, args.port))
    if args.host in ("0.0.0.0", "::", ""):
        for addr in lan_addresses():
            print("  局域网: http://%s:%d" % (addr, args.port))
    if args.token:
        print("  鉴权:   已开启（?token=... 或 X-Auth-Token 头）")
    elif args.host not in ("127.0.0.1", "localhost", "::1"):
        print("  警告:   未设置 --token，同网段任何人都能扫描并列举本机文件", file=sys.stderr)
    if args.roots:
        print("  白名单: " + ", ".join(args.roots))
    print("  并发扫描上限: %d" % (args.max_scans if args.max_scans > 0 else 999))
    sys.stdout.flush()

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n已停止")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
