#pragma once

#include <QString>
#include <QVariant>

namespace Huayan::Binding {

class HyBindingUpdate {
public:
    QString pageId;
    QString componentId;
    QString propertyName;
    QVariant value;
};

} // namespace Huayan::Binding
