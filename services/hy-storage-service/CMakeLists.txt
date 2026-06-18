add_executable(hy-storage-service src/main.cpp)

target_link_libraries(hy-storage-service PRIVATE hy_storage_core)
target_compile_features(hy-storage-service PRIVATE cxx_std_20)

install(TARGETS hy-storage-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-storage-service)
