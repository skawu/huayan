add_library(hy_messaging ${HUAYAN_LIB_TYPE}
    bus/HyEmbeddedBus.cpp
)

target_include_directories(hy_messaging
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        # #1187: the protocol-free runtime messaging port
        # <huayan/runtime/messaging/IRuntimeMessagingPort.h>
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(hy_messaging PUBLIC hy_foundation)

target_compile_features(hy_messaging PUBLIC cxx_std_20)
