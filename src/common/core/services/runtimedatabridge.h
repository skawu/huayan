#ifndef HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H
#define HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H

#include "huayanshared_export.h"
#include "tagquality.h"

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
    /// Canonical presentation quality of a tag, derived from the independent
    /// SampleQuality/Freshness/Connectivity axes. Tolerates both the int and
    /// string "quality" representations that different ITagService backends
    /// emit. Unknown tag => TagQuality::Unknown.
    Q_INVOKABLE TagQuality tagQuality(const QString &name) const;
    Q_INVOKABLE QVariant readTagValue(const QString &name,
                                      const QString &sourcePath = QStringLiteral("value"),
                                      const QVariant &fallback = QVariant()) const;
    Q_INVOKABLE QStringList getAllTags() const;
    Q_INVOKABLE bool updateTagValue(const QString &name, const QVariant &value);
    Q_INVOKABLE QVariantMap snapshot() const;

    /// Real sample ingestion into the ONE Runtime current-state authority.
    /// qualityCode uses adapter semantics: 0=Good, 1=Bad, 2=Uncertain.
    Q_INVOKABLE bool applySample(const QString &name, const QVariant &value,
                                 int qualityCode, qint64 timestampMs = 0,
                                 const QString &source = QString());

    /// Project a transport/session state into the ONE Runtime authority.
    /// Disconnected/Error makes previously observed samples stale while
    /// preserving value and SampleQuality. Connecting/Connected never makes a
    /// sample Fresh; only applySample() can restore freshness.
    void applySourceConnectivity(TagConnectivity connectivity);

    /// Expire already observed Fresh measurements against their canonical
    /// receive timestamp; no transport event or mock sample is manufactured.
    /// Passing nowUtcMs explicitly also supports deterministic clock-driven
    /// runtime validation without sleeps.
    /// Returns the number of transitions to Stale.
    int expireObservedSamples(qint64 nowUtcMs, qint64 staleAfterMs);

    /// Adapter sample quality -> canonical SampleQuality.
    /// Freshness and connectivity are deliberately not encoded here.
    static SampleQuality mapAdapterQuality(int qualityCode);

    /// Transitional legacy protocol-quality signal connection. New Runtime
    /// session paths should update canonical state axes through ITagService.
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
