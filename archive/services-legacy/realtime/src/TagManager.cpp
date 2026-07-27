#include "TagManager.h"
#include <algorithm>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace huayan {
namespace realtime {

bool TagManager::parsePath(const std::string& path,
                           std::string& area,
                           std::string& device,
                           std::string& tag)
{
    // Split by '/'
    size_t first = path.find('/');
    if (first == std::string::npos) return false;

    size_t second = path.find('/', first + 1);
    if (second == std::string::npos) return false;

    // No third slash allowed.
    if (path.find('/', second + 1) != std::string::npos) return false;

    area = path.substr(0, first);
    device = path.substr(first + 1, second - first - 1);
    tag = path.substr(second + 1);

    // Each component must be non-empty.
    return !area.empty() && !device.empty() && !tag.empty();
}

int64_t TagManager::registerTag(const std::string& path, const std::string& type)
{
    std::string area, device, tag;
    if (!parsePath(path, area, device, tag)) {
        throw std::runtime_error("TagManager: invalid path '" + path + "'");
    }

    std::unique_lock lock(mutex_);

    // Check for duplicate.
    auto areaIt = registry_.find(area);
    if (areaIt != registry_.end()) {
        auto devIt = areaIt->second.find(device);
        if (devIt != areaIt->second.end()) {
            if (devIt->second.find(tag) != devIt->second.end()) {
                throw std::runtime_error("TagManager: duplicate tag '" + path + "'");
            }
        }
    }

    int64_t id = nextId_++;
    TagEntry entry{id, path, area, device, tag, type};

    registry_[area][device][tag] = entry;

    // Expand idIndex if needed.
    if (static_cast<size_t>(id) >= idIndex_.size()) {
        idIndex_.resize(id + 1, nullptr);
    }
    idIndex_[id] = &registry_[area][device][tag];

    return id;
}

bool TagManager::unregisterTag(const std::string& path)
{
    std::string area, device, tag;
    if (!parsePath(path, area, device, tag)) return false;

    std::unique_lock lock(mutex_);

    auto areaIt = registry_.find(area);
    if (areaIt == registry_.end()) return false;

    auto devIt = areaIt->second.find(device);
    if (devIt == areaIt->second.end()) return false;

    auto tagIt = devIt->second.find(tag);
    if (tagIt == devIt->second.end()) return false;

    int64_t id = tagIt->second.id;
    if (static_cast<size_t>(id) < idIndex_.size()) {
        idIndex_[id] = nullptr;
    }

    devIt->second.erase(tagIt);

    // Clean up empty device map.
    if (devIt->second.empty()) {
        areaIt->second.erase(devIt);
    }
    // Clean up empty area map.
    if (areaIt->second.empty()) {
        registry_.erase(areaIt);
    }

    return true;
}

std::optional<TagEntry> TagManager::query(const std::string& path) const
{
    std::string area, device, tag;
    if (!parsePath(path, area, device, tag)) return std::nullopt;

    std::shared_lock lock(mutex_);

    auto areaIt = registry_.find(area);
    if (areaIt == registry_.end()) return std::nullopt;

    auto devIt = areaIt->second.find(device);
    if (devIt == areaIt->second.end()) return std::nullopt;

    auto tagIt = devIt->second.find(tag);
    if (tagIt == devIt->second.end()) return std::nullopt;

    return tagIt->second;
}

std::vector<TagEntry> TagManager::queryByPrefix(const std::string& prefix) const
{
    std::vector<TagEntry> results;

    std::shared_lock lock(mutex_);

    size_t slashPos = prefix.find('/');

    if (slashPos == std::string::npos) {
        // Prefix is just an area name.
        auto areaIt = registry_.find(prefix);
        if (areaIt != registry_.end()) {
            for (const auto& [devName, devMap] : areaIt->second) {
                for (const auto& [tagName, entry] : devMap) {
                    results.push_back(entry);
                }
            }
        }
    } else {
        // Prefix is "area/device".
        std::string area = prefix.substr(0, slashPos);
        std::string device = prefix.substr(slashPos + 1);

        auto areaIt = registry_.find(area);
        if (areaIt != registry_.end()) {
            auto devIt = areaIt->second.find(device);
            if (devIt != areaIt->second.end()) {
                for (const auto& [tagName, entry] : devIt->second) {
                    results.push_back(entry);
                }
            }
        }
    }

    return results;
}

const TagEntry* TagManager::queryById(int64_t id) const
{
    std::shared_lock lock(mutex_);
    if (id < 0 || static_cast<size_t>(id) >= idIndex_.size()) return nullptr;
    return idIndex_[id];
}

size_t TagManager::count() const
{
    std::shared_lock lock(mutex_);
    size_t n = 0;
    for (const auto& [area, devMap] : registry_) {
        for (const auto& [dev, tagMap] : devMap) {
            n += tagMap.size();
        }
    }
    return n;
}

} // namespace realtime
} // namespace huayan
