#include "DiscoveryService.h"

#include <chrono>
#include <cstring>
#include <sstream>
#include <thread>

#include <spdlog/spdlog.h>
#include <mqtt/async_client.h>

namespace huayan {
namespace realtime {

// ── Internal callback adapter ────────────────────────────────────

namespace {

class DiscoveryCallback : public virtual mqtt::callback {
public:
    DiscoveryCallback(DiscoveryService& svc) : svc_(svc) {}

    void connected(const std::string& /*cause*/) override
    {
        svc_.onConnected();
    }

    void connection_lost(const std::string& cause) override
    {
        svc_.onConnectionLost(cause);
    }

    void message_arrived(mqtt::const_message_ptr msg) override
    {
        if (msg) {
            svc_.onMessageArrived(msg->get_topic(), msg->to_string());
        }
    }

    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override {}

private:
    DiscoveryService& svc_;
};

} // anonymous namespace

// ── DiscoveryService public API ──────────────────────────────────

DiscoveryService::DiscoveryService(const std::string& brokerUri,
                                   const std::string& clientId,
                                   const std::string& serviceName,
                                   const std::string& version)
    : brokerUri_(brokerUri)
    , clientId_(clientId)
    , serviceName_(serviceName)
    , version_(version)
    , heartbeatTopic_("_sys/discovery/" + serviceName)
    , healthTopic_("_sys/health/" + serviceName)
{
    client_ = std::make_unique<mqtt::async_client>(brokerUri_, clientId_);
    callback_ = std::make_shared<DiscoveryCallback>(*this);
    client_->set_callback(*callback_);

    auto opts = mqtt::connect_options_builder()
        .keep_alive_interval(std::chrono::seconds(20))
        .clean_session(true)
        .automatic_reconnect(true)
        .finalize();
    connectOpts_ = std::make_unique<mqtt::connect_options>(opts);
}

DiscoveryService::~DiscoveryService()
{
    disconnect();
}

bool DiscoveryService::connect(int maxRetries, int retryDelayMs)
{
    auto log = spdlog::get("realtime");
    startTime_ = std::chrono::steady_clock::now();
    int attempt = 0;

    while (maxRetries <= 0 || attempt < maxRetries) {
        ++attempt;
        try {
            client_->connect(*connectOpts_)->wait();
            connected_.store(true, std::memory_order_release);
            if (log) log->info("[Discovery] Connected to {} (attempt {})", brokerUri_, attempt);

            // Publish initial heartbeat immediately.
            publishHeartbeat();

            // Subscribe to health check topic.
            client_->subscribe(healthTopic_, 1)->wait();
            if (log) log->info("[Discovery] Subscribed to {}", healthTopic_);

            return true;
        } catch (const mqtt::exception& e) {
            if (log) log->error("[Discovery] Connect attempt {} failed: {}", attempt, e.what());

            if (maxRetries > 0 && attempt >= maxRetries) {
                if (log) log->error("[Discovery] Exhausted {} retries. Giving up.", maxRetries);
                return false;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(retryDelayMs));
        }
    }

    return false;
}

void DiscoveryService::disconnect()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    auto log = spdlog::get("realtime");
    try {
        client_->disconnect()->wait();
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Discovery] Disconnect error: {}", e.what());
    }
    connected_.store(false, std::memory_order_release);
}

void DiscoveryService::publishHeartbeat()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    auto log = spdlog::get("realtime");

    std::string payload = buildHeartbeatPayload();
    try {
        client_->publish(heartbeatTopic_, payload, 1, false)->wait();
        if (log) log->info("[Discovery] Heartbeat published on {}", heartbeatTopic_);
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Discovery] Heartbeat publish failed: {}", e.what());
    }
}

std::string DiscoveryService::heartbeatTopic() const
{
    return heartbeatTopic_;
}

void DiscoveryService::setHealthCallback(HealthCallback cb)
{
    healthCallback_ = std::move(cb);
}

std::string DiscoveryService::healthTopic() const
{
    return healthTopic_;
}

void DiscoveryService::setStatus(ServiceStatus status)
{
    status_.store(status, std::memory_order_release);
}

long DiscoveryService::uptimeSec() const
{
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now - startTime_).count();
}

// ── MQTT callbacks ───────────────────────────────────────────────

void DiscoveryService::onConnected()
{
    auto log = spdlog::get("realtime");
    connected_.store(true, std::memory_order_release);
    if (log) log->info("[Discovery] Connection established.");

    // Re-subscribe on reconnect.
    try {
        client_->subscribe(healthTopic_, 1)->wait();
    } catch (const mqtt::exception& e) {
        if (log) log->error("[Discovery] Re-subscribe failed: {}", e.what());
    }
}

void DiscoveryService::onConnectionLost(const std::string& cause)
{
    auto log = spdlog::get("realtime");
    connected_.store(false, std::memory_order_release);
    if (log) log->error("[Discovery] Connection lost: {}", cause);
}

void DiscoveryService::onMessageArrived(const std::string& topic,
                                        const std::string& /*payload*/)
{
    auto log = spdlog::get("realtime");
    // Handle health check requests.
    if (topic == healthTopic_) {
        std::string response = buildHealthResponse();
        try {
            client_->publish(topic, response, 1, false)->wait();
            if (log) log->info("[Discovery] Health response published on {}", topic);
        } catch (const mqtt::exception& e) {
            if (log) log->error("[Discovery] Health response failed: {}", e.what());
        }
    }
}

// ── JSON builders ────────────────────────────────────────────────

std::string DiscoveryService::buildHeartbeatPayload() const
{
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{"
         << "\"name\":\"" << serviceName_ << "\","
         << "\"version\":\"" << version_ << "\","
         << "\"status\":\""
         << (status_.load(std::memory_order_acquire) == ServiceStatus::Ok ? "ok" : "degraded")
         << "\","
         << "\"timestamp\":" << now << ","
         << "\"health_endpoint\":\"_sys/health/" << serviceName_ << "\""
         << "}";
    return json.str();
}

std::string DiscoveryService::buildHealthResponse() const
{
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // If a custom health callback is set, use it.
    if (healthCallback_) {
        return healthCallback_();
    }

    std::ostringstream json;
    json << "{"
         << "\"status\":\""
         << (status_.load(std::memory_order_acquire) == ServiceStatus::Ok ? "ok" : "degraded")
         << "\","
         << "\"uptime\":" << uptimeSec() << ","
         << "\"version\":\"" << version_ << "\","
         << "\"timestamp\":" << now
         << "}";
    return json.str();
}

} // namespace realtime
} // namespace huayan
