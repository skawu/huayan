#ifndef HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H
#define HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QHash>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

class ITagService;

class HUAYANSHARED_EXPORT RuntimeDataBridge : public QObject
{
    Q_OBJECT
    friend class IProtocolAdapter;

public:
    explicit RuntimeDataBridge(ITagService *tagService, QObject *parent = nullptr);

    Q_INVOKABLE bool hasTag(const QString &name) const;
    Q_INVOKABLE QVariant getTagValue(const QString &name) const;
    Q_INVOKABLE QVariantMap getTagInfo(const QString &name) const;
    Q_INVOKABLE QVariant readTagValue(const QString &name,
                                      const QString &sourcePath = QStringLiteral("value"),
                                      const QVariant &fallback = QVariant()) const;
    Q_INVOKABLE QStringList getAllTags() const;
    Q_INVOKABLE bool updateTagValue(const QString &name, const QVariant &value);
    Q_INVOKABLE QVariantMap snapshot() const;

    /// @brief 连接协议适配器的质量信号到 TagService
    Q_INVOKABLE void connectProtocolQuality(QObject *adapter);

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);
    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);

private slots:
    void handleTagValueChanged(const QString &name, const QVariant &newValue);
    void handleTagAdded(const QString &name);
    void handleTagRemoved(const QString &name);
    void handleTagQualityReceived(const QString &tagName, int quality, const QString &description);

private:
    void syncAllTags();
    void syncSingleTag(const QString &name);
    QVariant resolveValueByPath(const QVariantMap &tagInfo,
                                const QString &sourcePath,
                                const QVariant &fallback) const;
    QVariant extractByPath(const QVariant &root,
                           const QStringList &segments,
                           const QVariant &fallback) const;
    void logTagTypeSummary() const;

    ITagService *m_tagService = nullptr;
    QHash<QString, QVariantMap> m_tagCache;
};

#endif // HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H