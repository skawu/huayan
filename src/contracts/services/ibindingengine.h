#ifndef HUAYAN_CORE_SERVICES_CONTRACTS_IBINDINGENGINE_H
#define HUAYAN_CORE_SERVICES_CONTRACTS_IBINDINGENGINE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QVariant>
#include <QJsonObject>
#include <QList>

/// @brief BindingEngine 接口
///
/// 负责管理 Designer 配置的绑定关系，在 Runtime 中将 tag 值变化实时同步到控件属性。
///
/// 数据流：
///   ITagService::tagValueChanged → IBindingEngine → QObject::setProperty()
///
/// V1.1 范围：
/// - 单向绑定：tag → widget property
/// - 支持 BindingModel 结构化模型和旧 bindings 弱结构
/// - 支持 valueType 显式声明、fallback 默认值、sourcePath 路径读取
///
/// V1.1 不纳入：
/// - 表达式支持（transformExpression）→ V1.2+
/// - 多源绑定 → V1.2+
/// - 回写 tag → 属于 Action 范畴
///
/// 注意：BindingModel 为 V1.1 新增的结构化模型类型，在实现层定义。
///       接口层使用 QVariantMap 传递 BindingModel 数据，避免对 incomplete type 的依赖。
///
class HUAYANSHARED_EXPORT IBindingEngine : public QObject
{
    Q_OBJECT

public:
    explicit IBindingEngine(QObject *parent = nullptr) : QObject(parent) {}
    ~IBindingEngine() override = default;

    /// @brief 注册单个绑定
    /// @param binding  绑定模型数据（QVariantMap 格式的 BindingModel）
    /// @param target   目标控件指针
    /// @return true 注册成功
    Q_INVOKABLE virtual bool registerBinding(const QVariantMap &binding, QObject *target) = 0;

    /// @brief 批量注册绑定
    /// @param bindings 绑定模型数据列表（每个元素为 QVariantMap 格式的 BindingModel）
    /// @param target   目标控件指针
    Q_INVOKABLE virtual void registerBindings(const QVariantList &bindings, QObject *target) = 0;

    /// @brief 注销指定绑定
    /// @param bindingId 绑定唯一标识
    Q_INVOKABLE virtual void unregisterBinding(const QString &bindingId) = 0;

    /// @brief 注销某个控件上的所有绑定
    /// @param target 目标控件指针
    Q_INVOKABLE virtual void unregisterBindingsForObject(QObject *target) = 0;

    /// @brief 手动触发指定绑定的刷新
    /// @param bindingId 绑定唯一标识
    Q_INVOKABLE virtual void refreshBinding(const QString &bindingId) = 0;

    /// @brief 手动触发某个控件上所有绑定的刷新
    /// @param target 目标控件指针
    Q_INVOKABLE virtual void refreshBindingsForObject(QObject *target) = 0;

    /// @brief 暂停所有绑定更新（批量操作时使用）
    Q_INVOKABLE virtual void suspendAll() = 0;

    /// @brief 恢复所有绑定更新
    Q_INVOKABLE virtual void resumeAll() = 0;

signals:
    /// @brief 绑定值已更新
    void bindingUpdated(const QString &bindingId, const QString &tagName, const QVariant &value);

    /// @brief 绑定更新失败（如 tag 不存在）
    void bindingFailed(const QString &bindingId, const QString &error);
};

#endif // HUAYAN_CORE_SERVICES_CONTRACTS_IBINDINGENGINE_H
