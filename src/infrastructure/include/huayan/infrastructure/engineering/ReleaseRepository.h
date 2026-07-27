#pragma once

#include <huayan/application/engineering/IReleaseRepository.h>

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

class ReleaseRepository final : public application::engineering::IReleaseRepository {
public:
    explicit ReleaseRepository(std::filesystem::path ticketRoot,
                                std::filesystem::path batchRoot,
                                std::filesystem::path executionRoot,
                                std::filesystem::path archiveRoot,
                                std::filesystem::path approvalRoot);
    ~ReleaseRepository() override = default;

    void saveReleaseTicket(const domain::engineering::ReleaseTicket& ticket) override;
    std::optional<domain::engineering::ReleaseTicket> getReleaseTicket(
        std::string_view releaseId) const override;
    std::vector<domain::engineering::ReleaseTicket> listReleaseTickets() const override;
    std::optional<domain::engineering::ReleaseTicket> findTicketByIdempotencyKey(
        std::string_view idempotencyKey) const override;

    void saveReleaseApproval(const domain::engineering::ReleaseApproval& approval) override;
    std::optional<domain::engineering::ReleaseApproval> getReleaseApproval(
        std::string_view approvalId) const override;
    std::optional<domain::engineering::ReleaseApproval> findApprovalByReleaseId(
        std::string_view releaseId) const override;

    void saveReleaseBatch(const domain::engineering::ReleaseBatch& batch) override;
    std::optional<domain::engineering::ReleaseBatch> getReleaseBatch(
        std::string_view batchId) const override;
    std::vector<domain::engineering::ReleaseBatch> listBatchesByRelease(
        std::string_view releaseId) const override;

    void saveReleaseExecution(const domain::engineering::ReleaseExecution& execution) override;
    std::optional<domain::engineering::ReleaseExecution> getReleaseExecution(
        std::string_view executionId) const override;
    std::vector<domain::engineering::ReleaseExecution> listExecutionsByBatch(
        std::string_view batchId) const override;

    void saveReleaseResult(const domain::engineering::ReleaseResult& result) override;
    std::optional<domain::engineering::ReleaseResult> getReleaseResult(
        std::string_view releaseId) const override;

    void saveReleaseArchiveRecord(const domain::engineering::ReleaseArchiveRecord& record) override;
    std::optional<domain::engineering::ReleaseArchiveRecord> getReleaseArchiveRecord(
        std::string_view archiveId) const override;
    std::optional<domain::engineering::ReleaseArchiveRecord> findArchiveByReleaseId(
        std::string_view releaseId) const override;

    static std::string escapeJson(const std::string& value);

private:
    std::filesystem::path m_ticketRoot;
    std::filesystem::path m_batchRoot;
    std::filesystem::path m_executionRoot;
    std::filesystem::path m_archiveRoot;
    std::filesystem::path m_approvalRoot;

    std::unordered_map<std::string, domain::engineering::ReleaseTicket> m_tickets;
    std::unordered_map<std::string, domain::engineering::ReleaseApproval> m_approvals;
    std::unordered_map<std::string, domain::engineering::ReleaseBatch> m_batches;
    std::unordered_map<std::string, domain::engineering::ReleaseExecution> m_executions;
    std::unordered_map<std::string, domain::engineering::ReleaseResult> m_results;
    std::unordered_map<std::string, domain::engineering::ReleaseArchiveRecord> m_archives;

    mutable std::mutex m_mutex;

    void loadFromDisk();

    static void validateId(std::string_view id, const char* label);
    void atomicWrite(const std::filesystem::path& path, const std::string& content) const;

    std::filesystem::path ticketPath(std::string_view releaseId) const;
    std::filesystem::path approvalDir(std::string_view releaseId) const;
    std::filesystem::path approvalPath(std::string_view approvalId) const;
    std::filesystem::path batchDir(std::string_view batchId) const;
    std::filesystem::path batchJsonPath(std::string_view batchId) const;
    std::filesystem::path executionDir(std::string_view executionId) const;
    std::filesystem::path executionJsonPath(std::string_view executionId) const;
    std::filesystem::path archivePath(std::string_view archiveId) const;
    std::filesystem::path resultPath(std::string_view releaseId) const;

    static std::string serializeTicket(const domain::engineering::ReleaseTicket& t);
    static domain::engineering::ReleaseTicket deserializeTicket(const std::string& json);

    static std::string serializeApproval(const domain::engineering::ReleaseApproval& a);
    static domain::engineering::ReleaseApproval deserializeApproval(const std::string& json);

    static std::string serializeBatch(const domain::engineering::ReleaseBatch& b);
    static domain::engineering::ReleaseBatch deserializeBatch(const std::string& json);

    static std::string serializeExecution(const domain::engineering::ReleaseExecution& e);
    static domain::engineering::ReleaseExecution deserializeExecution(const std::string& json);

    static std::string serializeResult(const domain::engineering::ReleaseResult& r);
    static domain::engineering::ReleaseResult deserializeResult(const std::string& json);

    static std::string serializeArchiveRecord(const domain::engineering::ReleaseArchiveRecord& r);
    static domain::engineering::ReleaseArchiveRecord deserializeArchiveRecord(const std::string& json);
};

}  // namespace huayan::infrastructure::engineering
