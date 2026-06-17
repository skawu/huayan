add_library(hy_messaging STATIC
    bus/HyEmbeddedBus.cpp
)

target_include_directories(hy_messaging
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_messaging PUBLIC hy_common)

target_compile_features(hy_messaging PUBLIC cxx_std_20)
