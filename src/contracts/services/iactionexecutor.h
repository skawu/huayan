#ifndef HUAYAN_CORE_SERVICES_CONTRACTS_IACTIONEXECUTOR_H
#define HUAYAN_CORE_SERVICES_CONTRACTS_IACTIONEXECUTOR_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QVariant>
#include <QJsonObject>
#include <QList>

class ITagService;

/// @brief Action 执行器接口
///
/// 负责管理 Designer 配置的动作关系，在 Runtime 中将用户交互信号映射到具体操作。
///
/// 数据流：
///   Widget signal → IActionExecutor → ITagService / QObject::setProperty() / PageLoader
///
/// V1.1 支持三种 Action 类型：
/// - writeTag：    向指定 tag 写入值
/// - setProperty： 修改指定控件的属性值
/// - switchPage：  切换到指定页面
///
/// V1.1 不纳入：
/// - 条件执行（condition）→ V1.2+
/// - 延迟执行（delay）→ V1.2+
/// - 循环/定时触发 → V1.2+
/// - 脚本动作 → V2.0+
///
/// 注意：ActionModel 为 V1.1 新增的结构化模型类型，在实现层定义。
///       接口层使用 QVariantMap 传递 ActionModel 数据，避免对 incomplete type 的依赖。
///
class HUAYANSHARED_EXPORT IActionExecutor : public QObject
{
    Q_OBJECT

public:
    explicit IActionExecutor(QObject *parent = nullptr) : QObject(parent) {}
    ~IActionExecutor() override = default;

    /// @brief 注册动作（连接控件信号到执行器）
    /// @param actions  动作模型数据列表（每个元素为 QVariantMap 格式的 ActionModel）
    /// @param source   触发信号的控件指针
    Q_INVOKABLE virtual void registerActions(const QVariantList &actions, QObject *source) = 0;

    /// @brief 注销某个控件上的所有动作
    /// @param source 触发信号的控件指针
    Q_INVOKABLE virtual void unregisterActions(QObject *source) = 0;

    /// @brief 注销指定动作
    /// @param actionId 动作唯一标识
    Q_INVOKABLE virtual void unregisterAction(const QString &actionId) = 0;

    /// @brief 手动执行指定动作
    /// @param actionId 动作唯一标识
    /// @param signalValue 信号传递的值（可选）
    Q_INVOKABLE virtual void executeAction(const QString &actionId, const QVariant &signalValue = QVariant()) = 0;

    /// @brief 暂停所有动作执行
    Q_INVOKABLE virtual void suspendAll() = 0;

    /// @brief 恢复所有动作执行
    Q_INVOKABLE virtual void resumeAll() = 0;

signals:
    /// @brief 动作开始执行
    void actionExecuting(const QString &actionId, const QString &type);

    /// @brief 动作执行成功
    void actionExecuted(const QString &actionId, const QString &type);

    /// @brief 动作执行失败
    void actionFailed(const QString &actionId, const QString &error);
};

#endif // HUAYAN_CORE_SERVICES_CONTRACTS_IACTIONEXECUTOR_H
