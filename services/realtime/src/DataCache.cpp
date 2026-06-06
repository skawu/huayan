#include "DataCache.h"
#include <algorithm>
#include <mutex>
#include <stdexcept>

namespace huayan {
namespace realtime {

DataCache::DataCache(size_t bufferSize)
    : bufferSize_(bufferSize)
{}

void DataCache::ensureCapacity(size_t tagCount)
{
    std::unique_lock lock(mutex_);
    if (buffers_.size() < tagCount) {
        buffers_.reserve(tagCount);
        while (buffers_.size() < tagCount) {
            buffers_.emplace_back(bufferSize_);
        }
    }
}

void DataCache::write(size_t tagId, const TagValue& value)
{
    std::unique_lock lock(mutex_);
    if (tagId >= buffers_.size()) {
        throw std::out_of_range("DataCache::write: tagId " +
                                std::to_string(tagId) + " out of range");
    }
    buffers_[tagId].push(value);
}

std::optional<TagValue> DataCache::readLatest(size_t tagId) const
{
    std::shared_lock lock(mutex_);
    if (tagId >= buffers_.size()) return std::nullopt;
    return buffers_[tagId].latest();
}

std::vector<TagValue> DataCache::readRange(size_t tagId, int64_t from, int64_t to) const
{
    std::shared_lock lock(mutex_);
    if (tagId >= buffers_.size()) return {};
    return buffers_[tagId].range(from, to);
}

size_t DataCache::bufferCount() const
{
    std::shared_lock lock(mutex_);
    return buffers_.size();
}

} // namespace realtime
} // namespace huayan
