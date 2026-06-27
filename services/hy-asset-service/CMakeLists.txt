add_executable(hy-asset-service src/main.cpp)

target_link_libraries(hy-asset-service PRIVATE Qt6::Core)
target_compile_features(hy-asset-service PRIVATE cxx_std_20)

install(TARGETS hy-asset-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
