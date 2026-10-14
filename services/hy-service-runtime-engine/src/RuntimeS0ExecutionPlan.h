#pragma once
#include "EnvironmentBindingResolver.h"
#include "RuntimePackageAdmission.h"
#include <string>
#include <vector>

namespace huayan::infrastructure::runtime {

// S0-only executable read-only pump monitoring plan, derived exclusively from
// independently admitted immutable RuntimeSnapshot bytes + the resolved
// site-local EnvironmentBindingSet. Never a second package schema/state store.
struct RuntimeS0MetricBinding {
    std::string tagName;
    std::string dataType;
    std::string topic;
};

struct RuntimeS0ExecutionPlan {
    std::string packageId;
    std::string packageDigest;
    std::string snapshotId;
    std::string runtimeMarker;
    std::string profileId;
    std::string bindingSetId;
    std::uint64_t bindingRevision{0};
    std::string bindingDigest;
    std::string mqttEndpoint;
    std::vector<RuntimeS0MetricBinding> metrics;
};

struct RuntimeS0PlanResult {
    bool ready{false};
    RuntimeS0ExecutionPlan plan;
    std::string diagnostic;
};

// The caller must first recover the durable selection and its environment
// provenance with RuntimePackageLifecycle::recoverActive(). This parser
// intentionally supports only a single S0 reference-pump/1 object and four
// explicit MQTT tag bindings; empty/placeholder snapshots fail closed.
[[nodiscard]] RuntimeS0PlanResult deriveS0ExecutionPlan(
    const AdmittedRuntimePackage& admitted,
    const ResolvedEnvironmentBindingSet& environment,
    const std::string& selectedProfileId);

[[nodiscard]] std::string serializeS0ExecutionPlan(
    const RuntimeS0ExecutionPlan& plan);

} // namespace huayan::infrastructure::runtime
