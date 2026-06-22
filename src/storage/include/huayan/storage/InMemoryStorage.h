#pragma once

#include <huayan/storage/StorageItem.h>
#include <huayan/storage/StorageService.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace huayan::storage {

class InMemoryStorage final : public IStorageReader,
                              public IStorageWriter {
public:
    bool write(const StorageItem& item) override
    {
        if (!isValidStorageItem(item)) {
            return false;
        }
        items_[item.key.value] = item;
        return true;
    }

    [[nodiscard]] std::optional<StorageItem> read(std::string_view key) const override
    {
        const auto it = items_.find(std::string{key});
        if (it == items_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return items_.size();
    }

private:
    std::unordered_map<std::string, StorageItem> items_;
};

}  // namespace huayan::storage
