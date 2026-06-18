add_executable(hy-gateway-service src/main.cpp)

target_link_libraries(hy-gateway-service PRIVATE hy_gateway_core)
target_compile_features(hy-gateway-service PRIVATE cxx_std_20)

install(TARGETS hy-gateway-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-gateway-service)
