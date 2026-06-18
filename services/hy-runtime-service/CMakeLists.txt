add_executable(hy-runtime-service src/main.cpp)

target_link_libraries(hy-runtime-service PRIVATE hy_runtime_core)
target_compile_features(hy-runtime-service PRIVATE cxx_std_20)

install(TARGETS hy-runtime-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-runtime-service)
