#include "Forwarder.h"

#include <chrono>
#include <iostream>
#include <thread>

#include <spdlog/spdlog.h>
#include <mqtt/async_client.h>

namespace huayan {
namespace realtime {

// ── Internal callback adapter for paho-mqtt-cpp ─────────────────

namespace {

class ForwarderCallback : public virtual mqtt::callback {
public:
    ForwarderCallback(Forwarder& fwd) : fwd_(fwd) {}

    void connected(const std::string& /*cause*/) override
    {
        fwd_.onConnected();
    }

    void connection_lost(const std::string& cause) override
    {
        fwd_.onConnectionLost(cause);
    }

    void message_arrived(mqtt::const_message_ptr msg) override
    {
        if (msg) {
            fwd_.onMessageArrived(msg->get_topic(), msg->to_string());
        }
    }

    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override
    {
        // No-op for now.
    }

private:
    Forwarder& fwd_;
};

} // anonymous namespace

// ── Forwarder public API ────────────────────────────────────────

Forwarder::Forwarder(const std::string& brokerUri, const std::string& clientId)
    : brokerUri_(brokerUri)
    , clientId_(clientId)
{
    client_ = std::make_unique<mqtt::async_client>(brokerUri_, clientId_);
    callback_ = std::make_shared<ForwarderCallback>(*this);
    client_->set_callback(*callback_);

    auto opts = mqtt::connect_options_builder()
        .keep_alive_interval(std::chrono::seconds(20))
        .clean_session(true)
        .automatic_reconnect(true)
        .finalize();
    connectOpts_ = std::make_unique<mqtt::connect_options>(opts);
}

Forwarder::~Forwarder()
{
    disconnect();
}

bool Forwarder::connect()
{
    auto log = spdlog::get("realtime");
    try {
        client_->connect(*connectOpts_)->wait();
        connected_.store(true, std::memory_order_release);
        reconnectDelaySec_ = BASE_RECONNECT_DELAY_SEC;
        if (log) log->info("[Forwarder] Connected to {}", brokerUri_);
        return true;
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Forwarder] Connect failed: {}", e.what());
        connected_.store(false, std::memory_order_release);
        return false;
    }
}

void Forwarder::disconnect()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    auto log = spdlog::get("realtime");
    try {
        client_->disconnect()->wait();
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Forwarder] Disconnect error: {}", e.what());
    }
    connected_.store(false, std::memory_order_release);
}

void Forwarder::publishTag(const std::string& area,
                           const std::string& device,
                           const std::string& tag,
                           const std::string& jsonPayload)
{
    if (!connected_.load(std::memory_order_acquire)) return;
    auto log = spdlog::get("realtime");

    std::string topic = "huayan/v1/tags/" + area + "/" + device + "/" + tag;
    try {
        client_->publish(topic, jsonPayload, 1, false)->wait();
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Forwarder] Publish error on {}: {}", topic, e.what());
    }
}

void Forwarder::subscribe(const std::string& topicFilter, int qos)
{
    auto log = spdlog::get("realtime");
    try {
        client_->subscribe(topicFilter, qos)->wait();
        if (log) log->info("[Forwarder] Subscribed to {} (qos={})", topicFilter, qos);
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Forwarder] Subscribe error: {}", e.what());
    }
}

void Forwarder::setMessageCallback(MessageCallback cb)
{
    messageCallback_ = std::move(cb);
}

void Forwarder::setConnectionCallback(ConnectionCallback cb)
{
    connectionCallback_ = std::move(cb);
}

// ── Internal callbacks ──────────────────────────────────────────

void Forwarder::onConnected()
{
    auto log = spdlog::get("realtime");
    connected_.store(true, std::memory_order_release);
    reconnectDelaySec_ = BASE_RECONNECT_DELAY_SEC;
    if (log) log->info("[Forwarder] Connection established.");
    if (connectionCallback_) connectionCallback_(true);
}

void Forwarder::onConnectionLost(const std::string& cause)
{
    auto log = spdlog::get("realtime");
    connected_.store(false, std::memory_order_release);
    if (log) log->error("[Forwarder] Connection lost: {}", cause);
    if (connectionCallback_) connectionCallback_(false);

    // Exponential backoff reconnect.
    if (log) log->info("[Forwarder] Reconnecting in {}s...", reconnectDelaySec_);
    std::this_thread::sleep_for(std::chrono::seconds(reconnectDelaySec_));

    try {
        client_->reconnect();
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Forwarder] Reconnect failed: {}", e.what());
        reconnectDelaySec_ = std::min(reconnectDelaySec_ * 2, MAX_RECONNECT_DELAY_SEC);
    }
}

void Forwarder::onMessageArrived(const std::string& topic, const std::string& payload)
{
    if (messageCallback_) {
        messageCallback_(topic, payload);
    }
}

} // namespace realtime
} // namespace huayan
