#pragma once

#include <QString>
#include <QVector>

namespace Huayan::Project {

struct HyProjectPageRef {
    QString pageId;
    QString name;
};

struct HyProjectTagRef {
    QString tagId;
    QString name;
    QString type;
};

struct HyProjectBindingRef {
    QString bindingId;
    QString sourceTagId;
    QString targetPageId;
    QString targetComponentId;
    QString targetProperty;
};

class HyProjectDocument {
public:
    QString projectId;
    QString name;
    QString schemaVersion;

    QVector<HyProjectPageRef> pages;
    QVector<HyProjectTagRef> tags;
    QVector<HyProjectBindingRef> bindings;
};

} // namespace Huayan::Project
