#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace huayan::service::engineeringpackage {

/// Facts of a managed project revision that the release authority signs.
/// These are minted by the managed engineering repository, NOT taken from the
/// editable .hy file, so editing committedBy/sequence/source in the file cannot
/// reproduce a valid signature (the signing key is an embedded trust anchor).
struct ReleaseRevisionFacts {
    std::string projectId;
    std::string revisionId;
    std::uint64_t sequence{0};
    std::string committedAt;
    std::string committedBy;
    std::string sourceDigest;  ///< SHA-256 of the signature-excluded canonical source
};

/// Facts of a release approval that the release authority signs.
struct ReleaseApprovalFacts {
    std::string projectId;
    std::string revisionId;
    std::string sourceDigest;
    std::string approver;
    std::string decision;      ///< must be "approved"
    std::string authorityId;   ///< which authority issued the approval
};

/// Trusted, signed release authority facts. Produced by the managed repository /
/// release service (which holds the embedded trust anchor) — never by editing the .hy.
struct ReleaseAuthorityBundle {
    ReleaseRevisionFacts revision;     ///< signed revision facts (must match the source)
    std::string revisionSignature;     ///< ReleaseAuthority::signRevision output
    ReleaseApprovalFacts approval;     ///< signed, approved release approval
    std::string approvalSignature;     ///< ReleaseAuthority::signApproval output
};

/// Trusted release authority for B1 (P0-G).
///
/// The signing key is an embedded trust anchor held by the managed engineering
/// repository / release service. It is intentionally NOT present in any editable
/// .hy file, so a frozen ReleaseBaseline is only valid when its revision and
/// release approval carry signatures verifiable against this anchor. This closes
/// the review #3097/5887252885 forgery: hand-editing committedBy/sequence/source
/// in the .hy produces no valid signature and is rejected.
class ReleaseAuthority {
public:
    /// Stable authority identity embedded in every signed approval.
    static const std::string& authorityId();

    /// Deterministically derive the digest a revision/approval is signed over:
    /// the canonical source with its own authoritySignature and releaseApproval
    /// fields removed (signatures cannot sign themselves).
    [[nodiscard]] static std::string canonicalSourceDigest(std::string_view canonicalSource);

    [[nodiscard]] static std::string signRevision(const ReleaseRevisionFacts& f);
    [[nodiscard]] static bool verifyRevision(const ReleaseRevisionFacts& f, std::string_view signature);

    [[nodiscard]] static std::string signApproval(const ReleaseApprovalFacts& a);
    [[nodiscard]] static bool verifyApproval(const ReleaseApprovalFacts& a, std::string_view signature);

    /// Constant-time hex equality (length + byte compare).
    [[nodiscard]] static bool signatureEqual(std::string_view a, std::string_view b);

    /// Build a trusted authority bundle by signing the revision + release approval
    /// facts of a canonical project source. This is the managed repository/release
    /// service path: only code that holds the embedded trust anchor may mint a valid
    /// bundle, so an attacker editing the .hy file cannot reproduce one. The canonical
    /// document stays schema-clean (the signature lives in the release artifact, not
    /// in the ProjectDocument per ADR-HY-015).
    [[nodiscard]] static ReleaseAuthorityBundle signReleaseAuthority(std::string_view canonicalSource);
};

}  // namespace huayan::service::engineeringpackage
