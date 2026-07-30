# HuayanTargets.cmake — Scope → product/target boundary.
#
# Maps a Scope to the products it is expected to build and verifies, at
# configure time, that the active configuration is consistent with that Scope.
# The authoritative Scope/product definitions live in
# tools/build/config/scopes/*.json; this module mirrors the product mapping so
# CMake can emit a diagnostics summary and (optionally) a target manifest.

include_guard(GLOBAL)

# huayan_scope_products(<scope> <out-var>)
# Returns the product list a scope is expected to produce.
function(huayan_scope_products SCOPE OUT_VAR)
    if(SCOPE STREQUAL "runtime-minimal")
        set(${OUT_VAR} "runtime" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "designer")
        set(${OUT_VAR} "designer" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "desktop-core")
        set(${OUT_VAR} "designer;runtime" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "backend-local")
        set(${OUT_VAR} "backend" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "gateway-dev")
        set(${OUT_VAR} "gateway" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "full-platform")
        set(${OUT_VAR} "designer;runtime;backend;gateway" PARENT_SCOPE)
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
# Emits a STATUS summary of the active scope and its expected products. Called
# once after add_subdirectory() so the resolved options are visible.
function(huayan_verify_scope_targets)
    if(NOT DEFINED HUAYAN_SCOPE OR HUAYAN_SCOPE STREQUAL "")
        return()
    endif()
    huayan_scope_products(${HUAYAN_SCOPE} _products)
    huayan_scope_satisfied(${HUAYAN_SCOPE} _ok)
    if(_ok)
        message(STATUS
            "Huayan: scope '${HUAYAN_SCOPE}' -> products: ${_products}")
    else()
        message(WARNING
            "Huayan: scope '${HUAYAN_SCOPE}' configured but product options do "
            "not match its expected product set (${_products}).")
    endif()
endfunction()
