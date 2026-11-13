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

/// An explicit, attributable release approval issued by a trusted authority/operator.
///
/// B1 (P0-G): signing is NEVER auto-approved. A revision may only be released when
/// an authority with the signing key attests an explicit approval carrying a real
/// approver identity, a positive decision, the authorizing policy, and a decision
/// timestamp. Editing any .hy cannot manufacture one (the attacker lacks both the
/// signing key and a legitimate approval record). The key is held by the managed
/// authority/signer; Producer/Designer/Runtime only carry verification capability
/// (offline-authority threat model; migrating to an asymmetric public-key verifier
/// is the stronger option and recommended for a future step).
struct ReleaseApprovalRecord {
    std::string approver;     ///< identity of the approving operator/authority
    std::string decision;     ///< must equal "approved"
    std::string policyId;     ///< release policy that authorized this approval
    std::string decidedAt;    ///< ISO-8601 timestamp of the approval decision
    std::string authorityId;  ///< which authority issued the approval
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

    /// Load the PRIVATE signing key (PEM EC) used to mint release bundles. This is a
    /// CONTROLLED capability: only the release signer (a separate, sealed process)
    /// calls this with a key from a secret store. Runtime/Designer/Producer never load
    /// a signing key and therefore can only VERIFY, never forge. Returns false on a
    /// malformed key. When no signing key is loaded, all sign*() calls fail closed.
    static bool loadSigningKey(std::string_view privateKeyPem);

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

    /// Build a trusted authority bundle by signing the revision + an EXPLICIT release
    /// approval. B1 (P0-G): the approval is never auto-manufactured — it must carry a
    /// real approver identity, a positive decision ("approved"), the authorizing
    /// policy, and a decision timestamp. When `approval` is not a valid approval
    /// (empty approver / decision != "approved" / empty decidedAt), the function fails
    /// closed and returns an empty bundle (freeze() will reject it). Only code that
    /// holds the trust anchor may mint a valid bundle, so an attacker editing the .hy
    /// file cannot reproduce one. The canonical document stays schema-clean (the
    /// signature lives in the release artifact, not in the ProjectDocument per
    /// ADR-HY-015).
    [[nodiscard]] static ReleaseAuthorityBundle signReleaseAuthority(
        std::string_view canonicalSource, const ReleaseApprovalRecord& approval);

    /// Verify a whole bundle: both the revision and the approval signatures must be
    /// valid AND the approval must bind the same projectId/revisionId/sourceDigest as
    /// the revision facts. Returns false on any inconsistency.
    [[nodiscard]] static bool verify(const ReleaseAuthorityBundle& bundle);
};

}  // namespace huayan::service::engineeringpackage
