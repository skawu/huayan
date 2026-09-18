# test_gateway_build_truth.cmake — 协议网关构建真值与离线依赖门禁（#2718 / TD-14 WBS-02）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_gateway_build_truth.cmake
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 事实依据：
#   - TD-02 目标清单把 `huayan_modbus_gateway` / `huayan_opcua_gateway` 登记为
#     EXISTING_KEEP(PRODUCT)；父级 `src/gateways/CMakeLists.txt` 曾从未注册这两个
#     子目录 ⇒ 已声明的目标在主构建中不可达（孤儿目标）；
#   - 两个子目录曾各自 `FetchContent(GIT_REPOSITORY …)` 联网获取 libmodbus /
#     open62541，违反离线/仓库受控依赖策略（仓库已有 dependence/ vendored 路径）。
#
# 本门禁防止上述两类回归再次发生。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

set(_parent "${HUAYAN_ROOT}/src/gateways/CMakeLists.txt")
set(_modbus "${HUAYAN_ROOT}/src/gateways/modbus/CMakeLists.txt")
set(_opcua "${HUAYAN_ROOT}/src/gateways/opcua/CMakeLists.txt")

foreach(_f IN ITEMS "${_parent}" "${_modbus}" "${_opcua}")
    if(NOT EXISTS "${_f}")
        message(FATAL_ERROR "[FAIL] 网关构建文件缺失：${_f}")
    endif()
endforeach()

# 1. 离线依赖：网关 CMake 不得出现任何联网获取路径（只看**可执行语句**，
#    注释允许记录历史成因——`#` 行不参与判定）。
file(GLOB_RECURSE _gateway_cmake_files
     RELATIVE "${HUAYAN_ROOT}" "${HUAYAN_ROOT}/src/gateways/*CMakeLists.txt")
foreach(_rel IN LISTS _gateway_cmake_files)
    file(READ "${HUAYAN_ROOT}/${_rel}" _text)
    string(REPLACE "\n" ";" _lines "${_text}")
    set(_code_text "")
    foreach(_line IN LISTS _lines)
        string(STRIP "${_line}" _stripped)
        if(_stripped MATCHES "^#")
            continue()
        endif()
        string(APPEND _code_text "${_line}\n")
    endforeach()

    string(FIND "${_code_text}" "FetchContent" _fetch)
    if(NOT _fetch EQUAL -1)
        message(FATAL_ERROR
            "[FAIL] 网关构建文件出现 FetchContent 联网获取：${_rel}（依赖必须走 "
            "dependence/ 仓库受控路径）")
    endif()
    string(FIND "${_code_text}" "GIT_REPOSITORY" _git_repo)
    if(NOT _git_repo EQUAL -1)
        message(FATAL_ERROR
            "[FAIL] 网关构建文件出现 GIT_REPOSITORY 联网获取：${_rel}")
    endif()
endforeach()

# 2. 注册真值：两个已声明目标必须由父级按各自选项注册子目录（防孤儿目标回归）。
file(READ "${_parent}" _parent_text)
foreach(_pair IN ITEMS "HUAYAN_BUILD_MODBUS;modbus" "HUAYAN_BUILD_OPCUA;opcua")
    list(GET _pair 0 _option)
    list(GET _pair 1 _subdir)
    string(FIND "${_parent_text}" "if(${_option})" _opt_index)
    string(FIND "${_parent_text}" "add_subdirectory(${_subdir})" _sub_index)
    if(_opt_index EQUAL -1 OR _sub_index EQUAL -1)
        message(FATAL_ERROR
            "[FAIL] 父级未按 ${_option} 注册 add_subdirectory(${_subdir})："
            "已声明的网关目标会再次成为不可达的孤儿目标")
    endif()
    if(NOT _opt_index LESS _sub_index)
        message(FATAL_ERROR
            "[FAIL] add_subdirectory(${_subdir}) 必须位于 ${_option} 条件内")
    endif()
endforeach()

# 3. 目标真值：子目录必须真正声明 TD-02 清单里的可执行目标名。
file(READ "${_modbus}" _modbus_text)
string(FIND "${_modbus_text}" "add_executable(huayan_modbus_gateway" _modbus_target)
if(_modbus_target EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] modbus 子目录未声明 add_executable(huayan_modbus_gateway)（TD-02 已声明该目标）")
endif()
file(READ "${_opcua}" _opcua_text)
string(FIND "${_opcua_text}" "add_executable(huayan_opcua_gateway" _opcua_target)
if(_opcua_target EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] opcua 子目录未声明 add_executable(huayan_opcua_gateway)（TD-02 已声明该目标）")
endif()

# 4. 禁止静默空链接：不得再引用仓库内无定义的目标变量占位符（同样只看可执行语句）。
foreach(_rel IN LISTS _gateway_cmake_files)
    file(READ "${HUAYAN_ROOT}/${_rel}" _text)
    string(REPLACE "\n" ";" _lines "${_text}")
    set(_code_text "")
    foreach(_line IN LISTS _lines)
        string(STRIP "${_line}" _stripped)
        if(_stripped MATCHES "^#")
            continue()
        endif()
        string(APPEND _code_text "${_line}\n")
    endforeach()

    string(FIND "${_code_text}" "\${PAHO_CPP_TARGET}" _placeholder)
    if(NOT _placeholder EQUAL -1)
        message(FATAL_ERROR
            "[FAIL] ${_rel} 仍引用未定义的 \${PAHO_CPP_TARGET}（会静默链接空目标）；"
            "必须使用集中解析器 huayan_resolve_paho_mqtt 的返回值")
    endif()
endforeach()

message(NOTICE "[OK]   协议网关构建真值与离线依赖门禁通过")
message(NOTICE "  [OK] test_gateway_build_truth 通过")
