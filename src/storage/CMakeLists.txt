add_library(hy_storage_core INTERFACE)

target_include_directories(hy_storage_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_storage_core
    INTERFACE
        hy_domain
        hy_foundation
        hy_infrastructure
)
target_compile_features(hy_storage_core INTERFACE cxx_std_20)
