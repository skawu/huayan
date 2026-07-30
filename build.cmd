@echo off
REM ============================================================================
REM  Huayan 统一构建入口（Windows）
REM
REM  这是 Huayan 唯一公开构建入口。它只负责定位 Python 并转发参数，
REM  不查找 Qt、不拼 CMake 参数、不部署 DLL。所有逻辑在
REM  tools/build/huayan_build.py 与 huayan_build 包中实现。
REM ============================================================================
setlocal enabledelayedexpansion
set "SCRIPT_DIR=%~dp0"
set "ENTRY=%SCRIPT_DIR%tools\build\huayan_build.py"
set "PY="

where py >nul 2>nul && set "PY=py"
if not defined PY (where python >nul 2>nul && set "PY=python")
if not defined PY (where python3 >nul 2>nul && set "PY=python3")
if not defined PY (
    echo [FAIL] 未找到 Python。请安装 Python 3.11+ 并加入 PATH，或使用 py launcher。
    exit /b 1
)

"%PY%" "%ENTRY%" %*
set "RC=%ERRORLEVEL%"
endlocal & exit /b %RC%
