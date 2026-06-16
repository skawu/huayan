#pragma once

#include "HyBindingUpdate.h"
#include "../project-model/HyRuntimeModelSnapshot.h"

#include <QObject>
#include <QVector>
#include <QString>
#include <QVariant>

namespace Huayan::Binding {

class HyBindingService : public QObject {
    Q_OBJECT

public:
    explicit HyBindingService(QObject* parent = nullptr);

    void loadSnapshot(const Huayan::Project::HyRuntimeModelSnapshot& snapshot);

public slots:
    void onTagValueChanged(const QString& tagId, const QVariant& value);

signals:
    void bindingUpdated(const Huayan::Binding::HyBindingUpdate& update);

private:
    QVector<Huayan::Project::HyRuntimeBindingSnapshot> m_bindings;
};

} // namespace Huayan::Binding
