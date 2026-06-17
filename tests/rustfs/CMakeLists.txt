# RustFS 对象存储接口单元测试
#
# 覆盖 RustFSClient 抽象接口 + LocalFileSystemRustFS 实现。
# 链接 huayan_rustfs_interface 静态库和 Qt6::Test。

find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(RUSTFS_INTERFACE_TEST
    rustfs_test.cpp
)

target_link_libraries(RUSTFS_INTERFACE_TEST
    PRIVATE
    huayan_rustfs_interface
    Qt6::Test
)

target_include_directories(RUSTFS_INTERFACE_TEST
    PRIVATE
    ${CMAKE_SOURCE_DIR}/integrations/rustfs
)

add_test(NAME RUSTFS_INTERFACE_TEST
    COMMAND RUSTFS_INTERFACE_TEST
)

set_tests_properties(RUSTFS_INTERFACE_TEST
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
