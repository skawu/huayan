add_library(hy_messaging STATIC
    bus/HyEmbeddedBus.cpp
)

target_sources(hy_messaging
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            bus/HyBusMessage.h
            bus/HyEmbeddedBus.h
)

target_link_libraries(hy_messaging
    PUBLIC
        Qt6::Core
)

target_compile_features(hy_messaging PUBLIC cxx_std_20)
