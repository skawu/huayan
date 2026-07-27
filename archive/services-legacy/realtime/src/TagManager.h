#pragma once
/// Huayan V0.4.0.0 — Hierarchical Tag Registry.
///
/// Tags are organized in a three-level hierarchy: area / device / tag.
/// Path format: "area/device/tag".
///
/// Thread-safe: uses std::shared_mutex for concurrent reads.

#include <cstdint>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace huayan {
namespace realtime {

/// Describes a registered tag.
struct TagEntry {
    int64_t id = 0;
    std::string path;    // "area/device/tag"
    std::string area;
    std::string device;
    std::string tag;
    std::string type;    // "float", "int", "bool", "string", etc.
    double lastValue = 0.0;
    int64_t lastTimestamp = 0;
};

class TagManager {
public:
    TagManager() = default;

    // ── Registration ───────────────────────────────────────────

    /// Register a new tag. Returns its unique ID.
    /// Throws std::runtime_error on duplicate.
    int64_t registerTag(const std::string& path, const std::string& type);

    /// Remove a tag. Returns true if it existed.
    bool unregisterTag(const std::string& path);

    // ── Query ───────────────────────────────────────────────────

    /// Exact path lookup.
    std::optional<TagEntry> query(const std::string& path) const;

    /// Prefix query: "area" or "area/device". Returns all matching tags.
    std::vector<TagEntry> queryByPrefix(const std::string& prefix) const;

    /// Lookup by numeric ID (O(1)).
    const TagEntry* queryById(int64_t id) const;

    /// Total number of registered tags.
    size_t count() const;

private:
    // Parse "area/device/tag" into components. Returns false if malformed.
    static bool parsePath(const std::string& path,
                          std::string& area,
                          std::string& device,
                          std::string& tag);

    mutable std::shared_mutex mutex_;

    // Three-level nested map: area → device → tag → TagEntry
    using DeviceMap = std::unordered_map<std::string, std::unordered_map<std::string, TagEntry>>;
    std::unordered_map<std::string, DeviceMap> registry_;

    // Flat ID → pointer index for O(1) lookup.
    std::vector<const TagEntry*> idIndex_;
    int64_t nextId_ = 0;
};

} // namespace realtime
} // namespace huayan
