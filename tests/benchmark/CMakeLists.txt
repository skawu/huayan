# Huayan V0.5.x — Performance benchmarks CMake
#
# Standalone benchmark executable measures throughput/latency of
# core Runtime services. Links HuayanShared + Qt6::Core.
#
# Run manually: ./huayan_benchmark

find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(huayan_benchmark
    bench_core.cpp
)

target_compile_features(huayan_benchmark PRIVATE cxx_std_20)

target_include_directories(huayan_benchmark PRIVATE
    ${CMAKE_SOURCE_DIR}/src/common
)

target_link_libraries(huayan_benchmark
    PRIVATE
    HuayanShared
    Qt6::Core
    # #1020：基准经 canonical store + TagServiceAdapter(src/common)
    hy_tagstore
)

# No ctest registration — benchmarks are manual performance runs,
# not correctness tests.
