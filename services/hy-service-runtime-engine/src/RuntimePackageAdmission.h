#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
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
};

struct RuntimePackageAdapterFact {
    std::string capability;
    std::string version;
};

/// Facts covered by `huayan.runtime-package-integrity/1`.
/// Producer and independent Runtime consumer must use the same serializer below;
/// no second JSON canonicalization/hash implementation is permitted.
struct RuntimePackageIntegrityFacts {
    std::string packageId;
    std::string packageVersion;
    std::string projectId;
    std::uint64_t projectRevision{0};
    std::string releaseBaselineId;
    std::string snapshotId;
    std::vector<RuntimePackageIntegrityEntry> entries;
    std::vector<RuntimePackageDependencyFact> dependencies;
    std::vector<RuntimePackageAdapterFact> adapters;
    std::vector<std::string> environmentRequirements;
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
};

struct RuntimePackageAdmissionResult {
    bool admitted{false};
    std::optional<AdmittedRuntimePackage> package;
    std::vector<RuntimePackageDiagnostic> diagnostics;
};

/// Independent Runtime-side reader/admission boundary for canonical directory
/// packages. It never consults ProjectDocument, a producer repository, a
/// "latest" scan, or a previous active package as fallback.
class RuntimePackageAdmission final {
public:
    [[nodiscard]] RuntimePackageAdmissionResult admit(
        const std::filesystem::path& packageRoot) const;

    [[nodiscard]] static std::string sha256Hex(std::string_view bytes);
    [[nodiscard]] static std::string sha256FileHex(const std::filesystem::path& path);

    /// Canonical bytes for package-integrity contract v1. This is deliberately
    /// package-specific; it is NOT a generic JSON canonicalizer.
    [[nodiscard]] static std::string canonicalIntegrityBytes(
        const RuntimePackageIntegrityFacts& facts);
    [[nodiscard]] static std::string packageDigestHex(
        const RuntimePackageIntegrityFacts& facts);
};

} // namespace huayan::infrastructure::runtime
