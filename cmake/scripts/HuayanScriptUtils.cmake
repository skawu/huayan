# HuayanScriptUtils.cmake — 构建脚本公共工具（CMake Script Mode）
#
# 替代旧 Python 编排器的 log.py / proc.py / tool.py / stages.py。
# 仅使用 CMake 原生能力，无外部依赖。

include_guard(GLOBAL)

# Scope 唯一事实源（纯数据 + include_guard，可在 Script Mode 重复 include）。
# 依赖锁校验要判定 scopes 数组里的值是否为已知 Scope，必须能拿到
# HUAYAN_SCOPE_LIST；单独 include 本文件的调用方（如原生脚本测试）不应被迫
# 自己先 include scope-targets.cmake。
if(NOT DEFINED HUAYAN_SCOPE_LIST AND DEFINED HUAYAN_ROOT
   AND EXISTS "${HUAYAN_ROOT}/cmake/scope-targets.cmake")
    include("${HUAYAN_ROOT}/cmake/scope-targets.cmake")
endif()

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
#             [STREAM_OUTPUT]          # 捕获同时实时输出，长任务失败可定位
#             [ALLOW_FAIL])
function(huayan_exec)
    set(_opts ALLOW_FAIL STREAM_OUTPUT)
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
        if(HX_STREAM_OUTPUT)
            list(APPEND _capture ECHO_OUTPUT_VARIABLE ECHO_ERROR_VARIABLE)
        endif()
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
# 打好，并落盘 huayan-test-labels.json。显式测试阶段读取该清单：0 用例或
# CTest 的 SKIP/Not Run 状态必须使阶段失败，不得计作 PASS。

# 返回 Windows 无人值守 CTest 的显式非交互参数（#2273）。
#
# 唯一事实源：huayan_ctest_label() 与无人值守脚本测试都从这里取参数，避免漂移。
# CTest 直接运行 test binary 时，Windows MSVC Debug CRT 的 assert 失败会弹出模态
# "Debug Assertion Failed!" 窗口，阻塞无人值守流程；显式 `--interactive-debug-mode 0`
# 让 CTest 在非交互模式下运行，失败以非零退出码 + stdout/stderr 返回，不要求人工
# 点击。显式声明而非依赖 CMake 版本默认值（CMake 3.x/4.x 默认交互行为可能变化），
# 且不修改 Windows WER/注册表。
function(huayan_ctest_unattended_args _out_var)
    set(_args --interactive-debug-mode 0)
    set(${_out_var} "${_args}" PARENT_SCOPE)
endfunction()

# 无人值守语义是否覆盖指定 ctest 命令行（#2273）。
#
# 供脚本测试断言 huayan_ctest_label() 构造的 ctest 命令确实包含非交互参数
# `--interactive-debug-mode 0`，把“Windows 无人值守永不等待模态弹窗”变成可机器
# 验证的构建事实。按参数对匹配（含 0），避免只命中标志名却漏掉其取值。
function(huayan_ctest_is_unattended _cmd _out)
    if("${_cmd}" MATCHES "--interactive-debug-mode[ \t]+0")
        set(${_out} TRUE PARENT_SCOPE)
    else()
        set(${_out} FALSE PARENT_SCOPE)
    endif()
endfunction()

# CTest exits 0 for tests that were skipped/not run. Release/Freeze evidence
# must not count SKIP as PASS, so detect CTest's explicit status markers and
# let the stage fail instead of silently recording a green stage.
function(huayan_ctest_has_skipped _output _out)
    if("${_output}" MATCHES "\\*\\*\\*(Not Run|Skipped)")
        set(${_out} TRUE PARENT_SCOPE)
    else()
        set(${_out} FALSE PARENT_SCOPE)
    endif()
endfunction()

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
            message(NOTICE "[FAIL] 标签 '${_label}' 在当前 Scope 下有 0 个 CTest 用例；"
                            "显式测试阶段不得把 SKIP 计作 PASS。")
            set(${_rc_var} 1 PARENT_SCOPE)
            return()
        endif()
        huayan_kv("ctest -L ${_label}" "${_n_tests} 个用例")
    endif()

    # #2273：无人值守测试显式进入非交互模式，杜绝 Windows modal 调试弹窗。
    huayan_ctest_unattended_args(_unattended_args)
    # CI 51021354526: 两个 MSVC 构建均成功，unit 阶段无可见进度并等待近6小时。
    # 实时输出仍保留完整捕获以执行 SKIP/零匹配门禁。为未声明 TIMEOUT 的用例
    # 设置180秒默认上限；单用例已声明的 TIMEOUT 继续优先。超时仍为失败。
    huayan_exec(
        WORKING_DIRECTORY "${HUAYAN_ROOT}"
        RESULT_VARIABLE _rc
        OUTPUT_VARIABLE _ctest_out
        STREAM_OUTPUT
        COMMAND "${_ctest}"
                --preset "${HUAYAN_PRESET}"
                --label-regex "^${_label}$"
                --no-tests=ignore
                --output-on-failure
                --timeout 180
                ${_unattended_args})

    huayan_ctest_has_skipped("${_ctest_out}" _has_skipped)
    if(_has_skipped OR "${_ctest_out}" MATCHES "No tests were found")
        message(NOTICE "[FAIL] 标签 '${_label}' 含 SKIP/Not Run 或零匹配；不得计作 PASS。")
        set(${_rc_var} 1 PARENT_SCOPE)
        return()
    endif()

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
# 事实源为 depends/dependencies.lock.json：每条依赖自带 required 与 scopes，
# 因此「当前 Scope 需要哪些依赖」由锁文件决定，脚本不再硬编码任何依赖名单。
#
# huayan_check_dependencies(<scope> <out-ok> [STRICT] [QUIET])
#
#   fail-closed：函数入口先把 _ok 置 FALSE，只有全部检查通过才置 TRUE。任何
#   结构性缺陷（锁文件缺失/非法/为空、字段缺失或类型非法、重复、目录缺失、
#   STRICT 下提交漂移或不可读）都必须让 verify/release 失败，不得以 warning 糊弄。
#
#   STRICT  额外校验 submodule 实际检出的提交号与锁文件一致。离线策略的核心
#           保证是「依赖停在锁定提交」，只查目录非空是查不出漂移的 —— 而 SBOM
#           恰恰是照抄锁文件里的 commit 对外声明的，不校验就等于让 SBOM 说一个
#           没人核实过的数。dependency 阶段用 STRICT，doctor 只做存在性体检。
#   QUIET   不逐条打印「就绪」，仅在异常时输出（供 doctor 复用，避免重复刷屏）。
#
#   失败时统一把原因追加到局部 _problems 列表；函数末尾统一打印并置 _ok=FALSE。
#   doctor 调用（QUIET + 非 STRICT）时，失败不会显示「依赖健康」，只显示缺陷。
function(huayan_check_dependencies _scope _ok_var)
    cmake_parse_arguments(_HYD "STRICT;QUIET" "" "" ${ARGN})
    set(${_ok_var} FALSE PARENT_SCOPE)

    set(_problems)
    # 结构性问题（不可继续逐条解析）单独置 flag；一旦置位，后续仍尝试尽量多报，
    # 但末尾必置 FALSE。
    set(_fatal_structure FALSE)

    set(_lock "${HUAYAN_ROOT}/depends/dependencies.lock.json")
    if(NOT EXISTS "${_lock}")
        list(APPEND _problems "锁文件不存在：${_lock}")
        set(_fatal_structure TRUE)
    else()
        file(READ "${_lock}" _json)
        # file(READ) 失败时 _json 为空，靠下面的 JSON 解析兜底报“非法 JSON”。
        string(JSON _deps_type ERROR_VARIABLE _json_err TYPE "${_json}" dependencies)
        if(_json_err)
            list(APPEND _problems "依赖锁不是合法 JSON：${_json_err}")
            set(_fatal_structure TRUE)
        elseif(NOT _deps_type STREQUAL "ARRAY")
            list(APPEND _problems "dependencies 字段不是数组（实际类型 ${_deps_type}）")
            set(_fatal_structure TRUE)
        else()
            string(JSON _n LENGTH "${_json}" dependencies)
            if(_n EQUAL 0)
                list(APPEND _problems "dependencies 为空数组（不允许空依赖锁通过）")
                set(_fatal_structure TRUE)
            endif()
        endif()
    endif()

    set(_seen_names)
    set(_seen_dirs)
    set(_missing)
    set(_drifted)

    # 只有锁结构可解析时才逐条解析。
    if(NOT _fatal_structure)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            # 依赖项必须是对象
            string(JSON _dep_type ERROR_VARIABLE _edt TYPE "${_json}" dependencies ${_i})
            if(_edt OR NOT _dep_type STREQUAL "OBJECT")
                list(APPEND _problems "dependencies[${_i}] 不是对象")
                continue()
            endif()
            string(JSON _dep GET "${_json}" dependencies ${_i})

            # ── 必填标量字段（缺失/空即判失败）──────────────────────────
            string(JSON _name ERROR_VARIABLE _en GET "${_dep}" name)
            if(_en OR _name STREQUAL "")
                list(APPEND _problems "依赖项 ${_i} 缺少或为空 name")
                continue()
            endif()

            string(JSON _local ERROR_VARIABLE _el GET "${_dep}" localDir)
            if(_el OR _local STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 缺少或为空 localDir")
                continue()
            endif()

            string(JSON _source ERROR_VARIABLE _esrc GET "${_dep}" sourceType)
            if(_esrc OR _source STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 缺少 sourceType")
                continue()
            endif()

            string(JSON _license ERROR_VARIABLE _elic GET "${_dep}" license)
            if(_elic OR _license STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 缺少 license")
                continue()
            endif()

            string(JSON _version ERROR_VARIABLE _ever GET "${_dep}" version)
            if(_ever OR _version STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 缺少 version")
                continue()
            endif()

            # ── required 类型必须合法（布尔）──────────────────────────────
            string(JSON _required_type ERROR_VARIABLE _ert TYPE "${_dep}" required)
            if(_ert)
                list(APPEND _problems "依赖 '${_name}' 缺少 required")
                continue()
            elseif(NOT _required_type STREQUAL "BOOLEAN")
                list(APPEND _problems "依赖 '${_name}' 的 required 类型非法（应为布尔，实际 ${_required_type}）")
                continue()
            endif()
            string(JSON _required GET "${_dep}" required)

            # ── scopes 类型必须合法（可选，缺省视为全 Scope）──────────────
            #
            # 必须先用 TYPE 判存在性与类型，不能用 LENGTH 探测：LENGTH 对
            # 字符串/对象/数字同样报错，用它区分「字段缺失」会把类型非法的锁
            # 误判成「无 scopes 字段」，进而当成全 Scope 通用放行（fail-open）。
            # TYPE 只在字段真正不存在时报错，是唯一可靠的存在性判据。
            string(JSON _scopes_type ERROR_VARIABLE _scopes_type_error
                   TYPE "${_dep}" scopes)
            if(_scopes_type_error)
                # 字段确实不存在：兼容现有契约，视为全 Scope 通用
                set(_scopes_present FALSE)
            elseif(NOT _scopes_type STREQUAL "ARRAY")
                list(APPEND _problems
                    "依赖 '${_name}' 的 scopes 类型非法（应为数组，实际 ${_scopes_type}）")
                continue()
            else()
                string(JSON _ns LENGTH "${_dep}" scopes)
                set(_scopes_present TRUE)
            endif()

            # 数组每一项必须是非空字符串，且必须是 HUAYAN_SCOPE_LIST 中的已知
            # Scope。未知 Scope 多半是拼写错误，静默放过会让该依赖在目标 Scope
            # 下被跳过，最终以「缺目录」或链接失败的形式远距离爆炸。
            set(_scopes_bad FALSE)
            if(_scopes_present AND _ns GREATER 0)
                math(EXPR _scheck_last "${_ns} - 1")
                foreach(_k RANGE ${_scheck_last})
                    string(JSON _sv_type ERROR_VARIABLE _esvt
                           TYPE "${_dep}" scopes ${_k})
                    if(_esvt OR NOT _sv_type STREQUAL "STRING")
                        list(APPEND _problems
                            "依赖 '${_name}' 的 scopes[${_k}] 类型非法（应为字符串，实际 ${_sv_type}）")
                        set(_scopes_bad TRUE)
                        break()
                    endif()
                    string(JSON _sv GET "${_dep}" scopes ${_k})
                    if(_sv STREQUAL "")
                        list(APPEND _problems "依赖 '${_name}' 的 scopes[${_k}] 为空字符串")
                        set(_scopes_bad TRUE)
                        break()
                    endif()
                    if(DEFINED HUAYAN_SCOPE_LIST AND NOT _sv IN_LIST HUAYAN_SCOPE_LIST)
                        string(REPLACE ";" ", " _scope_list_text "${HUAYAN_SCOPE_LIST}")
                        list(APPEND _problems
                            "依赖 '${_name}' 的 scopes[${_k}] 是未知 Scope '${_sv}'（可用： ${_scope_list_text}）")
                        set(_scopes_bad TRUE)
                        break()
                    endif()
                endforeach()
            endif()
            if(_scopes_bad)
                continue()
            endif()

            # ── 重复 name / localDir 检测 ────────────────────────────────
            if(_name IN_LIST _seen_names)
                list(APPEND _problems "重复依赖 name：${_name}")
            endif()
            if(_local IN_LIST _seen_dirs)
                list(APPEND _problems "重复依赖 localDir：${_local}")
            endif()
            list(APPEND _seen_names "${_name}")
            list(APPEND _seen_dirs "${_local}")

            # ── required submodule 必须记录 commit（STRICT 下用得上）──────
            if(_required AND _source STREQUAL "submodule")
                string(JSON _commit ERROR_VARIABLE _ec GET "${_dep}" commit)
                if(_ec OR _commit STREQUAL "")
                    list(APPEND _problems "依赖 '${_name}' 为 required submodule 但缺少 commit")
                    continue()
                endif()
            endif()

            # ── 是否属于当前 Scope ────────────────────────────────────────
            set(_in_scope TRUE)
            if(_scopes_present AND _ns EQUAL 0)
                # 显式声明了空 scopes 数组：不属于任何 Scope，跳过（不判失败）
                set(_in_scope FALSE)
            elseif(_scopes_present)
                set(_in_scope FALSE)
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

            # ── 目录存在性（当前 Scope 必需目录缺失即失败；required=false 不强制）─
            # 注意：仅对 required=true 的依赖做目录存在性强制。可选依赖缺目录属于
            # “功能未启用”，不是锁文件结构性缺陷，不应让整条链失败。
            set(_dir "${HUAYAN_ROOT}/depends/${_local}")
            file(GLOB _entries "${_dir}/*")
            if(NOT EXISTS "${_dir}" OR _entries STREQUAL "")
                if(_required)
                    list(APPEND _missing "${_name}")
                endif()
                continue()
            endif()

            # 非 STRICT：只报存在性。
            if(NOT _HYD_STRICT)
                if(NOT _HYD_QUIET)
                    huayan_kv("依赖 ${_name}" "就绪")
                endif()
                continue()
            endif()

            # STRICT：比对锁定提交与实际检出提交；任何一步不可读即判失败
            # （fail-closed：拿不到“停在锁定提交”的证据，就不允许放行）。
            string(JSON _locked ERROR_VARIABLE _elc GET "${_dep}" commit)
            if(_elc OR _locked STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 缺少 commit，STRICT 无法校验漂移")
                continue()
            endif()

            huayan_submodule_commit("${_dir}" _actual)
            if(_actual STREQUAL "")
                list(APPEND _problems "依赖 '${_name}' 无法读取检出提交，STRICT 判定失败")
                continue()
            endif()

            # 锁文件可能记全 40 位，实际读到的也可能是全长；按前缀双向匹配，
            # 与旧 dependency.check_dependencies 的判定保持一致。
            string(FIND "${_actual}" "${_locked}" _p1)
            string(FIND "${_locked}" "${_actual}" _p2)
            if(_p1 EQUAL 0 OR _p2 EQUAL 0)
                if(NOT _HYD_QUIET)
                    string(SUBSTRING "${_actual}" 0 12 _short)
                    huayan_kv("依赖 ${_name}" "就绪 @ ${_short}")
                endif()
            else()
                string(SUBSTRING "${_actual}" 0 12 _short_a)
                string(SUBSTRING "${_locked}" 0 12 _short_l)
                list(APPEND _drifted "${_name}（锁定 ${_short_l}，实际 ${_short_a}）")
            endif()
        endforeach()
    endif()

    # ── 汇总输出与裁决（fail-closed：任一问题即 FALSE）─────────────────────
    if(_missing)
        string(REPLACE ";" ", " _m "${_missing}")
        list(APPEND _problems "当前 Scope '${_scope}' 需要但未检出的依赖： ${_m}")
    endif()
    if(_drifted)
        string(REPLACE ";" ", " _d "${_drifted}")
        list(APPEND _problems "以下依赖未停在锁定提交（离线策略不允许静默漂移）： ${_d}")
    endif()

    if(_problems)
        message(NOTICE "[FAIL] 依赖锁校验未通过（fail-closed，_ok=FALSE）：")
        foreach(_p IN LISTS _problems)
            message(NOTICE "       - ${_p}")
        endforeach()
        message(NOTICE
            "       请检查 depends/dependencies.lock.json 与 submodule 检出状态；\n"
            "       若确需变更依赖版本，应同步更新锁文件。")
        set(${_ok_var} FALSE PARENT_SCOPE)
    else()
        set(${_ok_var} TRUE PARENT_SCOPE)
    endif()
endfunction()

# ── 读取 submodule 实际检出的提交号 ─────────────────────────────────────────
#
# 优先用 git；git 不可用时回退到解析 .git 文件/目录，保证在无 git 的构建机上
# 也不会因为拿不到提交号就把整条链判失败（此时降级为告警，见调用处）。
function(huayan_submodule_commit _dir _out)
    set(${_out} "" PARENT_SCOPE)

    find_program(_hy_git NAMES git NO_CACHE)
    if(_hy_git)
        execute_process(
            COMMAND "${_hy_git}" rev-parse HEAD
            WORKING_DIRECTORY "${_dir}"
            OUTPUT_VARIABLE _sha
            RESULT_VARIABLE _rc
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(_rc EQUAL 0 AND NOT _sha STREQUAL "")
            set(${_out} "${_sha}" PARENT_SCOPE)
            return()
        endif()
    endif()

    # 回退：submodule 的 .git 通常是指向父仓库 modules/ 的 gitfile。
    set(_gitpath "${_dir}/.git")
    if(NOT EXISTS "${_gitpath}")
        return()
    endif()
    if(IS_DIRECTORY "${_gitpath}")
        set(_gitdir "${_gitpath}")
    else()
        file(READ "${_gitpath}" _gf)
        string(STRIP "${_gf}" _gf)
        if(NOT _gf MATCHES "^gitdir:[ \t]*(.+)$")
            return()
        endif()
        set(_gitdir "${CMAKE_MATCH_1}")
        if(NOT IS_ABSOLUTE "${_gitdir}")
            set(_gitdir "${_dir}/${_gitdir}")
        endif()
    endif()

    if(NOT EXISTS "${_gitdir}/HEAD")
        return()
    endif()
    file(READ "${_gitdir}/HEAD" _head)
    string(STRIP "${_head}" _head)
    if(_head MATCHES "^ref:[ \t]*(.+)$")
        set(_ref "${CMAKE_MATCH_1}")
        if(EXISTS "${_gitdir}/${_ref}")
            file(READ "${_gitdir}/${_ref}" _sha)
            string(STRIP "${_sha}" _sha)
            set(${_out} "${_sha}" PARENT_SCOPE)
        endif()
    elseif(_head MATCHES "^[0-9a-fA-F]+$")
        set(${_out} "${_head}" PARENT_SCOPE)
    endif()
endfunction()
