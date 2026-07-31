# HuayanScriptUtils.cmake — 构建脚本公共工具（CMake Script Mode）
#
# 替代旧 Python 编排器的 log.py / proc.py / tool.py / stages.py。
# 仅使用 CMake 原生能力，无外部依赖。

include_guard(GLOBAL)

# ── 输出 ────────────────────────────────────────────────────────────────────

function(huayan_banner _title)
    message(NOTICE "")
    message(NOTICE "==== ${_title} ====")
endfunction()

function(huayan_kv _key _value)
    message(NOTICE "  ${_key}: ${_value}")
endfunction()

function(huayan_stage_begin _name)
    message(NOTICE "")
    message(NOTICE "---- [stage] ${_name} ----")
endfunction()

# 完成的阶段记录在 GLOBAL 属性中，供 HuayanReport 写入 latest.json。
function(huayan_stage_end _name)
    set_property(GLOBAL APPEND PROPERTY HUAYAN_COMPLETED_STAGES "${_name}")
    message(NOTICE "[ OK ] stage ${_name}")
endfunction()

function(huayan_warn _msg)
    message(NOTICE "[WARN] ${_msg}")
endfunction()

# ── 命令执行 ────────────────────────────────────────────────────────────────
#
# huayan_exec(COMMAND <cmd> [args...]
#             [WORKING_DIRECTORY <dir>]
#             [RESULT_VARIABLE <var>]   # 给出则不致命，由调用方判断
#             [OUTPUT_VARIABLE <var>]
#             [ALLOW_FAIL])
function(huayan_exec)
    set(_opts ALLOW_FAIL)
    set(_one WORKING_DIRECTORY RESULT_VARIABLE OUTPUT_VARIABLE)
    set(_multi COMMAND)
    cmake_parse_arguments(HX "${_opts}" "${_one}" "${_multi}" ${ARGN})

    if(NOT HX_COMMAND)
        message(FATAL_ERROR "huayan_exec: 缺少 COMMAND")
    endif()
    if(NOT HX_WORKING_DIRECTORY)
        set(HX_WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    endif()

    string(REPLACE ";" " " _pretty "${HX_COMMAND}")
    message(NOTICE "[CMD] ${_pretty}")

    set(_capture)
    if(HX_OUTPUT_VARIABLE)
        set(_capture OUTPUT_VARIABLE _out ERROR_VARIABLE _out OUTPUT_STRIP_TRAILING_WHITESPACE)
    endif()

    execute_process(
        COMMAND ${HX_COMMAND}
        WORKING_DIRECTORY "${HX_WORKING_DIRECTORY}"
        RESULT_VARIABLE _rc
        ${_capture})

    if(HX_OUTPUT_VARIABLE)
        set(${HX_OUTPUT_VARIABLE} "${_out}" PARENT_SCOPE)
    endif()

    if(HX_RESULT_VARIABLE)
        set(${HX_RESULT_VARIABLE} "${_rc}" PARENT_SCOPE)
        return()
    endif()

    if(NOT _rc EQUAL 0 AND NOT HX_ALLOW_FAIL)
        message(FATAL_ERROR "[FAIL] 命令失败（退出码 ${_rc}）： ${_pretty}")
    endif()
endfunction()

# ── 平台推断 ────────────────────────────────────────────────────────────────
#
# 结果写回 _out_var；若调用方已显式指定则仅做合法性校验。
function(huayan_detect_platform _out_var)
    set(_known win-msvc win-mingw linux-gcc)
    set(_value "${${_out_var}}")

    if(NOT _value STREQUAL "")
        if(NOT _value IN_LIST _known)
            string(REPLACE ";" ", " _list "${_known}")
            message(FATAL_ERROR "[FAIL] 未知平台: ${_value}（可用 ${_list}）")
        endif()
        return()
    endif()

    if(CMAKE_HOST_WIN32)
        # 宿主为 Windows：优先 MSVC；已处于 MinGW 环境（存在 g++ 且无 cl）时切换。
        find_program(_hy_cl NAMES cl)
        find_program(_hy_gxx NAMES g++)
        if(_hy_cl)
            set(_value "win-msvc")
        elseif(_hy_gxx)
            set(_value "win-mingw")
        else()
            set(_value "win-msvc")
        endif()
    else()
        set(_value "linux-gcc")
    endif()

    set(${_out_var} "${_value}" PARENT_SCOPE)
endfunction()

# ── CTest ───────────────────────────────────────────────────────────────────
#
# 按 label 运行测试。
#
# 旧 Python 编排器同样执行 `ctest -L <label>`，但仓库里没有任何测试设过 LABELS，
# 于是 unit / contract / integration 三个阶段长期匹配 0 个用例并静默通过（#1194
# 发现的实质缺陷）。分层标签现由 cmake/HuayanTestLabels.cmake 在 add_test 现场
# 打好，并落盘 huayan-test-labels.json。这里在执行前读取该清单显式报数：
# 用例数为 0 时必须在日志里明说“0 个用例”，不允许再出现无声的假绿。
function(huayan_ctest_label _label _rc_var)
    set(_ctest "${CMAKE_CTEST_COMMAND}")
    if(NOT _ctest)
        get_filename_component(_bin "${CMAKE_COMMAND}" DIRECTORY)
        set(_ctest "${_bin}/ctest")
    endif()

    set(_manifest "${HUAYAN_BUILD_DIR}/huayan-test-labels.json")
    if(EXISTS "${_manifest}")
        file(READ "${_manifest}" _labels_json)
        string(JSON _n_tests ERROR_VARIABLE _json_err
               LENGTH "${_labels_json}" "${_label}")
        if(_json_err)
            set(_n_tests 0)
        endif()
        if(_n_tests EQUAL 0)
            huayan_warn("标签 '${_label}' 在当前 Scope 下没有任何 CTest 用例，跳过。")
            set(${_rc_var} 0 PARENT_SCOPE)
            return()
        endif()
        huayan_kv("ctest -L ${_label}" "${_n_tests} 个用例")
    endif()

    huayan_exec(
        WORKING_DIRECTORY "${HUAYAN_ROOT}"
        RESULT_VARIABLE _rc
        COMMAND "${_ctest}"
                --preset "${HUAYAN_PRESET}"
                --label-regex "^${_label}$"
                --no-tests=ignore
                --output-on-failure)

    set(${_rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

# ── 产品版本（替代 build-system.json: productVersion）──────────────────────
#
# 唯一事实源是根 CMakeLists.txt 的 project(... VERSION ...)，不再另设配置文件。
function(huayan_product_version _out)
    set(${_out} "0.0.0.0" PARENT_SCOPE)
    set(_top "${HUAYAN_ROOT}/CMakeLists.txt")
    if(NOT EXISTS "${_top}")
        return()
    endif()
    file(READ "${_top}" _text)
    if(_text MATCHES "project[ \t]*\\([ \t\r\n]*HuayanSCADA[ \t\r\n]+VERSION[ \t]+([0-9][0-9.]*)")
        set(${_out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endif()
endfunction()

# ── 依赖锁校验（替代 dependency.py）─────────────────────────────────────────
#
# 事实源为 dependence/dependencies.lock.json：每条依赖自带 required 与 scopes，
# 因此「当前 Scope 需要哪些依赖」由锁文件决定，脚本不再硬编码任何依赖名单。
function(huayan_check_dependencies _scope _ok_var)
    set(${_ok_var} TRUE PARENT_SCOPE)

    set(_lock "${HUAYAN_ROOT}/dependence/dependencies.lock.json")
    if(NOT EXISTS "${_lock}")
        huayan_warn("未找到 ${_lock}，跳过依赖锁校验。")
        return()
    endif()

    file(READ "${_lock}" _json)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${_json}" dependencies)
    if(_e OR _n EQUAL 0)
        huayan_warn("依赖锁未声明任何依赖，跳过校验。")
        return()
    endif()

    set(_missing)
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _dep GET "${_json}" dependencies ${_i})
        string(JSON _name GET "${_dep}" name)
        string(JSON _local ERROR_VARIABLE _el GET "${_dep}" localDir)
        if(_el)
            set(_local "${_name}")
        endif()

        # required=false 的依赖缺失不判失败
        string(JSON _required ERROR_VARIABLE _er GET "${_dep}" required)
        if(_er OR NOT _required)
            continue()
        endif()

        # 依赖是否属于当前 Scope
        set(_in_scope FALSE)
        string(JSON _ns ERROR_VARIABLE _es LENGTH "${_dep}" scopes)
        if(_es)
            # 未声明 scopes 视为全 Scope 通用
            set(_in_scope TRUE)
        elseif(_ns GREATER 0)
            math(EXPR _slast "${_ns} - 1")
            foreach(_j RANGE ${_slast})
                string(JSON _s GET "${_dep}" scopes ${_j})
                if(_s STREQUAL "${_scope}")
                    set(_in_scope TRUE)
                    break()
                endif()
            endforeach()
        endif()

        if(NOT _in_scope)
            continue()
        endif()

        set(_dir "${HUAYAN_ROOT}/dependence/${_local}")
        file(GLOB _entries "${_dir}/*")
        if(NOT EXISTS "${_dir}" OR _entries STREQUAL "")
            list(APPEND _missing "${_name}")
        else()
            huayan_kv("依赖 ${_name}" "就绪")
        endif()
    endforeach()

    if(_missing)
        string(REPLACE ";" ", " _m "${_missing}")
        message(NOTICE "[FAIL] 当前 Scope '${_scope}' 需要但未检出的依赖： ${_m}")
        set(${_ok_var} FALSE PARENT_SCOPE)
    endif()
endfunction()
