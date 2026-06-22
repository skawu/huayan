#include "HyMqttPahoClient.h"

#include "bus/HyBusMessage.h"
#include "bus/HyEmbeddedBus.h"

#include <mqtt/async_client.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <sstream>
#include <stdexcept>

namespace Huayan::Messaging {

// ── PIMPL: wraps mqtt::async_client + callback ────────────

struct HyMqttPahoClient::Impl : public virtual mqtt::callback {
    std::unique_ptr<mqtt::async_client> client;
    std::string serverURI;
    std::string clientId;

    // Back-reference to the outer class for callback dispatch
    HyMqttPahoClient* owner = nullptr;

    // ── mqtt::callback overrides ────────────────────────────

    void connected(const std::string& /*cause*/) override
    {
        owner->m_connected.store(true);
        owner->m_reconnectAttempt = 0;

        if (owner->m_onConnected) {
            owner->m_onConnected();
        }
    }

    void connection_lost(const std::string& cause) override
    {
        owner->m_connected.store(false);

        if (owner->m_onConnectionLost) {
            owner->m_onConnectionLost(cause.empty() ? "unknown" : cause);
        }

        // Paho's automatic reconnect handles the reconnection;
        // we only need to track the state.
    }

    void message_arrived(mqtt::const_message_ptr msg) override
    {
        if (!msg) {
            return;
        }

        const std::string topic = msg->get_topic();
        const auto payload =
            reinterpret_cast<const uint8_t*>(msg->get_payload().data());
        const std::vector<uint8_t> payloadVec(payload,
                                              payload + msg->get_payload_size());

        // 1. Per-topic subscription callbacks (exact + wildcard matching)
        {
            std::lock_guard<std::mutex> lock(owner->m_subMutex);
            for (const auto& [filter, cb] : owner->m_subCallbacks) {
                if (topicMatches(topic, filter)) {
                    if (cb) {
                        cb(topic, payloadVec);
                    }
                }
            }
        }

        // 2. Global onMessage callback
        if (owner->m_onMessage) {
            owner->m_onMessage(topic, payloadVec);
        }

        // 3. Bridge to embedded bus
        if (owner->m_embeddedBus) {
            HyBusMessage busMsg;
            busMsg.topic = topic;
            busMsg.schema = "mqtt";
            busMsg.timestamp = std::chrono::system_clock::now();
            // Store raw payload bytes as a string in the payload map
            busMsg.payload["raw"] = std::string(
                reinterpret_cast<const char*>(payloadVec.data()),
                payloadVec.size());
            owner->m_embeddedBus->publish(busMsg);
        }
    }

    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override
    {
        // No-op for now; could be extended to track delivery confirmations.
    }

private:
    /// Simple topic wildcard matching: '+' matches one level, '#' matches all remaining.
    static bool topicMatches(const std::string& topic,
                             const std::string& filter)
    {
        if (filter == "#") {
            return true;
        }

        auto tIt = topic.begin();
        auto fIt = filter.begin();

        while (tIt != topic.end() && fIt != filter.end()) {
            if (*fIt == '+') {
                // Skip one level in the topic
                ++fIt;
                while (tIt != topic.end() && *tIt != '/') {
                    ++tIt;
                }
            } else if (*fIt == '#') {
                // Match everything remaining
                return true;
            } else if (*tIt != *fIt) {
                return false;
            } else {
                ++tIt;
                ++fIt;
            }
        }

        return tIt == topic.end() && fIt == filter.end();
    }
};

// ── HyMqttPahoClient implementation ────────────────────────

HyMqttPahoClient::HyMqttPahoClient()
    : m_impl(std::make_unique<Impl>())
{
    m_impl->owner = this;
}

HyMqttPahoClient::~HyMqttPahoClient()
{
    disconnect();
}

void HyMqttPahoClient::connect(const std::string& brokerUri,
                                const std::string& clientId)
{
    if (isConnected()) {
        return;
    }

    m_impl->serverURI = brokerUri;
    m_impl->clientId = clientId;

    m_impl->client = std::make_unique<mqtt::async_client>(brokerUri, clientId);

    // Register callback before connecting
    m_impl->client->set_callback(*m_impl);

    mqtt::connect_options connOpts;
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(1, kMaxReconnectDelaySec);

    try {
        m_impl->client->connect(connOpts)->wait();
        m_connected.store(true);
        m_reconnectAttempt = 0;
    } catch (const mqtt::exception& ex) {
        m_connected.store(false);
        throw std::runtime_error(
            std::string("MQTT connection failed: ") + ex.what());
    }
}

void HyMqttPahoClient::disconnect()
{
    if (!m_impl->client || !isConnected()) {
        return;
    }

    try {
        m_impl->client->disconnect()->wait();
    } catch (...) {
        // Swallow disconnect errors — we are shutting down anyway.
    }

    m_connected.store(false);
    m_impl->client.reset();
}

bool HyMqttPahoClient::isConnected() const
{
    return m_connected.load();
}

void HyMqttPahoClient::publish(const std::string& topic,
                                const std::vector<uint8_t>& payload,
                                HyMqttQoS qos)
{
    if (!m_impl->client) {
        throw std::runtime_error("MQTT client not connected");
    }

    const int qosInt = static_cast<int>(qos);
    const auto* data = reinterpret_cast<const char*>(payload.data());
    const size_t size = payload.size();

    m_impl->client->publish(topic, data, size, qosInt, false);
}

void HyMqttPahoClient::subscribe(const std::string& topic,
                                  HyMqttMessageCallback callback)
{
    if (!m_impl->client) {
        throw std::runtime_error("MQTT client not connected");
    }

    // Register per-topic callback
    {
        std::lock_guard<std::mutex> lock(m_subMutex);
        m_subCallbacks[topic] = std::move(callback);
    }

    m_impl->client->subscribe(topic, 1); // QoS 1
}

void HyMqttPahoClient::setCallbacks(HyMqttConnectionCallback onConnected,
                                     HyMqttConnectionLostCallback onConnectionLost,
                                     HyMqttMessageCallback onMessage)
{
    m_onConnected = std::move(onConnected);
    m_onConnectionLost = std::move(onConnectionLost);
    m_onMessage = std::move(onMessage);
}

void HyMqttPahoClient::setEmbeddedBus(HyEmbeddedBus* bus)
{
    m_embeddedBus = bus;
}

} // namespace Huayan::Messaging
