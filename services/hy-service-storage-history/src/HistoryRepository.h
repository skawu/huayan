#pragma once

#include <huayan/domain/storage/HistoryModels.h>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::storage {

class HistoryRepository {
public:
    explicit HistoryRepository(std::filesystem::path storageRoot);
    ~HistoryRepository() = default;

    void write(const domain::storage::HistoryRecord& rec);
    std::vector<domain::storage::HistoryRecord> query(const domain::storage::HistoryQuery& q) const;

    static std::string makeId(std::string_view prefix);
    static int64_t nowSec();

private:
    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;
    std::vector<domain::storage::HistoryRecord> m_records;
    static constexpr int kMaxRecords = 10000;
};

}  // namespace huayan::infrastructure::storage
