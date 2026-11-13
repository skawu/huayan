#pragma once

#include <filesystem>
#include <string>

namespace huayan::service::engineeringpackage {

// Result of producing a formal RuntimePackage from a real Designer project.
struct FormalPackageResult {
    bool ok = false;
    std::string packageDir;
    std::string manifestPath;
    std::string snapshotPath;
    std::string error;
    std::string packageId;
    std::string projectId;
    std::string snapshotSha256;
    std::string packageDigest;
};

// Formal runtime-package Producer.
//
// Reads a canonical Designer .hy (plain JSON with content.presentation.pages[].items
// + content.data.tags/bindings), and emits a GENERAL formal RuntimePackage:
//   - runtime-package-manifest/1  (path+size+sha256 of snapshot, SHA-256 package digest)
//   - runtime-snapshot/1         (objects + bindings + tags + environment requirements)
// to <outputDir>. The package is model-driven and NOT S0-Trial-specific: a pump project
// and a tank project produce the same shape of package (only the model differs).
//
// This is intentionally self-contained (RapidJSON + SHA-256 only) so it can be verified
// against the #2966 contract without depending on the unmerged Draft's 34-file engine.
class FormalRuntimePackageProducer {
public:
    // projectPath: a canonical Designer .hy
    // outputDir:   target directory for manifest.json + runtime-snapshot.json
    // createdBy:   provenance label embedded in the manifest
    FormalPackageResult produce(const std::filesystem::path& projectPath,
                                const std::filesystem::path& outputDir,
                                const std::string& createdBy);
};

}  // namespace huayan::service::engineeringpackage
