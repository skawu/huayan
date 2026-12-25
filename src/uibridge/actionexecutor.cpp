#include "actionexecutor.h"

#include "core/services/runtimedatabridge.h"

#include <QDebug>
#include <QGuiApplication>
#include <QMetaObject>
#include <QMetaMethod>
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
    // Navigation belongs to the registered source's own scene. Searching
    // other windows (or an ancestor's unrelated children) can jump projects.
    for (QObject *current = source; current; current = current->parent()) {
        if (current->objectName() == QStringLiteral("runtimeScene")
            || current->objectName() == QStringLiteral("sceneRoot"))
            return current;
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
    (void) registerImpl(actions, source, false);
}

QStringList ActionExecutor::registerScopedActions(const QVariantList &actions, QObject *source)
{
    return registerImpl(actions, source, true);
}

QStringList ActionExecutor::registerImpl(const QVariantList &actions, QObject *source, bool scoped)
{
    QStringList handles;
    if (!source) {
        qWarning().noquote() << "[EventFlow] registerActions failed: source is null";
        return handles;
    }

    for (const QVariant &value : actions) {
        const QVariantMap rawAction = value.toMap();
        const QVariant enabled = rawAction.value(QStringLiteral("enabled"));
        if (rawAction.contains(QStringLiteral("enabled"))
            && (enabled.metaType().id() != QMetaType::Bool || !enabled.toBool()))
            continue;

        QString actionId = firstString(rawAction, {"id", "actionId", "__modelId"});
        if (actionId.isEmpty()) {
            actionId = QStringLiteral("runtime-action-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        }

        const QString type = firstString(rawAction, {"type", "actionType"});
        if (type.isEmpty()) {
            qWarning().noquote() << "[EventFlow] registerActions skipped: action type is empty"
                                 << "id =" << actionId;
            continue;
        }

        QString handle = actionId;
        if (scoped) {
            do {
                handle = QStringLiteral("runtime-registration-%1").arg(
                    QUuid::createUuid().toString(QUuid::WithoutBraces));
            } while (m_actions.contains(handle));
        } else if (m_actions.contains(handle)) {
            qWarning().noquote() << "[EventFlow] registerActions skipped: duplicate action"
                                 << "id =" << actionId;
            continue;
        }

        QVariantMap normalizedAction;
        normalizedAction.insert(QStringLiteral("id"), actionId);
        normalizedAction.insert(QStringLiteral("type"), type);
        normalizedAction.insert(QStringLiteral("params"), normalizedParams(rawAction));

        m_actions.insert(handle, {normalizedAction, QPointer<QObject>(source), scoped});
        m_sourceIndex[source].insert(handle);
        handles.append(handle);

        qInfo().noquote() << "[EventFlow] actionRegistered"
                          << "id =" << actionId << "registration =" << handle
                          << "type =" << type << "source =" << source;
    }

    if (!handles.isEmpty()) {
        connect(source, &QObject::destroyed, this, &ActionExecutor::unregisterActions, Qt::UniqueConnection);
    }
    qInfo().noquote() << "[EventFlow] registerActions"
                      << "registered =" << handles.size() << "requested =" << actions.size();
    return handles;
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
    if (it == m_actions.end() || it.value().scoped) {
        qWarning().noquote()
            << "[EventFlow] unregisterAction skipped: unscoped action not found"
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
    const auto it = m_actions.constFind(actionId);
    if (it == m_actions.cend() || it.value().scoped) {
        emit actionFailed(actionId, QStringLiteral("unscoped action not found"));
        return;
    }
    executeRegistered(actionId, signalValue);
}

void ActionExecutor::executeScopedAction(const QString &handle, QObject *source, const QVariant &signalValue)
{
    const auto it = m_actions.constFind(handle);
    if (!source || it == m_actions.cend() || !it.value().scoped || it.value().source != source) {
        const auto id = it == m_actions.cend() ? handle : it.value().action.value("id").toString();
        emit actionFailed(id, QStringLiteral("action registration does not belong to source"));
        return;
    }
    executeRegistered(handle, signalValue);
}

void ActionExecutor::executeRegistered(const QString &handle, const QVariant &signalValue)
{
    const auto it = m_actions.constFind(handle);
    if (it == m_actions.cend() || !it.value().source) {
        emit actionFailed(handle, QStringLiteral("action source unavailable"));
        return;
    }
    // Copy before callbacks: navigation may synchronously unload its source
    // and erase the registration. Audit always refers to the model ID.
    const QVariantMap action = it.value().action;
    const QPointer<QObject> source = it.value().source;
    const QString actionId = action.value(QStringLiteral("id")).toString();
    if (m_suspended) {
        emit actionFailed(actionId, QStringLiteral("executor suspended"));
        return;
    }
    const QString type = action.value(QStringLiteral("type")).toString();
    const QVariantMap params = action.value(QStringLiteral("params")).toMap();

    qInfo().noquote() << "[EventFlow] actionExecuting" << "id =" << actionId
                      << "registration =" << handle << "type =" << type
                      << "signalValue =" << signalValue;
    emit actionExecuting(actionId, type);
    if (!source || !m_actions.contains(handle)
        || m_actions.value(handle).source != source || m_suspended) {
        emit actionFailed(actionId, QStringLiteral("action registration invalidated before execution"));
        return;
    }

    bool ok = false;
    if (type == QStringLiteral("writeTag") || type == QStringLiteral("setValue")) {
        ok = doWriteTag(actionId, params, signalValue);
    } else if (type == QStringLiteral("setProperty")) {
        ok = doSetProperty(actionId, source, params, signalValue);
    } else if (type == QStringLiteral("switchPage") || type == QStringLiteral("navigate")) {
        ok = doSwitchPage(actionId, source, params, signalValue);
    } else if (type == QStringLiteral("toggleVisible")) {
        ok = doToggleVisible(actionId, params, signalValue);
    } else {
        emit actionFailed(actionId, QStringLiteral("unknown action type: %1").arg(type));
        return;
    }

    if (ok) {
        qInfo().noquote() << "[EventFlow] actionExecuted" << "id =" << actionId
                          << "registration =" << handle << "type =" << type;
        emit actionExecuted(actionId, type);
    }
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

bool ActionExecutor::doSetProperty(const QString &actionId, QObject *source,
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

    if (!targetObject && source) {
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

bool ActionExecutor::doSwitchPage(const QString &actionId, QObject *source,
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

    QObject *scene = findSceneRootNear(source);
    if (!scene) {
        emit actionFailed(actionId, QStringLiteral("switchPage: source scene not found"));
        return false;
    }

    // QML functions use QVariant arguments/return values. A native test or
    // embedding scene may instead expose bool selectPage(QString). Neither
    // successful invocation nor a void return proves a page was selected.
    const auto *meta = scene->metaObject();
    bool selected = false;
    const int qmlMethod = meta->indexOfMethod("selectPage(QVariant)");
    const int typedMethod = meta->indexOfMethod("selectPage(QString)");
    if (qmlMethod >= 0 && meta->method(qmlMethod).returnMetaType().id() == QMetaType::QVariant) {
        QVariant result;
        selected = QMetaObject::invokeMethod(scene, "selectPage", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QVariant(targetPageId)))
            && result.metaType().id() == QMetaType::Bool && result.toBool();
    } else if (typedMethod >= 0 && meta->method(typedMethod).returnMetaType().id() == QMetaType::Bool) {
        bool result = false;
        selected = QMetaObject::invokeMethod(scene, "selectPage", Qt::DirectConnection,
            Q_RETURN_ARG(bool, result), Q_ARG(QString, targetPageId)) && result;
    }
    if (!selected) {
        emit actionFailed(actionId, QStringLiteral("switchPage: source scene rejected page"));
        return false;
    }
    qInfo().noquote()
        << "[EventFlow] switchPage"
        << "actionId =" << actionId
        << "pageId =" << targetPageId
        << "result = success";
    return true;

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
