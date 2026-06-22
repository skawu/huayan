#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

namespace huayan::domain::tag {

enum class TagDataType {
    Bool,
    Int64,
    Double,
    String,
};

enum class TagQuality {
    Good,
    Uncertain,
    Bad,
    Unknown,
};

using TagValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;
using TagTimestamp = std::chrono::system_clock::time_point;

struct TagId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct TagDefinition {
    TagId id;
    std::string name;
    std::string description;
    TagDataType dataType{TagDataType::Double};
    std::string source;
};

struct TagSnapshot {
    TagDefinition definition;
    TagValue value;
    TagQuality quality{TagQuality::Unknown};
    TagTimestamp timestamp{};
};

[[nodiscard]] constexpr std::string_view toString(TagDataType type) noexcept
{
    switch (type) {
    case TagDataType::Bool:
        return "bool";
    case TagDataType::Int64:
        return "int64";
    case TagDataType::Double:
        return "double";
    case TagDataType::String:
        return "string";
    }
    return "unknown";
}

[[nodiscard]] constexpr std::string_view toString(TagQuality quality) noexcept
{
    switch (quality) {
    case TagQuality::Good:
        return "good";
    case TagQuality::Uncertain:
        return "uncertain";
    case TagQuality::Bad:
        return "bad";
    case TagQuality::Unknown:
        return "unknown";
    }
    return "unknown";
}

[[nodiscard]] inline bool isValueCompatible(TagDataType type, const TagValue& value)
{
    if (std::holds_alternative<std::monostate>(value)) {
        return true;
    }

    switch (type) {
    case TagDataType::Bool:
        return std::holds_alternative<bool>(value);
    case TagDataType::Int64:
        return std::holds_alternative<std::int64_t>(value);
    case TagDataType::Double:
        return std::holds_alternative<double>(value);
    case TagDataType::String:
        return std::holds_alternative<std::string>(value);
    }
    return false;
}

}  // namespace huayan::domain::tag
