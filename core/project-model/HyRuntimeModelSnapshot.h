#pragma once

#include <QString>
#include <QVariant>
#include <QVector>
#include <QMap>

namespace Huayan::Project {

struct HyRuntimeComponentSnapshot {
    QString componentId;
    QString type;
    QMap<QString, QVariant> properties;
};

struct HyRuntimePageSnapshot {
    QString pageId;
    QString name;
    QVector<HyRuntimeComponentSnapshot> components;
};

struct HyRuntimeBindingSnapshot {
    QString bindingId;
    QString sourceTagId;
    QString targetPageId;
    QString targetComponentId;
    QString targetProperty;
};

class HyRuntimeModelSnapshot {
public:
    QString projectId;
    QString projectVersion;
    QString entryPageId;

    QVector<HyRuntimePageSnapshot> pages;
    QVector<HyRuntimeBindingSnapshot> bindings;
};

} // namespace Huayan::Project
