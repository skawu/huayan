#ifndef HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H
#define HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H

#include "../iactionexecutor.h"
#include <QMap>
#include <QSet>

/// @brief ActionExecutor 最小骨架实现
///
/// V1.1 骨架实现，支持 register → execute 的完整执行流程。
///
/// 实现状态：
/// - registerActions：存储 QVariantList（含 type / target / params）
/// - unregisterAction / unregisterActions：移除存储
/// - executeAction：模拟执行（qDebug 打印），支持三种类型：
///   - writeTag：   打印 tag 写入操作
///   - setProperty：模拟 setProperty 写入
///   - switchPage： 打印页面切换操作
/// - suspendAll / resumeAll：暂停/恢复控制
///
/// V1.1 不纳入：
/// - 对接 ITagService 数据流 → V1.2+
/// - 对接 ProtocolAdapter → V1.2+
/// - 条件执行（condition）→ V1.2+
/// - 延迟执行（delay）→ V1.2+
///
class ActionExecutor : public IActionExecutor
{
    Q_OBJECT

public:
    explicit ActionExecutor(QObject *parent = nullptr);
    ~ActionExecutor() override;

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

    /// @brief 模拟执行指定类型的动作
    void simulateWriteTag(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);
    void simulateSetProperty(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);
    void simulateSwitchPage(const QString &actionId, const QVariantMap &params, const QVariant &signalValue);

    QMap<QString, ActionEntry> m_actions;        ///< actionId → ActionEntry
    QMap<QObject *, QSet<QString>> m_sourceIndex; ///< source → actionId 集合
    bool m_suspended = false;                     ///< 是否暂停
};

#endif // HUAYAN_CORE_SERVICES_IMPL_ACTIONEXECUTOR_H
