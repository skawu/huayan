#pragma once
/// Huayan V0.4.0.0 — Ring-buffer Data Cache.
///
/// Each registered tag gets a fixed-size ring buffer.
/// O(1) writes via tag ID index. Read methods: latest, time-range query.

#include <cstdint>
#include <optional>
#include <shared_mutex>
#include <string>
#include <vector>

namespace huayan {
namespace realtime {

/// A single timestamped tag value.
struct TagValue {
    int64_t timestamp = 0;
    std::string value;  // JSON-encoded (or plain string for simple types)

    bool operator==(const TagValue& other) const {
        return timestamp == other.timestamp && value == other.value;
    }
};

/// Fixed-capacity ring buffer for a single tag's values.
template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(size_t capacity = 1024)
        : buf_(capacity)
    {}

    void push(const T& item)
    {
        buf_[head_] = item;
        head_ = (head_ + 1) % buf_.size();
        if (count_ < buf_.size()) {
            ++count_;
        }
    }

    std::optional<T> latest() const
    {
        if (count_ == 0) return std::nullopt;
        size_t idx = (head_ == 0) ? buf_.size() - 1 : head_ - 1;
        return buf_[idx];
    }

    /// Return all values with timestamp in [from, to]. Sorted chronologically.
    std::vector<T> range(int64_t from, int64_t to) const
    {
        std::vector<T> result;
        for (size_t i = 0; i < count_; ++i) {
            size_t idx = (head_ + buf_.size() - count_ + i) % buf_.size();
            if (buf_[idx].timestamp >= from && buf_[idx].timestamp <= to) {
                result.push_back(buf_[idx]);
            }
        }
        return result;
    }

    size_t size() const { return count_; }
    size_t capacity() const { return buf_.size(); }

private:
    std::vector<T> buf_;
    size_t head_ = 0;
    size_t count_ = 0;
};

/// Manages ring buffers for all tags.
class DataCache {
public:
    explicit DataCache(size_t bufferSize = 1024);

    /// Ensure internal storage is sized for at least `tagCount` tags.
    void ensureCapacity(size_t tagCount);

    /// Write a value for a specific tag (indexed by tag ID).
    void write(size_t tagId, const TagValue& value);

    /// Read the latest value for a tag.
    std::optional<TagValue> readLatest(size_t tagId) const;

    /// Read values in time range [from, to] for a tag.
    std::vector<TagValue> readRange(size_t tagId, int64_t from, int64_t to) const;

    /// Number of buffers currently allocated.
    size_t bufferCount() const;

private:
    mutable std::shared_mutex mutex_;
    size_t bufferSize_;
    std::vector<RingBuffer<TagValue>> buffers_;
};

} // namespace realtime
} // namespace huayan
