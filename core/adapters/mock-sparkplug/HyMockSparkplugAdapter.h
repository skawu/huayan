#pragma once

#include <QObject>
#include <QString>

namespace Huayan::Messaging {
class HyEmbeddedBus;
}

namespace Huayan::Adapters {

class HyMockSparkplugAdapter : public QObject {
    Q_OBJECT

public:
    explicit HyMockSparkplugAdapter(Huayan::Messaging::HyEmbeddedBus* bus, QObject* parent = nullptr);

    void publishSampleValue(const QString& tagId, double value);

private:
    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
};

} // namespace Huayan::Adapters
