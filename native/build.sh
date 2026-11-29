#!/usr/bin/env bash
# ============================================================
#  Disk Analyzer (Windows 原生版) —— 在 Linux 上交叉编译
#
#  依赖:
#    apt install g++-mingw-w64-x86-64 python3
#    (需要 posix 线程模型: x86_64-w64-mingw32-g++-posix)
#
#  用法:
#    ./build.sh            # 生成 DiskAnalyzer.exe
# ============================================================
set -euo pipefail
cd "$(dirname "$0")"

CXX="${CXX:-x86_64-w64-mingw32-g++-posix}"
if ! command -v "$CXX" >/dev/null 2>&1; then
    echo "找不到 $CXX，请安装 g++-mingw-w64-x86-64（posix 线程模型）" >&2
    exit 1
fi

echo "==> 生成 index_html.h"
python3 make_header.py

# mingw 头文件在 Linux 上是小写 eventtoken.h，而 WebView2.h 引用 EventToken.h
# （Windows 文件系统不区分大小写，Linux 区分，这里补一个大小写 shim）
shim="$(mktemp -d)"
trap 'rm -rf "$shim"' EXIT
found=""
for cand in \
    /usr/share/mingw-w64/include/eventtoken.h \
    /usr/x86_64-w64-mingw32/include/eventtoken.h \
    /usr/lib/gcc/x86_64-w64-mingw32/include/eventtoken.h; do
    if [ -f "$cand" ]; then found="$cand"; break; fi
done
if [ -z "$found" ]; then
    echo "警告: 找不到 eventtoken.h，构建可能失败" >&2
else
    mkdir -p "$shim"
    ln -sf "$found" "$shim/EventToken.h"
fi

echo "==> 编译 DiskAnalyzer.exe"
"$CXX" main.cpp -o DiskAnalyzer.exe \
    -I"$shim" \
    -std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type \
    -municode -mwindows -static -pthread \
    -lole32 -lshell32 -lshlwapi -luser32 -lgdi32 -ladvapi32 -ldwmapi

ls -lh DiskAnalyzer.exe
echo "OK: native/DiskAnalyzer.exe"
