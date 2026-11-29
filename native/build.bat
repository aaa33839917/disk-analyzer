@echo off
rem ============================================================
rem  Disk Analyzer (Windows 原生版) 构建脚本
rem
rem  依赖: MinGW-w64 g++，必须是 posix 线程模型
rem        (否则 std::thread / std::mutex 不可用)
rem  用法: build.bat
rem        或先设置 MINGW64=C:\mingw64 再运行
rem ============================================================
setlocal
if defined MINGW64 set "PATH=%MINGW64%\bin;%PATH%"
cd /d "%~dp0"

where g++.exe >nul 2>nul
if errorlevel 1 (
  echo 找不到 g++。请把 MinGW-w64 的 bin 目录加入 PATH，或设置 MINGW64 环境变量。
  exit /b 1
)

rem 1) 用最新的 ../index.html 重新生成内嵌页面
python make_header.py
if errorlevel 1 (
  echo 生成 index_html.h 失败（需要 Python 3）。
  exit /b 1
)

rem 2) 编译单文件 exe（静态链接，不依赖额外 DLL）
g++.exe main.cpp -o DiskAnalyzer.exe ^
  -std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type ^
  -municode -mwindows -static -pthread ^
  -lole32 -lshell32 -lshlwapi -luser32 -lgdi32 -ladvapi32 -ldwmapi

if errorlevel 1 (
  echo BUILD FAILED
  exit /b 1
)
echo OK: DiskAnalyzer.exe
