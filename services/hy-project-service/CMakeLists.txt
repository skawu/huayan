add_executable(hy-project-service src/main.cpp)

target_link_libraries(hy-project-service PRIVATE hy_runtime_core hy_application hy_domain)
target_compile_features(hy-project-service PRIVATE cxx_std_20)

install(TARGETS hy-project-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-project-service)
