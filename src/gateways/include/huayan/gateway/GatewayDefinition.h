#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace huayan::gateway {

struct GatewayId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct TagMapping {
    std::string source;
    std::string tagId;
};

struct GatewayDefinition {
    GatewayId id;
    std::string name;
    std::string protocol;
    bool enabled{true};
    std::vector<TagMapping> tagMappings;
};

[[nodiscard]] inline bool isValidGateway(const GatewayDefinition& gateway)
{
    return !gateway.id.empty() && !gateway.name.empty() && !gateway.protocol.empty();
}

[[nodiscard]] inline std::string_view findTagForSource(
    const GatewayDefinition& gateway,
    std::string_view source)
{
    for (const auto& mapping : gateway.tagMappings) {
        if (mapping.source == source) {
            return mapping.tagId;
        }
    }
    return {};
}

}  // namespace huayan::gateway
