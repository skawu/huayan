include_guard(GLOBAL)

# huayan_resolve_paho_mqtt(<out-target>)
# Returns the name of the built Paho MQTT C **async** target so callers can link
# it without hard-coding the static/shared variant.
#
# 注意：#1187 起 MQTT 会话边界使用 **Async (MQTTAsync_*)** C API，其符号只在
# `paho-mqtt3a*` 目标中；`paho-mqtt3c*` 只提供同步 API。同步目标**不能**满足
# `MQTTAsync_*` 引用，因此这里绝不回退：缺少 async 目标就是确定性的配置错误，
# 必须在配置期 fail-closed（#1187 冻结要求 7）。
function(huayan_resolve_paho_mqtt out_target)
    if(TARGET paho-mqtt3a-static)
        set(${out_target} paho-mqtt3a-static PARENT_SCOPE)
    elseif(TARGET paho-mqtt3a)
        set(${out_target} paho-mqtt3a PARENT_SCOPE)
    else()
        message(FATAL_ERROR
            "#1187: the MQTT session boundary requires the paho.mqtt.c ASYNC "
            "library (MQTTAsync_* lives in paho-mqtt3a / paho-mqtt3a-static), "
            "but no async target was produced by "
            "${CMAKE_SOURCE_DIR}/depends/paho.mqtt.c. Falling back to the "
            "synchronous paho-mqtt3c* target cannot resolve MQTTAsync_* "
            "references, so this is a deterministic configuration error.")
    endif()
endfunction()

# paho.mqtt.c 第三方 MQTT 客户端协议库（bundled submodule）。
# 集中管理其 CMake 选项，避免散落在各业务服务里用 CACHE FORCE 写死，
# 导致后续新服务重复引入时发生选项冲突。
#
# 选项采用"可覆盖默认值"：任意上层 CMakeLists 或命令行 -D PAHO_xxx=...
# 均可在本模块 include 之前覆盖。
#
# 全局守卫：paho.mqtt.c 一旦被 add_subdirectory 构建，后续任何服务 include 本模块
# 都将直接 return，复用同一个 target，不会重复构建或冲突。

if(TARGET paho-mqtt3c-static OR TARGET paho-mqtt3c)
    return()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/depends/paho.mqtt.c/CMakeLists.txt")
    message(FATAL_ERROR
        "paho.mqtt.c submodule is not initialized at "
        "${CMAKE_SOURCE_DIR}/depends/paho.mqtt.c. "
        "Run: git submodule update --init --recursive")
endif()

if(NOT DEFINED PAHO_BUILD_SHARED)
    set(PAHO_BUILD_SHARED ON CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_STATIC)
    set(PAHO_BUILD_STATIC OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_WITH_SSL)
    set(PAHO_WITH_SSL OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_ENABLE_TESTING)
    set(PAHO_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_ENABLE_CPACK)
    set(PAHO_ENABLE_CPACK OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_SAMPLES)
    set(PAHO_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_DOCUMENTATION)
    set(PAHO_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
endif()

# ── Qt autogen 隔离（必须保留，勿删）────────────────────────────────────────
# 本模块由 include() 引入，因此在“调用者的目录作用域”里执行。第一个 include 它
# 的可能是 apps/runtime——那里为了 Qt 应用打开了目录级 CMAKE_AUTOMOC/AUTOUIC/
# AUTORCC，而 add_subdirectory() 会把这些目录级变量继承给子目录，于是纯 C 的
# paho 目标也被打上 AUTOMOC 属性。
#
# 后果不是编译错误，而是架构门禁失败：Qt 边界检查把“带 AUTOMOC 的目标”视为使用
# Qt，链接 paho 的标准 C++ 服务（如 hy-service-adapter-mqtt）于是被判定为
# “transitively depends on Qt”，full-platform 配置阶段直接 FATAL_ERROR。
#
# 因此在进入子目录前强制关闭 autogen，出来后再恢复调用者原值——既不污染第三方
# 目标，也不影响调用者自身（apps/runtime 的 qt_add_executable 仍需 AUTOMOC）。
set(_huayan_paho_saved_automoc "${CMAKE_AUTOMOC}")
set(_huayan_paho_saved_autouic "${CMAKE_AUTOUIC}")
set(_huayan_paho_saved_autorcc "${CMAKE_AUTORCC}")
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

add_subdirectory(${CMAKE_SOURCE_DIR}/depends/paho.mqtt.c
                 ${CMAKE_BINARY_DIR}/_deps/paho-mqtt-c)


# Paho v1.3.16 (locked 4a939ddb...) uses DWORD* for the Win32-only
# MQTTAsync_init local rc, but the thread API takes int*. GCC 15+ rejects it.
# Upstream cfa4620c72c8d93ded04be602d367d886512dfc9 (#1666) changes
# exactly that declaration to int. Keep the submodule and dependency lock
# unchanged. Only the MinGW build compiles one verified, generated translation
# unit; never modify a checkout, disable an incompatible-pointer diagnostic,
# or substitute an unreviewed upstream version.
if(MINGW)
    file(READ "${CMAKE_SOURCE_DIR}/depends/dependencies.lock.json" _paho_lock)
    string(JSON _paho_dep_count LENGTH "${_paho_lock}" dependencies)
    math(EXPR _paho_last "${_paho_dep_count} - 1")
    set(_paho_locked_commit "")
    foreach(_paho_index RANGE ${_paho_last})
        string(JSON _paho_name GET "${_paho_lock}" dependencies ${_paho_index} name)
        if(_paho_name STREQUAL "paho.mqtt.c")
            string(JSON _paho_locked_commit GET "${_paho_lock}" dependencies ${_paho_index} commit)
            break()
        endif()
    endforeach()
    if(NOT _paho_locked_commit STREQUAL "4a939ddb01eea581a32fd6f0adcfee51b91d2601")
        message(FATAL_ERROR "Paho MinGW compatibility fix only applies to the reviewed dependency lock.")
    endif()
    set(_paho_source "${CMAKE_SOURCE_DIR}/depends/paho.mqtt.c/src/MQTTAsync.c")
    file(READ "${_paho_source}" _paho_text)
    # A Windows checkout may use CRLF; audit the canonical LF Git blob bytes.
    string(REPLACE "\r\n" "\n" _paho_text "${_paho_text}")
    string(SHA256 _paho_original_sha "${_paho_text}")
    if(NOT _paho_original_sha STREQUAL "05afa772499f442c318595f6cf640b9d0535e9484ec51da5ea59994e8f30494f")
        message(FATAL_ERROR "Paho MinGW compatibility fix source changed; re-audit locked dependency and upstream #1666.")
    endif()
    string(REPLACE "\tDWORD rc = 0;" "\tint rc = 0;" _paho_fixed "${_paho_text}")
    string(SHA256 _paho_fixed_sha "${_paho_fixed}")
    if(NOT _paho_fixed_sha STREQUAL "7448b3e357b521a9662a22c5ca5ad5876a67f3fd60cc80f44307b508d1421166")
        message(FATAL_ERROR "Paho MinGW compatibility fix did not produce the exact reviewed source.")
    endif()

    set(_paho_compat_dir "${CMAKE_BINARY_DIR}/_deps/paho-mqtt-c/huayan-mingw-compat")
    set(_paho_compat_source "${_paho_compat_dir}/MQTTAsync.c")
    file(MAKE_DIRECTORY "${_paho_compat_dir}")
    set(_paho_existing_sha "")
    if(EXISTS "${_paho_compat_source}")
        file(SHA256 "${_paho_compat_source}" _paho_existing_sha)
    endif()
    if(NOT _paho_existing_sha STREQUAL _paho_fixed_sha)
        file(WRITE "${_paho_compat_source}" "${_paho_fixed}")
    endif()
    # Reconfigure when either the locked original or generated unit changes.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/depends/dependencies.lock.json"
        "${_paho_source}" "${_paho_compat_source}")

    set(_paho_patched_targets 0)
    foreach(_paho_target paho-mqtt3a paho-mqtt3a-static paho-mqtt3as paho-mqtt3as-static)
        if(NOT TARGET ${_paho_target})
            continue()
        endif()
        get_target_property(_paho_sources ${_paho_target} SOURCES)
        set(_paho_updated_sources)
        set(_paho_source_count 0)
        foreach(_paho_entry IN LISTS _paho_sources)
            if(_paho_entry STREQUAL "MQTTAsync.c" OR _paho_entry STREQUAL _paho_source)
                list(APPEND _paho_updated_sources "${_paho_compat_source}")
                math(EXPR _paho_source_count "${_paho_source_count} + 1")
            else()
                list(APPEND _paho_updated_sources "${_paho_entry}")
            endif()
        endforeach()
        if(NOT _paho_source_count EQUAL 1)
            message(FATAL_ERROR "Unexpected Paho async target source layout: ${_paho_target}")
        endif()
        set_property(TARGET ${_paho_target} PROPERTY SOURCES "${_paho_updated_sources}")
        math(EXPR _paho_patched_targets "${_paho_patched_targets} + 1")
    endforeach()
    if(_paho_patched_targets EQUAL 0)
        message(FATAL_ERROR "Paho MinGW compatibility fix found no async target")
    endif()
    message(STATUS "Paho MinGW source correction: locked 4a939ddb + upstream cfa4620c, ${_paho_fixed_sha}, targets=${_paho_patched_targets}")
endif()

set(CMAKE_AUTOMOC "${_huayan_paho_saved_automoc}")
set(CMAKE_AUTOUIC "${_huayan_paho_saved_autouic}")
set(CMAKE_AUTORCC "${_huayan_paho_saved_autorcc}")
unset(_huayan_paho_saved_automoc)
unset(_huayan_paho_saved_autouic)
unset(_huayan_paho_saved_autorcc)

# 兜底：即便将来有人改动上面的作用域处理，也把已创建的 paho 目标属性显式清干净。
foreach(_huayan_paho_target
        paho-mqtt3c paho-mqtt3c-static
        paho-mqtt3a paho-mqtt3a-static
        paho-mqtt3cs paho-mqtt3cs-static
        paho-mqtt3as paho-mqtt3as-static
        MQTTVersion)
    if(TARGET ${_huayan_paho_target})
        set_target_properties(${_huayan_paho_target} PROPERTIES
            AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    endif()
endforeach()
unset(_huayan_paho_target)
