# test_mingw_path.cmake — Qt MinGW 工具链定位算法样例校验（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_mingw_path.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 复现 #1200 P1-1 的路径推导：从 Qt6_DIR=<kit>/lib/cmake/Qt6 反推 QT_KIT_ROOT
# （上三级）、QT_INSTALL_ROOT（再上两级），再在 <install>/Tools 下唯一命中
# g++.exe/gcc.exe 所在的 bin。用合成目录树验证推导公式与唯一性判定。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_tmp "${CMAKE_CURRENT_BINARY_DIR}/mingw_test_qt")

# 构造：<install>/6.8.3/mingw_64/lib/cmake/Qt6 + <install>/Tools/mingw1310_64/bin
file(REMOVE_RECURSE "${_tmp}")
file(MAKE_DIRECTORY "${_tmp}/6.8.3/mingw_64/lib/cmake/Qt6")
file(MAKE_DIRECTORY "${_tmp}/Tools/mingw1310_64/bin")
file(WRITE "${_tmp}/Tools/mingw1310_64/bin/g++.exe" "x")
file(WRITE "${_tmp}/Tools/mingw1310_64/bin/gcc.exe" "x")

# Qt6_DIR 是 Windows 风格（runner 里 install-qt-action 给的是 C:/Qt/...），
# 这里用 forward-slash 绝对路径模拟 POSIX 转换后的结果。
set(_qt6_posix "${_tmp}/6.8.3/mingw_64/lib/cmake/Qt6")

# ── 1. 路径推导公式 ───────────────────────────────────────────────────────
# Qt6_DIR=<install>/<version>/<kit>/lib/cmake/Qt6。
# QT_KIT_ROOT = Qt6_DIR/../../.. = <install>/<version>/<kit>（Kit 根）
# QT_INSTALL_ROOT = QT_KIT_ROOT/../.. = <install>（Qt 安装根，Tools 在此之下）
get_filename_component(_kit1 "${_qt6_posix}/../../.." ABSOLUTE)
get_filename_component(_install1 "${_kit1}/../.." ABSOLUTE)
if(NOT _kit1 STREQUAL "${_tmp}/6.8.3/mingw_64")
    message(FATAL_ERROR "QT_KIT_ROOT 推导错误： ${_kit1}")
endif()
if(NOT _install1 STREQUAL "${_tmp}")
    message(FATAL_ERROR "QT_INSTALL_ROOT 推导错误： ${_install1}")
endif()
message(NOTICE "[OK]   QT_KIT_ROOT / QT_INSTALL_ROOT 从 Qt6_DIR 推导正确")

# ── 2. 候选唯一命中（与 workflow 的 find+g++.exe+sed 逻辑等价）────────────
# find "$QT_INSTALL_ROOT/Tools" -type f -path '*/bin/g++.exe' →
# 等价于在 <install>/Tools 下递归找 bin/g++.exe。
file(GLOB_RECURSE _gxx "${_install1}/Tools/*g++.exe")
list(LENGTH _gxx _n_gxx)
if(NOT _n_gxx EQUAL 1)
    message(FATAL_ERROR "候选 g++.exe 数 ${_n_gxx} != 1（${_gxx}）")
endif()
get_filename_component(_mingw_bin "${_gxx}" DIRECTORY)
if(NOT _mingw_bin STREQUAL "${_tmp}/Tools/mingw1310_64/bin")
    message(FATAL_ERROR "MINGW_BIN 推导错误： ${_mingw_bin}")
endif()
if(NOT EXISTS "${_mingw_bin}/gcc.exe")
    message(FATAL_ERROR "候选目录缺 gcc.exe")
endif()
message(NOTICE "[OK]   MINGW_BIN 唯一命中： ${_mingw_bin}")

# ── 3. 多版本时应判失败（唯一性）──────────────────────────────────────────
file(MAKE_DIRECTORY "${_tmp}/Tools/mingw1000_64/bin")
file(WRITE "${_tmp}/Tools/mingw1000_64/bin/g++.exe" "x")
file(GLOB_RECURSE _gxx2 "${_install1}/Tools/*g++.exe")
list(LENGTH _gxx2 _n2)
if(_n2 EQUAL 1)
    message(FATAL_ERROR "多版本 MinGW 未被检测为不唯一")
endif()
message(NOTICE "[OK]   多版本 MinGW 被判定不唯一（${_n2} 个候选）")

# ── 4. 找不到时应判失败（存在性）──────────────────────────────────────────
set(_tmp2 "${CMAKE_CURRENT_BINARY_DIR}/mingw_test_qt_none")
file(REMOVE_RECURSE "${_tmp2}")
file(MAKE_DIRECTORY "${_tmp2}/6.8.3/mingw_64/lib/cmake/Qt6")
file(GLOB_RECURSE _gxx3 "${_tmp2}/*g++.exe")
list(LENGTH _gxx3 _n3)
if(NOT _n3 EQUAL 0)
    message(FATAL_ERROR "空树却找到 g++.exe： ${_gxx3}")
endif()
message(NOTICE "[OK]   无工具链时判定为空（应失败）")

file(REMOVE_RECURSE "${_tmp}" "${_tmp2}")
message(NOTICE "  [OK] test_mingw_path 通过")
