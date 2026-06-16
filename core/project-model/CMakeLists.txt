add_library(hy_project_model STATIC
    HyProjectModelEngine.cpp
)

target_sources(hy_project_model
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            HyProjectModelEngine.h
            HyProjectDocument.h
            HyRuntimeModelSnapshot.h
)

target_link_libraries(hy_project_model
    PUBLIC
        Qt6::Core
)

target_compile_features(hy_project_model PUBLIC cxx_std_20)
