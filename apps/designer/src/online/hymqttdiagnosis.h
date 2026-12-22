#pragma once

#include <QString>
#include <QVariantMap>

namespace huayan::designer {

// Immutable identity resolved by the editing authority, never by an editable
// QML projection. Observation is transient and may not be persisted.
struct MqttDiagnosisRequest {
    QString projectId;
    int revision{};
    QString connectionId;
    QString sourceId;
    QString pointId;
    QString tagPath;
    QString valueType;
    QString host;
    int port{};
};

// Runs on a worker, with an independent bounded read-only subscription.
// No publish, control action, credential handling or Runtime state mutation.
QVariantMap diagnoseMqttEndpoint(const MqttDiagnosisRequest& request);

} // namespace huayan::designer
