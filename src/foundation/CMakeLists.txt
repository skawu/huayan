add_library(hy_foundation INTERFACE)

target_include_directories(hy_foundation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hy_foundation INTERFACE cxx_std_20)
