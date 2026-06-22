#pragma once

#include <huayan/gateway/GatewayDefinition.h>

namespace huayan::gateway {

class GatewayContext final {
public:
    bool load(GatewayDefinition definition)
    {
        definition_ = definition;
        return isValidGateway(definition_);
    }

    [[nodiscard]] const GatewayDefinition& definition() const noexcept
    {
        return definition_;
    }

    [[nodiscard]] bool ready() const noexcept
    {
        return definition_.enabled && isValidGateway(definition_);
    }

private:
    GatewayDefinition definition_;
};

}  // namespace huayan::gateway
