#pragma once

#include "ReleaseAuthority.h"

#include <filesystem>
#include <string>

namespace huayan::service::engineeringpackage {

// Result of producing a formal RuntimePackage from a real Designer project.
struct FormalPackageResult {
    bool ok = false;
    std::string packageDir;
    std::string manifestPath;
    std::string snapshotPath;
    std::string tagCatalogPath;
    std::string error;
    std::string errorCode;
    std::string packageId;
    std::string projectId;
    std::string packageDigest;
    std::string releaseBaselineId;   ///< frozen content-complete ReleaseBaseline id (bl-<64hex>)
    std::string releaseBaselineRecordJson;
    std::string snapshotId;
    std::uint64_t projectRevision{0};
};

// Formal runtime-package Producer.
//
// Reads a canonical Designer .hy (plain JSON with content.presentation.pages[].items
// plus content.data.tags / dataSources / bindingModels) and emits a GENERAL formal
// RuntimePackage conforming to the FROZEN #2966 contracts:
//   - huayan.runtime-package-manifest/1   (exactly 10 required members)
//   - huayan.runtime-snapshot/1           (exactly 8 required members)
//   - huayan.runtime-package-integrity/1  (packageDigest computed with the SAME
//     RuntimePackageAdmission::packageDigestHex used by the independent Runtime
//     admission, so the package is verifiable by the native admit() boundary).
//
// The Producer is intentionally self-contained (RapidJSON + the native integrity
// formula). It produces a model-driven package that is NOT S0-Trial-specific: when a
// project declares tag bindings it declares the general huayan.mqtt requirement, and
// never writes an S0-only field.
class FormalRuntimePackageProducer {
public:
    // projectPath: a canonical Designer .hy
    // outputDir:   target directory for manifest.json + runtime-snapshot.json
    // createdBy:   provenance label (recorded in the snapshot runtimeMarker)
    // projectPath: a canonical Designer .hy
    // outputDir:   target directory for manifest.json + runtime-snapshot.json
    // createdBy:   provenance label (recorded in the snapshot runtimeMarker)
    // authority:  trusted, signed release authority facts (B1). The Producer does NOT
    //             mint these; they are supplied by the managed repository/release service.
    FormalPackageResult produce(const std::filesystem::path& projectPath,
                                const std::filesystem::path& outputDir,
                                const std::string& createdBy,
                                const ReleaseAuthorityBundle& authority);

    // Production entry point: same contract, but the canonical project source is
    // supplied in memory (e.g. the bytes the release command already holds) instead
    // of a file path. Used by PackageServiceImpl so the conforming Producer runs in
    // the production service, not only under HUAYAN_BUILD_TESTS.
    FormalPackageResult produceFromSource(const std::string& canonicalSourceJson,
                                          const std::filesystem::path& outputDir,
                                          const std::string& createdBy,
                                          const ReleaseAuthorityBundle& authority);
};

}  // namespace huayan::service::engineeringpackage
