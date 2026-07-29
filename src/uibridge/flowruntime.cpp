#include "flowruntime.h"
#include "core/services/impl/bindingengine.h"
#include "actionexecutor.h"
#include "core/services/runtimedatabridge.h"
#include <QDebug>

FlowRuntime::FlowRuntime(BindingEngine *bindingEngine,
                         ActionExecutor *actionExecutor,
                         RuntimeDataBridge *dataBridge,
                         QObject *parent)
    : QObject(parent)
    , m_bindingEngine(bindingEngine)
    , m_actionExecutor(actionExecutor)
    , m_dataBridge(dataBridge)
{
    qDebug().noquote()
        << "[FlowRuntime] created:"
        << "bindingEngine =" << m_bindingEngine
        << "actionExecutor =" << m_actionExecutor
        << "dataBridge =" << m_dataBridge;
}

FlowRuntime::~FlowRuntime() = default;

bool FlowRuntime::initialize()
{
    if (!m_bindingEngine) {
        qWarning() << "[FlowRuntime] initialize: bindingEngine is null";
        return false;
    }
    if (!m_actionExecutor) {
        qWarning() << "[FlowRuntime] initialize: actionExecutor is null";
        return false;
    }
    if (!m_dataBridge) {
        qWarning() << "[FlowRuntime] initialize: dataBridge is null";
        return false;
    }

    // ── 设置服务间依赖 ─────────────────────────────────────
    m_bindingEngine->setDataBridge(m_dataBridge);
    m_actionExecutor->setDataBridge(m_dataBridge);

    // ── 连接 RuntimeDataBridge → BindingEngine ─────────────
    // 当 tag 值变化时，自动刷新绑定
    connect(m_dataBridge, &RuntimeDataBridge::tagValueChanged,
            this, &FlowRuntime::onTagValueChanged);

    emit flowStatus("FlowRuntime initialized: data flow ready");

    qDebug().noquote()
        << "[FlowRuntime] initialized:"
        << "tagValueChanged → refreshBindings connected";
    return true;
}

void FlowRuntime::onTagValueChanged(const QString &tagName, const QVariant &newValue)
{
    Q_UNUSED(newValue);

    if (!m_bindingEngine) {
        return;
    }

    // 查找绑定到该 tag 的所有 bindingId 并刷新
    const QStringList allBindingIds = m_bindingEngine->bindingIds();
    int refreshedCount = 0;

    for (const QString &bindingId : allBindingIds) {
        const QVariantMap config = m_bindingEngine->bindingConfig(bindingId);
        if (config.isEmpty()) {
            continue;
        }

        // 匹配 tagName（支持 tagName 和 sourceRef 字段）
        const QString boundTagName = config.value("tagName").toString();
        const QString sourceRef = config.value("sourceRef").toString();

        if (boundTagName == tagName || sourceRef == tagName) {
            m_bindingEngine->refreshBinding(bindingId);
            ++refreshedCount;
        }
    }

    if (refreshedCount > 0) {
        qDebug().noquote()
            << "[FlowRuntime] tagValueChanged:"
            << "tag =" << tagName
            << "refreshed" << refreshedCount << "bindings";
    }
}
