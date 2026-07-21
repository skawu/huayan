add_library(hy_domain INTERFACE)

target_include_directories(hy_domain INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_domain INTERFACE hy_foundation)
target_compile_features(hy_domain INTERFACE cxx_std_20)

add_subdirectory(tags)
add_subdirectory(binding)
add_subdirectory(project-model)
