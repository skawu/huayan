add_library(hy_common INTERFACE)

target_sources(hy_common
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            HyValue.h
)

target_compile_features(hy_common INTERFACE cxx_std_20)
