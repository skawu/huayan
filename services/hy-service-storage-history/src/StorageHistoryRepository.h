#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/storage/StorageModels.h>

namespace huayan::infrastructure::storage {

class StorageHistoryRepository {
public:
    explicit StorageHistoryRepository(std::filesystem::path historyRoot, std::filesystem::path trendRoot, std::filesystem::path eventRoot)
        : m_historyRoot(std::move(historyRoot)), m_trendRoot(std::move(trendRoot)), m_eventRoot(std::move(eventRoot))
    { loadFromDisk(); }

    void saveRecord(const domain::storage::HistoryRecord& v) { m_records[v.recordId] = v; }
    std::optional<domain::storage::HistoryRecord> getRecord(std::string_view id) const {
        validateId(id, "recordId"); auto it = m_records.find(std::string(id)); if (it == m_records.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_historyRoot, m_trendRoot, m_eventRoot;
    std::unordered_map<std::string, domain::storage::HistoryRecord> m_records;
    void loadFromDisk() { m_records.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("STORAGE_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("STORAGE_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("STORAGE_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("STORAGE_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::storage
