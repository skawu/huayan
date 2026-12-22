# Huayan Unit Tests
#
# Tests use Qt6::Test and link against the shared Huayan core library.

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_unit_test target source)
    add_executable(${target}
        ${source}
    )
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common
    )
    add_test(NAME ${target}
        COMMAND ${target}
    )
    # Qt-linked unit tests must run self-contained: PREPEND the Qt kit bin (where
    # Qt6Test.dll / plugins live) to the existing PATH, derived from Qt6::Core.
    # Never replace the caller's PATH: other tools/deps must stay resolvable on
    # every platform. Without this, ctest runs fail with 0xC0000135 even though
    # the exe builds. Platform separator keeps Windows/macOS/Linux correct.
    if(CMAKE_HOST_WIN32)
        set(_huayan_path_sep ";")
    else()
        set(_huayan_path_sep ":")
    endif()
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;PATH=$<TARGET_FILE_DIR:Qt6::Core>${_huayan_path_sep}$ENV{PATH}"
    )
endfunction()

# #1020 — Qt-free canonical Tag layer test. Links only the header-only standard
# C++20 interface libs (hy_domain + hy_application); no Qt dependency, no QObject/
# QString/QVariant. Proves the canonical Tag public interfaces are standard C++20
# and that domain state + application subscription ports behave as specified.
add_executable(huayan_canonical_tag_test canonical_tag_test.cpp)
target_link_libraries(huayan_canonical_tag_test PRIVATE hy_domain hy_application)
target_compile_features(huayan_canonical_tag_test PRIVATE cxx_std_20)
add_test(NAME huayan_canonical_tag_test COMMAND huayan_canonical_tag_test)

# Industrial object type value constraints are a pure canonical domain contract.
add_executable(hyindustrialobjectconstraints_test hyindustrialobjectconstraints_test.cpp)
target_link_libraries(hyindustrialobjectconstraints_test PRIVATE hy_domain)
target_compile_features(hyindustrialobjectconstraints_test PRIVATE cxx_std_20)
add_test(NAME hyindustrialobjectconstraints_test COMMAND hyindustrialobjectconstraints_test)
add_executable(hyindustrialobjecttypegraph_test hyindustrialobjecttypegraph_test.cpp)
target_link_libraries(hyindustrialobjecttypegraph_test PRIVATE hy_domain)
target_compile_features(hyindustrialobjecttypegraph_test PRIVATE cxx_std_20)
add_test(NAME hyindustrialobjecttypegraph_test COMMAND hyindustrialobjecttypegraph_test)
add_executable(hyindustrialobjectinstancegraph_test hyindustrialobjectinstancegraph_test.cpp)
target_link_libraries(hyindustrialobjectinstancegraph_test PRIVATE hy_domain)
target_compile_features(hyindustrialobjectinstancegraph_test PRIVATE cxx_std_20)
add_test(NAME hyindustrialobjectinstancegraph_test COMMAND hyindustrialobjectinstancegraph_test)

# #1020 — Qt-free test for the canonical in-memory Tag store (hy_tagstore).
add_executable(huayan_canonical_tagstore_test canonical_tagstore_test.cpp)
target_link_libraries(huayan_canonical_tagstore_test PRIVATE hy_tagstore hy_domain hy_application)
target_compile_features(huayan_canonical_tagstore_test PRIVATE cxx_std_20)
add_test(NAME huayan_canonical_tagstore_test COMMAND huayan_canonical_tagstore_test)

# #1020 — Qt-free test for the canonical MockTagStore test-double.
add_executable(huayan_canonical_mocktagstore_test canonical_mocktagstore_test.cpp)
target_link_libraries(huayan_canonical_mocktagstore_test PRIVATE hy_tagstore hy_domain hy_application)
target_compile_features(huayan_canonical_mocktagstore_test PRIVATE cxx_std_20)
add_test(NAME huayan_canonical_mocktagstore_test COMMAND huayan_canonical_mocktagstore_test)

huayan_add_unit_test(test_runtimedatabridge test_runtimedatabridge.cpp)
# #1020 slice 5b: canonical TagServiceAdapter + InMemoryTagStore 取代 legacy
# MockTagService/StaticTagService(测试替身)。
target_link_libraries(test_runtimedatabridge PRIVATE hy_tagstore)
huayan_add_unit_test(test_bindingengine test_bindingengine.cpp)
target_link_libraries(test_bindingengine PRIVATE hy_tagstore)
huayan_add_unit_test(test_runtime_truth_migration_contract test_runtime_truth_migration_contract.cpp)
target_compile_definitions(test_runtime_truth_migration_contract PRIVATE
    HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")

# #1187 — Runtime/Adapter MQTT boundary (unit + contract + integration + boundary).
#
# 注册前提（#931 构建体系缺陷修复后才显形的**测试归属缺陷**，裁定 D119-b=A）：
# 本测试**直接编译并驱动 Runtime 的 MQTT 适配器**（`MqttDataBridge` /
# `HyMqttRuntimeAdapter` / `ActionExecutor`），并按 `HUAYAN_MQTT_ADAPTER` 断言适配器边界
# 契约。该前提由 **Scope 事实源**决定：
#   * `HUAYAN_SCOPE_FEATURES_designer = platform-core;designer-core`（**无 runtime-core**）
#     ⇒ `cmake/HuayanOptions.cmake` 不打开 `HUAYAN_BUILD_MQTT`（顶层 `CMakeLists.txt` 对
#     含 Runtime 的 Scope 强制 ON）；
#   ⇒ 在 `designer` 下本测试以 `HUAYAN_MQTT_ADAPTER=0` 编译并**中止**（实测 `exit=3`，
#     即 CRT `abort()` 语义；因 abort 丢弃 stdout 缓冲，故"失败且零输出"）；
#   * `desktop-core` / `full-platform` 下 MQTT 为 ON，**同一测试通过**
#     （`build.cmd verify --scope desktop-core` 11 阶段全绿可证）。
# 故按 Scope 事实源把注册限定到 MQTT 开启的 Scope。**不删测试、不放宽断言**
# （构建使用指南·禁止事项）。回归门禁见 `script-test_scope_target_truth`。
if(HUAYAN_BUILD_MQTT)
    add_executable(test_mqtt_boundary
        test_mqtt_boundary.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/control/ActionExecutor.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/control/ActionExecutor.h
        ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp
        ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.h
    )
    target_link_libraries(test_mqtt_boundary
        PRIVATE
        HuayanShared
        Qt6::Test
        Qt6::Quick
        Qt6::Qml
        hy_messaging
    )
    target_include_directories(test_mqtt_boundary
        PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/runtime/src
        ${CMAKE_SOURCE_DIR}/src/common
        ${CMAKE_SOURCE_DIR}/src/adapters
    )
    # #1187 R2-1: the test now exercises the real adapter, so it needs the bundled
    # paho.mqtt.**c** async library (the repository vendors paho.mqtt.c only).
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    huayan_resolve_paho_mqtt(PAHO_C_TEST_TARGET)
    target_link_libraries(test_mqtt_boundary PRIVATE ${PAHO_C_TEST_TARGET})
    target_compile_definitions(test_mqtt_boundary PRIVATE HUAYAN_MQTT_ADAPTER=1)

    target_compile_definitions(test_mqtt_boundary
        PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"
    )
    set_target_properties(test_mqtt_boundary PROPERTIES AUTOMOC ON)
    add_test(NAME test_mqtt_boundary COMMAND test_mqtt_boundary)
    set_tests_properties(test_mqtt_boundary PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
else()
    message(NOTICE
        "  [SKIP] test_mqtt_boundary：Scope '${HUAYAN_SCOPE}' 未启用 MQTT（缺 runtime-core），"
        "该测试的 Runtime/MQTT 适配器前提不成立。")
endif()

# #1177 ENG-P0 — Runtime 真实数据纵向（MQTT→权威 tag 库）集成测试。
# 用桩 IRuntimeMessagingPort 注入 MqttDataBridge，无需真实 broker / GUI / paho，
# 在任何 scope 下确定性验证：参考泵 tag 落入权威库、未注册 tag 拒绝、质量门控、
# --broker 自动连接态投影。MqttDataBridge.cpp 自身无 paho 依赖、无 MQTT 宏守卫。
add_executable(test_runtime_mqtt_vertical
    test_runtime_mqtt_vertical.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
)
target_link_libraries(test_runtime_mqtt_vertical
    PRIVATE
    HuayanShared
    Qt6::Test
    Qt6::Qml
    Qt6::Quick
    hy_tagstore
)
target_include_directories(test_runtime_mqtt_vertical
    PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/messaging/include
)
set_target_properties(test_runtime_mqtt_vertical PROPERTIES AUTOMOC ON)
add_test(NAME test_runtime_mqtt_vertical COMMAND test_runtime_mqtt_vertical)
set_tests_properties(test_runtime_mqtt_vertical PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# #2751-b（D38=统一 m_）— 成员命名零容忍门禁：源码扫描（类体成员不得使用尾下划线形式）。
# 判据 = 判据 A+（字符串/注释感知剥离 + 类体定位 + 成员声明匹配），与 #2751 b1 报告一致；
# b2 已把 108 处尾下划线成员归一为 m_（44 文件）⇒ 本门禁**无需基线**，直接零容忍；
# 含非真空守卫（扫描文件数 / m_ 成员数下限）与判据自证（合成样本负向 + 注释字符串正向）。
huayan_add_unit_test(test_member_naming_convention test_member_naming_convention.cpp)
target_compile_definitions(test_member_naming_convention
    PRIVATE
    HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"
)
set_target_properties(test_member_naming_convention PROPERTIES AUTOMOC ON)

# TD-08 / #2715（D10=a）— 真实 broker 链路回归：外部 mosquitto_pub → 真实 paho 适配器 →
# MqttDataBridge → RuntimeDataBridge::applySample → TagService → Alarm + History。
#
# 标签为 **smoke**（既有清点标签中的"运行冒烟"）——它满足全部约束：
#   ① 必须落在 `HuayanTestLabels.cmake` 的清点标签集内（未知标签会被 test-inventory
#      的零测试守卫判为"标签清单漂移"而失败）；
#   ② 不属于任何 Scope 的 HUAYAN_SCOPE_REQUIRED_TEST_LABELS（非必测）；
#   ③ `build.cmd verify` 只运行 unit/contract/integration/boundary ⇒ 本用例**不**被
#      verify 连带执行，因此"需要本机 broker"不会影响各 Scope 的门禁结果。
# 运行时若前置（broker / mosquitto_pub / HUAYAN_MQTT_ADAPTER=1）缺失 ⇒ **FAIL**（绝不静默跳过）。
# 显式运行方式：ctest --test-dir <build> -L smoke
add_executable(test_runtime_mqtt_live_link
    test_runtime_mqtt_live_link.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
    ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp
    ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.h
)
target_link_libraries(test_runtime_mqtt_live_link
    PRIVATE
    HuayanShared
    Qt6::Test
    Qt6::Quick
    Qt6::Qml
    hy_messaging
    hy_tagstore
)
target_include_directories(test_runtime_mqtt_live_link
    PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/adapters
)
if(HUAYAN_BUILD_MQTT)
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    huayan_resolve_paho_mqtt(PAHO_LIVE_LINK_TEST_TARGET)
    target_link_libraries(test_runtime_mqtt_live_link PRIVATE ${PAHO_LIVE_LINK_TEST_TARGET})
    target_compile_definitions(test_runtime_mqtt_live_link PRIVATE HUAYAN_MQTT_ADAPTER=1)
else()
    target_compile_definitions(test_runtime_mqtt_live_link PRIVATE HUAYAN_MQTT_ADAPTER=0)
endif()
set_target_properties(test_runtime_mqtt_live_link PROPERTIES AUTOMOC ON)

# 显式非必测标签：注册后立即恢复作用域，避免污染本目录后续用例的自动打标。
set(_huayan_saved_test_label "${HUAYAN_TEST_LABEL}")
set(HUAYAN_TEST_LABEL "smoke")
add_test(NAME test_runtime_mqtt_live_link COMMAND test_runtime_mqtt_live_link)
set_tests_properties(test_runtime_mqtt_live_link PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
set(HUAYAN_TEST_LABEL "${_huayan_saved_test_label}")

# P0-D (D.9) — accepted formal RuntimePackage -> independent Runtime -> local test
# MQTT broker vertical. Compiles the ONE conforming Producer + the native #2966
# RuntimePackageAdmission (single authority) and drives the REAL paho adapter
# against an in-process MQTT 3.1.1 broker (no external mosquitto). Deterministic
# and required (its broker is in-process). See apps/runtime/src/project/
# AdmittedPackageRuntime.{h,cpp}.
if(HUAYAN_BUILD_MQTT)
    set(_hy_pkg_src "${CMAKE_SOURCE_DIR}/services/hy-service-engineering-package/src")
    add_executable(test_runtime_package_vertical
        test_runtime_package_vertical.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/project/AdmittedPackageRuntime.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/project/AdmittedPackageRuntime.h
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
        ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.cpp
        ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/hy_mqtt_runtime_adapter.h
        ${_hy_pkg_src}/ReleaseBaselineFreeze.cpp
        ${_hy_pkg_src}/FormalRuntimePackageProducer.cpp
        ${_hy_pkg_src}/ReleaseAuthority.cpp
    )
    target_link_libraries(test_runtime_package_vertical
        PRIVATE
        HuayanShared
        Qt6::Test
        Qt6::Quick
        Qt6::Qml
        Qt6::Network
        hy_messaging
        hy_tagstore
        hy_foundation
        hy_runtime_package_native
    )
    target_include_directories(test_runtime_package_vertical
        PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/runtime/src
        ${CMAKE_SOURCE_DIR}/src/common
        ${CMAKE_SOURCE_DIR}/src/adapters
        ${_hy_pkg_src}
        ${CMAKE_SOURCE_DIR}/depends/rapidjson/include
    )
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    huayan_resolve_paho_mqtt(PAHO_PKG_VERTICAL_TEST_TARGET)
    target_link_libraries(test_runtime_package_vertical PRIVATE ${PAHO_PKG_VERTICAL_TEST_TARGET})
    target_compile_definitions(test_runtime_package_vertical
        PRIVATE
        HUAYAN_MQTT_ADAPTER=1
        HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
        HUAYAN_SCHEMAS_DIR="${CMAKE_SOURCE_DIR}/schemas"
        HUAYAN_DEFAULT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas"
    )
    # E3.9: real Runtime executable process-level evidence (headless selftest). Only
    # when the Runtime product is in this scope; otherwise the slot QSKIPs.
    if(TARGET HuayanRuntime)
        target_compile_definitions(test_runtime_package_vertical PRIVATE
            HUAYAN_RUNTIME_EXE="$<TARGET_FILE:HuayanRuntime>"
            HUAYAN_RUNTIME_BIN_DIR="$<TARGET_FILE_DIR:HuayanRuntime>"
            HUAYAN_QT_BIN_DIR="$<TARGET_FILE_DIR:Qt6::Core>")
        add_dependencies(test_runtime_package_vertical HuayanRuntime)
    endif()
    set_target_properties(test_runtime_package_vertical PROPERTIES AUTOMOC ON)
    add_test(NAME test_runtime_package_vertical COMMAND test_runtime_package_vertical)
    set_tests_properties(test_runtime_package_vertical PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # B1 (P0-G): copy OpenSSL DLL next to the test exe for release-authority EC verify.
    if(OpenSSL_FOUND AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
        add_custom_command(TARGET test_runtime_package_vertical POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                    "$<TARGET_FILE_DIR:test_runtime_package_vertical>/libcrypto-3-x64.dll"
            COMMENT "Copying OpenSSL libcrypto DLL next to test_runtime_package_vertical")
    endif()
else()
    message(NOTICE
        "  [SKIP] test_runtime_package_vertical：Scope '${HUAYAN_SCOPE}' 未启用 MQTT。")
endif()

huayan_add_unit_test(test_statictagservice test_statictagservice.cpp)
target_link_libraries(test_statictagservice PRIVATE hy_tagstore)
huayan_add_unit_test(test_actionexecutor test_actionexecutor.cpp)
target_link_libraries(test_actionexecutor PRIVATE HuayanUiBridge)
target_link_libraries(test_actionexecutor PRIVATE hy_tagstore)
target_include_directories(test_actionexecutor PRIVATE ${CMAKE_SOURCE_DIR}/src)
huayan_add_unit_test(test_tagquality test_tagquality.cpp)
target_link_libraries(test_tagquality PRIVATE hy_tagstore)
if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_modbusadapter test_modbusadapter.cpp)
endif()
huayan_add_unit_test(test_alarmservice test_alarmservice.cpp)
target_link_libraries(test_alarmservice PRIVATE hy_tagstore)

# #2836 片2 — 告警模型适配器（核心域 domain::runtime ↔ Qt/UI 面 runtime::alarm）。
# 口径断言：D48（ruleId 有损·双向不映射）/ D49（operatorName）/ D50 + 实证修正（秒基准 UTC）。
huayan_add_unit_test(test_alarmmodeladapter test_alarmmodeladapter.cpp)
target_sources(test_alarmmodeladapter PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm/AlarmModelAdapter.cpp)
target_include_directories(test_alarmmodeladapter PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm
    ${CMAKE_SOURCE_DIR}/src/domain/include)
huayan_add_unit_test(test_memorytrendservice test_memorytrendservice.cpp)
target_link_libraries(test_memorytrendservice PRIVATE hy_tagstore)

huayan_add_unit_test(test_historyservice test_historyservice.cpp)
target_link_libraries(test_historyservice PRIVATE hy_tagstore)

if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_datasourcemanager test_datasourcemanager.cpp)
    target_link_libraries(test_datasourcemanager PRIVATE hy_tagstore)
endif()

huayan_add_unit_test(test_mockadapter test_mockadapter.cpp)

huayan_add_unit_test(test_runtimeauditlog test_runtimeauditlog.cpp)

add_executable(test_hy_embedded_bus test_hy_embedded_bus.cpp)
target_link_libraries(test_hy_embedded_bus
    PRIVATE
    hy_messaging
    Qt6::Test
)
target_include_directories(test_hy_embedded_bus
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/messaging
)
target_compile_features(test_hy_embedded_bus PRIVATE cxx_std_20)
add_test(NAME test_hy_embedded_bus COMMAND test_hy_embedded_bus)
set_tests_properties(test_hy_embedded_bus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# SIFB 注册表测试：额外链接 huayan_iec61499_model
huayan_add_unit_test(test_sifb test_sifb.cpp)
target_link_libraries(test_sifb PRIVATE huayan_iec61499_model)

# Engineering canonical contract (#2714): compile-time proof that ALL canonical engineering
# headers coexist in one TU (a re-appearing duplicate definition breaks the build), plus
# canonical semantic locking (validation pass criteria, ProjectStatus::Frozen, defaults).
huayan_add_unit_test(test_engineering_canonical_contract test_engineering_canonical_contract.cpp)
target_include_directories(test_engineering_canonical_contract PRIVATE
    ${CMAKE_SOURCE_DIR}/src/domain/include)

# TD-08 / #2715 runtime sample authority: four-element identity (value/timestamp/quality/source)
# through the one authoritative path, plus fail-closed negatives (Bad/Uncertain/unregistered).
huayan_add_unit_test(test_runtime_sample_authority test_runtime_sample_authority.cpp)
target_link_libraries(test_runtime_sample_authority PRIVATE hy_tagstore)
