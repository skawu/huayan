#ifndef HUAYAN_CORE_SERVICES_TAGQUALITY_H
#define HUAYAN_CORE_SERVICES_TAGQUALITY_H

#include <QString>

/// Canonical sample/acquisition quality. This axis describes the accepted sample
/// itself and must never encode time freshness or transport connectivity.
enum class SampleQuality : quint8 {
    Good = 0,
    Uncertain = 1,
    Bad = 2,
    Unknown = 3
};

/// Canonical temporal freshness of the last accepted sample.
enum class TagFreshness : quint8 {
    NeverObserved = 0,
    Fresh = 1,
    Stale = 2
};

/// Canonical source/session connectivity. This axis is independent of sample
/// quality and freshness.
enum class TagConnectivity : quint8 {
    Unknown = 0,
    Connecting = 1,
    Connected = 2,
    Disconnected = 3,
    Error = 4
};

inline QString sampleQualityToString(SampleQuality q)
{
    switch (q) {
    case SampleQuality::Good:      return QStringLiteral("good");
    case SampleQuality::Uncertain: return QStringLiteral("uncertain");
    case SampleQuality::Bad:       return QStringLiteral("bad");
    case SampleQuality::Unknown:   return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

inline QString tagFreshnessToString(TagFreshness freshness)
{
    switch (freshness) {
    case TagFreshness::NeverObserved: return QStringLiteral("never-observed");
    case TagFreshness::Fresh:         return QStringLiteral("fresh");
    case TagFreshness::Stale:         return QStringLiteral("stale");
    }
    return QStringLiteral("never-observed");
}

inline QString tagConnectivityToString(TagConnectivity connectivity)
{
    switch (connectivity) {
    case TagConnectivity::Unknown:      return QStringLiteral("unknown");
    case TagConnectivity::Connecting:   return QStringLiteral("connecting");
    case TagConnectivity::Connected:    return QStringLiteral("connected");
    case TagConnectivity::Disconnected: return QStringLiteral("disconnected");
    case TagConnectivity::Error:        return QStringLiteral("error");
    }
    return QStringLiteral("unknown");
}

/// Compatibility/presentation quality retained for existing Qt consumers.
///
/// IMPORTANT: this is not the canonical Runtime state authority. Stale and
/// Disconnected are presentation outcomes derived from independent axes.
enum class TagQuality : quint8 {
    Good = 0,
    Stale = 1,
    Bad = 2,
    Unknown = 3,
    Disconnected = 4
};

inline TagQuality presentationTagQuality(SampleQuality quality,
                                         TagFreshness freshness,
                                         TagConnectivity connectivity)
{
    if (connectivity == TagConnectivity::Disconnected
        || connectivity == TagConnectivity::Error) {
        return TagQuality::Disconnected;
    }
    if (freshness == TagFreshness::NeverObserved) {
        return TagQuality::Unknown;
    }
    if (freshness == TagFreshness::Stale) {
        return TagQuality::Stale;
    }
    switch (quality) {
    case SampleQuality::Good:      return TagQuality::Good;
    case SampleQuality::Bad:       return TagQuality::Bad;
    case SampleQuality::Uncertain:
    case SampleQuality::Unknown:   return TagQuality::Unknown;
    }
    return TagQuality::Unknown;
}

inline SampleQuality sampleQualityFromLegacy(TagQuality quality)
{
    switch (quality) {
    case TagQuality::Good: return SampleQuality::Good;
    case TagQuality::Bad:  return SampleQuality::Bad;
    case TagQuality::Stale:
    case TagQuality::Disconnected:
    case TagQuality::Unknown:
        return SampleQuality::Unknown;
    }
    return SampleQuality::Unknown;
}

inline QString tagQualityToString(TagQuality q)
{
    switch (q) {
    case TagQuality::Good:         return QStringLiteral("good");
    case TagQuality::Stale:        return QStringLiteral("stale");
    case TagQuality::Bad:          return QStringLiteral("bad");
    case TagQuality::Unknown:      return QStringLiteral("unknown");
    case TagQuality::Disconnected: return QStringLiteral("disconnected");
    }
    return QStringLiteral("unknown");
}

inline QString tagQualityState(TagQuality q)
{
    switch (q) {
    case TagQuality::Good:         return QStringLiteral("fresh");
    case TagQuality::Stale:        return QStringLiteral("stale");
    case TagQuality::Bad:          return QStringLiteral("bad");
    case TagQuality::Disconnected: return QStringLiteral("offline");
    case TagQuality::Unknown:
    default:                       return QStringLiteral("unknown");
    }
}

inline TagQuality tagQualityFromString(const QString &s)
{
    if (s == QStringLiteral("good")) return TagQuality::Good;
    if (s == QStringLiteral("stale")) return TagQuality::Stale;
    if (s == QStringLiteral("bad")) return TagQuality::Bad;
    if (s == QStringLiteral("disconnected")) return TagQuality::Disconnected;
    return TagQuality::Unknown;
}

/// Adapter-side sample quality at the protocol boundary.
enum class DataQuality {
    Good,
    Bad,
    Uncertain
};

inline SampleQuality dataQualityToSampleQuality(DataQuality dq)
{
    switch (dq) {
    case DataQuality::Good:      return SampleQuality::Good;
    case DataQuality::Bad:       return SampleQuality::Bad;
    case DataQuality::Uncertain: return SampleQuality::Uncertain;
    }
    return SampleQuality::Unknown;
}

/// Legacy compatibility projection. New Runtime sample ingestion must use
/// dataQualityToSampleQuality() so Uncertain never becomes Stale.
inline TagQuality dataQualityToTagQuality(DataQuality dq)
{
    return presentationTagQuality(dataQualityToSampleQuality(dq),
                                  TagFreshness::Fresh,
                                  TagConnectivity::Connected);
}

inline int dataQualityToInt(DataQuality dq)
{
    return static_cast<int>(dataQualityToTagQuality(dq));
}

struct TagQualityEvent {
    QString tagName;
    TagQuality oldQuality;
    TagQuality newQuality;
    QString source;
};

#endif // HUAYAN_CORE_SERVICES_TAGQUALITY_H
