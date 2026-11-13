#pragma once
///
/// Huayan — ReleaseBaseline freeze (P0-E, E1) with a trusted release authority (B1).
///
/// Replaces the previous pseudo-baseline `bl-<sha256(revision)[:16]>` (which only
/// hashed the revision envelope, so tampering `content` kept the same baseline id).
///
/// A frozen ReleaseBaseline is content-complete and independently verifiable:
///   * sourceDigest  = SHA-256 of the canonical artifact bytes
///   * contentDigest = SHA-256 of a deterministic (key-sorted) serialization of `content`
///   * baselineId    = "bl-" + SHA-256 over the frozen fact set (project/revision/digests/deps/authority)
///
/// B1 trusted authority: a frozen baseline is ONLY valid when the managed engineering
/// repository / release service (the `ReleaseAuthority` trust anchor, embedded in the
/// binary and NEVER present in the editable .hy) has signed the revision and a
/// ReleaseApproval whose facts match the frozen source. The signed facts arrive as a
/// `ReleaseAuthorityBundle` — a separate trusted input, NOT embedded in the canonical
/// ProjectDocument (which stays schema-clean per ADR-HY-015). Hand-editing
/// committedBy/sequence/source in the .hy cannot reproduce a valid signature and, even
/// if a stale signature is supplied, the source facts will not match the signed bundle,
/// so the review #3097/5887252885 forgery is closed.
///
/// Candidate vs Baseline is explicit: a draft revision (`sequence == 0`) is a Candidate
/// and is NOT frozen; missing/unmatched/unsigned facts fail closed.

#include "ReleaseAuthority.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::service::engineeringpackage {

struct ReleaseBaselineDependency {
    std::string id;
    std::string version;
    std::string sha256;
};

struct ReleaseBaselineRecord {
    std::string contract{"huayan.release-baseline/1"};
    std::string baselineId;   ///< "bl-" + 64 lowercase hex (content-complete)
    std::string projectId;
    std::string revisionId;
    std::uint64_t sequence{0};
    std::string committedAt;
    std::string committedBy;
    std::string sourceDigest;   ///< SHA-256 of the canonical artifact
    std::string contentDigest;  ///< SHA-256 of the deterministic content subtree
    std::vector<ReleaseBaselineDependency> dependencies;
    std::string schemaStatus;   ///< "Valid" | "Skipped"
    std::string frozenAt;
    std::string frozenBy;

    // B1 trusted authority provenance (signed by the managed release authority).
    std::string revisionAuthoritySignature;
    ReleaseApprovalFacts approval;
    std::string approvalSignature;
};

struct ReleaseBaselineResult {
    bool ok{false};
    bool candidate{false};  ///< true when sequence==0 (draft, not a released baseline)
    std::string errorCode;
    std::string errorMessage;
    ReleaseBaselineRecord record;
    std::string recordJson;  ///< stable, reviewable JSON of the frozen record (in-package resource)
};

namespace ReleaseBaselineFreeze {

/// Freeze a canonical project document into a content-complete, authority-signed
/// ReleaseBaseline. Requires a trusted `authority` bundle whose signed revision and
/// ReleaseApproval match the source. Returns `.ok == false` (fail-closed) on any
/// mismatch, missing commit fact, unsigned/forged authority, or schema failure.
[[nodiscard]] ReleaseBaselineResult freeze(std::string_view canonicalSource,
                                           const std::string& frozenBy,
                                           const ReleaseAuthorityBundle& authority);

/// Re-derive and compare a previously frozen baseline against a (possibly tampered)
/// canonical source. Returns false if the baseline id, digests, or the recorded
/// authority signatures no longer match.
[[nodiscard]] bool verify(const ReleaseBaselineRecord& record,
                          std::string_view canonicalSource,
                          std::string& detail);

}  // namespace ReleaseBaselineFreeze

}  // namespace huayan::service::engineeringpackage
