add_library(hy_runtime_core INTERFACE)

target_include_directories(hy_runtime_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_runtime_core
    INTERFACE
        hy_application
        hy_infrastructure
        hy_protocols
)
target_compile_features(hy_runtime_core INTERFACE cxx_std_20)
