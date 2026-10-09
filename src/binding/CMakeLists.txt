add_library(hy_binding ${HUAYAN_LIB_TYPE}
    HyBindingService.cpp
)

target_include_directories(hy_binding PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_binding PUBLIC
    hy_foundation
    hy_project_model
    hy_tags
)

target_compile_features(hy_binding PUBLIC cxx_std_20)
