#ifndef HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H
#define HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H

#include "huayanuibridge_export.h"

#include "contracts/services/iactionexecutor.h"
#include <QMap>
#include <QSet>

class RuntimeDataBridge;

/// @brief ActionExecutor 数据流执行实现
///
/// V1.1 数据流执行实现，对接 RuntimeDataBridge 执行真实操作。
///
/// 实现状态：
/// - registerActions：存储 QVariantList（含 type / target / params）
/// - unregisterAction / unregisterActions：移除存储
/// - executeAction：真实执行，支持三种类型：
///   - writeTag：   通过 RuntimeDataBridge 写入 tag
///   - setProperty：通过 QObject::setProperty 修改控件属性
///   - switchPage： 通过页面选择函数切换页面
/// - setDataBridge：设置 RuntimeDataBridge 实例
/// - suspendAll / resumeAll：暂停/恢复控制
///
/// V1.1 不纳入：
/// - 条件执行（condition）→ V1.2+
/// - 延迟执行（delay）→ V1.2+
///
class HUAYANUIBRIDGE_EXPORT ActionExecutor : public IActionExecutor
{
    Q_OBJECT

public:
    explicit ActionExecutor(QObject *parent = nullptr);
    ~ActionExecutor() override;

    /// @brief 设置 RuntimeDataBridge 实例
    /// @param dataBridge 数据桥接实例指针（非拥有）
    Q_INVOKABLE void setDataBridge(RuntimeDataBridge *dataBridge);

    // ── IActionExecutor 接口实现 ─────────────────────────────

    void registerActions(const QVariantList &actions, QObject *source) override;
    void unregisterActions(QObject *source) override;
    void unregisterAction(const QString &actionId) override;
    void executeAction(const QString &actionId, const QVariant &signalValue = QVariant()) override;
    void suspendAll() override;
    void resumeAll() override;

private:
    /// @brief 动作条目
    struct ActionEntry {
        QVariantMap action;  ///< 动作模型数据
        QObject    *source;  ///< 触发信号的控件指针
    };

    /// @brief 执行指定类型的动作
    bool doWriteTag(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);
    bool doSetProperty(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);
    bool doSwitchPage(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);
    bool doToggleVisible(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);

    /// @brief 通过 objectName 查找目标控件
    QObject *findTargetByName(const QString &targetName) const;

    RuntimeDataBridge *m_dataBridge = nullptr; ///< 数据桥接（非拥有）
    QMap<QString, ActionEntry> m_actions;        ///< actionId → ActionEntry
    QMap<QObject *, QSet<QString>> m_sourceIndex; ///< source → actionId 集合
    bool m_suspended = false;                     ///< 是否暂停
};

#endif // HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H
