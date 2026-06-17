#include "HyEmbeddedBus.h"

namespace Huayan::Messaging {

void HyEmbeddedBus::addListener(HyBusListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
    }
}

void HyEmbeddedBus::publish(const HyBusMessage& message) const
{
    for (auto* listener : m_listeners) {
        if (listener) {
            listener->onBusMessage(message);
        }
    }
}

} // namespace Huayan::Messaging
