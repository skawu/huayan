add_executable(hy-service-runtime-engine
    src/main.cpp
    src/RuntimeServiceImpl.cpp
)
target_include_directories(hy-service-runtime-engine PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-runtime-engine PRIVATE cxx_std_20)
target_link_libraries(hy-service-runtime-engine PRIVATE hy_foundation)
install(TARGETS hy-service-runtime-engine RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-runtime-engine)
if(HUAYAN_BUILD_TESTS)
  add_executable(test_runtime_engine_domain tests/unit/test_RuntimeEngineDomain.cpp)
  target_include_directories(test_runtime_engine_domain PRIVATE ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_engine_domain PRIVATE cxx_std_20)
  add_test(NAME test_runtime_engine_domain COMMAND test_runtime_engine_domain)
  add_executable(test_runtime_engine_service tests/unit/test_RuntimeEngineService.cpp)
  target_include_directories(test_runtime_engine_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_engine_service PRIVATE cxx_std_20)
  add_test(NAME test_runtime_engine_service COMMAND test_runtime_engine_service)
endif()
