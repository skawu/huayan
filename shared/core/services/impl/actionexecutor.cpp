#include "actionexecutor.h"
#include "../runtimedatabridge.h"
#include <QDebug>
#include <QGuiApplication>
#include <QWindow>
#include <QQuickWindow>
#include <QQuickItem>

ActionExecutor::ActionExecutor(QObject *parent)
    : IActionExecutor(parent)
{
}

ActionExecutor::~ActionExecutor() = default;

void ActionExecutor::setDataBridge(RuntimeDataBridge *dataBridge)
{
    m_dataBridge = dataBridge;
    qDebug().noquote()
        << "[ActionExecutor] RuntimeDataBridge set:" << (m_dataBridge ? "connected" : "null");
}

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

    // ── 根据类型执行 ─────────────────────────────────────
    if (type == "writeTag") {
        doWriteTag(actionId, params, signalValue);
    } else if (type == "setProperty") {
        doSetProperty(actionId, params, signalValue);
    } else if (type == "switchPage") {
        doSwitchPage(actionId, params, signalValue);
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

QObject *ActionExecutor::findTargetByName(const QString &targetName) const
{
    if (targetName.isEmpty()) {
        return nullptr;
    }

    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        QQuickWindow *quickWin = qobject_cast<QQuickWindow *>(window);
        if (quickWin) {
            // 在 QQuickWindow 中查找指定 objectName 的子对象
            QObject *target = quickWin->findChild<QObject *>(targetName);
            if (target) {
                return target;
            }
        }
    }
    return nullptr;
}

// ── 执行：writeTag ──────────────────────────────────────────
void ActionExecutor::doWriteTag(const QString &actionId,
                                 const QVariantMap &params,
                                 const QVariant &signalValue)
{
    const QString tagName = params.value("tagName").toString();
    const QVariant value  = signalValue.isValid() ? signalValue : params.value("value");

    if (tagName.isEmpty()) {
        qWarning().noquote()
            << "[ActionExecutor] doWriteTag: tagName is empty, actionId =" << actionId;
        emit actionFailed(actionId, "writeTag: tagName is empty");
        return;
    }

    if (m_dataBridge) {
        bool ok = m_dataBridge->updateTagValue(tagName, value);
        qDebug().noquote()
            << "[ActionExecutor] doWriteTag:"
            << "tag =" << tagName
            << "value =" << value
            << "result =" << (ok ? "success" : "failed");
        if (!ok) {
            emit actionFailed(actionId, "writeTag: failed to update tag: " + tagName);
        }
    } else {
        qWarning().noquote()
            << "[ActionExecutor] doWriteTag: no RuntimeDataBridge,"
            << "tag =" << tagName
            << "value =" << value
            << "(simulated)";
    }
}

// ── 执行：setProperty ───────────────────────────────────────
void ActionExecutor::doSetProperty(const QString &actionId,
                                    const QVariantMap &params,
                                    const QVariant &signalValue)
{
    const QString targetName = params.value("target").toString();
    const QString property   = params.value("property").toString();
    const QVariant value     = signalValue.isValid() ? signalValue : params.value("value");

    if (property.isEmpty()) {
        qWarning().noquote()
            << "[ActionExecutor] doSetProperty: property is empty, actionId =" << actionId;
        emit actionFailed(actionId, "setProperty: property is empty");
        return;
    }

    QObject *targetObj = nullptr;

    // 优先通过 targetName 查找
    if (!targetName.isEmpty()) {
        targetObj = findTargetByName(targetName);
    }

    // 未找到 target 时，使用 source 控件
    if (!targetObj) {
        auto it = m_actions.find(actionId);
        if (it != m_actions.end()) {
            targetObj = it.value().source;
        }
    }

    if (targetObj) {
        targetObj->setProperty(property.toUtf8().constData(), value);
        qDebug().noquote()
            << "[ActionExecutor] doSetProperty:"
            << "target =" << (targetObj->objectName().isEmpty() ? targetName : targetObj->objectName())
            << "property =" << property
            << "value =" << value;
    } else {
        qWarning().noquote()
            << "[ActionExecutor] doSetProperty: target not found:"
            << "targetName =" << targetName
            << "(simulated)";
    }
}

// ── 执行：switchPage ────────────────────────────────────────
void ActionExecutor::doSwitchPage(const QString &actionId,
                                   const QVariantMap &params,
                                   const QVariant &signalValue)
{
    const QString pageId   = params.value("pageId").toString();
    const QString pageName = params.value("pageName").toString();

    if (pageId.isEmpty() && pageName.isEmpty()) {
        qWarning().noquote()
            << "[ActionExecutor] doSwitchPage: pageId and pageName are empty, actionId =" << actionId;
        emit actionFailed(actionId, "switchPage: pageId is empty");
        return;
    }

    const QString targetPageId = !pageId.isEmpty() ? pageId : pageName;

    // 遍历所有顶层窗口，查找 sceneRoot 并调用 selectPage
    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        QQuickWindow *quickWin = qobject_cast<QQuickWindow *>(window);
        if (!quickWin) {
            continue;
        }

        // 从 contentItem 开始递归查找 sceneRoot
        QQuickItem *contentItem = quickWin->contentItem();
        if (!contentItem) {
            continue;
        }

        QObject *sceneRoot = contentItem->findChild<QObject *>("sceneRoot");
        if (!sceneRoot) {
            // 可能 sceneRoot 就是 contentItem 本身或父级
            if (contentItem->objectName() == "sceneRoot") {
                sceneRoot = contentItem;
            }
        }

        if (sceneRoot) {
            QMetaObject::invokeMethod(sceneRoot, "selectPage",
                                      Qt::DirectConnection,
                                      Q_ARG(QString, targetPageId));
            qDebug().noquote()
                << "[ActionExecutor] doSwitchPage:"
                << "pageId =" << targetPageId;
            return;
        }
    }

    // 查找顶层 root QObject（通过 QObject::parent 遍历）
    for (QWindow *window : windows) {
        QQuickWindow *quickWin = qobject_cast<QQuickWindow *>(window);
        if (!quickWin) {
            continue;
        }

        // 遍历所有 children 查找 sceneRoot
        const auto children = quickWin->findChildren<QObject *>();
        for (QObject *child : children) {
            if (child->objectName() == "sceneRoot") {
                QMetaObject::invokeMethod(child, "selectPage",
                                          Qt::DirectConnection,
                                          Q_ARG(QString, targetPageId));
                qDebug().noquote()
                    << "[ActionExecutor] doSwitchPage (fallback):"
                    << "pageId =" << targetPageId;
                return;
            }
        }
    }

    qWarning().noquote()
        << "[ActionExecutor] doSwitchPage: sceneRoot not found,"
        << "pageId =" << pageId
        << "pageName =" << pageName
        << "(simulated)";
}
