add_library(hy_adapters ${HUAYAN_LIB_TYPE}
    mock-sparkplug/HyMockSparkplugAdapter.cpp
)

target_include_directories(hy_adapters PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(hy_adapters PUBLIC hy_messaging)

target_compile_features(hy_adapters PUBLIC cxx_std_20)
