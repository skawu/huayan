#pragma once

#include <rapidjson/document.h>

#include <cstdint>
#include <optional>

namespace huayan::infrastructure::runtime {

/// Engineered revision sequence accepted by the release chain.
///
/// ProjectDocument owns a signed int64 sequence. Release packages may keep an
/// unsigned representation, but a value is admitted only when the source JSON
/// is an EXACT non-negative int64: RapidJSON's IsInt64 rejects negative values,
/// fractions, and integers above INT64_MAX. No caller may substitute 0 when the
/// member is absent or malformed.
[[nodiscard]] inline std::optional<std::uint64_t> readRevisionSequence(
    const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) return std::nullopt;
    const auto it = object.FindMember(key);
    if (it == object.MemberEnd() || !it->value.IsInt64()) return std::nullopt;
    const auto value = it->value.GetInt64();
    if (value < 0) return std::nullopt;
    return static_cast<std::uint64_t>(value);
}

}  // namespace huayan::infrastructure::runtime
