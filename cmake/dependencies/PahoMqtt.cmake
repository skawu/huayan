include_guard(GLOBAL)

# huayan_resolve_paho_mqtt(<out-target>)
# Returns the name of the built Paho MQTT C target so callers can link it
# without hard-coding the static/shared variant.
#
# 注意：当 paho.mqtt.cpp（C++ 封装层）被启用时，C 库由 cpp 库内部统一构建
# （异步变体 paho-mqtt3a[-static]），此处返回该 cpp 内部 c 库目标；
# 否则回退到独立 bundled 的同步变体 paho-mqtt3c。
function(huayan_resolve_paho_mqtt out_target)
    if(TARGET eclipse-paho-mqtt-c::paho-mqtt3a-static)
        set(${out_target} eclipse-paho-mqtt-c::paho-mqtt3a-static PARENT_SCOPE)
    elseif(TARGET paho-mqtt3a-static)
        set(${out_target} paho-mqtt3a-static PARENT_SCOPE)
    elseif(TARGET paho-mqtt3c-static)
        set(${out_target} paho-mqtt3c-static PARENT_SCOPE)
    else()
        set(${out_target} paho-mqtt3c PARENT_SCOPE)
    endif()
endfunction()

# huayan_resolve_paho_mqtt_cpp(<out-target>)
# Returns the built Paho MQTT C++ (paho-mqtt-cpp) static target so callers
# (e.g. apps/runtime MqttDataBridge, gateways) can link mqtt::async_client.
function(huayan_resolve_paho_mqtt_cpp out_target)
    if(TARGET PahoMqttCpp::paho-mqttpp3-static)
        set(${out_target} PahoMqttCpp::paho-mqttpp3-static PARENT_SCOPE)
    elseif(TARGET PahoMqttCpp::paho-mqttpp3)
        set(${out_target} PahoMqttCpp::paho-mqttpp3 PARENT_SCOPE)
    else()
        message(FATAL_ERROR
            "paho.mqtt.cpp was not built. Ensure the paho.mqtt.cpp submodule "
            "is initialized and HUAYAN_PAHO_CPP_ENABLED is on.")
    endif()
endfunction()

# ── paho.mqtt.cpp（C++ 封装层，提供 mqtt::async_client 等 API）─────────────────
# MqttDataBridge / gateways 使用 C++ async_client API，需要 paho-mqtt-cpp。
# 以受控 submodule (dependence/paho.mqtt.cpp, tag v1.6.0) 引入；其内嵌 C 库通过
# PAHO_WITH_MQTT_C=TRUE 复用本项目 bundled 的 dependence/paho.mqtt.c（externals 软链），
# 不再另行下载，符合依赖受控来源红线。
#
# 为避免 C 库被 add_subdirectory 两次（主依赖段 + cpp 内部）导致目标重名冲突，
# 此处先构建 cpp 库（由其内部独占 C 库构建），主依赖段随后检测 C 库目标已存在则跳过。

if(TARGET PahoMqttCpp::paho-mqttpp3-static OR TARGET PahoMqttCpp::paho-mqttpp3)
    # 已构建，全局守卫避免重复 add_subdirectory。
    return()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.cpp/CMakeLists.txt")
    message(FATAL_ERROR
        "paho.mqtt.cpp submodule is not initialized at "
        "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.cpp. "
        "Run: git submodule update --init --recursive")
endif()

# cpp 库要求其内部 C 库源码位于 externals/paho.mqtt.c；
# 复用本项目受控的 dependence/paho.mqtt.c（构建期动态软链，避免重复来源与下载，
# 且不污染 cpp submodule 的 git 历史）。软链为构建产物，本地用 .git/info/exclude
# 忽略，他人 clone 后由本段在 configure 阶段自动重建，完全可复现。
set(_huayan_pahocpp_c_src "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.cpp/externals/paho.mqtt.c")
set(_huayan_pahocpp_c_real "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c")
if(NOT EXISTS "${_huayan_pahocpp_c_real}/CMakeLists.txt")
    message(FATAL_ERROR
        "bundled paho.mqtt.c not found at ${_huayan_pahocpp_c_real}. "
        "Run: git submodule update --init --recursive")
endif()
if(NOT EXISTS "${_huayan_pahocpp_c_src}")
    # 惰性创建符号链接（SYMBOLIC），避免触碰 cpp submodule 的提交历史。
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E create_symlink
                "${_huayan_pahocpp_c_real}" "${_huayan_pahocpp_c_src}"
        RESULT_VARIABLE _huayan_pahocpp_link_ret)
    if(NOT _huayan_pahocpp_link_ret EQUAL 0 OR NOT EXISTS "${_huayan_pahocpp_c_src}")
        message(FATAL_ERROR
            "failed to symlink bundled paho.mqtt.c into cpp externals: "
            "${_huayan_pahocpp_c_real} -> ${_huayan_pahocpp_c_src}")
    endif()
    unset(_huayan_pahocpp_link_ret)
    # 构建期生成的 externals/ 软链会使 cpp submodule 显示 dirty。用本地 git config
    # (submodule.<name>.ignore=dirty) 抑制主仓库的 dirty 噪音；该配置仅存于本地
    # .git/config，不进任何仓库历史，他人 clone 后 configure 自动建链、可复现。
    execute_process(
        COMMAND git config submodule.dependence/paho.mqtt.cpp.ignore dirty
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_QUIET ERROR_QUIET)
endif()

# 进入子目录前关闭 Qt autogen，避免 C++ 第三方目标被误标 AUTOMOC（Qt 边界门禁）。
set(_huayan_pahocpp_saved_automoc "${CMAKE_AUTOMOC}")
set(_huayan_pahocpp_saved_autouic "${CMAKE_AUTOUIC}")
set(_huayan_pahocpp_saved_autorcc "${CMAKE_AUTORCC}")
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# cpp 库选项集中管理：静态、关闭 SSL/测试/样例/文档，内部自带 C 库（异步变体）。
set(PAHO_WITH_MQTT_C TRUE CACHE BOOL "" FORCE)
set(PAHO_BUILD_STATIC TRUE CACHE BOOL "" FORCE)
set(PAHO_BUILD_SHARED FALSE CACHE BOOL "" FORCE)
set(PAHO_WITH_SSL FALSE CACHE BOOL "" FORCE)
set(PAHO_BUILD_TESTS FALSE CACHE BOOL "" FORCE)
set(PAHO_BUILD_SAMPLES FALSE CACHE BOOL "" FORCE)
set(PAHO_BUILD_EXAMPLES FALSE CACHE BOOL "" FORCE)
set(PAHO_BUILD_DOCUMENTATION FALSE CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.cpp
                 ${CMAKE_BINARY_DIR}/_deps/paho-mqtt-cpp)

set(CMAKE_AUTOMOC "${_huayan_pahocpp_saved_automoc}")
set(CMAKE_AUTOUIC "${_huayan_pahocpp_saved_autouic}")
set(CMAKE_AUTORCC "${_huayan_pahocpp_saved_autorcc}")
unset(_huayan_pahocpp_saved_automoc)
unset(_huayan_pahocpp_saved_autouic)
unset(_huayan_pahocpp_saved_autorcc)
unset(_huayan_pahocpp_c_src)

# 显式清掉 cpp 库及其内部 C 库目标的 autogen 属性，兜底 Qt 边界门禁。
foreach(_huayan_pahocpp_target
        paho-mqttpp3 paho-mqttpp3-static paho-mqttpp3-shared
        paho-mqtt3a paho-mqtt3a-static)
    if(TARGET ${_huayan_pahocpp_target})
        set_target_properties(${_huayan_pahocpp_target} PROPERTIES
            AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    endif()
endforeach()
unset(_huayan_pahocpp_target)

# ── paho.mqtt.c 第三方 MQTT 客户端协议库（bundled submodule）────────────────────
# 集中管理其 CMake 选项，避免散落在各业务服务里用 CACHE FORCE 写死，
# 导致后续新服务重复引入时发生选项冲突。
#
# 全局守卫：paho.mqtt.c 一旦被构建（无论是本段独立构建，还是由上方 cpp 库
# PAHO_WITH_MQTT_C 内部构建），后续任何服务 include 本模块都将直接 return，
# 复用同一个 target，不会重复构建或冲突。

if(TARGET paho-mqtt3a-static OR TARGET paho-mqtt3a
   OR TARGET paho-mqtt3c-static OR TARGET paho-mqtt3c)
    # C 库已由 cpp 路径或本段构建，跳过。
    return()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c/CMakeLists.txt")
    message(FATAL_ERROR
        "paho.mqtt.c submodule is not initialized at "
        "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c. "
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

add_subdirectory(${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c
                 ${CMAKE_BINARY_DIR}/_deps/paho-mqtt-c)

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
