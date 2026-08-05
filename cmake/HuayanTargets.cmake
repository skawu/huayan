# HuayanTargets.cmake — Scope → product/target boundary.
#
# Maps a Scope to the products it is expected to build and verifies, at
# configure time, that the active build graph really contains the corresponding
# targets. The authoritative Scope/product definitions live in
# cmake/scope-targets.cmake — CMake itself is the single source of truth.

include_guard(GLOBAL)

# Scope → 产品清单/target 映射来自 cmake/scope-targets.cmake（唯一事实源）。
include(${CMAKE_CURRENT_LIST_DIR}/scope-targets.cmake)

# huayan_scope_products(<scope> <out-var>)
# Returns the product list a scope is expected to produce.
function(huayan_scope_products SCOPE OUT_VAR)
    if(DEFINED HUAYAN_SCOPE_PRODUCTS_${SCOPE})
        set(${OUT_VAR} "${HUAYAN_SCOPE_PRODUCTS_${SCOPE}}" PARENT_SCOPE)
    else()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif()
endfunction()

# huayan_scope_enabled(<scope> <out-var>)
# Best-effort: returns TRUE when the current HUAYAN_BUILD_* options satisfy the
# scope's product set, i.e. the configured options match the scope.
function(huayan_scope_satisfied SCOPE OUT_VAR)
    if(SCOPE STREQUAL "runtime-minimal")
        set(_ok ${HUAYAN_BUILD_CORE})
    elseif(SCOPE STREQUAL "designer")
        set(_ok ${HUAYAN_BUILD_CORE})
    elseif(SCOPE STREQUAL "desktop-core")
        set(_ok ${HUAYAN_BUILD_CORE})
    elseif(SCOPE STREQUAL "backend-local")
        set(_ok ${HUAYAN_BUILD_SERVICE_SKELETONS})
    elseif(SCOPE STREQUAL "gateway-dev")
        set(_ok ${HUAYAN_BUILD_GATEWAYS})
    elseif(SCOPE STREQUAL "full-platform")
        if(HUAYAN_BUILD_CORE AND HUAYAN_BUILD_GATEWAYS AND HUAYAN_BUILD_SERVICE_SKELETONS)
            set(_ok TRUE)
        else()
            set(_ok FALSE)
        endif()
    else()
        set(_ok FALSE)
    endif()
    set(${OUT_VAR} ${_ok} PARENT_SCOPE)
endfunction()

# huayan_verify_scope_targets()
#
# Scope target truth 门禁：在所有 add_subdirectory() 完成后调用，逐个校验
# 当前 Scope 声明的产品所对应的 CMake target 真实存在于构建图中。
#
# 这是「Scope 唯一事实来自 CMake target truth」的落点：Scope 声明什么产品，
# 构建图就必须真的产出对应 target，否则配置期直接失败，不允许出现
# 「Scope 说要构建、实际什么都没生成」的静默漂移。
function(huayan_verify_scope_targets)
    if(NOT DEFINED HUAYAN_SCOPE OR HUAYAN_SCOPE STREQUAL "")
        return()
    endif()

    huayan_scope_products(${HUAYAN_SCOPE} _products)
    if(_products STREQUAL "")
        message(FATAL_ERROR
            "Huayan: scope '${HUAYAN_SCOPE}' 未在 cmake/scope-targets.cmake 中声明产品清单。")
    endif()

    huayan_scope_satisfied(${HUAYAN_SCOPE} _ok)
    if(NOT _ok)
        message(FATAL_ERROR
            "Huayan: scope '${HUAYAN_SCOPE}' 的构建选项与其产品集 (${_products}) 不一致。")
    endif()

    set(_missing "")
    set(_present "")
    foreach(_product IN LISTS _products)
        set(_expected "${HUAYAN_PRODUCT_TARGETS_${_product}}")
        if(_expected STREQUAL "")
            message(FATAL_ERROR
                "Huayan: 产品 '${_product}' 未在 cmake/scope-targets.cmake 中声明 target 映射。")
        endif()
        foreach(_tgt IN LISTS _expected)
            if(TARGET ${_tgt})
                list(APPEND _present "${_tgt}")
            else()
                list(APPEND _missing "${_product}:${_tgt}")
            endif()
        endforeach()
    endforeach()

    if(_missing)
        string(REPLACE ";" "\n    - " _m "${_missing}")
        message(FATAL_ERROR
            "Huayan: scope '${HUAYAN_SCOPE}' 声明的以下 target 未出现在构建图中：\n"
            "    - ${_m}\n"
            "  请检查 cmake/HuayanOptions.cmake 的 Scope→选项映射，"
            "或更新 cmake/scope-targets.cmake 的产品→target 映射。")
    endif()

    list(LENGTH _present _n)
    message(STATUS
        "Huayan: scope '${HUAYAN_SCOPE}' -> products: ${_products} (${_n} 个 target 已校验)")

    # ── 排他校验（P1-6）：当前 Scope 不应出现“非本 Scope 已知产品”的 target ──
    # 防止 Scope 声明 runtime-minimal 却把 Designer 一起加进构建图（曾发生的漂移）。
    # legacy 无 Scope 模式跳过排他检查（显式 option 由调用方全权控制）。
    set(_all_products "designer;runtime;backend;gateway")
    set(_excluded "")
    foreach(_prod IN LISTS _all_products)
        if(_prod IN_LIST _products)
            continue()
        endif()
        set(_expected_excluded "${HUAYAN_PRODUCT_TARGETS_${_prod}}")
        foreach(_tgt IN LISTS _expected_excluded)
            if(TARGET ${_tgt})
                list(APPEND _excluded "${_prod}:${_tgt}")
            endif()
        endforeach()
    endforeach()

    if(_excluded)
        string(REPLACE ";" "\n    - " _ex "${_excluded}")
        message(FATAL_ERROR
            "Huayan: scope '${HUAYAN_SCOPE}' 不应包含以下其他产品的 target，但构建图中出现了：\n"
            "    - ${_ex}\n"
            "  这表明 Scope 的产品边界与实际构建图不一致。请检查"
            " cmake/HuayanOptions.cmake 的 Scope→选项映射与顶层 CMakeLists.txt 的 add_subdirectory 门控。")
    endif()
endfunction()
