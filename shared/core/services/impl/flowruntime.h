#ifndef HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H
#define HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H

#include <QObject>
#include <QString>
#include <QVariant>

class BindingEngine;
class ActionExecutor;

/// @brief FlowRuntime 流式运行链
///
/// V1.1 最小"流式运行链"实现，串联 BindingEngine 和 ActionExecutor。
///
/// 数据流：
///   BindingEngine::bindingUpdated → FlowRuntime → ActionExecutor::executeAction
///
/// Mock Flow：
///   temperature → binding update → setProperty
///
/// V1.1 范围：
/// - 持有 BindingEngine* 和 ActionExecutor* 指针
/// - 连接 bindingUpdated → executeAction
/// - 提供 startMockFlow() 方法启动模拟链路
/// - 使用 [Binding] [Flow] [Action] 标签输出完整链路日志
///
/// V1.1 不纳入：
/// - 对接 UI → V1.2+
/// - 对接真实协议 → V1.2+
/// - 条件/延迟执行 → V1.2+
///
class FlowRuntime : public QObject
{
    Q_OBJECT

public:
    explicit FlowRuntime(BindingEngine *bindingEngine,
                         ActionExecutor *actionExecutor,
                         QObject *parent = nullptr);
    ~FlowRuntime() override;

    /// @brief 启动 Mock Flow：模拟 temperature 数据变化 → binding update → setProperty
    /// @param bindingId  绑定标识
    /// @param actionId   动作标识
    void startMockFlow(const QString &bindingId, const QString &actionId);

private slots:
    /// @brief 处理 BindingEngine::bindingUpdated 信号，触发 ActionExecutor::executeAction
    void onBindingUpdated(const QString &bindingId,
                          const QString &tagName,
                          const QVariant &value);

private:
    BindingEngine   *m_bindingEngine;   ///< 绑定引擎（非拥有）
    ActionExecutor  *m_actionExecutor;  ///< 动作执行器（非拥有）
};

#endif // HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H
