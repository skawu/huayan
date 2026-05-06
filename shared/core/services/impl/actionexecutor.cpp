#include "actionexecutor.h"
#include <QDebug>

ActionExecutor::ActionExecutor(QObject *parent)
    : IActionExecutor(parent)
{
}

ActionExecutor::~ActionExecutor() = default;

void ActionExecutor::registerActions(const QVariantList &actions, QObject *source)
{
    if (!source) {
        qWarning() << "ActionExecutor::registerActions: source is null";
        return;
    }

    int successCount = 0;
    for (const QVariant &v : actions) {
        const QVariantMap action = v.toMap();
        const QString actionId = action.value("id").toString();

        if (actionId.isEmpty()) {
            qWarning() << "ActionExecutor::registerActions: action id is empty, skipping";
            continue;
        }

        if (m_actions.contains(actionId)) {
            qWarning() << "ActionExecutor::registerActions: duplicate action id:" << actionId;
            continue;
        }

        m_actions.insert(actionId, {action, source});
        m_sourceIndex[source].insert(actionId);
        ++successCount;

        qDebug() << "ActionExecutor: registered action" << actionId
                 << "type =" << action.value("type").toString()
                 << "for source" << source;
    }

    qDebug() << "ActionExecutor: registered" << successCount
             << "of" << actions.size() << "actions for source" << source;
}

void ActionExecutor::unregisterActions(QObject *source)
{
    if (!source) {
        qWarning() << "ActionExecutor::unregisterActions: source is null";
        return;
    }

    auto it = m_sourceIndex.find(source);
    if (it == m_sourceIndex.end()) {
        return;
    }

    const QSet<QString> actionIds = it.value();
    for (const QString &id : actionIds) {
        m_actions.remove(id);
    }
    m_sourceIndex.erase(it);

    qDebug() << "ActionExecutor: unregistered" << actionIds.size()
             << "actions for source" << source;
}

void ActionExecutor::unregisterAction(const QString &actionId)
{
    auto it = m_actions.find(actionId);
    if (it == m_actions.end()) {
        qWarning() << "ActionExecutor::unregisterAction: action not found:" << actionId;
        return;
    }

    QObject *source = it.value().source;
    if (source) {
        m_sourceIndex[source].remove(actionId);
        if (m_sourceIndex[source].isEmpty()) {
            m_sourceIndex.remove(source);
        }
    }

    m_actions.erase(it);
    qDebug() << "ActionExecutor: unregistered action" << actionId;
}

void ActionExecutor::executeAction(const QString &actionId, const QVariant &signalValue)
{
    if (m_suspended) {
        qDebug() << "ActionExecutor::executeAction: suspended, skipping" << actionId;
        return;
    }

    auto it = m_actions.find(actionId);
    if (it == m_actions.end()) {
        qWarning() << "ActionExecutor::executeAction: action not found:" << actionId;
        emit actionFailed(actionId, "action not found");
        return;
    }

    const ActionEntry &entry = it.value();
    const QVariantMap &action = entry.action;
    const QString type = action.value("type").toString();
    const QVariantMap params = action.value("params").toMap();

    qDebug().noquote()
        << "[ActionExecutor] executeAction:"
        << "id =" << actionId
        << "type =" << type
        << "source =" << entry.source;

    emit actionExecuting(actionId, type);

    // ── 根据类型模拟执行 ─────────────────────────────────
    if (type == "writeTag") {
        simulateWriteTag(actionId, params, signalValue);
    } else if (type == "setProperty") {
        simulateSetProperty(actionId, params, signalValue);
    } else if (type == "switchPage") {
        simulateSwitchPage(actionId, params, signalValue);
    } else {
        qWarning().noquote()
            << "[ActionExecutor]  >> unknown action type:" << type;
        emit actionFailed(actionId, "unknown action type: " + type);
        return;
    }

    emit actionExecuted(actionId, type);
}

void ActionExecutor::suspendAll()
{
    m_suspended = true;
    qDebug() << "ActionExecutor: suspended";
}

void ActionExecutor::resumeAll()
{
    m_suspended = false;
    qDebug() << "ActionExecutor: resumed";
}

// ── 模拟执行：writeTag ──────────────────────────────────────
void ActionExecutor::simulateWriteTag(const QString &actionId,
                                       const QVariantMap &params,
                                       const QVariant &signalValue)
{
    const QString tagName = params.value("tagName").toString();
    const QVariant value  = signalValue.isValid() ? signalValue : params.value("value");

    qDebug().noquote()
        << "[ActionExecutor]  >> writeTag:"
        << "tag =" << tagName
        << "value =" << value
        << "(simulated, real write in V1.2+)";
}

// ── 模拟执行：setProperty ───────────────────────────────────
void ActionExecutor::simulateSetProperty(const QString &actionId,
                                          const QVariantMap &params,
                                          const QVariant &signalValue)
{
    const QString targetName = params.value("target").toString();
    const QString property   = params.value("property").toString();
    const QVariant value     = signalValue.isValid() ? signalValue : params.value("value");

    qDebug().noquote()
        << "[ActionExecutor]  >> setProperty:"
        << "target =" << targetName
        << "property =" << property
        << "value =" << value
        << "(simulated, real setProperty in V1.2+)";
}

// ── 模拟执行：switchPage ────────────────────────────────────
void ActionExecutor::simulateSwitchPage(const QString &actionId,
                                         const QVariantMap &params,
                                         const QVariant &signalValue)
{
    const QString pageId   = params.value("pageId").toString();
    const QString pageName = params.value("pageName").toString();

    qDebug().noquote()
        << "[ActionExecutor]  >> switchPage:"
        << "pageId =" << pageId
        << "pageName =" << pageName
        << "(simulated, real switch in V1.2+)";
}
