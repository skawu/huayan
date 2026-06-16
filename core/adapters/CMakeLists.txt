add_library(hy_adapters STATIC
    mock-sparkplug/HyMockSparkplugAdapter.cpp
)

target_sources(hy_adapters
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            mock-sparkplug/HyMockSparkplugAdapter.h
)

target_link_libraries(hy_adapters
    PUBLIC
        Qt6::Core
        hy_messaging
)

target_compile_features(hy_adapters PUBLIC cxx_std_20)
