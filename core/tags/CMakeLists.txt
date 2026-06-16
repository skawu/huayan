add_library(hy_tags STATIC
    HyTagService.cpp
)

target_sources(hy_tags
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            HyTagValue.h
            HyTagService.h
)

target_link_libraries(hy_tags
    PUBLIC
        Qt6::Core
        hy_messaging
)

target_compile_features(hy_tags PUBLIC cxx_std_20)
