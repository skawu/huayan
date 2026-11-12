#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace huayan::Core {

using HyValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;

inline double toDouble(const HyValue& value, double fallback = 0.0)
{
    if (const auto* doubleValue = std::get_if<double>(&value)) {
        return *doubleValue;
    }
    if (const auto* intValue = std::get_if<std::int64_t>(&value)) {
        return static_cast<double>(*intValue);
    }
    return fallback;
}

} // namespace huayan::Core
