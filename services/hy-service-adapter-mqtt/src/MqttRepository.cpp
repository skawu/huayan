#include "MqttRepository.h"
#include <chrono>
#include <random>
#include <sstream>

using namespace huayan::domain::adapter;

namespace huayan::infrastructure::adapter {

int64_t MqttRepository::nowSec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string MqttRepository::makeId(std::string_view p) {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream os;
    os << p << "_" << std::hex << rng();
    return os.str();
}

namespace {
// 由 broker 配置构造 paho 需要的 "tcp://host:port" 地址
std::string buildAddress(const MqttBroker& b) {
    std::string a = b.host;
    if (a.rfind("mqtt://", 0) == 0) a.replace(0, 7, "tcp://");
    auto pos = a.find("://");
    if (pos == std::string::npos) {
        return "tcp://" + a + ":" + std::to_string(b.port);
    }
    std::string after = a.substr(pos + 3);
    if (after.find(':') == std::string::npos) {
        a += ":" + std::to_string(b.port);
    }
    return a;
}
}  // namespace

MqttRepository::~MqttRepository() {
    std::lock_guard lock(m_transportMutex);
    while (!m_connections.empty()) closeTransport(m_connections.begin()->first);
}

void MqttRepository::closeTransport(const std::string& brokerId) {
    // Invalidate while the context still exists; a delayed callback cannot
    // affect the same broker ID after reconnect or a different broker.
    {
        std::lock_guard lock(m_mutex);
        m_activeContexts.erase(brokerId);
    }
    auto it = m_connections.find(brokerId);
    if (it == m_connections.end()) return;
    if (it->second.client) {
        if (MQTTClient_isConnected(it->second.client))
            MQTTClient_disconnect(it->second.client, 1000);
        MQTTClient_destroy(&it->second.client);
    }
    m_connections.erase(it);
}

void MqttRepository::setError(const std::string& brokerId, std::string detail) {
    std::lock_guard lock(m_mutex);
    auto& status = m_status[brokerId];
    status.adapterId = brokerId;
    status.state = ConnectionState::error;
    ++status.errorCount;
    status.detail = std::move(detail);
}

MqttBroker MqttRepository::addBroker(const MqttBroker& b) {
    std::lock_guard transport(m_transportMutex);
    auto br = b;
    br.brokerId = br.brokerId.empty() ? makeId("brk") : br.brokerId;
    bool changed = false;
    {
        std::lock_guard lock(m_mutex);
        const auto it = m_brokers.find(br.brokerId);
        if (it != m_brokers.end()) {
            changed = it->second.host != br.host || it->second.port != br.port ||
                      it->second.clientId != br.clientId;
        }
    }
    if (changed) closeTransport(br.brokerId);
    std::lock_guard lock(m_mutex);
    m_brokers[br.brokerId] = br;
    auto& status = m_status[br.brokerId];
    status.adapterId = br.brokerId;
    if (changed) {
        status.state = ConnectionState::disconnected;
        status.detail.clear();
        // Samples from the previous endpoint cannot be evidence for the new one.
        for (const auto& [id, topic] : m_topics)
            if (topic.brokerId == br.brokerId) m_messages.erase(id);
    }
    return br;
}

MqttTopic MqttRepository::addTopic(const MqttTopic& t) {
    std::lock_guard transport(m_transportMutex);
    auto tp = t;
    tp.topicId = tp.topicId.empty() ? makeId("topic") : tp.topicId;
    {
        std::lock_guard lock(m_mutex);
        if (!m_brokers.contains(tp.brokerId) || tp.topic.empty() ||
            tp.qos < 0 || tp.qos > 2) return {};
        const auto old = m_topics.find(tp.topicId);
        if (old != m_topics.end() &&
            (old->second.brokerId != tp.brokerId || old->second.topic != tp.topic))
            return {}; // stable identity cannot be retargeted implicitly
        m_topics[tp.topicId] = tp;
    }
    const auto connection = m_connections.find(tp.brokerId);
    if (tp.direction == "sub" && connection != m_connections.end() &&
        MQTTClient_isConnected(connection->second.client) &&
        MQTTClient_subscribe(connection->second.client, tp.topic.c_str(), tp.qos)
            != MQTTCLIENT_SUCCESS) {
        closeTransport(tp.brokerId);
        setError(tp.brokerId, "subscribe failed");
    }
    return tp;
}

AdapterStatus MqttRepository::connect(std::string_view brokerId) {
    std::lock_guard transport(m_transportMutex);
    const std::string id(brokerId);
    MqttBroker br;
    std::vector<MqttTopic> subscriptions;
    {
        std::lock_guard lock(m_mutex);
        const auto it = m_brokers.find(id);
        if (it == m_brokers.end()) return AdapterStatus{id, ConnectionState::disconnected, {}, 0, 0};
        br = it->second;
        for (const auto& [topicId, topic] : m_topics)
            if (topic.brokerId == id && topic.direction == "sub")
                subscriptions.push_back(topic);
    }
    const auto existing = m_connections.find(id);
    if (existing != m_connections.end() &&
        MQTTClient_isConnected(existing->second.client) &&
        getStatus(id).state == ConnectionState::connected) return getStatus(id);
    closeTransport(id);
    {
        std::lock_guard lock(m_mutex);
        auto& status = m_status[id];
        status.adapterId = id;
        status.state = ConnectionState::connecting;
        status.detail.clear();
        // Reconnect starts a new observation window; old samples are not current.
        for (const auto& [topicId, topic] : m_topics)
            if (topic.brokerId == id) m_messages.erase(topicId);
    }

    MqttConnection conn;
    conn.context = std::make_shared<ConnectionContext>(ConnectionContext{this, id});
    const auto address = buildAddress(br);
    const auto clientId = br.clientId.empty() ? ("huayan-" + br.brokerId) : br.clientId;
    int rc = MQTTClient_create(&conn.client, address.c_str(), clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTCLIENT_SUCCESS) {
        setError(id, "MQTTClient_create failed");
        return getStatus(id);
    }
    m_connections.emplace(id, std::move(conn));
    auto& active = m_connections.at(id);
    {
        std::lock_guard lock(m_mutex);
        m_activeContexts[id] = active.context.get();
    }
    rc = MQTTClient_setCallbacks(active.client, active.context.get(), connLost, msgArrived, nullptr);
    if (rc == MQTTCLIENT_SUCCESS)
        rc = MQTTClient_setCommandTimeout(active.client, 5000);
    if (rc == MQTTCLIENT_SUCCESS) {
        MQTTClient_connectOptions opts = MQTTClient_connectOptions_initializer;
        opts.connectTimeout = 3;
        opts.keepAliveInterval = 20;
        rc = MQTTClient_connect(active.client, &opts);
    }
    if (rc != MQTTCLIENT_SUCCESS) {
        closeTransport(id);
        setError(id, "connect failed (no broker / refused)");
        return getStatus(id);
    }
    for (const auto& topic : subscriptions) {
        if (MQTTClient_subscribe(active.client, topic.topic.c_str(), topic.qos)
            != MQTTCLIENT_SUCCESS) {
            closeTransport(id);
            setError(id, "subscribe failed");
            return getStatus(id);
        }
    }
    {
        std::lock_guard lock(m_mutex);
        auto& status = m_status[id];
        // A loss callback racing the initial handshake always wins.
        if (status.state == ConnectionState::connecting) {
            status.state = ConnectionState::connected;
            status.lastConnected = nowSec();
            status.detail.clear();
        }
    }
    return getStatus(id);
}

AdapterStatus MqttRepository::disconnect(std::string_view brokerId) {
    std::lock_guard transport(m_transportMutex);
    const std::string id(brokerId);
    closeTransport(id);
    std::lock_guard lock(m_mutex);
    auto& status = m_status[id];
    status.state = ConnectionState::disconnected;
    status.adapterId = id;
    status.detail.clear();
    return status;
}

void MqttRepository::publish(const MqttMessage& m) {
    std::lock_guard transport(m_transportMutex);
    MqttTopic topic;
    MqttMessage msg = m;
    {
        std::lock_guard lock(m_mutex);
        const auto tit = m_topics.find(m.topicId);
        if (tit == m_topics.end()) return;
        topic = tit->second;
        msg.timestamp = nowSec();
        msg.brokerId = topic.brokerId;
        msg.topic = topic.topic;
        msg.origin = MqttMessageOrigin::LocalCache;
        msg.retained = false;
        appendMessageLocked(msg);
    }
    const auto connection = m_connections.find(topic.brokerId);
    if (connection == m_connections.end() || !MQTTClient_isConnected(connection->second.client))
        return;
    MQTTClient_message pub = MQTTClient_message_initializer;
    pub.payload = const_cast<char*>(msg.payload.data());
    pub.payloadlen = static_cast<int>(msg.payload.size());
    pub.qos = topic.qos;
    MQTTClient_deliveryToken token;
    if (MQTTClient_publishMessage(connection->second.client, topic.topic.c_str(), &pub, &token)
        != MQTTCLIENT_SUCCESS)
        setError(topic.brokerId, "publish failed");
}

void MqttRepository::appendMessageLocked(MqttMessage message) {
    auto& history = m_messages[message.topicId];
    if (m_maxMessagesPerTopic && history.size() >= m_maxMessagesPerTopic)
        history.erase(history.begin(), history.begin() +
            static_cast<std::ptrdiff_t>(history.size() - m_maxMessagesPerTopic + 1));
    history.push_back(std::move(message));
}

std::optional<MqttMessage> MqttRepository::latestBrokerObservation(std::string_view tid) const {
    std::lock_guard lock(m_mutex);
    const auto topic = m_topics.find(std::string(tid));
    if (topic == m_topics.end()) return std::nullopt;
    const auto status = m_status.find(topic->second.brokerId);
    if (status == m_status.end() || status->second.state != ConnectionState::connected ||
        !m_activeContexts.contains(topic->second.brokerId)) return std::nullopt;
    const auto it = m_messages.find(std::string(tid));
    if (it == m_messages.end()) return std::nullopt;
    for (auto sample = it->second.rbegin(); sample != it->second.rend(); ++sample)
        if (sample->origin == MqttMessageOrigin::BrokerObservation) return *sample;
    return std::nullopt;
}

std::vector<MqttMessage> MqttRepository::getMessages(std::string_view tid) const {
    std::lock_guard lock(m_mutex);
    const auto it = m_messages.find(std::string(tid));
    return it != m_messages.end() ? it->second : std::vector<MqttMessage>{};
}

AdapterStatus MqttRepository::getStatus(std::string_view bid) const {
    std::lock_guard lock(m_mutex);
    const auto it = m_status.find(std::string(bid));
    return it != m_status.end() ? it->second : AdapterStatus{std::string(bid), ConnectionState::disconnected, {}, 0, 0};
}

void MqttRepository::storeMessage(const ConnectionContext& context,
                                  std::string_view topic, const void* payload,
                                  int len, bool retained) {
    if (len < 0 || (len > 0 && !payload)) return;
    std::lock_guard lock(m_mutex);
    const auto active = m_activeContexts.find(context.brokerId);
    if (active == m_activeContexts.end() || active->second != &context) return;
    // Exact topic alone is not a global identity: match the broker captured
    // by this connection's callback context, then its registered topic IDs.
    for (const auto& [id, registration] : m_topics) {
        if (registration.brokerId != context.brokerId ||
            registration.topic != topic || registration.direction != "sub") continue;
        MqttMessage msg;
        msg.topicId = id;
        if (len > 0) msg.payload.assign(static_cast<const char*>(payload), static_cast<size_t>(len));
        msg.timestamp = nowSec();
        msg.brokerId = context.brokerId;
        msg.topic = registration.topic;
        msg.origin = MqttMessageOrigin::BrokerObservation;
        msg.retained = retained;
        appendMessageLocked(std::move(msg));
    }
}

int MqttRepository::msgArrived(void* context, char* topicName, int topicLen,
                               MQTTClient_message* msg) {
    auto* source = static_cast<ConnectionContext*>(context);
    if (source && topicName && msg) {
        const auto topic = topicLen > 0
            ? std::string_view(topicName, static_cast<size_t>(topicLen)) : std::string_view(topicName);
        source->repository->storeMessage(*source, topic, msg->payload, msg->payloadlen,
                                         msg->retained != 0);
    }
    MQTTClient_freeMessage(&msg);
    MQTTClient_free(topicName);
    return 1;
}

void MqttRepository::connectionLost(const ConnectionContext& context) {
    std::lock_guard lock(m_mutex);
    const auto active = m_activeContexts.find(context.brokerId);
    if (active == m_activeContexts.end() || active->second != &context) return;
    // Invalidate observations immediately on a loss, even before the
    // transport owner has destroyed the old Paho handle.
    m_activeContexts.erase(active);
    auto& status = m_status[context.brokerId];
    status.state = ConnectionState::error;
    status.detail = "broker connection lost";
    ++status.errorCount;
}

void MqttRepository::connLost(void* context, char* cause) {
    auto* source = static_cast<ConnectionContext*>(context);
    if (source) source->repository->connectionLost(*source);
    // Paho documents cause as currently NULL; it does not transfer ownership.
    (void)cause;
}

}  // namespace huayan::infrastructure::adapter
