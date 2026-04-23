#include "runtimedatabridge.h"

#include "itagservice.h"

#include <QDebug>

RuntimeDataBridge::RuntimeDataBridge(ITagService *tagService, QObject *parent)
    : QObject(parent)
    , m_tagService(tagService)
{
    if (!m_tagService) {
        qWarning() << "RuntimeDataBridge created without tag service";
        return;
    }

    syncAllTags();

    connect(m_tagService, &ITagService::tagValueChanged,
            this, &RuntimeDataBridge::handleTagValueChanged);
    connect(m_tagService, &ITagService::tagAdded,
            this, &RuntimeDataBridge::handleTagAdded);
    connect(m_tagService, &ITagService::tagRemoved,
            this, &RuntimeDataBridge::handleTagRemoved);

    qInfo() << "RuntimeDataBridge initialized with" << m_tagCache.size() << "tag(s)";
}

bool RuntimeDataBridge::hasTag(const QString &name) const
{
    return m_tagCache.contains(name);
}

QVariant RuntimeDataBridge::getTagValue(const QString &name) const
{
    return m_tagCache.value(name).value(QStringLiteral("value"));
}

QVariantMap RuntimeDataBridge::getTagInfo(const QString &name) const
{
    return m_tagCache.value(name);
}

QStringList RuntimeDataBridge::getAllTags() const
{
    return m_tagCache.keys();
}

bool RuntimeDataBridge::updateTagValue(const QString &name, const QVariant &value)
{
    if (!m_tagService) {
        return false;
    }
    return m_tagService->updateTagValue(name, value);
}

QVariantMap RuntimeDataBridge::snapshot() const
{
    QVariantMap result;
    for (auto it = m_tagCache.cbegin(); it != m_tagCache.cend(); ++it) {
        result.insert(it.key(), it.value());
    }
    return result;
}

void RuntimeDataBridge::handleTagValueChanged(const QString &name, const QVariant &newValue)
{
    syncSingleTag(name);
    emit tagValueChanged(name, newValue);
}

void RuntimeDataBridge::handleTagAdded(const QString &name)
{
    syncSingleTag(name);
    emit tagAdded(name);
}

void RuntimeDataBridge::handleTagRemoved(const QString &name)
{
    m_tagCache.remove(name);
    emit tagRemoved(name);
}

void RuntimeDataBridge::syncAllTags()
{
    if (!m_tagService) {
        return;
    }

    m_tagCache.clear();
    const QStringList tagNames = m_tagService->getAllTags();
    for (const QString &tagName : tagNames) {
        syncSingleTag(tagName);
    }
}

void RuntimeDataBridge::syncSingleTag(const QString &name)
{
    if (!m_tagService || name.isEmpty()) {
        return;
    }

    if (!m_tagService->hasTag(name)) {
        m_tagCache.remove(name);
        return;
    }

    QVariantMap info = m_tagService->getTagInfo(name);
    if (info.isEmpty()) {
        info.insert(QStringLiteral("name"), name);
        info.insert(QStringLiteral("value"), m_tagService->getTagValue(name));
    }

    if (!info.contains(QStringLiteral("name"))) {
        info.insert(QStringLiteral("name"), name);
    }
    if (!info.contains(QStringLiteral("value"))) {
        info.insert(QStringLiteral("value"), m_tagService->getTagValue(name));
    }

    m_tagCache.insert(name, info);
}
