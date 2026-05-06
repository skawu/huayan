#ifndef HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H
#define HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H

#include "../ibindingengine.h"
#include <QMap>
#include <QSet>

/// @brief BindingEngine 最小闭环实现
///
/// V1.1 最小闭环实现，支持 register → refresh 的完整执行流程。
///
/// 实现状态：
/// - registerBinding / registerBindings：存储 QVariantMap（含 sourcePath / property）
/// - unregisterBinding / unregisterBindingsForObject：移除存储
/// - refreshBinding / refreshBindingsForObject：模拟执行（打印 sourcePath，模拟 setProperty）
/// - suspendAll / resumeAll：暂停/恢复控制
///
/// V1.1 不纳入：
/// - 对接 ITagService 数据流 → V1.2+
/// - 对接 RuntimeDataBridge → V1.2+
/// - 表达式/转换支持 → V1.2+
///
class BindingEngine : public IBindingEngine
{
    Q_OBJECT

public:
    explicit BindingEngine(QObject *parent = nullptr);
    ~BindingEngine() override;

    // ── IBindingEngine 接口实现 ───────────────────────────────

    bool registerBinding(const QVariantMap &binding, QObject *target) override;
    void registerBindings(const QVariantList &bindings, QObject *target) override;
    void unregisterBinding(const QString &bindingId) override;
    void unregisterBindingsForObject(QObject *target) override;
    void refreshBinding(const QString &bindingId) override;
    void refreshBindingsForObject(QObject *target) override;
    void suspendAll() override;
    void resumeAll() override;

private:
    /// @brief 绑定条目
    struct BindingEntry {
        QVariantMap binding;   ///< 绑定模型数据
        QObject    *target;    ///< 目标控件指针
    };

    QMap<QString, BindingEntry> m_bindings;       ///< bindingId → BindingEntry
    QMap<QObject *, QSet<QString>> m_targetIndex; ///< target → bindingId 集合
    bool m_suspended = false;                     ///< 是否暂停
};

#endif // HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H
