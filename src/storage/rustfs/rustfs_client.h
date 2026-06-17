#ifndef RUSTFS_CLIENT_H
#define RUSTFS_CLIENT_H

#include <QByteArray>
#include <QString>
#include <QStringList>

/// @brief RustFS 对象存储抽象接口
///
/// 提供类似 S3 的 key-value 二进制存储操作。
/// 所有实现必须保证线程安全或由调用方协调。
///
/// V0.2.1.0: 本地文件系统默认实现
/// V0.4+:    对接 Rust 实现的 RustFS 服务
class RustFSClient
{
public:
    virtual ~RustFSClient() = default;

    /// @brief 存储二进制数据
    /// @param key 对象键（类似 S3 key）
    /// @param data 二进制数据
    /// @return true 成功
    virtual bool put(const QString &key, const QByteArray &data) = 0;

    /// @brief 获取二进制数据
    /// @param key 对象键
    /// @return 数据，空 QByteArray 表示未找到或失败
    virtual QByteArray get(const QString &key) = 0;

    /// @brief 删除对象
    /// @param key 对象键
    /// @return true 成功删除或不存在
    virtual bool remove(const QString &key) = 0;

    /// @brief 列出指定前缀下的所有对象键
    /// @param prefix 前缀过滤器
    /// @return 对象键列表
    virtual QStringList list(const QString &prefix = QString()) = 0;

    /// @brief 检查对象是否存在
    /// @param key 对象键
    /// @return true 存在
    virtual bool exists(const QString &key) = 0;
};

#endif // RUSTFS_CLIENT_H
