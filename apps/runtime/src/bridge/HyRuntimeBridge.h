#pragma once

#include "../../../../src/binding/HyBindingService.h"
#include "../../../../src/binding/HyBindingUpdate.h"
#include "../../../../src/platform/common/HyValue.h"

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
