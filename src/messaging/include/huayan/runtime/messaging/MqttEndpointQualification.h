#pragma once

#include <charconv>
#include <string_view>

namespace huayan::runtime::messaging {

// huayan.mqtt/1 currently supports only an explicit plain MQTT endpoint.
// TLS, WebSocket and secret resolution are NOT implemented by this contract.
// No rejected input is returned in diagnostic text.
enum class MqttEndpointQualification {
    PlainSupported,
    Empty,
    InvalidEndpoint,
    InlineCredential,
    SecurityModeUnsupported,
};

[[nodiscard]] inline MqttEndpointQualification qualifyMqttEndpoint(
    std::string_view endpoint) noexcept
{
    using Result = MqttEndpointQualification;
    if (endpoint.empty()) return Result::Empty;
    if (endpoint.find('@') != std::string_view::npos)
        return Result::InlineCredential;
    for (const unsigned char ch : endpoint) {
        if (ch <= 0x20 || ch == 0x7f) return Result::InvalidEndpoint;
    }
    if (endpoint.starts_with("mqtts://") || endpoint.starts_with("ssl://")
        || endpoint.starts_with("tls://") || endpoint.starts_with("wss://")
        || endpoint.starts_with("ws://"))
        return Result::SecurityModeUnsupported;

    std::string_view hostPort;
    if (endpoint.starts_with("tcp://")) hostPort = endpoint.substr(6);
    else if (endpoint.starts_with("mqtt://")) hostPort = endpoint.substr(7);
    else return Result::InvalidEndpoint;
    if (hostPort.find_first_of("/?#%\\") != std::string_view::npos)
        return Result::InvalidEndpoint;
    const auto colon = hostPort.rfind(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 == hostPort.size())
        return Result::InvalidEndpoint;
    const auto host = hostPort.substr(0, colon);
    if (host.find(':') != std::string_view::npos)
        return Result::InvalidEndpoint; // current formal contract has no IPv6 authority
    const auto portText = hostPort.substr(colon + 1);
    unsigned int port = 0;
    const auto parsed = std::from_chars(portText.data(), portText.data() + portText.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != portText.data() + portText.size()
        || port == 0 || port > 65535)
        return Result::InvalidEndpoint;
    return Result::PlainSupported;
}

[[nodiscard]] inline const char* mqttEndpointQualificationCode(
    MqttEndpointQualification result) noexcept
{
    switch (result) {
    case MqttEndpointQualification::PlainSupported: return "MQTT_PLAIN_SUPPORTED";
    case MqttEndpointQualification::Empty: return "MQTT_ENDPOINT_MISSING";
    case MqttEndpointQualification::InlineCredential: return "MQTT_INLINE_CREDENTIAL_REJECTED";
    case MqttEndpointQualification::SecurityModeUnsupported: return "MQTT_SECURITY_MODE_UNSUPPORTED";
    case MqttEndpointQualification::InvalidEndpoint: return "MQTT_ENDPOINT_INVALID";
    }
    return "MQTT_ENDPOINT_INVALID";
}

} // namespace huayan::runtime::messaging
