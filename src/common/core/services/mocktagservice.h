#ifndef HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H
#define HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H

#include "huayanshared_export.h"

#include "itagservice.h"

#include <QDateTime>
#include <QMap>
#include <QTimer>

class HUAYANSHARED_EXPORT MockTagService : public ITagService
{
    Q_OBJECT

public:
    struct TagInfo {
        QString name;
        QVariant value;
        QString dataType;
        QDateTime sourceTimestamp;
        QDateTime receivedAt;
        bool isValid;
        QString description;
        SampleQuality sampleQuality = SampleQuality::Unknown;
        TagFreshness freshness = TagFreshness::NeverObserved;
        TagConnectivity connectivity = TagConnectivity::Unknown;
        QString source = QStringLiteral("mock");
        quint64 sequence = 0;
    };

    // Simulation remains enabled for existing design/mock consumers by default.
    // Real-wire regressions must disable it so no synthetic data overwrites the
    // one authoritative observation from the externally published MQTT sample.
    explicit MockTagService(QObject *parent = nullptr, bool autoSimulate = true);
    ~MockTagService() override;

    bool registerTag(const QString &name, const QString &dataType = "double") override;
    bool updateTagValue(const QString &name, const QVariant &value) override;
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
    QVariant getTagValue(const QString &name) const override;
    QVariantMap getTagInfo(const QString &name) const override;
    QVariantMap getTagCurrentState(const QString &name) const override;
    bool hasTag(const QString &name) const override;
    QStringList getAllTags() const override;

private slots:
    void simulateDataUpdate();

private:
    TagQuality legacyPresentationQuality(const TagInfo &info) const;

    QMap<QString, TagInfo> m_tags;
    QTimer *m_simulationTimer;
};

#endif // HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H
