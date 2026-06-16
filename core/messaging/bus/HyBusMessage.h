#pragma once

#include <QString>
#include <QVariant>
#include <QMap>
#include <QDateTime>

namespace Huayan::Messaging {

class HyBusMessage {
public:
    QString topic;
    QString schema;
    QMap<QString, QVariant> payload;
    QDateTime timestamp;
};

} // namespace Huayan::Messaging
