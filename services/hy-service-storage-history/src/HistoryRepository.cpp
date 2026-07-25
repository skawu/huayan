#include "HistoryRepository.h"
#include <algorithm>
#include <chrono>
#include <random>
#include <sstream>

namespace huayan::infrastructure::storage {

int64_t HistoryRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string HistoryRepository::makeId(std::string_view prefix)
{
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream oss;
    oss << prefix << "_" << std::hex << rng();
    return oss.str();
}

HistoryRepository::HistoryRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
}

void HistoryRepository::write(const domain::storage::HistoryRecord& rec)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto r = rec;
    r.recordId  = rec.recordId.empty() ? makeId("hrec") : rec.recordId;
    r.createdAt = nowSec();
    m_records.push_back(r);
    if (static_cast<int>(m_records.size()) > kMaxRecords)
        m_records.erase(m_records.begin(), m_records.begin() + (m_records.size() - kMaxRecords));
}

std::vector<domain::storage::HistoryRecord> HistoryRepository::query(
    const domain::storage::HistoryQuery& q) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::storage::HistoryRecord> result;
    int count = 0;
    for (auto it = m_records.rbegin(); it != m_records.rend() && count < q.limit; ++it) {
        if (!q.instanceId.empty() && it->instanceId != q.instanceId) continue;
        if (q.type != it->type) continue;
        if (q.from > 0 && it->createdAt < q.from) continue;
        if (q.to   > 0 && it->createdAt > q.to)   continue;
        result.push_back(*it);
        ++count;
    }
    std::reverse(result.begin(), result.end());
    return result;
}

}  // namespace huayan::infrastructure::storage
