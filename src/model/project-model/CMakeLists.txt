add_library(hy_project_model ${HUAYAN_LIB_TYPE}
    HyProjectModelEngine.cpp
)

target_include_directories(hy_project_model
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_project_model PUBLIC hy_foundation)

target_compile_features(hy_project_model PUBLIC cxx_std_20)
