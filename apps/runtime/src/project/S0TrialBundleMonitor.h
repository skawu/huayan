#pragma once

#include <string>
#include <vector>

#include "huayan/domain/engineering/PackageModels.h"
#include "huayan/domain/engineering/ProjectDocument.h"
#include "project/S0MonitorModel.h"
#include "project/S0MonitorSession.h"
#include "project/S0PackageAdmission.h"
#include "project/S0RuntimePackage.h"

namespace huayan {
namespace runtime {
namespace s0 {

/// S0 Trial Bundle monitor: the runtime object a non-implementation target user
/// drives in the S0 Trial Bundle to truthfully monitor the approved reference
/// pump. It composes the deterministic S0 pipeline (model -> MQTT bindings ->
/// portable package -> admission -> live session) so the Trial Bundle only has
/// to feed Local Runtime MQTT messages in and read the monitor view out.
///
/// Wiring it up:
///   auto m = S0TrialBundleMonitor::fromDocument(doc);
///   if (!m.admissible()) { /* reject in UI */ }
///   runtime.onTagValue([&](topic, payload){ m.ingest(topic, payload); });
///   m.setConnection(Connected);
///   for (const auto& v : m.view()) { /* render v.tagName/v.value/v.freshness/v.sampleQuality */ }
struct S0TrialBundleMonitor {
    S0MonitorModel model;
    std::vector<S0MqttBinding> bindings;
    ::huayan::domain::engineering::RuntimePackage package;
    S0AdmissionResult admission;
    S0MonitorSession session;

    /// Build the monitor from the approved canonical reference project. The
    /// package is admitted immediately; callers should check `admissible()`.
    static S0TrialBundleMonitor fromDocument(
        const ::huayan::domain::engineering::ProjectDocument& doc,
        const S0PackageOptions& opts = {})
    {
        S0TrialBundleMonitor m;
        m.model = deriveS0MonitorModel(doc);
        m.bindings = deriveS0MqttBindings(m.model);
        m.package = buildS0RuntimePackage(doc, opts);
        m.admission = s0AssessPackageAdmission(m.package);
        return m;
    }

    bool admissible() const { return admission.admissible; }

    /// Reflect runtime connection (disconnect/reconnect) on the live session.
    void setConnection(S0ConnectionState st) { s0SetConnection(session, st); }

    /// Feed one Local Runtime MQTT message (topic `huayan/v1/tags/<tagPath>`).
    void ingest(const std::string& topic, const std::string& payload)
    {
        s0IngestMqttMessage(session, bindings, topic, payload);
    }

    /// Current user-facing monitor view (truthful: stale while disconnected).
    std::vector<S0MetricView> view() const { return s0DeriveMonitorView(session); }
};

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
