#pragma once

#include "HyBusMessage.h"

#include <QObject>
#include <QString>

namespace Huayan::Messaging {

class HyEmbeddedBus : public QObject {
    Q_OBJECT

public:
    explicit HyEmbeddedBus(QObject* parent = nullptr);

    void publish(const HyBusMessage& message);

signals:
    void messagePublished(const Huayan::Messaging::HyBusMessage& message);
};

} // namespace Huayan::Messaging
