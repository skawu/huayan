#include "statictagservice.h"

bool StaticTagService::canonicalStateCurrent(const QString &name,
                                             quint64 sequence) const
{
    return m_canonicalSequence.contains(name)
        && m_canonicalSequence.value(name) == sequence;
}

TagQuality StaticTagService::legacyPresentationQuality(const QString &name) const
{
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return TagQuality::Unknown;
    }

    const bool canonical = canonicalStateCurrent(name, it->sequence);
    const SampleQuality sampleQuality = canonical && m_sampleQuality.contains(name)
        ? m_sampleQuality.value(name)
        : sampleQualityFromLegacy(it->quality);

    const TagFreshness freshness = canonical && m_freshness.contains(name)
        ? m_freshness.value(name)
        : (it->sequence == 0
               ? TagFreshness::NeverObserved
               : (it->quality == TagQuality::Stale
                      ? TagFreshness::Stale
                      : TagFreshness::Fresh));

    const TagConnectivity connectivity = canonical && m_connectivity.contains(name)
        ? m_connectivity.value(name)
        : (it->quality == TagQuality::Disconnected
               ? TagConnectivity::Disconnected
               : TagConnectivity::Unknown);

    return presentationTagQuality(sampleQuality, freshness, connectivity);
}

TagQuality StaticTagService::refreshLegacyProjection(const QString &name)
{
    auto it = m_tags.find(name);
    if (it == m_tags.end()) {
        return TagQuality::Unknown;
    }

    const TagQuality oldQuality = it->quality;
    const TagQuality projection = legacyPresentationQuality(name);
    it->quality = projection;
    if (oldQuality != projection) {
        emit tagQualityChanged(name, projection, tagQualityToString(projection));
    }
    return projection;
}

bool StaticTagService::updateRuntimeSample(const QString &name, const QVariant &value,
                                           SampleQuality quality, qint64 timestampMs,
                                           const QString &source)
{
    auto current = m_tags.constFind(name);
    if (current == m_tags.constEnd()) {
        return false;
    }

    const bool canonical = canonicalStateCurrent(name, current->sequence);
    const TagConnectivity connectivity = canonical && m_connectivity.contains(name)
        ? m_connectivity.value(name)
        : (current->quality == TagQuality::Disconnected
               ? TagConnectivity::Disconnected
               : TagConnectivity::Unknown);

    const TagQuality projection = presentationTagQuality(
        quality, TagFreshness::Fresh, connectivity);
    if (!updateTagSample(name, value, projection, timestampMs, source)) {
        return false;
    }

    const auto updated = m_tags.constFind(name);
    if (updated == m_tags.constEnd()) {
        return false;
    }

    m_sampleQuality.insert(name, quality);
    m_freshness.insert(name, TagFreshness::Fresh);
    m_connectivity.insert(name, connectivity);
    m_sourceTimestamp.insert(
        name,
        timestampMs > 0
            ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
            : QDateTime());
    m_receivedAt.insert(name, QDateTime::currentDateTimeUtc());
    m_canonicalSequence.insert(name, updated->sequence);

    refreshLegacyProjection(name);
    emit tagRuntimeStateChanged(name);
    return true;
}

bool StaticTagService::updateTagFreshness(const QString &name,
                                          TagFreshness freshness)
{
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return false;
    }
    if (!canonicalStateCurrent(name, it->sequence)) {
        m_sampleQuality.remove(name);
        m_connectivity.remove(name);
        m_sourceTimestamp.remove(name);
        m_receivedAt.remove(name);
        m_canonicalSequence.insert(name, it->sequence);
    }
    m_freshness.insert(name, freshness);
    refreshLegacyProjection(name);
    emit tagRuntimeStateChanged(name);
    return true;
}

bool StaticTagService::updateTagConnectivity(const QString &name,
                                             TagConnectivity connectivity)
{
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return false;
    }
    if (!canonicalStateCurrent(name, it->sequence)) {
        m_sampleQuality.remove(name);
        m_freshness.remove(name);
        m_sourceTimestamp.remove(name);
        m_receivedAt.remove(name);
        m_canonicalSequence.insert(name, it->sequence);
    }
    m_connectivity.insert(name, connectivity);
    refreshLegacyProjection(name);
    emit tagRuntimeStateChanged(name);
    return true;
}

QVariantMap StaticTagService::getTagCurrentState(const QString &name) const
{
    QVariantMap state = getTagInfo(name);
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return state;
    }

    const bool canonical = canonicalStateCurrent(name, it->sequence);
    const SampleQuality sampleQuality = canonical && m_sampleQuality.contains(name)
        ? m_sampleQuality.value(name)
        : sampleQualityFromLegacy(it->quality);
    const TagFreshness freshness = canonical && m_freshness.contains(name)
        ? m_freshness.value(name)
        : (it->sequence == 0
               ? TagFreshness::NeverObserved
               : (it->quality == TagQuality::Stale
                      ? TagFreshness::Stale
                      : TagFreshness::Fresh));
    const TagConnectivity connectivity = canonical && m_connectivity.contains(name)
        ? m_connectivity.value(name)
        : (it->quality == TagQuality::Disconnected
               ? TagConnectivity::Disconnected
               : TagConnectivity::Unknown);

    const TagQuality projection = presentationTagQuality(sampleQuality,
                                                         freshness,
                                                         connectivity);
    state.insert(QStringLiteral("observation"),
                 it->sequence == 0 ? QStringLiteral("never-observed")
                                   : QStringLiteral("observed"));
    state.insert(QStringLiteral("sampleQuality"), sampleQualityToString(sampleQuality));
    state.insert(QStringLiteral("freshness"), tagFreshnessToString(freshness));
    state.insert(QStringLiteral("connectivity"), tagConnectivityToString(connectivity));
    state.insert(QStringLiteral("sourceTimestamp"),
                 canonical ? m_sourceTimestamp.value(name) : QDateTime());
    state.insert(QStringLiteral("receivedAt"),
                 canonical ? m_receivedAt.value(name) : QDateTime());
    state.insert(QStringLiteral("qualityString"), tagQualityToString(projection));
    state.insert(QStringLiteral("qualityState"), tagQualityState(projection));
    state.insert(QStringLiteral("stale"), freshness == TagFreshness::Stale);
    state.insert(QStringLiteral("offline"),
                 connectivity == TagConnectivity::Disconnected
                     || connectivity == TagConnectivity::Error);
    return state;
}
