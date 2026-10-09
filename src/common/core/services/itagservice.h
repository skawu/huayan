#ifndef HUAYAN_CORE_SERVICES_ITAGSERVICE_H
#define HUAYAN_CORE_SERVICES_ITAGSERVICE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "tagquality.h"

class HUAYANSHARED_EXPORT ITagService : public QObject
{
    Q_OBJECT

public:
    explicit ITagService(QObject *parent = nullptr);
    ~ITagService() override;

    Q_INVOKABLE virtual bool registerTag(const QString &name, const QString &dataType = "double") = 0;
    Q_INVOKABLE virtual bool updateTagValue(const QString &name, const QVariant &value) = 0;

    /// Legacy compatibility entry. New Runtime sample ingestion should use
    /// updateRuntimeSample() so sample quality remains independent from
    /// freshness/connectivity.
    Q_INVOKABLE virtual bool updateTagValueWithQuality(const QString &name,
                                                       const QVariant &value,
                                                       TagQuality quality);

    /// Legacy full-sample entry retained for existing callers.
    Q_INVOKABLE virtual bool updateTagSample(const QString &name, const QVariant &value,
                                             TagQuality quality, qint64 timestampMs,
                                             const QString &source);

    /// Canonical Runtime sample entry for #1438.
    ///
    /// An accepted sample updates value/provenance + SampleQuality and may make
    /// freshness Fresh, but it must not encode connectivity into sample quality.
    Q_INVOKABLE virtual bool updateRuntimeSample(const QString &name,
                                                 const QVariant &value,
                                                 SampleQuality quality,
                                                 qint64 timestampMs,
                                                 const QString &source);

    /// Canonical independent state-axis updates. Implementations that own the
    /// Runtime current-state store override these. Default is fail-closed.
    Q_INVOKABLE virtual bool updateTagFreshness(const QString &name,
                                                TagFreshness freshness);
    Q_INVOKABLE virtual bool updateTagConnectivity(const QString &name,
                                                   TagConnectivity connectivity);

    /// Legacy presentation-quality update. This must not become the canonical
    /// source for freshness/connectivity in new code.
    Q_INVOKABLE virtual bool updateTagQuality(const QString &name, TagQuality quality);

    Q_INVOKABLE virtual QVariant getTagValue(const QString &name) const = 0;
    Q_INVOKABLE virtual QString getTagQuality(const QString &name) const;

    /// Canonical Runtime current-state projection. The default implementation
    /// returns getTagInfo(); concrete Runtime stores should include at least
    /// sampleQuality/freshness/connectivity/source/timestamps.
    Q_INVOKABLE virtual QVariantMap getTagCurrentState(const QString &name) const;

    Q_INVOKABLE virtual QVariantMap getTagInfo(const QString &name) const = 0;
    Q_INVOKABLE virtual bool hasTag(const QString &name) const = 0;
    Q_INVOKABLE virtual QStringList getAllTags() const = 0;

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);
    void tagQualityChanged(const QString &name, TagQuality quality, const QString &qualityStr);
    void tagRuntimeStateChanged(const QString &name);
    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);
};

#endif // HUAYAN_CORE_SERVICES_ITAGSERVICE_H
