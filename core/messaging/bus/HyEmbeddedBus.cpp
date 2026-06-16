#include "HyEmbeddedBus.h"

namespace Huayan::Messaging {

HyEmbeddedBus::HyEmbeddedBus(QObject* parent)
    : QObject(parent)
{
}

void HyEmbeddedBus::publish(const HyBusMessage& message)
{
    emit messagePublished(message);
}

} // namespace Huayan::Messaging
