add_executable(hy-service-runtime-binding
    src/main.cpp
    src/BindingRepository.cpp
    src/BindingServiceImpl.cpp
    # #2836 片 b4：应用层绑定端口（application::runtime::IBindingService）的显式适配实现
    src/BindingPortService.cpp
)
target_include_directories(hy-service-runtime-binding PRIVATE src
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
target_compile_features(hy-service-runtime-binding PRIVATE cxx_std_20)
target_link_libraries(hy-service-runtime-binding PRIVATE hy_foundation)
install(TARGETS hy-service-runtime-binding RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-runtime-binding)
endif()
if(HUAYAN_BUILD_TESTS)
  add_executable(test_runtime_binding_domain tests/unit/test_RuntimeBindingDomain.cpp)
  target_include_directories(test_runtime_binding_domain PRIVATE ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_binding_domain PRIVATE cxx_std_20)
  add_test(NAME test_runtime_binding_domain COMMAND test_runtime_binding_domain)
  add_executable(test_runtime_binding_service tests/unit/test_RuntimeBindingService.cpp)
  target_include_directories(test_runtime_binding_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_binding_service PRIVATE cxx_std_20)
  add_test(NAME test_runtime_binding_service COMMAND test_runtime_binding_service)

  # #2836 片 b4 — 应用层绑定端口（IBindingService）适配器
  add_executable(test_binding_port_service tests/unit/test_BindingPortService.cpp
      src/BindingRepository.cpp src/BindingPortService.cpp)
  target_include_directories(test_binding_port_service PRIVATE src
      ${CMAKE_SOURCE_DIR}/src/domain/include
      ${CMAKE_SOURCE_DIR}/src/application/include)
  target_compile_features(test_binding_port_service PRIVATE cxx_std_20)
  add_test(NAME test_binding_port_service COMMAND test_binding_port_service)
endif()
