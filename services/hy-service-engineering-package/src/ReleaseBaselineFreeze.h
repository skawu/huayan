#pragma once
///
/// Huayan — ReleaseBaseline freeze (P0-E, E1).
///
/// Replaces the previous pseudo-baseline `bl-<sha256(revision)[:16]>` (which only
/// hashed the revision envelope, so tampering `content` kept the same baseline id).
///
/// A frozen ReleaseBaseline is content-complete and independently verifiable:
///   * sourceDigest  = SHA-256 of the exact canonical artifact bytes (any tamper changes it)
///   * contentDigest = SHA-256 of a deterministic (key-sorted) serialization of `content`
///   * baselineId    = "bl-" + SHA-256 over the frozen fact set (project/revision/digests/deps)
///
/// Candidate vs Baseline is explicit: a draft revision (`sequence == 0`) is a
/// Candidate and is NOT frozen into a Baseline; missing commit facts or unresolved
/// external references fail closed. No string-hash is presented as an authorization.
///
/// There is no pre-existing ReleaseBaseline authority in this tree (only a planned
/// `ReleaseBaselinePort` in the design docs), so this is the minimal real freeze
/// permitted by the task; it never invents a baseline for an unauthorized revision.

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
    std::string sourceDigest;   ///< SHA-256 of the exact canonical artifact
    std::string contentDigest;  ///< SHA-256 of the deterministic content subtree
    std::vector<ReleaseBaselineDependency> dependencies;
    std::string schemaStatus;   ///< "Valid" | "Skipped"
    std::string frozenAt;
    std::string frozenBy;
};

struct ReleaseBaselineResult {
    bool ok{false};
    bool candidate{false};  ///< true when the revision is a draft (not a released baseline)
    std::string errorCode;
    std::string errorMessage;
    ReleaseBaselineRecord record;
    std::string recordJson;
};

class ReleaseBaselineFreeze {
public:
    /// Freeze a canonical project document into an immutable ReleaseBaseline.
    /// Pure (no disk writes). Fail-closed when the document is not a valid,
    /// committed, self-consistent project revision.
    [[nodiscard]] static ReleaseBaselineResult freeze(std::string_view canonicalSource,
                                                      const std::string& frozenBy);

    /// Independently re-verify a previously frozen record against the same source.
    /// Returns false (with `detail`) when the baseline id, digests or revision
    /// facts no longer match the source.
    [[nodiscard]] static bool verify(const ReleaseBaselineRecord& record,
                                     std::string_view canonicalSource,
                                     std::string& detail);
};

}  // namespace huayan::service::engineeringpackage
