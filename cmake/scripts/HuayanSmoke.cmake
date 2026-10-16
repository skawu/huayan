# HuayanSmoke.cmake — 安装树 / 软件包冒烟验证（CMake Script Mode）
#
# 替代旧 Python 编排器的：
#   orchestrator._stage_install_smoke
#   orchestrator._stage_package_smoke
#   orchestrator._verify_install_tree_clean
#   orchestrator._scan_for_dev_paths
#   orchestrator._unpack
#
# 判定规则与旧实现保持等价，避免纠偏过程中放松门禁。

include_guard(GLOBAL)

# 打包安装树中绝不允许出现的构建内部文件。
# 注意：install_manifest.txt 是 `cmake --install` 的正常产物，不在禁止之列。
set(HUAYAN_FORBIDDEN_INSTALL_FILES
    "CMakeCache.txt"
    "cmake_install.cmake")

# 会被扫描是否泄漏开发机绝对路径的文本类文件后缀。
set(HUAYAN_SCANNED_TEXT_EXTS
    ".cmake" ".pc" ".txt" ".json" ".conf" ".ini" ".xml" ".pri")

# 开发机绝对路径特征串。
set(HUAYAN_DEV_PATH_NEEDLES
    "/root/" "C:/Users/" "/home/" "build/work" "CMakeFiles")

# ── 扫描目录内的开发机路径泄漏 ─────────────────────────────────────────────
#
# huayan_scan_dev_paths(<dir> <out-leaks>)  最多返回 10 条。
function(huayan_scan_dev_paths _dir _out_leaks)
    set(_leaks)
    if(NOT EXISTS "${_dir}")
        set(${_out_leaks} "" PARENT_SCOPE)
        return()
    endif()

    file(GLOB_RECURSE _files LIST_DIRECTORIES false "${_dir}/*")
    foreach(_f IN LISTS _files)
        list(LENGTH _leaks _n)
        if(_n GREATER_EQUAL 10)
            break()
        endif()

        get_filename_component(_ext "${_f}" LAST_EXT)
        if(NOT _ext IN_LIST HUAYAN_SCANNED_TEXT_EXTS)
            continue()
        endif()

        file(READ "${_f}" _text)
        get_filename_component(_name "${_f}" NAME)
        foreach(_needle IN LISTS HUAYAN_DEV_PATH_NEEDLES)
            string(FIND "${_text}" "${_needle}" _pos)
            if(NOT _pos EQUAL -1)
                list(APPEND _leaks "${_name}:${_needle}")
                break()
            endif()
        endforeach()
    endforeach()

    set(${_out_leaks} "${_leaks}" PARENT_SCOPE)
endfunction()

# ── 安装树洁净检查 ──────────────────────────────────────────────────────────
#
# huayan_smoke_tree_clean(<install-dir> <repo-root> <out-ok>)
function(huayan_smoke_tree_clean _install _repo _out_ok)
    set(${_out_ok} TRUE PARENT_SCOPE)

    if(NOT EXISTS "${_install}")
        message(NOTICE "  [FAIL] 安装目录不存在： ${_install}")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    # 1. 构建内部文件
    set(_forbidden)
    file(GLOB_RECURSE _all LIST_DIRECTORIES false RELATIVE "${_install}" "${_install}/*")
    foreach(_rel IN LISTS _all)
        get_filename_component(_name "${_rel}" NAME)
        if(_name IN_LIST HUAYAN_FORBIDDEN_INSTALL_FILES)
            list(APPEND _forbidden "${_rel}")
        endif()
    endforeach()

    # 2. 开发机路径泄漏
    huayan_scan_dev_paths("${_install}" _leaks)

    list(LENGTH _all _file_count)
    list(LENGTH _forbidden _nf)
    list(LENGTH _leaks _nl)
    message(NOTICE "  安装树：${_file_count} 个文件，构建内部文件 ${_nf} 个，路径泄漏 ${_nl} 处。")

    foreach(_f IN LISTS _forbidden)
        message(NOTICE "  [FORBIDDEN] ${_f}")
    endforeach()
    foreach(_l IN LISTS _leaks)
        message(NOTICE "  [DEV-PATH] ${_l}")
    endforeach()

    if(_nf GREATER 0 OR _nl GREATER 0)
        set(${_out_ok} FALSE PARENT_SCOPE)
    endif()
endfunction()

# ── 收集安装树中的可执行文件 ───────────────────────────────────────────────
function(huayan_collect_installed_executables _install _out)
    set(_exes)
    if(EXISTS "${_install}")
        file(GLOB_RECURSE _all LIST_DIRECTORIES false "${_install}/*")
        foreach(_f IN LISTS _all)
            get_filename_component(_name "${_f}" NAME)
            get_filename_component(_ext "${_f}" LAST_EXT)
            if(_name MATCHES "^hy-" OR _name MATCHES "^Huayan" OR _ext STREQUAL ".exe")
                list(APPEND _exes "${_name}")
            endif()
        endforeach()
    endif()
    list(REMOVE_DUPLICATES _exes)
    list(SORT _exes)
    set(${_out} "${_exes}" PARENT_SCOPE)
endfunction()

# ── 收集安装树中的库文件 ───────────────────────────────────────────────────
function(huayan_collect_installed_libraries _install _out)
    set(_libs)
    if(EXISTS "${_install}")
        file(GLOB_RECURSE _all LIST_DIRECTORIES false "${_install}/*")
        foreach(_f IN LISTS _all)
            get_filename_component(_name "${_f}" NAME)
            # 覆盖 libfoo.so / libfoo.so.1.2 / foo.dll / libfoo.dylib / libfoo.a / foo.lib
            if(_name MATCHES "\\.(so|dylib|a)$"
               OR _name MATCHES "\\.so\\.[0-9]"
               OR _name MATCHES "\\.(dll|lib)$")
                list(APPEND _libs "${_name}")
            endif()
        endforeach()
    endif()
    list(REMOVE_DUPLICATES _libs)
    list(SORT _libs)
    set(${_out} "${_libs}" PARENT_SCOPE)
endfunction()

# ── install-smoke ───────────────────────────────────────────────────────────
#
# huayan_smoke_install(<install-dir> <scope> <out-ok>)
#
# 判据完全来自 cmake/scope-targets.cmake 的 target truth：
# Scope 声明的每个可执行（HUAYAN_PRODUCT_EXECUTABLES_<product>）与每个库
# （HUAYAN_PRODUCT_LIBRARIES_<product>）都必须出现在安装树中。
#
# 注意这里不再沿用旧实现的「至少存在一个可执行」：该判据对纯库 Scope
# （gateway-dev）永远为假，会把正常构建误判为失败；反过来它也管不住
# 「库产品没进安装树」这类真实缺陷。改为「Scope 声明的产物必须齐全，
# 且至少有一件产物」，两类 Scope 都能判准。
function(huayan_smoke_install _install _scope _out_ok)
    set(${_out_ok} TRUE PARENT_SCOPE)

    if(NOT EXISTS "${_install}")
        message(NOTICE "  [FAIL] 安装目录不存在： ${_install}")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    huayan_collect_installed_executables("${_install}" _exes)
    huayan_collect_installed_libraries("${_install}" _libs)
    list(LENGTH _exes _n_exe)
    list(LENGTH _libs _n_lib)

    message(NOTICE "  安装树可执行文件： ${_n_exe} 个")
    foreach(_e IN LISTS _exes)
        message(NOTICE "    - ${_e}")
    endforeach()
    if(_n_lib GREATER 0)
        message(NOTICE "  安装树库文件： ${_n_lib} 个")
        foreach(_l IN LISTS _libs)
            message(NOTICE "    - ${_l}")
        endforeach()
    endif()

    set(_missing)
    set(_declared 0)

    foreach(_product IN LISTS HUAYAN_SCOPE_PRODUCTS_${_scope})
        # 1) 声明的可执行必须存在
        foreach(_want IN LISTS HUAYAN_PRODUCT_EXECUTABLES_${_product})
            math(EXPR _declared "${_declared} + 1")
            if(NOT _want IN_LIST _exes AND NOT "${_want}.exe" IN_LIST _exes)
                list(APPEND _missing "${_product}/${_want}（可执行）")
            endif()
        endforeach()

        # 2) 声明的库必须存在（按平台命名惯例匹配 libfoo.so / foo.dll / ...）
        foreach(_want IN LISTS HUAYAN_PRODUCT_LIBRARIES_${_product})
            math(EXPR _declared "${_declared} + 1")
            set(_hit FALSE)
            foreach(_l IN LISTS _libs)
                if(_l MATCHES "^(lib)?${_want}\\.")
                    set(_hit TRUE)
                    break()
                endif()
            endforeach()
            if(NOT _hit)
                list(APPEND _missing "${_product}/${_want}（库）")
            endif()
        endforeach()

        # S0 requires a RUNNABLE installed trio, not just filenames found
        # somewhere in a possibly multi-product / multi-root package tree.
        # The Qt bridge resolves both the engine and the Reference Pump from
        # QCoreApplication::applicationDirPath() (the Runtime binary's bin/).
        if(_product STREQUAL "runtime")
            file(GLOB_RECURSE _runtime_installed_files
                LIST_DIRECTORIES false RELATIVE "${_install}" "${_install}/*")
            set(_colocated_s0_bundle FALSE)
            foreach(_relative IN LISTS _runtime_installed_files)
                if(NOT _relative MATCHES "(^|/)bin/HuayanRuntime(\\.exe)?$")
                    continue()
                endif()
                get_filename_component(_runtime_bin "${_relative}" DIRECTORY)
                list(FIND _runtime_installed_files
                    "${_runtime_bin}/hy-service-runtime-engine" _engine_plain)
                list(FIND _runtime_installed_files
                    "${_runtime_bin}/hy-service-runtime-engine.exe" _engine_exe)
                list(FIND _runtime_installed_files
                    "${_runtime_bin}/trialbundle/reference-pump/manifest.json" _pump_manifest)
                list(FIND _runtime_installed_files
                    "${_runtime_bin}/trialbundle/reference-pump/runtime-snapshot.json" _pump_snapshot)
                if((_engine_plain GREATER -1 OR _engine_exe GREATER -1)
                   AND _pump_manifest GREATER -1 AND _pump_snapshot GREATER -1)
                    set(_colocated_s0_bundle TRUE)
                    break()
                endif()
            endforeach()
            # Keep the two S0 reference asset requirements in the declared
            # inventory, but enforce that both and the engine share Runtime's
            # actual bin/ directory. An unrelated directory cannot satisfy it.
            math(EXPR _declared "${_declared} + 2")
            if(NOT _colocated_s0_bundle)
                list(APPEND _missing
                    "runtime/Trial Bundle（HuayanRuntime 同目录须有引擎及完整参考泵运行包）")
            endif()
        endif()
    endforeach()

    if(_missing)
        foreach(_m IN LISTS _missing)
            message(NOTICE "  [MISSING] Scope '${_scope}' 声明的产物未进安装树： ${_m}")
        endforeach()
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    if(_declared EQUAL 0)
        message(NOTICE
            "  [FAIL] Scope '${_scope}' 未在 cmake/scope-targets.cmake 中声明任何"
            "产物，install-smoke 无从校验。")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    math(EXPR _n_all "${_n_exe} + ${_n_lib}")
    if(_n_all EQUAL 0)
        message(NOTICE "  [FAIL] 安装树中没有任何可执行或库文件。")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    message(NOTICE "  Scope '${_scope}' 声明的 ${_declared} 件产物均已进入安装树。")
endfunction()

# ── package-smoke（干净目录解包验证）───────────────────────────────────────
#
# huayan_smoke_package(<artifact-dir> <scope> <out-ok>)
function(huayan_smoke_package _artifacts _scope _out_ok)
    set(${_out_ok} TRUE PARENT_SCOPE)

    file(GLOB _pkgs LIST_DIRECTORIES false "${_artifacts}/*")
    set(_candidates)
    foreach(_p IN LISTS _pkgs)
        if(NOT _p MATCHES "\\.sha256$" AND NOT _p MATCHES "SHA256SUMS")
            list(APPEND _candidates "${_p}")
        endif()
    endforeach()

    if(NOT _candidates)
        message(NOTICE "  [FAIL] 未生成软件包： ${_artifacts}")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    # 优先选择可由 CMake 原生解包的归档：.tar.gz / .tgz > .zip > 其它
    set(_sample "")
    foreach(_pat "\\.tar\\.gz$" "\\.tgz$" "\\.zip$")
        foreach(_c IN LISTS _candidates)
            if(_sample STREQUAL "" AND _c MATCHES "${_pat}")
                set(_sample "${_c}")
            endif()
        endforeach()
        if(NOT _sample STREQUAL "")
            break()
        endif()
    endforeach()

    if(_sample STREQUAL "")
        list(GET _candidates 0 _sample)
        message(NOTICE "  [WARN] 无 tar/zip 归档，跳过解包验证（样本： ${_sample}）。")
        return()
    endif()

    # 干净目录：每次重建，确保验证结果不受上次残留影响
    set(_unpacked "${HUAYAN_ROOT}/build/unpacked/${_scope}")
    if(EXISTS "${_unpacked}")
        file(REMOVE_RECURSE "${_unpacked}")
    endif()
    file(MAKE_DIRECTORY "${_unpacked}")

    get_filename_component(_sname "${_sample}" NAME)
    message(NOTICE "  解包样本： ${_sname} -> ${_unpacked}")
    file(ARCHIVE_EXTRACT INPUT "${_sample}" DESTINATION "${_unpacked}")

    # 解包后同样不允许出现开发机绝对路径
    huayan_scan_dev_paths("${_unpacked}" _leaks)
    list(LENGTH _leaks _nl)
    if(_nl GREATER 0)
        foreach(_l IN LISTS _leaks)
            message(NOTICE "  [DEV-PATH] ${_l}")
        endforeach()
        message(NOTICE "  [FAIL] 解包目录包含开发机绝对路径。")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    # 解包后必须仍能看到 Scope 声明的可执行
    huayan_smoke_install("${_unpacked}" "${_scope}" _exe_ok)
    if(NOT _exe_ok)
        message(NOTICE "  [FAIL] 解包目录缺少 Scope '${_scope}' 声明的可执行。")
        set(${_out_ok} FALSE PARENT_SCOPE)
        return()
    endif()

    message(NOTICE "  解包验证通过： ${_sname}")
endfunction()
