add_library(hy_foundation INTERFACE)

target_include_directories(hy_foundation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hy_foundation INTERFACE cxx_std_20)

# hy_common: shared primitive value type (HyValue), migrated from src/platform/common.
# Kept as a stable INTERFACE target so existing consumers keep resolving huayan/core/HyValue.h.
add_library(hy_common INTERFACE)
target_include_directories(hy_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hy_common INTERFACE cxx_std_20)
