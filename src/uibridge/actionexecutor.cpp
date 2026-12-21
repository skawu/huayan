#include "actionexecutor.h"

#include "core/services/runtimedatabridge.h"

#include <QDebug>
#include <QGuiApplication>
#include <QMetaObject>
#include <QQuickItem>
#include <QQuickWindow>
#include <QUuid>
#include <QWindow>

namespace {

QString firstString(const QVariantMap &map, std::initializer_list<const char *> keys)
{
    for (const char *key : keys) {
        const QString value = map.value(QString::fromLatin1(key)).toString();
        if (!value.isEmpty()) {
            return value;
        }
    }
    return QString();
}

QVariantMap normalizedParams(const QVariantMap &action)
{
    QVariantMap params = action.value(QStringLiteral("params")).toMap();
    if (params.isEmpty()) {
        params = action.value(QStringLiteral("parameters")).toMap();
    }

    static const QSet<QString> reservedKeys = {
        QStringLiteral("id"),
        QStringLiteral("actionId"),
        QStringLiteral("__modelId"),
        QStringLiteral("type"),
        QStringLiteral("title"),
        QStringLiteral("trigger"),
        QStringLiteral("enabled"),
        QStringLiteral("params"),
        QStringLiteral("parameters")
    };

    for (auto it = action.cbegin(); it != action.cend(); ++it) {
        if (!reservedKeys.contains(it.key()) && !params.contains(it.key())) {
            params.insert(it.key(), it.value());
        }
    }

    return params;
}

QVariant selectedActionValue(const QVariantMap &params, const QVariant &signalValue)
{
    const bool useSignalValue = params.value(QStringLiteral("useSignalValue"), false).toBool();
    if (useSignalValue && signalValue.isValid()) {
        return signalValue;
    }
    if (params.contains(QStringLiteral("value"))) {
        return params.value(QStringLiteral("value"));
    }
    return signalValue;
}

QObject *findChildByObjectName(QObject *root, const QString &objectName)
{
    if (!root || objectName.isEmpty()) {
        return nullptr;
    }
    if (root->objectName() == objectName) {
        return root;
    }
    return root->findChild<QObject *>(objectName);
}

bool isUnsafeActionInputState(const QString &state)
{
    const QString normalized = state.trimmed().toLower();
    return normalized == QStringLiteral("stale")
        || normalized == QStringLiteral("bad")
        || normalized == QStringLiteral("offline")
        || normalized == QStringLiteral("disconnected");
}

QObject *findSceneRootNear(QObject *source)
{
    for (QObject *current = source; current; current = current->parent()) {
        if (current->objectName() == QStringLiteral("sceneRoot")) {
            return current;
        }
        if (QObject *sceneRoot = current->findChild<QObject *>(QStringLiteral("sceneRoot"))) {
            return sceneRoot;
        }
    }
    return nullptr;
}

} // namespace

ActionExecutor::ActionExecutor(QObject *parent)
    : IActionExecutor(parent)
{
}

ActionExecutor::~ActionExecutor() = default;

void ActionExecutor::setDataBridge(RuntimeDataBridge *dataBridge)
{
    m_dataBridge = dataBridge;
    qInfo().noquote()
        << "[EventFlow] dataBridge"
        << (m_dataBridge ? "connected" : "null");
}

void ActionExecutor::registerActions(const QVariantList &actions, QObject *source)
{
    if (!source) {
        qWarning().noquote() << "[EventFlow] registerActions failed: source is null";
        return;
    }

    int successCount = 0;
    for (const QVariant &value : actions) {
        const QVariantMap rawAction = value.toMap();
        QString actionId = firstString(rawAction, {"id", "actionId", "__modelId"});
        if (actionId.isEmpty()) {
            actionId = QStringLiteral("runtime-action-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        }

        const QString type = firstString(rawAction, {"type", "actionType"});
        if (type.isEmpty()) {
            qWarning().noquote()
                << "[EventFlow] registerActions skipped: action type is empty"
                << "id =" << actionId;
            continue;
        }

        if (m_actions.contains(actionId)) {
            qWarning().noquote()
                << "[EventFlow] registerActions skipped: duplicate action"
                << "id =" << actionId;
            continue;
        }

        QVariantMap normalizedAction;
        normalizedAction.insert(QStringLiteral("id"), actionId);
        normalizedAction.insert(QStringLiteral("type"), type);
        normalizedAction.insert(QStringLiteral("params"), normalizedParams(rawAction));

        m_actions.insert(actionId, {normalizedAction, source});
        m_sourceIndex[source].insert(actionId);
        ++successCount;

        qInfo().noquote()
            << "[EventFlow] actionRegistered"
            << "id =" << actionId
            << "type =" << type
            << "source =" << source;
    }

    if (successCount > 0) {
        connect(source, &QObject::destroyed, this, &ActionExecutor::unregisterActions, Qt::UniqueConnection);
    }

    qInfo().noquote()
        << "[EventFlow] registerActions"
        << "registered =" << successCount
        << "requested =" << actions.size();
}

void ActionExecutor::unregisterActions(QObject *source)
{
    if (!source) {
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

    qInfo().noquote()
        << "[EventFlow] unregisterActions"
        << "count =" << actionIds.size()
        << "source =" << source;
}

void ActionExecutor::unregisterAction(const QString &actionId)
{
    auto it = m_actions.find(actionId);
    if (it == m_actions.end()) {
        qWarning().noquote()
            << "[EventFlow] unregisterAction skipped: action not found"
            << "id =" << actionId;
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
    qInfo().noquote() << "[EventFlow] actionUnregistered id =" << actionId;
}

void ActionExecutor::executeAction(const QString &actionId, const QVariant &signalValue)
{
    if (m_suspended) {
        qWarning().noquote()
            << "[EventFlow] actionSkipped"
            << "id =" << actionId
            << "reason = suspended";
        emit actionFailed(actionId, QStringLiteral("executor suspended"));
        return;
    }

    auto it = m_actions.find(actionId);
    if (it == m_actions.end()) {
        qWarning().noquote()
            << "[EventFlow] actionFailed"
            << "id =" << actionId
            << "reason = action not found";
        emit actionFailed(actionId, QStringLiteral("action not found"));
        return;
    }

    const ActionEntry &entry = it.value();
    const QVariantMap &action = entry.action;
    const QString type = action.value(QStringLiteral("type")).toString();
    const QVariantMap params = action.value(QStringLiteral("params")).toMap();

    qInfo().noquote()
        << "[EventFlow] actionExecuting"
        << "id =" << actionId
        << "type =" << type
        << "signalValue =" << signalValue;
    emit actionExecuting(actionId, type);

    bool ok = false;
    if (type == QStringLiteral("writeTag") || type == QStringLiteral("setValue")) {
        ok = doWriteTag(actionId, params, signalValue);
    } else if (type == QStringLiteral("setProperty")) {
        ok = doSetProperty(actionId, params, signalValue);
    } else if (type == QStringLiteral("switchPage") || type == QStringLiteral("navigate")) {
        ok = doSwitchPage(actionId, params, signalValue);
    } else if (type == QStringLiteral("toggleVisible")) {
        ok = doToggleVisible(actionId, params, signalValue);
    } else {
        const QString error = QStringLiteral("unknown action type: %1").arg(type);
        qWarning().noquote()
            << "[EventFlow] actionFailed"
            << "id =" << actionId
            << "reason =" << error;
        emit actionFailed(actionId, error);
        return;
    }

    if (!ok) {
        return;
    }

    qInfo().noquote()
        << "[EventFlow] actionExecuted"
        << "id =" << actionId
        << "type =" << type;
    emit actionExecuted(actionId, type);
}

void ActionExecutor::suspendAll()
{
    m_suspended = true;
    qInfo().noquote() << "[EventFlow] suspended";
}

void ActionExecutor::resumeAll()
{
    m_suspended = false;
    qInfo().noquote() << "[EventFlow] resumed";
}

QObject *ActionExecutor::findTargetByName(const QString &targetName) const
{
    if (targetName.isEmpty()) {
        return nullptr;
    }

    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        QQuickWindow *quickWindow = qobject_cast<QQuickWindow *>(window);
        if (!quickWindow) {
            continue;
        }
        if (QObject *target = quickWindow->findChild<QObject *>(targetName)) {
            return target;
        }
    }
    return nullptr;
}

bool ActionExecutor::doWriteTag(const QString &actionId,
                                const QVariantMap &params,
                                const QVariant &signalValue)
{
    const QString tagName = firstString(params, {"tagName", "tag", "sourceRef"});
    const QVariant value = selectedActionValue(params, signalValue);

    if (tagName.isEmpty()) {
        emit actionFailed(actionId, QStringLiteral("writeTag: tagName is empty"));
        return false;
    }

    if (!m_dataBridge) {
        emit actionFailed(actionId, QStringLiteral("writeTag: RuntimeDataBridge is null"));
        return false;
    }

    const QString inputTagName = firstString(params, {"inputTag", "sourceTag", "guardTag"});
    if (!inputTagName.isEmpty()) {
        const QVariantMap inputInfo = m_dataBridge->getTagInfo(inputTagName);
        if (inputInfo.isEmpty()) {
            emit actionFailed(actionId, QStringLiteral("writeTag: input tag not found: %1").arg(inputTagName));
            return false;
        }

        const QString qualityState = inputInfo.value(QStringLiteral("qualityState"),
                                                     inputInfo.value(QStringLiteral("qualityString"),
                                                                     inputInfo.value(QStringLiteral("quality")))).toString();
        const QString sampleQuality = inputInfo.value(QStringLiteral("sampleQuality")).toString().trimmed().toLower();
        const QString freshness = inputInfo.value(QStringLiteral("freshness")).toString().trimmed().toLower();
        const QString connectivity = inputInfo.value(QStringLiteral("connectivity")).toString().trimmed().toLower();
        if (isUnsafeActionInputState(qualityState)
            || sampleQuality != QStringLiteral("good")
            || freshness != QStringLiteral("fresh")
            || connectivity != QStringLiteral("connected")) {
            emit actionFailed(actionId,
                              QStringLiteral("writeTag: input tag '%1' is not confirmed live (quality=%2, freshness=%3, connectivity=%4)")
                                  .arg(inputTagName, sampleQuality, freshness, connectivity));
            return false;
        }
    }

    const bool ok = m_dataBridge->updateTagValue(tagName, value);
    qInfo().noquote()
        << "[EventFlow] writeTag"
        << "actionId =" << actionId
        << "tag =" << tagName
        << "value =" << value
        << "result =" << (ok ? "success" : "failed");
    if (!ok) {
        emit actionFailed(actionId, QStringLiteral("writeTag: failed to update tag: %1").arg(tagName));
    }
    return ok;
}

bool ActionExecutor::doSetProperty(const QString &actionId,
                                   const QVariantMap &params,
                                   const QVariant &signalValue)
{
    const QString targetName = firstString(params, {"target", "targetId", "objectName"});
    const QString property = firstString(params, {"property", "targetProperty"});
    const QVariant value = selectedActionValue(params, signalValue);

    if (property.isEmpty()) {
        emit actionFailed(actionId, QStringLiteral("setProperty: property is empty"));
        return false;
    }

    QObject *targetObject = nullptr;
    if (!targetName.isEmpty()) {
        targetObject = findTargetByName(targetName);
    }

    auto it = m_actions.find(actionId);
    if (!targetObject && it != m_actions.end()) {
        QObject *source = it.value().source;
        targetObject = targetName.isEmpty() ? source : findChildByObjectName(source, targetName);
        if (!targetObject) {
            targetObject = source;
        }
    }

    if (!targetObject) {
        emit actionFailed(actionId, QStringLiteral("setProperty: target not found: %1").arg(targetName));
        return false;
    }

    const bool ok = targetObject->setProperty(property.toUtf8().constData(), value);
    qInfo().noquote()
        << "[EventFlow] setProperty"
        << "actionId =" << actionId
        << "target =" << (targetObject->objectName().isEmpty() ? targetName : targetObject->objectName())
        << "property =" << property
        << "value =" << value
        << "result =" << (ok ? "success" : "failed");
    if (!ok) {
        emit actionFailed(actionId, QStringLiteral("setProperty: failed to set property: %1").arg(property));
    }
    return ok;
}

bool ActionExecutor::doSwitchPage(const QString &actionId,
                                  const QVariantMap &params,
                                  const QVariant &signalValue)
{
    Q_UNUSED(signalValue);

    const QString pageId = firstString(params, {"pageId", "page", "targetPageId"});
    const QString pageName = params.value(QStringLiteral("pageName")).toString();
    const QString targetPageId = !pageId.isEmpty() ? pageId : pageName;

    if (targetPageId.isEmpty()) {
        emit actionFailed(actionId, QStringLiteral("switchPage: pageId is empty"));
        return false;
    }

    auto invokeSelectPage = [&](QObject *sceneRoot) -> bool {
        if (!sceneRoot) {
            return false;
        }
        const bool invoked = QMetaObject::invokeMethod(sceneRoot,
                                                       "selectPage",
                                                       Qt::DirectConnection,
                                                       Q_ARG(QString, targetPageId));
        if (invoked) {
            qInfo().noquote()
                << "[EventFlow] switchPage"
                << "actionId =" << actionId
                << "pageId =" << targetPageId
                << "result = success";
        }
        return invoked;
    };

    auto it = m_actions.find(actionId);
    if (it != m_actions.end() && invokeSelectPage(findSceneRootNear(it.value().source))) {
        return true;
    }

    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        QQuickWindow *quickWindow = qobject_cast<QQuickWindow *>(window);
        if (!quickWindow || !quickWindow->contentItem()) {
            continue;
        }

        QObject *sceneRoot = quickWindow->contentItem()->findChild<QObject *>(QStringLiteral("sceneRoot"));
        if (!sceneRoot && quickWindow->contentItem()->objectName() == QStringLiteral("sceneRoot")) {
            sceneRoot = quickWindow->contentItem();
        }
        if (invokeSelectPage(sceneRoot)) {
            return true;
        }
    }

    for (QWindow *window : windows) {
        QQuickWindow *quickWindow = qobject_cast<QQuickWindow *>(window);
        if (!quickWindow) {
            continue;
        }

        const auto children = quickWindow->findChildren<QObject *>();
        for (QObject *child : children) {
            if (child->objectName() == QStringLiteral("sceneRoot") && invokeSelectPage(child)) {
                return true;
            }
        }
    }

    emit actionFailed(actionId, QStringLiteral("switchPage: sceneRoot not found"));
    return false;
}

// ── 执行：toggleVisible ─────────────────────────────────────
bool ActionExecutor::doToggleVisible(const QString &actionId,
                                     const QVariantMap &params,
                                     const QVariant &signalValue)
{
    const QString targetName = params.value("target").toString();
    const QString targetId   = params.value("targetId").toString();

    QObject *targetObj = nullptr;

    // 优先通过 targetId 查找 widgetById map（QML 侧）
    if (!targetId.isEmpty()) {
        targetObj = findTargetByName(targetId);
    }

    // 其次通过 targetName
    if (!targetObj && !targetName.isEmpty()) {
        targetObj = findTargetByName(targetName);
    }

    // 未找到 target 时报错返回
    if (!targetObj) {
        const QString error = QStringLiteral("toggleVisible: target not found: targetId=%1 targetName=%2")
            .arg(targetId, targetName);
        qWarning().noquote() << "[ActionExecutor]" << error;
        emit actionFailed(actionId, error);
        return false;
    }

    // 确定下一个可见性状态，复用 selectedActionValue 保持与 setProperty 一致的取值契约
    const QVariant resolvedValue = selectedActionValue(params, signalValue);
    bool nextVisible;
    if (resolvedValue.isValid()) {
        if (resolvedValue.typeId() == QMetaType::QString) {
            const QString s = resolvedValue.toString().toLower();
            nextVisible = !(s == "false" || s == "0" || s == "off" || s == "hidden");
        } else {
            nextVisible = resolvedValue.toBool();
        }
    } else {
        nextVisible = !targetObj->property("visible").toBool();
    }

    const bool ok = targetObj->setProperty("visible", nextVisible);
    if (!ok) {
        const QString error = QStringLiteral("toggleVisible: setProperty failed: visible=%1").arg(nextVisible);
        qWarning().noquote() << "[ActionExecutor]" << error;
        emit actionFailed(actionId, error);
        return false;
    }
    qDebug().noquote()
        << "[ActionExecutor] doToggleVisible:"
        << "target =" << (targetObj->objectName().isEmpty() ? targetName : targetObj->objectName())
        << "visible =" << nextVisible;
    return true;
}
