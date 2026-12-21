#!/bin/sh
echo \" <<'__HUAYAN_POLYGLOT__' >/dev/null ">NUL "
@rem 双语引导壳（对齐 Eclipse 4diac compile.cmd）：本文件不再包含派发逻辑，
@rem 仅做 Windows 端的 UTF-8 控制台准备与 POSIX shell 定位，再把全部工作交给
@rem scripts/huayan-build.sh（唯一派发真相源）。POSIX 端经下方 heredoc 跳过本段后，
@rem 同样 exec 该脚本。Windows 首行会打印一次无害的 "'#!' is not recognized"。
@echo off
setlocal EnableExtensions
set "HY_ORIG_CP=65001"
for /f "delims=" %%i in ('chcp') do set "HY_CP_LINE=%%i"
for /f "tokens=2 delims=:" %%j in ("%HY_CP_LINE%") do set "HY_ORIG_CP=%%j"
set "HY_ORIG_CP=%HY_ORIG_CP: =%"
if not defined HY_ORIG_CP set "HY_ORIG_CP=65001"
rem #2700 Windows UTF-8 console contract: switch to 65001 before any Chinese output, restore caller codepage before exit.
chcp 65001 >nul 2>&1

rem ── 定位 POSIX shell（Git for Windows 的 sh.exe）；找不到则明确报错 ────────
set "HY_SH="
for %%S in (
    "%ProgramFiles%\Git\bin\sh.exe"
    "%ProgramFiles(x86)%\Git\bin\sh.exe"
    "%ProgramW6432%\Git\bin\sh.exe"
) do if not defined HY_SH if exist %%S set "HY_SH=%%~S"
if not defined HY_SH (
    for /f "delims=" %%I in ('where sh 2^>nul') do if not defined HY_SH set "HY_SH=%%I"
)
if not defined HY_SH (
    echo [FAIL] 未找到 POSIX shell（Git for Windows 的 sh.exe）。
    echo        请安装 Git for Windows，或将 sh.exe 所在目录加入 PATH。
    chcp %HY_ORIG_CP% >nul 2>&1
    exit /b 1
)

rem ── 仓库根 = build.cmd 所在目录；调用唯一派发脚本 ──────────────────────
set "HY_ROOT=%~dp0"
if "%HY_ROOT:~-1%"=="\" set "HY_ROOT=%HY_ROOT:~0,-1%"
"%HY_SH%" "%HY_ROOT%\scripts\huayan-build.sh" %*
set "HY_RC=%ERRORLEVEL%"
chcp %HY_ORIG_CP% >nul 2>&1
exit /b %HY_RC%
__HUAYAN_POLYGLOT__
exec /bin/sh "$(dirname "$0")/scripts/huayan-build.sh" "$@"
