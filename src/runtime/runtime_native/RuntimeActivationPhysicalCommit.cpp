// G2: local, self-contained implementation of the #2684 physical atomic-commit
// primitive used by the reused Draft RuntimeActivationStore. Kept inside the single
// native boundary so the lifecycle store needs no extra infrastructure link; the
// Draft RuntimeActivation.cpp is reused verbatim.
#include "huayan/infrastructure/storage/PhysicalFileCommit.h"

#include <climits>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace huayan::infrastructure::storage {

unsigned setPhysicalCommitFaultMask(unsigned /*mask*/) noexcept
{
    // Test-only fault injection is not wired into the runtime boundary; default no-op.
    return 0u;
}

// Atomic file commit: write to an isolated stage in the target's directory, then
// rename onto the target (same-filesystem atomic replace). No delete-then-rename.
PhysicalCommitResult commitFileAtomically(const std::filesystem::path& target,
                                          const std::string& content)
{
    PhysicalCommitResult result;
    const auto parent = target.parent_path();
    std::error_code ec;
    if (!parent.empty() && !std::filesystem::exists(parent, ec)) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "create_directories: " + ec.message();
            return result;
        }
    }

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(0, INT_MAX);
    const std::filesystem::path stage = std::filesystem::path(target.string() + ".stage." + std::to_string(dis(gen)));

    {
        std::ofstream out(stage, std::ios::binary | std::ios::trunc);
        if (!out) {
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "stage open failed";
            return result;
        }
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.flush();
        if (!out) {
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "stage write failed";
            return result;
        }
    }

    result.stagePath = stage.string();
    std::filesystem::rename(stage, target, ec);
    if (ec) {
        std::error_code ignore;
        std::filesystem::remove(stage, ignore);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "rename: " + ec.message();
        return result;
    }

    result.status = PhysicalCommitStatus::Committed;
    return result;
}

}  // namespace huayan::infrastructure::storage
