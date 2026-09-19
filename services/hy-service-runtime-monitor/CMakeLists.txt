set(MONITOR_SOURCES
    src/main.cpp
    src/MonitorRepository.cpp
    src/MonitorServiceImpl.cpp
    # #2836 片3：应用层告警端口（application::runtime::IAlarmService）的显式适配实现
    src/MonitorAlarmService.cpp
    # #2836 片 b4：应用层趋势端口（application::runtime::ITrendService）的显式适配实现
    src/MonitorTrendService.cpp
)

add_executable(hy-service-runtime-monitor ${MONITOR_SOURCES})
target_include_directories(hy-service-runtime-monitor PRIVATE src
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
target_compile_features(hy-service-runtime-monitor PRIVATE cxx_std_20)
target_link_libraries(hy-service-runtime-monitor PRIVATE hy_foundation)
install(TARGETS hy-service-runtime-monitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-runtime-monitor)
endif()

if(HUAYAN_BUILD_TESTS)
  add_executable(test_monitor_domain tests/unit/test_MonitorDomain.cpp)
  target_include_directories(test_monitor_domain PRIVATE ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_monitor_domain PRIVATE cxx_std_20)
  add_test(NAME test_monitor_domain COMMAND test_monitor_domain)

  add_executable(test_monitor_service tests/unit/test_MonitorService.cpp
      src/MonitorRepository.cpp src/MonitorServiceImpl.cpp)
  target_include_directories(test_monitor_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_monitor_service PRIVATE cxx_std_20)
  add_test(NAME test_monitor_service COMMAND test_monitor_service)

  # #2836 片3 — 应用层告警端口（IAlarmService）适配器
  add_executable(test_monitor_alarm_service tests/unit/test_MonitorAlarmService.cpp
      src/MonitorRepository.cpp src/MonitorAlarmService.cpp)
  target_include_directories(test_monitor_alarm_service PRIVATE src
      ${CMAKE_SOURCE_DIR}/src/domain/include
      ${CMAKE_SOURCE_DIR}/src/application/include)
  target_compile_features(test_monitor_alarm_service PRIVATE cxx_std_20)
  add_test(NAME test_monitor_alarm_service COMMAND test_monitor_alarm_service)

  # #2836 片 b4 — 应用层趋势端口（ITrendService）适配器
  add_executable(test_monitor_trend_service tests/unit/test_MonitorTrendService.cpp
      src/MonitorRepository.cpp src/MonitorTrendService.cpp)
  target_include_directories(test_monitor_trend_service PRIVATE src
      ${CMAKE_SOURCE_DIR}/src/domain/include
      ${CMAKE_SOURCE_DIR}/src/application/include)
  target_compile_features(test_monitor_trend_service PRIVATE cxx_std_20)
  add_test(NAME test_monitor_trend_service COMMAND test_monitor_trend_service)
endif()
