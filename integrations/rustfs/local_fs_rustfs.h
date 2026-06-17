#ifndef LOCAL_FS_RUSTFS_H
#define LOCAL_FS_RUSTFS_H

#include "rustfs_client.h"

#include <QString>

/// @brief 本地文件系统实现的 RustFS 客户端
///
/// 存储根目录: {rootDir}/.rustfs/
/// rootDir 优先级:
///   1. 环境变量 RUSTFS_ROOT
///   2. QCoreApplication::applicationDirPath()
///
/// put:   写入 {root}/{key} 文件，自动创建父目录
/// get:   读取 {root}/{key} 文件，不存在返回空 QByteArray
/// remove: 删除 {root}/{key} 文件，不存在视为成功
/// list:  递归扫描 {root}/{prefix}*，返回相对路径列表
/// exists: 检查 {root}/{key} 文件是否存在
class LocalFileSystemRustFS : public RustFSClient
{
public:
    /// @brief 构造，自动确定存储根目录
    explicit LocalFileSystemRustFS();

    /// @brief 构造，指定存储根目录（用于测试）
    explicit LocalFileSystemRustFS(const QString &rootDir);

    ~LocalFileSystemRustFS() override = default;

    // RustFSClient interface
    bool put(const QString &key, const QByteArray &data) override;
    QByteArray get(const QString &key) override;
    bool remove(const QString &key) override;
    QStringList list(const QString &prefix = QString()) override;
    bool exists(const QString &key) override;

    /// @brief 获取当前存储根目录
    QString rootDir() const { return m_rootDir; }

private:
    /// @brief 将对象键转换为文件系统路径
    QString keyToPath(const QString &key) const;

    QString m_rootDir;
};

#endif // LOCAL_FS_RUSTFS_H
