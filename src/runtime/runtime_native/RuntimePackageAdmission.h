#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::infrastructure::runtime {

struct RuntimePackageDiagnostic {
    std::string code;
    std::string message;
    std::string path;
};

struct RuntimePackageIntegrityEntry {
    std::string path;
    std::uint64_t size{0};
    std::string sha256;
};

struct RuntimePackageDependencyFact {
    std::string id;
    std::string version;
    std::string sha256;

    [[nodiscard]] bool operator==(const RuntimePackageDependencyFact& other) const noexcept
    {
        return id == other.id && version == other.version && sha256 == other.sha256;
    }
};

struct RuntimePackageAdapterFact {
    std::string capability;
    std::string version;
};

struct RuntimeEnvironmentRequirement {
    std::string requirementKey;
    std::string kind;
    std::string contract;

    [[nodiscard]] bool operator==(const RuntimeEnvironmentRequirement& other) const noexcept
    {
        return requirementKey == other.requirementKey
            && kind == other.kind
            && contract == other.contract;
    }
};

/// Facts covered by `huayan.runtime-package-integrity/1`.
/// Producer and independent Runtime consumer use this same serializer.
struct RuntimePackageIntegrityFacts {
    std::string packageId;
    std::string packageVersion;
    std::string projectId;
    std::uint64_t projectRevision{0};
    std::string releaseBaselineId;
    std::string snapshotId;
    std::string runtimeProduct{"Huayan Runtime"};
    std::string runtimeContract{"huayan.runtime/1"};
    std::vector<RuntimePackageIntegrityEntry> entries;
    std::vector<RuntimePackageDependencyFact> dependencies;
    std::vector<RuntimePackageAdapterFact> adapters;
    std::vector<RuntimeEnvironmentRequirement> environmentRequirements;
};

/// Runtime installation facts used for exact local admission. They are not
/// package-owned and are never fetched from the network during admission.
struct RuntimeAdmissionTarget {
    std::string product{"Huayan Runtime"};
    std::string runtimeContract{"huayan.runtime/1"};
    std::vector<RuntimePackageDependencyFact> installedDependencies;
    std::vector<RuntimePackageAdapterFact> supportedAdapters;
};

struct AdmittedRuntimePackage {
    std::filesystem::path packageRoot;
    std::string packageId;
    std::string packageVersion;
    std::string snapshotId;
    std::string packageDigest;
    std::string manifestJson;
    std::string runtimeSnapshotJson;
    std::map<std::string, std::string> entryDigests;
    std::vector<RuntimePackageDependencyFact> resolvedDependencies;
    std::vector<RuntimePackageAdapterFact> resolvedAdapters;
    std::vector<RuntimeEnvironmentRequirement> environmentRequirements;
};

struct RuntimePackageAdmissionResult {
    bool admitted{false};
    std::optional<AdmittedRuntimePackage> package;
    std::vector<RuntimePackageDiagnostic> diagnostics;
};

/// Independent Runtime-side reader/admission boundary for canonical directory
/// packages. It never consults ProjectDocument, producer repositories, a
/// `latest` scan, network dependency lookup, or a previous active package.
class RuntimePackageAdmission final {
public:
    explicit RuntimePackageAdmission(RuntimeAdmissionTarget target = {})
        : m_target(std::move(target)) {}

    [[nodiscard]] RuntimePackageAdmissionResult admit(
        const std::filesystem::path& packageRoot) const;

    [[nodiscard]] static std::string sha256Hex(std::string_view bytes);
    [[nodiscard]] static std::string sha256FileHex(const std::filesystem::path& path);

    /// Package-specific deterministic integrity bytes. This is deliberately
    /// NOT a generic JSON canonicalizer.
    [[nodiscard]] static std::string canonicalIntegrityBytes(
        const RuntimePackageIntegrityFacts& facts);
    [[nodiscard]] static std::string packageDigestHex(
        const RuntimePackageIntegrityFacts& facts);

private:
    RuntimeAdmissionTarget m_target;
};

} // namespace huayan::infrastructure::runtime
