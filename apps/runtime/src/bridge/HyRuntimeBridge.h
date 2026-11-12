#pragma once

#include "../../../../src/binding/hy_binding_service.h"
#include "../../../../src/binding/hy_binding_update.h"
#include "../../../../src/platform/common/hy_value.h"

#include <QObject>
#include <QString>
#include <QVariant>

namespace huayan::Runtime {

class HyRuntimeBridge : public QObject, public huayan::Binding::HyBindingUpdateListener {
    Q_OBJECT

public:
    explicit HyRuntimeBridge(QObject* parent = nullptr);

    void onBindingUpdated(const huayan::Binding::HyBindingUpdate& update) override;

signals:
    void propertyUpdateRequested(const QString& pageId,
                                 const QString& componentId,
                                 const QString& propertyName,
                                 const QVariant& value);

private:
    static QVariant toQVariant(const huayan::Core::HyValue& value);
};

} // namespace huayan::Runtime
