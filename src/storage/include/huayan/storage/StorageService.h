#pragma once

#include <huayan/storage/StorageItem.h>

#include <optional>
#include <string_view>

namespace huayan::storage {

class IStorageReader {
public:
    virtual ~IStorageReader() = default;

    [[nodiscard]] virtual std::optional<StorageItem> read(std::string_view key) const = 0;
};

class IStorageWriter {
public:
    virtual ~IStorageWriter() = default;

    virtual bool write(const StorageItem& item) = 0;
};

}  // namespace huayan::storage
