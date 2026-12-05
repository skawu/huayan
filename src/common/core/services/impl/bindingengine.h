#ifndef HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H
#define HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H

#include "huayanshared_export.h"

#include "contracts/services/ibindingengine.h"
#include <QMap>
#include <QPointer>
#include <QSet>

class RuntimeDataBridge;

/// @brief BindingEngine 数据流闭环实现
///
/// V1.1 数据流闭环实现，对接 RuntimeDataBridge 读取真实 tag 数据。
///
/// 数据流：
///   RuntimeDataBridge → refreshBinding() → emit bindingUpdated() → QML UI property
///
/// 实现状态：
/// - registerBinding / registerBindings：存储 QVariantMap（含 sourcePath / property / tagName）
/// - unregisterBinding / unregisterBindingsForObject：移除存储
/// - refreshBinding / refreshBindingsForObject：从 RuntimeDataBridge 读取真实数据
/// - setDataBridge：设置 RuntimeDataBridge 实例
/// - suspendAll / resumeAll：暂停/恢复控制
///
/// V1.1 不纳入：
/// - 表达式/转换支持（transformExpression）→ V1.2+
/// - 多源绑定 → V1.2+
///
class HUAYANSHARED_EXPORT BindingEngine : public IBindingEngine
{
    Q_OBJECT

public:
    explicit BindingEngine(QObject *parent = nullptr);
    ~BindingEngine() override;

    /// @brief 设置 RuntimeDataBridge 实例
    /// @param dataBridge 数据桥接实例指针（非拥有）
    Q_INVOKABLE void setDataBridge(RuntimeDataBridge *dataBridge);

    /// @brief 获取所有注册绑定的 ID 列表
    Q_INVOKABLE QStringList bindingIds() const;

    /// @brief 获取指定绑定的配置信息
    Q_INVOKABLE QVariantMap bindingConfig(const QString &bindingId) const;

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
    /// @brief 从绑定配置中提取 tagName
    QString resolveTagName(const QVariantMap &binding) const;

    /// @brief 从绑定配置中提取 sourcePath
    QString resolveSourcePath(const QVariantMap &binding) const;

    /// @brief 绑定条目
    struct BindingEntry {
        QVariantMap binding;        ///< 绑定模型数据
        QPointer<QObject> target;   ///< 目标控件指针；QML 场景重建后旧控件会被销毁，
                                    ///< 用 QPointer 自动置空，避免 tag 更新刷新绑定时
                                    ///< 对悬空指针 setProperty 触发 0xC0000005
    };

    RuntimeDataBridge *m_dataBridge = nullptr; ///< 数据桥接（非拥有）
    QMap<QString, BindingEntry> m_bindings;       ///< bindingId → BindingEntry
    QMap<QObject *, QSet<QString>> m_targetIndex; ///< target → bindingId 集合
    bool m_suspended = false;                     ///< 是否暂停
};

#endif // HUAYAN_CORE_SERVICES_IMPL_BINDINGENGINE_H
