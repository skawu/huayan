#ifndef HUAYAN_CORE_SERVICES_STATICTAGSERVICE_H
#define HUAYAN_CORE_SERVICES_STATICTAGSERVICE_H

#include "huayanshared_export.h"

#include "tagquality.h"
#include "itagservice.h"

#include <QDateTime>
#include <QJsonValue>
#include <QMap>

class HUAYANSHARED_EXPORT StaticTagService : public ITagService
{
    Q_OBJECT

public:
    struct TagInfo {
        QString name;
        QVariant value;
        QString dataType;
        QDateTime sourceTimestamp;
        QDateTime receivedAt;
        SampleQuality sampleQuality = SampleQuality::Unknown;
        TagFreshness freshness = TagFreshness::NeverObserved;
        TagConnectivity connectivity = TagConnectivity::Unknown;
        QString source = QStringLiteral("static");
        quint64 sequence = 0;
        bool isValid;
        QString description;
    };

    explicit StaticTagService(QObject *parent = nullptr);
    ~StaticTagService() override;

    bool registerTag(const QString &name, const QString &dataType = "double") override;
    bool updateTagValue(const QString &name, const QVariant &value) override;
    QVariant getTagValue(const QString &name) const override;
    QVariantMap getTagInfo(const QString &name) const override;
    QVariantMap getTagCurrentState(const QString &name) const override;
    bool updateTagValueWithQuality(const QString &name, const QVariant &value,
                                   TagQuality quality) override;
    bool updateTagSample(const QString &name, const QVariant &value,
                         TagQuality quality, qint64 timestampMs,
                         const QString &source) override;
    bool updateRuntimeSample(const QString &name, const QVariant &value,
                             SampleQuality quality, qint64 timestampMs,
                             const QString &source) override;
    bool updateTagFreshness(const QString &name, TagFreshness freshness) override;
    bool updateTagConnectivity(const QString &name,
                               TagConnectivity connectivity) override;
    bool updateTagQuality(const QString &name, TagQuality quality) override;
    QString getTagQuality(const QString &name) const override;
    bool hasTag(const QString &name) const override;
    QStringList getAllTags() const override;

    bool loadFromFile(const QString &filePath, QString *errorMessage = nullptr);
    bool loadFromVariantList(const QVariantList &tags, QString *errorMessage = nullptr);
    Q_INVOKABLE bool reload();
    Q_INVOKABLE QString sourcePath() const;

    static QStringList allowedDataTypes();
    static bool isValidDataType(const QString &dataType);

private:
    QVariant convertValue(const QString &dataType, const QJsonValue &value) const;
    QVariant defaultValueForType(const QString &dataType) const;
    QVariant normalizeValueForType(const QString &dataType, const QVariant &value) const;
    bool replaceTags(const QList<TagInfo> &tags, QString *conflictName = nullptr);
    TagQuality legacyPresentationQuality(const TagInfo &info) const;

    QMap<QString, TagInfo> m_tags;
    QString m_sourcePath;
};

#endif // HUAYAN_CORE_SERVICES_STATICTAGSERVICE_H
