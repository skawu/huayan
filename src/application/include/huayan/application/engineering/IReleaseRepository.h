#pragma once

#include <huayan/domain/engineering/ReleaseModels.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

class IReleaseRepository {
public:
    virtual ~IReleaseRepository() = default;

    // ── ReleaseTicket ────────────────────────────────────

    virtual void saveReleaseTicket(const domain::engineering::ReleaseTicket& ticket) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseTicket> getReleaseTicket(
        std::string_view releaseId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::ReleaseTicket> listReleaseTickets() const = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseTicket> findTicketByIdempotencyKey(
        std::string_view idempotencyKey) const = 0;

    // ── ReleaseApproval ──────────────────────────────────

    virtual void saveReleaseApproval(const domain::engineering::ReleaseApproval& approval) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseApproval> getReleaseApproval(
        std::string_view approvalId) const = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseApproval> findApprovalByReleaseId(
        std::string_view releaseId) const = 0;

    // ── ReleaseBatch ─────────────────────────────────────

    virtual void saveReleaseBatch(const domain::engineering::ReleaseBatch& batch) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseBatch> getReleaseBatch(
        std::string_view batchId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::ReleaseBatch> listBatchesByRelease(
        std::string_view releaseId) const = 0;

    // ── ReleaseExecution ─────────────────────────────────

    virtual void saveReleaseExecution(const domain::engineering::ReleaseExecution& execution) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseExecution> getReleaseExecution(
        std::string_view executionId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::ReleaseExecution> listExecutionsByBatch(
        std::string_view batchId) const = 0;

    // ── ReleaseResult ────────────────────────────────────

    virtual void saveReleaseResult(const domain::engineering::ReleaseResult& result) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseResult> getReleaseResult(
        std::string_view releaseId) const = 0;

    // ── ReleaseArchiveRecord ─────────────────────────────

    virtual void saveReleaseArchiveRecord(const domain::engineering::ReleaseArchiveRecord& record) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseArchiveRecord> getReleaseArchiveRecord(
        std::string_view archiveId) const = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseArchiveRecord> findArchiveByReleaseId(
        std::string_view releaseId) const = 0;
};

}  // namespace huayan::application::engineering
