set(MONITOR_SOURCES
    src/main.cpp
    src/MonitorRepository.cpp
    src/MonitorServiceImpl.cpp
)

add_executable(hy-service-runtime-monitor ${MONITOR_SOURCES})
target_include_directories(hy-service-runtime-monitor PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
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
endif()
