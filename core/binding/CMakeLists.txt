add_library(hy_binding STATIC
    HyBindingService.cpp
)

target_sources(hy_binding
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            HyBindingUpdate.h
            HyBindingService.h
)

target_link_libraries(hy_binding
    PUBLIC
        Qt6::Core
        hy_project_model
)

target_compile_features(hy_binding PUBLIC cxx_std_20)
