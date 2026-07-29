# RustFS 对象存储抽象层
#
# 提供 RustFSClient 抽象接口和 LocalFileSystemRustFS 默认实现。
#
# V0.2.1.0:
#   - RustFSClient（纯虚接口）
#   - LocalFileSystemRustFS（本地 .rustfs/ 目录实现）
#
# V0.4+:
#   - 对接 Rust 实现的 RustFS 服务
#
# 依赖:
#   - Qt6::Core（QFile, QDir, QByteArray, QStringList 等）

add_library(huayan_rustfs_interface ${HUAYAN_LIB_TYPE}
    rustfs_client.h
    local_fs_rustfs.h
    local_fs_rustfs.cpp
)

target_include_directories(huayan_rustfs_interface
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(huayan_rustfs_interface
    PUBLIC
    Qt6::Core
)
