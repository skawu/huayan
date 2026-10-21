#pragma once

#include "core/services/itagservice.h"
#include "huayan/application/tag/TagService.h"
#include "huayan/domain/tag/Tag.h"

#include <QDateTime>
#include <QMap>
#include <QVariant>

/// Anti-corruption adapter: exposes the legacy `ITagService` contract on top of
/// the canonical application ports (`ITagQueryService` + `ITagCommandService`),
/// so existing QObject consumers (RuntimeDataBridge, AlarmService, HistoryService,
/// BindingEngine…) keep working unchanged while the canonical stores become the
/// single authority for tag state. This makes `TagServiceAdapter` the ONE canonical
/// `ITagService` implementation shared by the runtime (backed by `TagRegistry`) and
/// the Qt-free canonical stores (`InMemoryTagStore` / `MockTagStore`) used by unit
/// tests — the #1020 convergence of the legacy MockTagService / StaticTagService /
/// TagServiceFactory duplicates into a single canonical authority.
///
/// Design notes:
/// - The registry stores the canonical snapshot (value + the three quality axes
///   + timestamp + definition). Fields that are presentation-only in the legacy
///   model (original dataType string, the 5-value TagQuality projection,
///   sequence, isValid, per-axis timestamps) are kept in supplementary maps —
///   they are NOT canonical state (see hy_common tagquality.h: TagQuality is a
///   "compatibility/presentation quality … not the canonical Runtime state
///   authority").
/// - Signals are emitted directly inside each update method (matching
///   StaticTagService's per-call emission) rather than via the registry's
///   publish/sink fan-out, because the snapshot does not encode *which* axis
///   changed; direct emission preserves the exact legacy signal pattern.
class TagServiceAdapter : public ITagService {
    Q_OBJECT
public:
    explicit TagServiceAdapter(huayan::application::tag::ITagQueryService& query,
                               huayan::application::tag::ITagCommandService& command,
                               QObject* parent = nullptr);
    ~TagServiceAdapter() override;

    // ITagService — pure virtuals
    bool registerTag(const QString& name, const QString& dataType = "double") override;
    bool updateTagValue(const QString& name, const QVariant& value) override;
    QVariant getTagValue(const QString& name) const override;
    QVariantMap getTagInfo(const QString& name) const override;
    bool hasTag(const QString& name) const override;
    QStringList getAllTags() const override;

    // ITagService — overridable defaults (implemented to match StaticTagService)
    bool updateTagValueWithQuality(const QString& name, const QVariant& value,
                                   TagQuality quality) override;
    bool updateTagSample(const QString& name, const QVariant& value, TagQuality quality,
                         qint64 timestampMs, const QString& source) override;
    bool updateRuntimeSample(const QString& name, const QVariant& value,
                             SampleQuality quality, qint64 timestampMs,
                             const QString& source) override;
    bool updateTagFreshness(const QString& name, TagFreshness freshness) override;
    bool updateTagConnectivity(const QString& name, TagConnectivity connectivity) override;
    bool updateTagQuality(const QString& name, TagQuality quality) override;
    QString getTagQuality(const QString& name) const override;
    QVariantMap getTagCurrentState(const QString& name) const override;

    // StaticTagService-compatible hydration (not part of ITagService)
    bool loadFromFile(const QString& filePath, QString* errorMessage = nullptr);
    bool loadFromVariantList(const QVariantList& tags, QString* errorMessage = nullptr);

    // StaticTagService-compatible file-source tracking (hydration provenance):
    // loadFromFile records the path; reload() re-hydrates from it.
    QString sourcePath() const { return m_sourcePath; }
    bool reload();

    // StaticTagService-compatible dataType whitelist.
    static QStringList allowedDataTypes();

private:
    huayan::application::tag::ITagQueryService& m_query;
    huayan::application::tag::ITagCommandService& m_command;

    QMap<QString, QString> m_dataType;         // original dataType string
    QString m_sourcePath;                      // last successful loadFromFile path
    QMap<QString, TagQuality> m_legacyQuality; // 5-value presentation projection
    QMap<QString, quint64> m_sequence;
    QMap<QString, bool> m_isValid;
    QMap<QString, QDateTime> m_lastUpdate;
    QMap<QString, QDateTime> m_sourceTimestamp;
    QMap<QString, QDateTime> m_receivedAt;

    static bool isValidDataType(const QString& dataType);
    static QVariant defaultValueForType(const QString& dataType);
    static QVariant normalizeValueForType(const QString& dataType, const QVariant& value);

    huayan::domain::tag::TagDataType mapDataType(const QString& dataType) const;
    huayan::domain::tag::TagValue toTagValue(const QString& dataType,
                                            const QVariant& value) const;
    static QVariant fromTagValue(const huayan::domain::tag::TagValue& value);
    // Reconstructs the legacy QVariantMap/QVariantList view for object/array
    // tags (canonical TagValue persists them as JSON text) so nested sourcePath
    // binding and direct consumers see the same types StaticTagService exposed.
    QVariant decodeByName(const QString& name,
                          const huayan::domain::tag::TagValue& value) const;
    static std::chrono::system_clock::time_point toChrono(const QDateTime& dt);
};
