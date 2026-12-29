#pragma once

#include "hyphysicalauthority.h"
#include "hyphysicalmanifest.h"

#include <array>
#include <memory>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::service::engineeringasset {

// The physical application intent is deliberately separate from record-only
// validation. A DEV snapshot can never convey production/import permission.
enum class PhysicalPreflightError {
    None, FormatUnsupported, SchemaInvalid, ResourceMissing, ResourceExtra,
    ResourceLimit, PathUnsafe, DuplicateIdentity, ContentMismatch,
    DependencyMissing, DependencyConflict, DependencyCycle, LicenseDenied,
    SourceUnverified, AccessDenied, GrantExpired, AuthorityRevoked,
    SnapshotChanged, IoFailure, DeadlineExceeded
};
std::string_view physicalPreflightErrorCode(PhysicalPreflightError) noexcept;

enum class PhysicalPreflightStatus { QualifiedDev, Rejected, NotVerified };
struct FrozenPhysicalResource {
    PhysicalResource declaration;
    std::string bytes;
};
struct FrozenPhysicalPackage {
    ParsedPhysicalManifest manifest;
    std::string rawManifest;
    std::vector<FrozenPhysicalResource> resources;
};
struct DevPhysicalSnapshot {
    std::string trustDomain{"DEV"};
    std::string rootPackageId;
    std::vector<FrozenPhysicalPackage> packages;
};
struct PhysicalPreflightResult {
    PhysicalPreflightStatus status{PhysicalPreflightStatus::NotVerified};
    PhysicalPreflightError error{PhysicalPreflightError::SourceUnverified};
    std::shared_ptr<const DevPhysicalSnapshot> snapshot;
};

// Trusted assembly inputs, not package/user fields. Schema order is component,
// kit, template. The independent DEV builder obtains real compiled registry
// membership and resource hashes. Its digest is part of the trusted policy
// snapshot, never a trust claim supplied by the physical envelope.
struct TrustedDefinitionProfile {
    std::array<std::string, 3> schemaBytes;
    std::string sourceCommit, sourceRegistryDigest, compiledArtifactDigest;
    std::map<std::string, std::string> qrcResourceDigests;
    std::map<std::string, std::string> licenseContents;
};
std::optional<std::string> definitionProfileDigest(const TrustedDefinitionProfile&) noexcept;

struct PhysicalDefinitionReference { std::string kind, id, version; };
struct PhysicalDefinitionValidation {
    PhysicalPreflightError error{PhysicalPreflightError::SchemaInvalid};
    std::vector<PhysicalDefinitionReference> references;
};
// Definition/schema/identity validation only; no source/grant/OS qualification.
// Used by the same internal application kernel and focused tests.
PhysicalDefinitionValidation validatePhysicalDefinition(
    const TrustedDefinitionProfile&, const PhysicalResource&, std::string_view bytes) noexcept;

// The exact frozen-content dependency/identity graph, not source authorization.
// Production calls this same bounded evaluator before publishing any snapshot.
struct PhysicalClosureNodeView {
    const ParsedPhysicalManifest* manifest{};
    std::span<const PhysicalDefinitionReference> references;
};
PhysicalPreflightError validatePhysicalClosureGraph(std::span<const PhysicalClosureNodeView>,
                                                    std::string_view rootPackageId) noexcept;


// Actual registered directory capability. Only trusted application composition
// supplies handles; the opaque preflight request cannot supply paths or FDs.
class PhysicalRootRegistration final {
public:
    static std::shared_ptr<const PhysicalRootRegistration> create(
        int trustedParentFd, std::string rootName, int pinnedRootFd,
        std::string sourceId) noexcept;
    ~PhysicalRootRegistration();
    PhysicalRootRegistration(const PhysicalRootRegistration&) = delete;
    PhysicalRootRegistration& operator=(const PhysicalRootRegistration&) = delete;
    int parentFd() const noexcept { return parentFd_; }
    int pinnedRootFd() const noexcept { return rootFd_; }
    std::string_view name() const noexcept { return name_; }
    std::string_view sourceId() const noexcept { return sourceId_; }
private:
    PhysicalRootRegistration(int parentFd, std::string name, int rootFd,
                             std::string sourceId);
    int parentFd_{-1}, rootFd_{-1};
    std::string name_, sourceId_;
};

class AssetServiceImpl;
class DevPhysicalPreflightContext final {
public:
    using Roots = std::map<std::string, std::shared_ptr<const PhysicalRootRegistration>>;
    // Internal composition only. The default AssetService constructor never
    // installs this DEV context; no user-visible configuration enables it.
    DevPhysicalPreflightContext(std::shared_ptr<const DevTrustPolicyProvider> policy,
                                TrustedDefinitionProfile profile, Roots roots);
private:
    friend class AssetServiceImpl;
    PhysicalPreflightResult preflight(std::string_view opaqueGrantId) const noexcept;
    std::shared_ptr<const DevTrustPolicyProvider> policy_;
    const TrustedDefinitionProfile profile_;
    const Roots roots_;
};

} // namespace huayan::service::engineeringasset
