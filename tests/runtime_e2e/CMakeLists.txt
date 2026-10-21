# Huayan V0.5.x — Runtime E2E integration tests CMake
#
# Tests the full Runtime stack: DataBridge → BindingEngine →
# AlarmService → MemoryTrendService → Multi-project isolation.
#
# Uses Qt Test + HuayanShared library (same pattern as tests/unit/).

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_unit_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
        # #1020：canonical store + TagServiceAdapter(src/common)
        hy_tagstore
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common
    )
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

huayan_add_unit_test(huayan_runtime_e2e runtime_e2e.cpp)

# ─────────────────────────────────────────────────────────────────────
# #2836 片3 — 端到端：Tag → 规则 → 告警 →（片2 适配器 / 片3 核心端口）→ QML
# 直接编译所需实现（适配器、仓储、端口）以避免为一个测试引入新的库目标。
# ─────────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS Test Quick)

add_executable(huayan_alarm_pipeline_e2e
    alarm_pipeline_e2e.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm/AlarmModelAdapter.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src/MonitorRepository.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src/MonitorAlarmService.cpp)
target_link_libraries(huayan_alarm_pipeline_e2e
    PRIVATE
    HuayanShared
    Qt6::Test
    Qt6::Quick
    # #1020：canonical store + TagServiceAdapter(src/common)
    hy_tagstore)
target_include_directories(huayan_alarm_pipeline_e2e
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src)
target_compile_features(huayan_alarm_pipeline_e2e PRIVATE cxx_std_20)
add_test(NAME huayan_alarm_pipeline_e2e COMMAND huayan_alarm_pipeline_e2e)
set_tests_properties(huayan_alarm_pipeline_e2e
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ─────────────────────────────────────────────────────────────────────
# #2836 片 b1 — 集成：装载 → 状态 → 规则评估 → 启停 → 卸载（真实仓储 + 端口适配器）
# ─────────────────────────────────────────────────────────────────────
add_executable(huayan_engine_port_e2e
    engine_port_e2e.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-engine/src/RuntimePortService.cpp)
target_link_libraries(huayan_engine_port_e2e
    PRIVATE
    Qt6::Test)
target_include_directories(huayan_engine_port_e2e
    PRIVATE
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-engine/src
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
target_compile_features(huayan_engine_port_e2e PRIVATE cxx_std_20)
add_test(NAME huayan_engine_port_e2e COMMAND huayan_engine_port_e2e)
set_tests_properties(huayan_engine_port_e2e
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ─────────────────────────────────────────────────────────────────────
# #2836 片 b4 — 集成：趋势端口（注册点/采样/最近 N/订阅）+ 绑定端口（注册/评估/列举/删除）
# ─────────────────────────────────────────────────────────────────────
add_executable(huayan_trend_binding_port_e2e
    trend_binding_port_e2e.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src/MonitorRepository.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src/MonitorTrendService.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-binding/src/BindingRepository.cpp
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-binding/src/BindingPortService.cpp)
target_link_libraries(huayan_trend_binding_port_e2e
    PRIVATE
    Qt6::Test)
target_include_directories(huayan_trend_binding_port_e2e
    PRIVATE
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-monitor/src
    ${CMAKE_SOURCE_DIR}/services/hy-service-runtime-binding/src
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
target_compile_features(huayan_trend_binding_port_e2e PRIVATE cxx_std_20)
add_test(NAME huayan_trend_binding_port_e2e COMMAND huayan_trend_binding_port_e2e)
set_tests_properties(huayan_trend_binding_port_e2e
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ─────────────────────────────────────────────────────────────────────
# #2836 片 b5 — 趋势端口外观（TrendServiceFacade）逐方法转发单测
#   测试替身（FakeTrendPort）证明「外观 → ITrendService」转发正确性；
#   不编译仓储/端口实现（属 test_MonitorTrendService / huayan_trend_binding_port_e2e 职责）。
#   链接 HuayanShared 以解析 `setProjectDir` 转发的既有 HistoryService 符号。
# ─────────────────────────────────────────────────────────────────────
add_executable(huayan_trend_facade_test
    trend_facade_test.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/trend/TrendServiceFacade.h)
target_link_libraries(huayan_trend_facade_test
    PRIVATE
    HuayanShared
    Qt6::Test)
target_include_directories(huayan_trend_facade_test
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include
    ${CMAKE_SOURCE_DIR}/apps/runtime/src)
set_target_properties(huayan_trend_facade_test PROPERTIES AUTOMOC ON)
target_compile_features(huayan_trend_facade_test PRIVATE cxx_std_20)
add_test(NAME huayan_trend_facade_test COMMAND huayan_trend_facade_test)
set_tests_properties(huayan_trend_facade_test
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ─────────────────────────────────────────────────────────────────────
# #2836 片 b5-2 — 告警混合外观（AlarmServiceFacade）+ 同源适配器（LegacyAlarmPortAdapter）单测
#   证明「acknowledgeAlarm 经端口」+「其余方法与信号走既有」+「不支持方法的显式行为」。
#   链接 HuayanShared（既有 AlarmService 本体，保证与 QML 同源）。
# ─────────────────────────────────────────────────────────────────────
add_executable(huayan_alarm_facade_test
    alarm_facade_test.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm/AlarmServiceFacade.h
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/alarm/LegacyAlarmPortAdapter.h)
target_link_libraries(huayan_alarm_facade_test
    PRIVATE
    HuayanShared
    Qt6::Test)
target_include_directories(huayan_alarm_facade_test
    PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
set_target_properties(huayan_alarm_facade_test PROPERTIES AUTOMOC ON)
target_compile_features(huayan_alarm_facade_test PRIVATE cxx_std_20)
add_test(NAME huayan_alarm_facade_test COMMAND huayan_alarm_facade_test)
set_tests_properties(huayan_alarm_facade_test
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
