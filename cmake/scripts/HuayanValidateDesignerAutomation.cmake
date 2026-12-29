# HuayanValidateDesignerAutomation.cmake — Designer headless 自动化门禁（CTest label: validate）
#
# 验证 Designer 的 headless 自动化 CLI 在 offscreen 下确实落盘：
#   HuayanDesigner[.exe] --automation-open <canonical 例> --automation-save <out>.hy
# 并校验 <out>.hy 是合法 canonical 文档（schemaVersion / metadata / content 标记齐全）。
#
# 设计要点（与 D11 一致）：
#   - **纯 CMake 实现**（file(READ) + string(FIND) 校验 canonical 标记），不依赖 Python，
#     因此无需在 HuayanGateInventory.cmake 的 _GI_ALLOW 登记 Python 例外；保持
#     「构建链不依赖 Python」。
#   - 本门禁刻意 label=validate，**不参与** build.cmd verify 的 unit/contract/integration/
#     boundary 阶段；仅由 CI / `ctest -L validate` 显式执行。
#   - 若当前 Scope 未构建 Designer（如 backend-local），exe 不存在 ⇒ SKIP（exit 0），
#     不影响其它门禁与跨 Scope 的 verify 收敛。
#   - 落盘成功/失败的同时，Designer 会把结果写入 %TEMP%/huayan-designer-startup-<PID>-<unique>.log
#     （"Automation open/save completed" / "Automation open failed" / "Automation save failed"），
#     CI 可据此定位，无需依赖 GUI 子系统 exe 不可见的 stdout。

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _da_root)

# 定位 Designer 可执行文件（Windows 带 .exe；其它平台无后缀）；未构建则 SKIP
set(_da_exe "")
foreach(_cand
        "${HUAYAN_BUILD_BIN}/bin/HuayanDesigner.exe"
        "${HUAYAN_BUILD_BIN}/install/bin/HuayanDesigner.exe"
        "${HUAYAN_BUILD_BIN}/bin/HuayanDesigner"
        "${HUAYAN_BUILD_BIN}/install/bin/HuayanDesigner")
    if(EXISTS "${_cand}")
        set(_da_exe "${_cand}")
        break()
    endif()
endforeach()
if(_da_exe STREQUAL "")
    message(NOTICE "[SKIP] 当前 Scope 未构建 Designer（Designer headless 自动化门禁跳过）。")
    return()
endif()

set(_da_example "${_da_root}/examples/projects/pump-station-monitoring-canonical.hy")
if(NOT EXISTS "${_da_example}")
    message(FATAL_ERROR "[FAIL] canonical 样例缺失：${_da_example}")
endif()

if(NOT DEFINED HUAYAN_BUILD_BIN OR HUAYAN_BUILD_BIN STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_BUILD_BIN=<构建目录>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_BUILD_BIN}" _da_bin)
set(_da_out "${_da_bin}/huayan-designer-automation-out.hy")

# 用 offscreen 平台，避免在无显示的 CI 上创建窗口而阻塞/失败
set(ENV{QT_QPA_PLATFORM} "offscreen")

# 定位 Qt 运行时并加入 PATH：本仓库的 windeployqt 未把 Qt DLL 部署到 bin/ 旁，
# 且 CI / CTest 环境不一定在 PATH 提供 Qt bin ⇒ 由本脚本自行检索（标准 Qt 安装目录 +
# 构建树），避免对外部环境做假设，也不引入 Python / 修改构建链（符合 D11）。
set(_da_qt_bin "")
foreach(_qpat
        "${_da_bin}/bin/Qt6Core.dll"
        "C:/Qt/*/msvc*/bin/Qt6Core.dll"
        "D:/Qt/*/msvc*/bin/Qt6Core.dll"
        "E:/Qt/*/msvc*/bin/Qt6Core.dll"
        "${_da_bin}/install/bin/Qt6Core.dll")
    file(GLOB _da_qt_hits "${_qpat}")
    if(_da_qt_hits)
        list(GET _da_qt_hits 0 _da_qt_core)
        get_filename_component(_da_qt_bin "${_da_qt_core}" DIRECTORY)
        break()
    endif()
endforeach()
if(_da_qt_bin STREQUAL "")
    message(NOTICE "[WARN] 未找到 Qt 运行时（Qt6Core.dll）；若 exe 因 DLL 缺失失败，"
                    "请确认 Qt bin 已在 PATH 或已随 exe 部署。")
else()
    set(ENV{PATH} "${_da_qt_bin};$ENV{PATH}")
    message(NOTICE "  qt = ${_da_qt_bin}")
endif()

message(NOTICE "==== Designer headless 自动化门禁（validate）====")
message(NOTICE "  exe = ${_da_exe}")
message(NOTICE "  in  = ${_da_example}")
message(NOTICE "  out = ${_da_out}")

execute_process(
    COMMAND "${_da_exe}"
            --automation-open "${_da_example}"
            --automation-save "${_da_out}"
    RESULT_VARIABLE _da_rc
    TIMEOUT 180)

if(NOT _da_rc EQUAL 0)
    message(FATAL_ERROR
        "[FAIL] Designer 自动化 CLI 退出码=${_da_rc}（期望 0）。\n"
        "       详见启动日志 %TEMP%/huayan-designer-startup-<PID>-<unique>.log 的"
        " 'Automation open/save completed' / 'Automation open failed' / 'Automation save failed'。")
endif()

if(NOT EXISTS "${_da_out}")
    message(FATAL_ERROR
        "[FAIL] Designer 自动化 CLI 未落盘：${_da_out}（退出码 0 但文件缺失）。\n"
        "       这是 #2991 早期「headless 下不落盘」演示缺口的回归信号。")
endif()

# 纯 CMake canonical 标记校验（不依赖 Python）
file(READ "${_da_out}" _da_body)
set(_da_missing "")
foreach(_marker IN ITEMS "\"schemaVersion\"" "\"metadata\"" "\"content\"")
    string(FIND "${_da_body}" "${_marker}" _pos)
    if(_pos EQUAL -1)
        list(APPEND _da_missing "${_marker}")
    endif()
endforeach()
if(NOT _da_missing STREQUAL "")
    message(FATAL_ERROR "[FAIL] 落盘文件缺少 canonical 标记：${_da_missing}")
endif()

message(NOTICE "[ OK ] Designer headless 自动化门禁通过（落盘 + canonical 结构完整）。")
