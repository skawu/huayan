#ifndef HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H
#define HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H

#include <QObject>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

class ITagService;

class RuntimeDataBridge : public QObject
{
    Q_OBJECT

public:
    explicit RuntimeDataBridge(ITagService *tagService, QObject *parent = nullptr);

    Q_INVOKABLE bool hasTag(const QString &name) const;
    Q_INVOKABLE QVariant getTagValue(const QString &name) const;
    Q_INVOKABLE QVariantMap getTagInfo(const QString &name) const;
    Q_INVOKABLE QStringList getAllTags() const;
    Q_INVOKABLE bool updateTagValue(const QString &name, const QVariant &value);
    Q_INVOKABLE QVariantMap snapshot() const;

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);
    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);

private slots:
    void handleTagValueChanged(const QString &name, const QVariant &newValue);
    void handleTagAdded(const QString &name);
    void handleTagRemoved(const QString &name);

private:
    void syncAllTags();
    void syncSingleTag(const QString &name);

    ITagService *m_tagService = nullptr;
    QHash<QString, QVariantMap> m_tagCache;
};

#endif // HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H
