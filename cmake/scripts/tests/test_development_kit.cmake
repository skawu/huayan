# test_development_kit.cmake — Qt SDK Development Kit 工具发现回归门禁
#
# 固化 #2204：Qt SDK Tools/CMake/Ninja 是默认开发工具来源；系统工具仅 fallback；
# Windows MinGW 使用 Qt SDK 配套唯一候选；最低兼容基线与 Qt 链接边界保持不变。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

# CTest 以 "${CMAKE_CURRENT_LIST_DIR}/../../.." 传入 HUAYAN_ROOT，其中含未解析的
# ".." 段；而 HuayanDevelopmentKit 的推导函数返回**规范化**路径。两者逐字比较时
# expected 带 "../.."、actual 已被规范化 ⇒ 必然失败（#2264）。
# 故先规范化为绝对路径，再构造全部期望值。
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

include("${HUAYAN_ROOT}/cmake/scripts/HuayanDevelopmentKit.cmake")

# 测试根使用仓库相对/fixture 路径（worktree 内），不绑定具体用户名、盘符或某台
# 主机 Temp（#2255）。经 get_filename_component(... ABSOLUTE) 规范化，避免 Windows
# 反斜杠、POSIX 正斜杠或 ".." 段导致 SDK Root 推导结果与原始拼接不一致。
get_filename_component(_tmp "${HUAYAN_ROOT}/build/_devkit_test" ABSOLUTE)
set(_sdk "${_tmp}/huayan_devkit_test/Qt")
set(_kit "${_sdk}/6.12.1/gcc_64")
set(_qt6_dir "${_kit}/lib/cmake/Qt6")
file(REMOVE_RECURSE "${_tmp}/huayan_devkit_test")
file(MAKE_DIRECTORY
    "${_qt6_dir}"
    "${_sdk}/Tools/CMake/bin"
    "${_sdk}/Tools/Ninja"
    "${_sdk}/Tools/mingw1310_64/bin")

if(CMAKE_HOST_WIN32)
    set(_fake_cmake "${_sdk}/Tools/CMake/bin/cmake.exe")
    set(_fake_ninja "${_sdk}/Tools/Ninja/ninja.exe")
else()
    set(_fake_cmake "${_sdk}/Tools/CMake/bin/cmake")
    set(_fake_ninja "${_sdk}/Tools/Ninja/ninja")
endif()
file(WRITE "${_fake_cmake}" "synthetic-cmake")
file(WRITE "${_fake_ninja}" "synthetic-ninja")
file(WRITE "${_sdk}/Tools/mingw1310_64/bin/g++.exe" "synthetic-gxx")
file(WRITE "${_sdk}/Tools/mingw1310_64/bin/gcc.exe" "synthetic-gcc")

# 1. Qt Kit / Qt6_DIR 都必须能机械反推出同一个 SDK Root。
huayan_qt_sdk_root_from_prefix("${_kit}" _root_from_kit)
if(NOT _root_from_kit STREQUAL "${_sdk}")
    message(FATAL_ERROR
        "Qt Kit -> SDK Root 推导失败：expected=${_sdk}, actual=${_root_from_kit}")
endif()

huayan_qt_sdk_root_from_qt6_dir("${_qt6_dir}" _root_from_qt6)
if(NOT _root_from_qt6 STREQUAL "${_sdk}")
    message(FATAL_ERROR
        "Qt6_DIR -> SDK Root 推导失败：expected=${_sdk}, actual=${_root_from_qt6}")
endif()
message(NOTICE "[OK]   Qt Kit / Qt6_DIR 可机械推导 Qt SDK Root")

# 2. SDK 内通用工具候选必须被精确发现。
huayan_qt_sdk_cmake_candidate("${_sdk}" _cmake_candidate)
if(NOT _cmake_candidate STREQUAL "${_fake_cmake}")
    message(FATAL_ERROR
        "Qt SDK CMake 候选错误：expected=${_fake_cmake}, actual=${_cmake_candidate}")
endif()

huayan_qt_sdk_ninja_candidate("${_sdk}" _ninja_candidate)
if(NOT _ninja_candidate STREQUAL "${_fake_ninja}")
    message(FATAL_ERROR
        "Qt SDK Ninja 候选错误：expected=${_fake_ninja}, actual=${_ninja_candidate}")
endif()

huayan_tool_is_from_qt_sdk("${_fake_cmake}" "${_sdk}" _cmake_from_sdk)
huayan_tool_is_from_qt_sdk("${_fake_ninja}" "${_sdk}" _ninja_from_sdk)
if(NOT _cmake_from_sdk OR NOT _ninja_from_sdk)
    message(FATAL_ERROR "Qt SDK Tools 来源分类失败")
endif()
message(NOTICE "[OK]   Qt SDK Tools/CMake 与 Tools/Ninja 候选及来源分类正确")

# 3. Windows MinGW 必须唯一命中 Qt SDK 配套工具链；多个版本时不得猜选。
huayan_qt_sdk_mingw_bin_candidate("${_sdk}" _mingw_bin _mingw_count)
if(NOT _mingw_count EQUAL 1 OR NOT _mingw_bin STREQUAL "${_sdk}/Tools/mingw1310_64/bin")
    message(FATAL_ERROR
        "Qt SDK MinGW 唯一候选解析失败：count=${_mingw_count}, bin=${_mingw_bin}")
endif()
file(MAKE_DIRECTORY "${_sdk}/Tools/mingw1200_64/bin")
file(WRITE "${_sdk}/Tools/mingw1200_64/bin/g++.exe" "synthetic-gxx")
file(WRITE "${_sdk}/Tools/mingw1200_64/bin/gcc.exe" "synthetic-gcc")
huayan_qt_sdk_mingw_bin_candidate("${_sdk}" _mingw_ambiguous _mingw_count2)
if(NOT _mingw_count2 EQUAL 2 OR NOT _mingw_ambiguous STREQUAL "")
    message(FATAL_ERROR
        "多个 Qt MinGW 候选未 fail-closed：count=${_mingw_count2}, selected=${_mingw_ambiguous}")
endif()
message(NOTICE "[OK]   Qt SDK MinGW 唯一候选可用，多候选 fail-closed")

# 4. build.cmd bootstrap 必须先通过 Qt 线索（qmake/qtpaths **家族**）解析 SDK Root，
#    再按 explicit > Qt SDK > PATH/System 选择通用工具；常见安装目录只能是 fallback seed。
#
# #2264：断言按**行为 token**（家族循环 + 与 fallback 的先后）而非旧的字面单命令串。
# 实现已把 "qmake6/qtpaths6 单点探测" 演进为 "qmake6|qmake"、"qtpaths6|qtpaths" 家族
# 循环（语义更强：覆盖无 6 后缀的安装），故旧的 `command -v qmake6` 字面断言失效；
# 这里改为断言"家族循环存在、且两者都排在常见目录 fallback 之前"，约束不比原来弱。
# #2700：POSIX 引导逻辑唯一真相源已迁入 scripts/huayan-build.sh，
# build.cmd 只负责 UTF-8 控制台准备与 POSIX shell 定位。
file(READ "${HUAYAN_ROOT}/scripts/huayan-build.sh" _entry)

string(FIND "${_entry}" "for tool_name in qmake6 qmake; do" _posix_qmake_loop)
string(FIND "${_entry}" "qt_sdk_root_from_qmake" _posix_qmake_fn)
string(FIND "${_entry}" "for tool_name in qtpaths6 qtpaths; do" _posix_qtpaths_loop)
string(FIND "${_entry}" "qt_sdk_root_from_qtpaths" _posix_qtpaths_fn)
string(FIND "${_entry}" "[ -d /opt/Qt/Tools ]" _posix_common_root)
if(_posix_qmake_loop EQUAL -1 OR _posix_qmake_fn EQUAL -1
   OR _posix_qtpaths_loop EQUAL -1 OR _posix_qtpaths_fn EQUAL -1
   OR _posix_common_root EQUAL -1
   OR NOT (_posix_qmake_loop LESS _posix_common_root
           AND _posix_qtpaths_loop LESS _posix_common_root))
    message(FATAL_ERROR
        "POSIX bootstrap 必须在 /opt/Qt 等常见路径 fallback 前通过 qmake/qtpaths 家族发现 Qt SDK Root")
endif()

file(READ "${HUAYAN_ROOT}/build.cmd" _win_launcher)
string(FIND "${_win_launcher}" "scripts\\huayan-build.sh" _win_delegate_path)
string(FIND "${_win_launcher}" "%HY_SH%" _win_posix_shell)
if(_win_delegate_path EQUAL -1 OR _win_posix_shell EQUAL -1)
    message(FATAL_ERROR
        "Windows build.cmd 必须通过 POSIX shell 委托给唯一派发脚本 scripts/huayan-build.sh")
endif()
message(NOTICE "[OK]   Windows build.cmd 委托唯一派发脚本，Qt SDK Root bootstrap 与 POSIX 共用同一实现")

string(FIND "${_entry}" "HUAYAN_CMAKE 指定的 CMake 不存在或不可执行" _cmake_explicit)
string(FIND "${_entry}" "Tools/CMake_64/bin/cmake" _cmake_sdk)
string(FIND "${_entry}" "elif command -v cmake >/dev/null 2>&1; then" _cmake_path)
if(_cmake_explicit EQUAL -1 OR _cmake_sdk EQUAL -1 OR _cmake_path EQUAL -1
   OR NOT (_cmake_explicit LESS _cmake_sdk AND _cmake_sdk LESS _cmake_path))
    message(FATAL_ERROR "build.cmd CMake 优先级不是 explicit > Qt SDK > PATH/System")
endif()

string(FIND "${_entry}" "HUAYAN_NINJA 指定的 Ninja 不存在或不可执行" _ninja_explicit)
string(FIND "${_entry}" "Tools/Ninja/ninja" _ninja_sdk)
string(FIND "${_entry}" "elif command -v ninja >/dev/null 2>&1; then" _ninja_path)
if(_ninja_explicit EQUAL -1 OR _ninja_sdk EQUAL -1 OR _ninja_path EQUAL -1
   OR NOT (_ninja_explicit LESS _ninja_sdk AND _ninja_sdk LESS _ninja_path))
    message(FATAL_ERROR "build.cmd Ninja 优先级不是 explicit > Qt SDK > PATH/System")
endif()

string(FIND "${_entry}" "PATH=\"$(dirname -- \"$HY_NINJA\"):$PATH\"" _path_inject)
if(_path_inject EQUAL -1)
    message(FATAL_ERROR "build.cmd 未把已解析 Ninja 目录注入子进程 PATH")
endif()

file(READ "${HUAYAN_ROOT}/cmake/scripts/HuayanDoctor.cmake" _doctor)
string(FIND "${_doctor}" "get_filename_component(_ninja_dir" _doctor_ninja_dir)
string(FIND "${_doctor}" "_huayan_prepend_tool_dir(" _doctor_ninja_inject)
if(_doctor_ninja_dir EQUAL -1 OR _doctor_ninja_inject EQUAL -1)
    message(FATAL_ERROR "doctor 未把二次解析到的 Ninja 注入后续 configure 子进程环境")
endif()

# doctor 的 Qt 自动发现结果也必须贯通到后续 configure：
# - SDK Root hint 要能按当前 platform 补出标准 Qt 6.12.1 Kit；
# - 仅在 Qt 版本/ABI 已通过时导出 Qt6_ROOT，避免 find_package(Qt6) 再次丢失同一 Kit。
string(FIND "${_doctor}" "HUAYAN_QT_SDK_ROOT_HINT" _doctor_sdk_hint)
string(FIND "${_doctor}" "set(ENV{Qt6_ROOT}" _doctor_qt_root_export)
string(FIND "${_doctor}" "Qt configure hint" _doctor_qt_configure_hint)
if(_doctor_sdk_hint EQUAL -1 OR _doctor_qt_root_export EQUAL -1 OR _doctor_qt_configure_hint EQUAL -1)
    message(FATAL_ERROR "doctor 未把 Qt SDK Root/Kit 自动发现结果贯通到后续 configure")
endif()

# doctor 还必须把已解析 **Qt Kit 的 bin** 注入后续子进程 PATH（#931 缺陷回归门禁）。
# 该目录是 Windows 上 Qt 运行时 DLL（Qt6Core.dll 等）的唯一来源；缺失时所有 Qt 链接的
# test 可执行文件以 0xC0000135（STATUS_DLL_NOT_FOUND）退出，dev/verify 会在 CTest 阶段
# 整体失败，而调用方只能手改 PATH 绕过——这正是构建使用指南明文禁止的做法。
string(FIND "${_doctor}" "_huayan_prepend_tool_dir(\"\${_qt_prefix}/bin\")" _doctor_qt_bin_inject)
if(_doctor_qt_bin_inject EQUAL -1)
    message(FATAL_ERROR
        "doctor 未把 Qt Kit bin 注入后续子进程 PATH：Qt 链接的测试会以 0xC0000135 失败（#931）")
endif()

# win-msvc + Debug 下还必须注入 MSVC Debug CRT 与 UCRT 目录：Qt GUI DLL（Qt6Gui.dll 等）
# 传递依赖 *D 版 CRT（MSVCP140D / MSVCP140_1D / MSVCP140_2D / VCRUNTIME140D / ucrtbased），
# 它们不在 Qt Kit bin 下。缺失时同样以 0xC0000135 失败（表现为"大部分通过、个别失败"）。
string(FIND "${_doctor}" "_huayan_prepend_msvc_crt_dirs(" _doctor_crt_inject)
string(FIND "${_doctor}" "debug_nonredist" _doctor_crt_dir)
if(_doctor_crt_inject EQUAL -1 OR _doctor_crt_dir EQUAL -1)
    message(FATAL_ERROR
        "doctor 未注入 MSVC Debug CRT/UCRT 目录：win-msvc Debug 测试会因传递依赖缺失 0xC0000135")
endif()
# ── 缺口 0c：注入之后必须**校验可解析性**（注入 ≠ 可解析）──────────────────────────
# 仅注入目录不足以避免 0xC0000135：目录里可能没有所需 DLL（Qt 静态 Kit、只装 headers、
# VS 工作负载不全、Windows SDK 无 UCRT Debug）。故 doctor 必须把"注入结果"作为可判定项
# 报出，失败时给出与 cl.exe 缺失同级的指引——而不是把失败留给 CTest 阶段由调用方猜。
string(FIND "${_doctor}" "_huayan_prepend_msvc_crt_dirs(\"\${_cl}\" _crt_status)" _doctor_crt_status)
string(FIND "${_doctor}" "MSVC Debug CRT/UCRT" _doctor_crt_report)
if(_doctor_crt_status EQUAL -1 OR _doctor_crt_report EQUAL -1)
    message(FATAL_ERROR
        "doctor 未回传/未报出 MSVC Debug CRT 注入结果：注入≠可解析，缺失会推迟到 CTest 阶段 0xC0000135（缺口 0c）")
endif()
string(FIND "${_doctor}" "msvcp140d.dll" _doctor_crt_dll_probe)
string(FIND "${_doctor}" "ucrtbased.dll" _doctor_ucrt_dll_probe)
if(_doctor_crt_dll_probe EQUAL -1 OR _doctor_ucrt_dll_probe EQUAL -1)
    message(FATAL_ERROR
        "doctor 未对 CRT/UCRT 目录做 DLL 存在性校验（msvcp140d.dll / ucrtbased.dll）：缺口 0c 未闭环")
endif()
string(FIND "${_doctor}" "Qt runtime bin" _doctor_qt_runtime_report)
string(FIND "${_doctor}" "Qt6Cored.dll" _doctor_qt_debug_dll_probe)
if(_doctor_qt_runtime_report EQUAL -1 OR _doctor_qt_debug_dll_probe EQUAL -1)
    message(FATAL_ERROR
        "doctor 未对 Qt Kit bin 做运行时 DLL 存在性校验（Qt6Core[d].dll / Qt6Gui[d].dll）：缺口 0c 未闭环")
endif()
message(NOTICE "[OK]   doctor 已校验 Qt bin 与（Debug）CRT/UCRT 的运行时 DLL 可解析性（缺口 0c）")

message(NOTICE "[OK]   bootstrap/doctor 已把 Ninja 与 Qt Kit（含运行时 bin）贯通到真实 CMake configure")

# 5. 最低兼容基线不得因默认开发工具来源改变。
file(READ "${HUAYAN_ROOT}/CMakePresets.json" _presets)
string(JSON _schema GET "${_presets}" version)
string(JSON _major GET "${_presets}" cmakeMinimumRequired major)
string(JSON _minor GET "${_presets}" cmakeMinimumRequired minor)
if(NOT _schema EQUAL 3 OR NOT _major EQUAL 3 OR NOT _minor EQUAL 22)
    message(FATAL_ERROR
        "Qt SDK Development Kit 不得抬高 Preset/CMake 基线：schema=${_schema}, minimum=${_major}.${_minor}")
endif()
message(NOTICE "[OK]   CMakePresets schema v3 / CMake 3.22 最低兼容基线保持")

# POSIX executable fixtures exercise actual qmake discovery, not source tokens.
if(NOT CMAKE_HOST_WIN32)
    include("${HUAYAN_ROOT}/cmake/scripts/HuayanDoctor.cmake")
    set(HUAYAN_PLATFORM linux-gcc)
    set(HUAYAN_QT_SDK_ROOT_HINT "${_sdk}")
    set(_old "${_sdk}/6.8.3/gcc_64")
    foreach(_fixture IN ITEMS "${_old}" "${_kit}")
        file(MAKE_DIRECTORY "${_fixture}/bin")
        if(_fixture STREQUAL _old)
            set(_fixture_version "6.8.3")
        else()
            set(_fixture_version "${HUAYAN_REQUIRED_QT_VERSION}")
        endif()
        file(WRITE "${_fixture}/bin/qmake" "#!/bin/sh\ncase \"$2\" in\nQT_VERSION) echo '${_fixture_version}' ;;\nQT_INSTALL_PREFIX) echo '${_fixture}' ;;\nQMAKE_XSPEC) echo linux-g++ ;;\n*) exit 1 ;;\nesac\n")
        file(CHMOD "${_fixture}/bin/qmake" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    endforeach()
    set(ENV{QTDIR} "${_old}")
    set(ENV{Qt6_DIR} "")
    set(ENV{CMAKE_PREFIX_PATH} "")
    huayan_find_qt("" _found _version _abi _root)
    if(NOT _found STREQUAL _kit OR NOT _version STREQUAL HUAYAN_REQUIRED_QT_VERSION)
        message(FATAL_ERROR "Qt discovery did not skip obsolete Kit: ${_found}, ${_version}")
    endif()
    huayan_find_qt("${_old}" _found _version _abi _root)
    if(NOT _found STREQUAL "")
        message(FATAL_ERROR "Explicit obsolete Kit unexpectedly admitted")
    endif()
    message(NOTICE "[OK] Qt discovery skips obsolete automatic Kit and rejects explicit obsolete Kit")
endif()

file(REMOVE_RECURSE "${_tmp}/huayan_devkit_test")
message(NOTICE "  [OK] test_development_kit 通过")
