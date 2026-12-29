#pragma once

#include "hyphysicalmanifest.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace huayan::service::engineeringasset {

// B2-DEV only. The reader accepts handles from an independently authorized source
// registry; it does not grant authority or select a root from a package/user path.
enum class RootedReadError {
    None, SourceUnverified, AccessDenied, PathUnsafe, ResourceMissing,
    ResourceExtra, ResourceLimit, ContentMismatch, SnapshotChanged, IoFailure,
    DeadlineExceeded
};
std::string_view rootedReadErrorCode(RootedReadError error) noexcept;

// Verify the actual current thread's real/effective/saved/filesystem identity.
// The grant subject and VFS subject must be identical; unsupported or
// ambiguous kernel evidence is never accepted.
bool currentLinuxFilesystemIdentityMatches(std::uint32_t effectiveUid,
                                          std::uint32_t effectiveGid) noexcept;

// Bind a trusted root registration to its current kernel identity and name.
// This is not a signature or independent proof of local physical backing.
std::optional<std::string> physicalRootRegistrationDigest(
    int parentFd, std::string_view name, int rootFd) noexcept;

// Exactly one non-resettable budget for the whole dependency closure. A caller
// also reserves graph edges; reader counters are private and all sizes are
// checked before allocation/opening the declared resources.
class PhysicalReadBudget final {
public:
    PhysicalReadBudget() noexcept;
    PhysicalReadBudget(const PhysicalReadBudget&) = delete;
    PhysicalReadBudget& operator=(const PhysicalReadBudget&) = delete;
    PhysicalReadBudget(PhysicalReadBudget&&) = delete;
    PhysicalReadBudget& operator=(PhysicalReadBudget&&) = delete;

    bool expired() const noexcept;
    bool reserveEdges(std::size_t count) noexcept;

private:
    friend class RootedPhysicalReader;
    bool reserveManifest(std::uint64_t bytes) noexcept;
    bool reserveTree(std::size_t entries, std::size_t resources,
                     std::uint64_t bytes) noexcept;

    std::chrono::steady_clock::time_point deadline_;
    std::size_t packages_{16}, resources_{1024}, entries_{2048}, edges_{4096};
    std::uint64_t bytes_{64u * 1024u * 1024u};
};

struct RootedBytesResult {
    RootedReadError error{RootedReadError::SourceUnverified};
    std::string bytes;
};

class RootedPhysicalReader final {
public:
    // rootName is a single, trusted registration component. parentFd and
    // pinnedRootFd are pre-authorized directory handles. Ownership is retained
    // by the caller; the backend duplicates the handles it needs.
    static std::pair<std::unique_ptr<RootedPhysicalReader>, RootedReadError>
    open(int trustedParentFd, std::string_view registeredRootName,
         int pinnedRootFd, PhysicalReadBudget& budget);

    ~RootedPhysicalReader();
    RootedPhysicalReader(const RootedPhysicalReader&) = delete;
    RootedPhysicalReader& operator=(const RootedPhysicalReader&) = delete;
    RootedPhysicalReader(RootedPhysicalReader&&) noexcept;
    RootedPhysicalReader& operator=(RootedPhysicalReader&&) noexcept;

    // Contract order: readManifest -> B1 parse/verify authority -> verifyTree
    // (initial exact enumeration and pinned resources) -> readResource for
    // every declared resource -> recheck all package readers before publish.
    // These bytes are private to the preflight transaction, never a consumer
    // snapshot. A failure poisons this reader and returns no bytes.
    RootedBytesResult readManifest(PhysicalReadBudget& budget);
    RootedReadError verifyTree(const ParsedPhysicalManifest& manifest,
                               PhysicalReadBudget& budget);
    RootedBytesResult readResource(const PhysicalResource& resource,
                                   PhysicalReadBudget& budget);
    RootedReadError recheck(PhysicalReadBudget& budget);

private:
    struct Impl;
    explicit RootedPhysicalReader(std::unique_ptr<Impl> impl) noexcept;
    std::unique_ptr<Impl> impl_;
};

} // namespace huayan::service::engineeringasset
