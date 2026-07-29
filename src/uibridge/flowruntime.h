#ifndef HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H
#define HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H

#include "huayanuibridge_export.h"

#include <QObject>
#include <QString>
#include <QVariant>

class BindingEngine;
class ActionExecutor;
class RuntimeDataBridge;

/// @brief FlowRuntime 数据流运行时
///
/// V1.1 数据流运行时实现，串联 BindingEngine 和 ActionExecutor。
///
/// 数据流：
///   TagService → RuntimeDataBridge → BindingEngine → UI Property
///   UI Event → ActionExecutor → RuntimeDataBridge → TagService
///
/// V1.1 范围：
/// - 持有 BindingEngine*、ActionExecutor*、RuntimeDataBridge* 指针
/// - 连接 RuntimeDataBridge::tagValueChanged → BindingEngine::refreshBinding
/// - 提供 initialize() 完成初始化设置
///
class HUAYANUIBRIDGE_EXPORT FlowRuntime : public QObject
{
    Q_OBJECT

public:
    explicit FlowRuntime(BindingEngine *bindingEngine,
                         ActionExecutor *actionExecutor,
                         RuntimeDataBridge *dataBridge,
                         QObject *parent = nullptr);
    ~FlowRuntime() override;

    /// @brief 初始化数据流运行时
    /// 设置服务指针并连接信号
    Q_INVOKABLE bool initialize();

    /// @brief 获取 BindingEngine 指针
    BindingEngine *bindingEngine() const { return m_bindingEngine; }

    /// @brief 获取 ActionExecutor 指针
    ActionExecutor *actionExecutor() const { return m_actionExecutor; }

    /// @brief 获取 RuntimeDataBridge 指针
    RuntimeDataBridge *dataBridge() const { return m_dataBridge; }

signals:
    /// @brief 数据流运行时状态更新
    void flowStatus(const QString &message);

private slots:
    /// @brief 处理 RuntimeDataBridge tagValueChanged 信号
    /// 自动刷新匹配的绑定
    void onTagValueChanged(const QString &tagName, const QVariant &newValue);

private:
    BindingEngine      *m_bindingEngine;
    ActionExecutor     *m_actionExecutor;
    RuntimeDataBridge  *m_dataBridge;
};

#endif // HUAYAN_CORE_SERVICES_IMPL_FLOWRUNTIME_H
