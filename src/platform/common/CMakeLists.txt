add_library(hy_common INTERFACE)

target_include_directories(hy_common
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(hy_common INTERFACE cxx_std_20)
