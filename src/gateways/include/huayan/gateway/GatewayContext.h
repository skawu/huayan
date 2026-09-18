#pragma once

#include <huayan/gateway/GatewayDefinition.h>

namespace huayan::gateway {

class GatewayContext final {
public:
    bool load(GatewayDefinition definition)
    {
        m_definition = definition;
        return isValidGateway(m_definition);
    }

    [[nodiscard]] const GatewayDefinition& definition() const noexcept
    {
        return m_definition;
    }

    [[nodiscard]] bool ready() const noexcept
    {
        return m_definition.enabled && isValidGateway(m_definition);
    }

private:
    GatewayDefinition m_definition;
};

}  // namespace huayan::gateway
