#pragma once

#include <QString>
#include <QVariant>
#include <QMetaType>

namespace Huayan::Binding {

class HyBindingUpdate {
public:
    QString pageId;
    QString componentId;
    QString propertyName;
    QVariant value;
};

} // namespace Huayan::Binding

Q_DECLARE_METATYPE(Huayan::Binding::HyBindingUpdate)
