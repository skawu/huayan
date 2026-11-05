#pragma once

#include "RuntimePackageAdmission.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::runtime {

struct EnvironmentBinding {
    std::string requirementKey;
    std::string kind;
    bool enabled{false};
    std::map<std::string, std::string> nonSecretValues;
    std::optional<std::string> secretRef;
};

struct EnvironmentBindingSet {
    std::string bindingSetId;
    std::uint64_t revision{0};
    std::string runtimeProfileId;
    std::string updatedAt;
    std::vector<EnvironmentBinding> bindings;
};

struct ResolvedEnvironmentBinding {
    RuntimeEnvironmentRequirement requirement;
    EnvironmentBinding binding;
};

struct ResolvedEnvironmentBindingSet {
    std::string bindingSetId;
    std::uint64_t revision{0};
    std::string runtimeProfileId;
    std::string nonSecretDigest;
    std::vector<ResolvedEnvironmentBinding> bindings;
};

struct EnvironmentBindingDiagnostic {
    std::string code;
    std::string message;
    std::string requirementKey;
};

struct EnvironmentBindingResolutionResult {
    bool resolved{false};
    std::optional<ResolvedEnvironmentBindingSet> bindingSet;
    std::vector<EnvironmentBindingDiagnostic> diagnostics;
};

/// Resolves immutable package requirements against one explicit site-local
/// EnvironmentBindingSet. It performs no network probe and never supplies
/// localhost/mock/default values for absent bindings.
class EnvironmentBindingResolver final {
public:
    [[nodiscard]] EnvironmentBindingResolutionResult resolveFile(
        const std::vector<RuntimeEnvironmentRequirement>& requirements,
        const std::filesystem::path& bindingSetPath,
        const std::string& expectedRuntimeProfileId) const;

    [[nodiscard]] static std::string nonSecretDigest(
        const EnvironmentBindingSet& bindingSet);

    /// Shared #1404 MQTT endpoint syntax gate for operator configuration and
    /// package requirement resolution. This does not probe reachability.
    [[nodiscard]] static bool acceptsMqttEndpoint(std::string_view endpoint);
};

} // namespace huayan::infrastructure::runtime
