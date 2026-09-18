#include "mocktagservice.h"

#include <QDebug>
#include <QRandomGenerator>

namespace {

QString timestampString(const QDateTime &timestamp)
{
    return timestamp.toUTC().toString(Qt::ISODateWithMs);
}

} // namespace

MockTagService::MockTagService(QObject *parent)
    : ITagService(parent)
    , m_simulationTimer(new QTimer(this))
{
    m_simulationTimer->setInterval(1000);
    connect(m_simulationTimer, &QTimer::timeout, this, &MockTagService::simulateDataUpdate);
    m_simulationTimer->start();

    registerTag("temperature", "double");
    registerTag("pressure", "double");
    registerTag("flow_rate", "double");
    registerTag("motor_status", "string");
    registerTag("valve_position", "int");

    qDebug() << "MockTagService initialized with" << m_tags.size() << "tags";
}

MockTagService::~MockTagService()
{
    m_simulationTimer->stop();
}

bool MockTagService::registerTag(const QString &name, const QString &dataType)
{
    if (m_tags.contains(name)) {
        qDebug() << "Tag already exists:" << name;
        return false;
    }

    TagInfo info;
    info.name = name;
    info.dataType = dataType;
    info.isValid = true;
    info.lastUpdate = QDateTime::currentDateTime();
    info.quality = TagQuality::Unknown;
    info.source = QStringLiteral("mock");
    info.sequence = 0;
    info.description = QString("Auto-generated tag: %1").arg(name);

    if (dataType == "double") {
        info.value = 0.0;
    } else if (dataType == "int") {
        info.value = 0;
    } else if (dataType == "string") {
        info.value = "";
    } else if (dataType == "bool") {
        info.value = false;
    }

    m_tags.insert(name, info);
    emit tagAdded(name);
    qDebug() << "Registered tag:" << name << "type:" << dataType;
    return true;
}

bool MockTagService::updateTagValue(const QString &name, const QVariant &value)
{
    return updateTagValueWithQuality(name, value, TagQuality::Good);
}

bool MockTagService::updateTagValueWithQuality(const QString &name, const QVariant &value, TagQuality quality)
{
    // 兼容入口：无样本时间戳/来源 ⇒ 由 updateTagSample 以接收时刻与本服务默认来源补齐。
    return updateTagSample(name, value, quality, 0, QString());
}

bool MockTagService::updateTagSample(const QString &name, const QVariant &value,
                                     TagQuality quality, qint64 timestampMs,
                                     const QString &source)
{
    if (!m_tags.contains(name)) {
        qDebug() << "Tag not found:" << name;
        return false;
    }

    TagInfo &tagInfo = m_tags[name];
    TagQuality oldQuality = tagInfo.quality;
    tagInfo.value = value;
    tagInfo.quality = quality;
    // TD-08 / #2715：样本时间戳必须保真；timestampMs<=0 表示调用方未提供 ⇒ 退回接收时刻。
    tagInfo.lastUpdate = timestampMs > 0
        ? QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC)
        : QDateTime::currentDateTimeUtc();
    if (!source.isEmpty()) {
        tagInfo.source = source;
    }
    ++tagInfo.sequence;

    emit tagValueChanged(name, value);
    if (oldQuality != quality) {
        emit tagQualityChanged(name, quality, tagQualityToString(quality));
        qDebug() << "Tag quality changed:" << name
                 << tagQualityToString(oldQuality) << "->" << tagQualityToString(quality);
    }
    qDebug() << "Updated tag sample:" << name << "value:" << value
             << "quality:" << tagQualityToString(quality) << "source:" << tagInfo.source;
    return true;
}

bool MockTagService::updateTagQuality(const QString &name, TagQuality quality)
{
    if (!m_tags.contains(name)) {
        return false;
    }

    TagInfo &tagInfo = m_tags[name];
    TagQuality oldQuality = tagInfo.quality;
    if (oldQuality == quality) {
        return true;
    }

    tagInfo.quality = quality;
    tagInfo.lastUpdate = QDateTime::currentDateTime();
    ++tagInfo.sequence;
    emit tagQualityChanged(name, quality, tagQualityToString(quality));
    qDebug() << "Tag quality changed:" << name
             << tagQualityToString(oldQuality) << "->" << tagQualityToString(quality);
    return true;
}

QString MockTagService::getTagQuality(const QString &name) const
{
    auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return QString();
    }
    return tagQualityToString(it->quality);
}

QVariant MockTagService::getTagValue(const QString &name) const
{
    return m_tags.contains(name) ? m_tags.value(name).value : QVariant();
}

QVariantMap MockTagService::getTagInfo(const QString &name) const
{
    QVariantMap info;
    const auto it = m_tags.constFind(name);
    if (it == m_tags.constEnd()) {
        return info;
    }

    info["name"] = it->name;
    info["value"] = it->value;
    info["dataType"] = it->dataType;
    info["lastUpdate"] = it->lastUpdate;
    info["timestamp"] = timestampString(it->lastUpdate);
    info["isValid"] = it->isValid;
    info["quality"] = tagQualityToString(it->quality);
    info["qualityString"] = tagQualityToString(it->quality);
    info["qualityState"] = tagQualityState(it->quality);
    info["stale"] = it->quality == TagQuality::Stale;
    info["offline"] = it->quality == TagQuality::Disconnected;
    info["source"] = it->source;
    info["sequence"] = QVariant::fromValue<qulonglong>(it->sequence);
    info["description"] = it->description;
    return info;
}

bool MockTagService::hasTag(const QString &name) const
{
    return m_tags.contains(name);
}

QStringList MockTagService::getAllTags() const
{
    return QStringList(m_tags.keys());
}

void MockTagService::simulateDataUpdate()
{
    const double temp = 50.0 + QRandomGenerator::global()->bounded(150.0);
    updateTagValue("temperature", temp);

    const double pressure = 5.0 + QRandomGenerator::global()->bounded(10.0);
    updateTagValue("pressure", pressure);

    const double flow = QRandomGenerator::global()->bounded(1000.0);
    updateTagValue("flow_rate", flow);

    const QStringList statuses = {"运行", "停止", "故障"};
    const QString status = statuses.at(QRandomGenerator::global()->bounded(statuses.size()));
    updateTagValue("motor_status", status);

    const int position = QRandomGenerator::global()->bounded(101);
    updateTagValue("valve_position", position);
}
