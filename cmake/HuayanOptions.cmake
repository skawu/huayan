# HuayanOptions.cmake — Scope → build-option resolution.
#
# This module is the CMake-side single source of truth for translating a
# product Scope (selected by the orchestrator via -DHUAYAN_SCOPE=<scope>) into
# the existing HUAYAN_BUILD_* options. It deliberately introduces NO new
# boolean switches: a Scope only re-drives the established feature flags that
# already gate add_subdirectory() calls in the top-level CMakeLists.txt.
#
# The authoritative Scope definitions live in tools/build/config/scopes/*.json
# (qtUsage + products + features). The mapping below mirrors that table so the
# CMake configure step is the fact source for "what gets built".

include_guard(GLOBAL)

# Derived Qt usage policy for the active scope. Empty means "no scope set".
set(HUAYAN_SCOPE_QT_USAGE "" CACHE STRING
    "Qt usage policy derived from HUAYAN_SCOPE: required | forbidden | mixed" FORCE)

# huayan_scope_qt_usage(<scope> <out-var>)
# Returns the qtUsage of a scope: required | forbidden | mixed | "" (unknown).
function(huayan_scope_qt_usage SCOPE OUT_VAR)
    if(SCOPE STREQUAL "runtime-minimal" OR SCOPE STREQUAL "designer"
            OR SCOPE STREQUAL "desktop-core")
        set(${OUT_VAR} "required" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "backend-local" OR SCOPE STREQUAL "gateway-dev")
        set(${OUT_VAR} "forbidden" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "full-platform")
        set(${OUT_VAR} "mixed" PARENT_SCOPE)
    else()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif()
endfunction()

# huayan_scope_features(<scope> <out-var>)
# Returns the feature list carried by a scope (used for diagnostics only).
function(huayan_scope_features SCOPE OUT_VAR)
    if(SCOPE STREQUAL "runtime-minimal")
        set(${OUT_VAR} "platform-core;runtime-core" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "designer")
        set(${OUT_VAR} "platform-core;designer-core" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "desktop-core")
        set(${OUT_VAR} "platform-core;designer-core;runtime-core" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "backend-local")
        set(${OUT_VAR} "platform-core;service-skeletons" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "gateway-dev")
        set(${OUT_VAR} "platform-core;gateways" PARENT_SCOPE)
    elseif(SCOPE STREQUAL "full-platform")
        set(${OUT_VAR} "platform-core;designer-core;runtime-core;service-skeletons;gateways" PARENT_SCOPE)
    else()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif()
endfunction()

# huayan_apply_scope()
# Reads HUAYAN_SCOPE and resolves it into the HUAYAN_BUILD_* cache options.
# Must be called after the option() declarations in the top-level
# CMakeLists.txt and before any add_subdirectory() that consumes them.
function(huayan_apply_scope)
    if(NOT DEFINED HUAYAN_SCOPE OR HUAYAN_SCOPE STREQUAL "")
        message(STATUS
            "Huayan: no HUAYAN_SCOPE set — using explicit HUAYAN_BUILD_* options (legacy mode).")
        return()
    endif()

    huayan_scope_qt_usage(${HUAYAN_SCOPE} _qt_usage)
    huayan_scope_features(${HUAYAN_SCOPE} _features)
    set(HUAYAN_SCOPE_QT_USAGE "${_qt_usage}" CACHE STRING "" FORCE)

    if(_qt_usage STREQUAL "")
        message(FATAL_ERROR
            "Unknown HUAYAN_SCOPE='${HUAYAN_SCOPE}'. "
            "Valid scopes: runtime-minimal, designer, desktop-core, "
            "backend-local, gateway-dev, full-platform")
    endif()

    message(STATUS
        "Huayan: applying scope '${HUAYAN_SCOPE}' (qtUsage=${_qt_usage}, "
        "features=${_features})")

    # Reset product/feature flags so the scope is the single source of truth.
    # Protocol features (MODBUS/MQTT) are also reset; scopes re-enable what the
    # products they contain actually require.
    foreach(_opt PLATFORM_CORE CORE REALTIME PROJECT_MGMT GATEWAYS
            SERVICE_SKELETONS TESTS MODBUS MQTT OPCUA)
        set(HUAYAN_BUILD_${_opt} OFF CACHE BOOL "" FORCE)
    endforeach()

    if(HUAYAN_SCOPE STREQUAL "runtime-minimal")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MQTT ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    elseif(HUAYAN_SCOPE STREQUAL "designer")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MODBUS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    elseif(HUAYAN_SCOPE STREQUAL "desktop-core")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MQTT ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MODBUS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    elseif(HUAYAN_SCOPE STREQUAL "backend-local")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_SERVICE_SKELETONS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    elseif(HUAYAN_SCOPE STREQUAL "gateway-dev")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_GATEWAYS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    elseif(HUAYAN_SCOPE STREQUAL "full-platform")
        set(HUAYAN_BUILD_PLATFORM_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_CORE ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_GATEWAYS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_SERVICE_SKELETONS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MQTT ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_MODBUS ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_OPCUA ON CACHE BOOL "" FORCE)
        set(HUAYAN_BUILD_TESTS ON CACHE BOOL "" FORCE)
    endif()
endfunction()
