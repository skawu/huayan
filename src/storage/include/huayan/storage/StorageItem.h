#pragma once

#include <string>

namespace huayan::storage {

struct StorageKey {
    std::string value;

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct StorageItem {
    StorageKey key;
    std::string kind;
    std::string data;
};

[[nodiscard]] inline bool isValidStorageItem(const StorageItem& item)
{
    return !item.key.empty() && !item.kind.empty();
}

}  // namespace huayan::storage
