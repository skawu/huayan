#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace huayan::infrastructure::runtime {

struct RuntimePackageDiagnostic {
    std::string code;
    std::string message;
    std::string path;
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
};

} // namespace huayan::infrastructure::runtime
