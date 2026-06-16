#include "HyMockSparkplugAdapter.h"
#include "../../messaging/bus/HyEmbeddedBus.h"

#include <QDateTime>

namespace Huayan::Adapters {

HyMockSparkplugAdapter::HyMockSparkplugAdapter(Huayan::Messaging::HyEmbeddedBus* bus, QObject* parent)
    : QObject(parent)
    , m_bus(bus)
{
}

void HyMockSparkplugAdapter::publishSampleValue(const QString& tagId, double value)
{
    if (!m_bus) {
        return;
    }

    Huayan::Messaging::HyBusMessage message;
    message.topic = QStringLiteral("spBv1.0/huayan/DDATA/mock-node/mock-device");
    message.schema = QStringLiteral("sparkplug.metric.sample.v1");
    message.timestamp = QDateTime::currentDateTimeUtc();
    message.payload.insert(QStringLiteral("tagId"), tagId);
    message.payload.insert(QStringLiteral("value"), value);
    message.payload.insert(QStringLiteral("quality"), QStringLiteral("Good"));

    m_bus->publish(message);
}

} // namespace Huayan::Adapters
