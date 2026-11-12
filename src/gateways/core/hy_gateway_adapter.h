#pragma once

#include "../model/hy_protocol_message.h"

#include <string>

namespace huayan::Gateway {

class HyGatewayMessageSink {
public:
    virtual ~HyGatewayMessageSink() = default;
    virtual void onProtocolMessage(const HyProtocolMessage& message) = 0;
};

class HyGatewayAdapter {
public:
    virtual ~HyGatewayAdapter() = default;

    virtual std::string adapterName() const = 0;
    virtual void setMessageSink(HyGatewayMessageSink* sink) = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
};

} // namespace huayan::Gateway
