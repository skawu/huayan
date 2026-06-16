#pragma once

#include <QString>
#include <QVariant>
#include <QDateTime>

namespace Huayan::Tags {

class HyTagValue {
public:
    QString tagId;
    QVariant value;
    QString quality;
    QDateTime timestamp;
};

} // namespace Huayan::Tags
