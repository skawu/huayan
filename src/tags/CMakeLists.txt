add_library(hy_tags ${HUAYAN_LIB_TYPE}
    HyTagService.cpp
)

target_include_directories(hy_tags PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_tags PUBLIC
    hy_foundation
    hy_messaging
)

target_compile_features(hy_tags PUBLIC cxx_std_20)
