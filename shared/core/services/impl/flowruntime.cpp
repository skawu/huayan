#include "flowruntime.h"
#include "bindingengine.h"
#include "actionexecutor.h"
#include <QDebug>

FlowRuntime::FlowRuntime(BindingEngine *bindingEngine,
                         ActionExecutor *actionExecutor,
                         QObject *parent)
    : QObject(parent)
    , m_bindingEngine(bindingEngine)
    , m_actionExecutor(actionExecutor)
{
    // ── 串联 BindingEngine → ActionExecutor ──────────────────
    // 当 BindingEngine 完成绑定刷新后，自动触发 ActionExecutor 执行对应动作
    connect(m_bindingEngine, &BindingEngine::bindingUpdated,
            this, &FlowRuntime::onBindingUpdated);

    qDebug().noquote()
        << "[FlowRuntime] initialized:"
        << "bindingEngine =" << m_bindingEngine
        << "actionExecutor =" << m_actionExecutor;
}

FlowRuntime::~FlowRuntime() = default;

void FlowRuntime::startMockFlow(const QString &bindingId, const QString &actionId)
{
    qDebug().noquote()
        << "\n=== [Flow] Mock Flow Start ==="
        << "\n[Flow] bindingId =" << bindingId
        << "\n[Flow] actionId  =" << actionId
        << "\n[Flow] Step 1: Simulating temperature data change...";

    // ── Step 1: 注册模拟绑定 ─────────────────────────────────
    // 模拟 Designer 配置的绑定：temperature tag → 控件属性
    QVariantMap mockBinding;
    mockBinding["id"]         = bindingId;
    mockBinding["sourcePath"] = "tags.temperature";
    mockBinding["tagName"]    = "temperature";
    mockBinding["property"]   = "text";
    mockBinding["fallback"]   = 25.0;  // 模拟温度值

    // 使用 this 作为模拟目标控件
    m_bindingEngine->registerBinding(mockBinding, this);

    qDebug().noquote()
        << "[Flow] Step 2: Registered binding" << bindingId
        << "(temperature → text property)";

    // ── Step 2: 注册模拟动作 ─────────────────────────────────
    // 模拟 Designer 配置的动作：binding 更新后执行 setProperty
    QVariantMap mockAction;
    mockAction["id"]   = actionId;
    mockAction["type"] = "setProperty";
    QVariantMap params;
    params["target"]   = "mockWidget";
    params["property"] = "color";
    params["value"]    = "#FF0000";  // 模拟红色
    mockAction["params"] = params;

    QVariantList actions;
    actions.append(mockAction);
    m_actionExecutor->registerActions(actions, this);

    qDebug().noquote()
        << "[Flow] Step 3: Registered action" << actionId
        << "(setProperty: mockWidget.color → #FF0000)";

    // ── Step 3: 触发绑定刷新 ─────────────────────────────────
    // 模拟 temperature 数据变化，触发 BindingEngine 刷新
    qDebug().noquote()
        << "[Flow] Step 4: Triggering binding refresh...";

    m_bindingEngine->refreshBinding(bindingId);

    qDebug().noquote()
        << "[Flow] Step 5: Binding refresh triggered,"
        << "waiting for ActionExecutor callback...\n";
}

void FlowRuntime::onBindingUpdated(const QString &bindingId,
                                    const QString &tagName,
                                    const QVariant &value)
{
    qDebug().noquote()
        << "\n--- [Flow] Bridge: Binding → Action ---";

    // ── [Binding] 阶段日志 ───────────────────────────────────
    qDebug().noquote()
        << "[Binding] bindingUpdated:"
        << "id =" << bindingId
        << "tag =" << tagName
        << "value =" << value;

    // ── [Flow] 阶段日志 ──────────────────────────────────────
    qDebug().noquote()
        << "[Flow] Routing binding update to action executor...";

    // ── [Action] 阶段：触发 ActionExecutor ───────────────────
    // 根据 tagName 查找对应的 actionId 并执行
    // V1.1 简化实现：使用 tagName 作为 actionId 的查找依据
    // V1.2+ 将引入完整的 binding → action 映射表
    const QString actionId = QString("action_%1").arg(tagName);

    qDebug().noquote()
        << "[Action] Executing action for tag:" << tagName
        << "actionId:" << actionId;

    m_actionExecutor->executeAction(actionId, value);

    qDebug().noquote()
        << "--- [Flow] Bridge: Binding → Action Complete ---\n";
}
