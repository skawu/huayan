#pragma once

#include "hyphysicalmanifest.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::service::engineeringasset {

// Internal, DEV-only authority records. No source of authority is taken from a
// physical package or request; the request supplies only an opaque grant ID.
// A1.3 A3 signatures are canonical DER ECDSA P-256/SHA-256, not Runtime keys.
struct OriginBinding {
    std::string originId, issuerKeyId, trustDomain;
    std::string sourceKind, sourceId, packageId, packageVersion;
    std::string rawManifestDigest, packageDigest;
    std::uint64_t issuedAtUtcSeconds{};
    std::vector<unsigned char> signature;
    bool operator==(const OriginBinding&) const = default;
};
struct ReadGrant {
    std::string grantId, issuerKeyId, trustDomain, originId;
    std::string sourceKind, sourceId, rootId, subjectId;
    std::string packageId, packageVersion, rawManifestDigest, packageDigest;
    std::string scope{"physical-preflight-read"};
    std::string policyRevisionDigest;
    std::uint64_t issuedAtUtcSeconds{}, expiresAtUtcSeconds{};
    std::vector<unsigned char> signature;
    bool operator==(const ReadGrant&) const = default;
};

// Canonical A3 payload encoding, shared with a separate, trusted fixture signer.
// This code never reads a private key or creates a signature.
std::optional<std::vector<unsigned char>> canonicalOriginPayload(const OriginBinding&);
std::optional<std::vector<unsigned char>> canonicalReadGrantPayload(const ReadGrant&);

enum class DevKeyRole { Origin, ReadGrant };
struct DevTrustKey {
    DevKeyRole role{DevKeyRole::Origin};
    std::string publicKeyPem;
    std::set<std::string> sourceIds;
    bool operator==(const DevTrustKey&) const = default;
};
struct DevSubjectBinding {
    std::uint32_t uid{}, gid{};
    std::set<std::uint32_t> supplementaryGroups;
    bool operator==(const DevSubjectBinding&) const = default;
};

// Immutable snapshots supplied by independently controlled DEV composition.
// Root registration in this policy names a source; the rooted reader holds and
// rechecks the actual OS capability. Policy updates publish a new snapshot.
struct DevTrustConfig {
    std::string definitionProfileDigest; // trusted schema, resource and license profile registration
    std::string policyRevisionDigest;
    std::map<std::string, DevTrustKey> keys;
    std::map<std::string, OriginBinding> origins;
    std::map<std::string, ReadGrant> grants;
    std::map<std::string, std::string> roots; // rootId -> sourceId
    // Actual trusted handle registration identity digest, one per rootId.
    // Application composition verifies against the live pinned registration.
    std::map<std::string, std::string> rootRegistrationDigests;
    std::map<std::string, DevSubjectBinding> subjects; // subjectId -> OS identity
    std::set<std::string> revokedOrigins, revokedGrants, revokedKeys;
    bool operator==(const DevTrustConfig&) const = default;
};
// Deterministic trusted-policy generation. Grant/origin records are separately
// signed and excluded to avoid circularity; their full snapshot is rechecked.
std::optional<std::string> devPolicyRevisionDigest(const DevTrustConfig&) noexcept;

class DevTrustPolicyProvider {
public:
    virtual ~DevTrustPolicyProvider() = default;
    virtual std::shared_ptr<const DevTrustConfig> current() const = 0;
};

// No ambient admin privilege or ambiguous namespace identity is qualified. This
// qualification is intentionally bounded to the proven Linux identity case.
std::optional<DevSubjectBinding> currentDevSubject() noexcept;

enum class AuthorityError {
    None, SourceUnverified, AccessDenied, GrantExpired, AuthorityRevoked,
    ContentMismatch, IoFailure
};
std::string_view authorityErrorCode(AuthorityError) noexcept;

struct VerifiedDevGrant {
    OriginBinding origin;
    ReadGrant grant;
    DevSubjectBinding subject;
    std::chrono::system_clock::time_point startedWall;
    std::chrono::steady_clock::time_point startedSteady, expiresSteady;
    std::shared_ptr<const DevTrustConfig> policy;
};
struct DevGrantVerification {
    AuthorityError error{AuthorityError::SourceUnverified};
    std::optional<VerifiedDevGrant> grant;
};

DevGrantVerification verifyDevGrant(const DevTrustPolicyProvider&, std::string_view opaqueGrantId) noexcept;
AuthorityError verifyDevManifest(const VerifiedDevGrant&, const ParsedPhysicalManifest&) noexcept;
// Verifies current policy, signatures, identity and both wall/monotonic time
// again. The original grant and immutable full policy may not change.
AuthorityError recheckDevGrant(const DevTrustPolicyProvider&, const VerifiedDevGrant&) noexcept;

} // namespace huayan::service::engineeringasset
