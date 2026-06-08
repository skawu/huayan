#ifndef HUAYAN_IEC61499_FBNETWORKOPS_H
#define HUAYAN_IEC61499_FBNETWORKOPS_H

#include "Connection.h"
#include "DeviceModel.h"

#include <QList>
#include <QString>

/// @brief 连接信息（用于 getAllConnections 返回）
struct ConnectionInfo
{
    QString sourceBlock;
    QString sourcePort;
    QString targetBlock;
    QString targetPort;
    bool isEvent; ///< true = 事件连接，false = 数据连接
};

/// @brief FBNetwork 操作工具类
///
/// 在现有 FBNetwork 数据模型之上提供带校验的操作原语。
/// 不替代 FBNetwork，而是提供丰富的名称唯一性校验、
/// 端口类型校验和连接完整性维护。
///
/// 使用方式：
/// @code
///   FBNetwork network;
///   FBNetworkOps ops(&network);
///   auto *fb = new BasicFunctionBlock(&network);
///   fb->setName("FB1");
///   ops.addFunctionBlock(fb);
/// @endcode
class FBNetworkOps
{
public:
    explicit FBNetworkOps(FBNetwork *network)
        : network_(network) {}

    // ── 功能块管理 ────────────────────────────────────────────

    /// @brief 向网络中添加功能块，校验名称唯一性
    /// @return true 成功，false 名称已存在
    bool addFunctionBlock(FunctionBlock *fb);

    /// @brief 按名称移除功能块，同时清理相关连接
    /// @return true 成功，false 未找到
    bool removeFunctionBlock(const QString &name);

    /// @brief 按名称查找功能块
    /// @return 找到的 FunctionBlock 指针，未找到返回 nullptr
    FunctionBlock *findFunctionBlock(const QString &name) const;

    // ── 连接管理 ──────────────────────────────────────────────

    /// @brief 添加事件连接，校验端口类型（必须为事件端口）
    /// @param sourceBlock  源功能块名称
    /// @param sourcePort   源事件端口名称
    /// @param targetBlock  目标功能块名称
    /// @param targetPort   目标事件端口名称
    /// @return true 成功，false 校验失败（FB 不存在或端口类型不匹配）
    bool addEventConnection(const QString &sourceBlock,
                            const QString &sourcePort,
                            const QString &targetBlock,
                            const QString &targetPort);

    /// @brief 添加数据连接，校验端口类型（必须为数据端口）
    /// @param sourceBlock  源功能块名称
    /// @param sourcePort   源数据端口名称
    /// @param targetBlock  目标功能块名称
    /// @param targetPort   目标数据端口名称
    /// @return true 成功，false 校验失败（FB 不存在或端口类型不匹配）
    bool addDataConnection(const QString &sourceBlock,
                           const QString &sourcePort,
                           const QString &targetBlock,
                           const QString &targetPort);

    /// @brief 按源端口移除连接
    /// @param sourceBlock  源功能块名称
    /// @param sourcePort   源端口名称
    /// @param isEvent      true 移除事件连接，false 移除数据连接
    /// @return true 成功，false 未找到匹配的连接
    bool removeConnection(const QString &sourceBlock,
                          const QString &sourcePort,
                          bool isEvent);

    /// @brief 获取所有连接信息
    QList<ConnectionInfo> getAllConnections() const;

private:
    FBNetwork *network_;

    /// 在功能块的 eventInputs/eventOutputs 中查找端口
    static bool hasEventPort(const FunctionBlock *fb,
                             const QString &portName);

    /// 在功能块的 dataInputs/dataOutputs 中查找端口
    static bool hasDataPort(const FunctionBlock *fb,
                            const QString &portName);
};

#endif // HUAYAN_IEC61499_FBNETWORKOPS_H
