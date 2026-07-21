#pragma once

#include "../../../../src/domain/binding/HyBindingService.h"
#include "../../../../src/domain/binding/HyBindingUpdate.h"
#include "huayan/core/HyValue.h"

#include <QObject>
#include <QString>
#include <QVariant>

namespace Huayan::Runtime {

class HyRuntimeBridge : public QObject, public Huayan::Binding::HyBindingUpdateListener {
    Q_OBJECT

public:
    explicit HyRuntimeBridge(QObject* parent = nullptr);

    void onBindingUpdated(const Huayan::Binding::HyBindingUpdate& update) override;

signals:
    void propertyUpdateRequested(const QString& pageId,
                                 const QString& componentId,
                                 const QString& propertyName,
                                 const QVariant& value);

private:
    static QVariant toQVariant(const Huayan::Core::HyValue& value);
};

} // namespace Huayan::Runtime
