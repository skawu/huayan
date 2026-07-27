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

MqttBroker MqttRepository::addBroker(const MqttBroker& b) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto br = b;
    br.brokerId = br.brokerId.empty() ? makeId("brk") : br.brokerId;
    m_brokers[br.brokerId] = br;
    m_status[br.brokerId].adapterId = br.brokerId;
    return br;
}

MqttTopic MqttRepository::addTopic(const MqttTopic& t) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto tp = t;
    tp.topicId = tp.topicId.empty() ? makeId("topic") : tp.topicId;
    m_topics[tp.topicId] = tp;
    m_topicNameToId[tp.topic] = tp.topicId;
    return tp;
}

AdapterStatus MqttRepository::connect(std::string_view brokerId) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_brokers.find(std::string(brokerId));
    if (it == m_brokers.end()) {
        return getStatus(brokerId);
    }
    const auto& br = it->second;

    MqttConnection conn;
    conn.address   = buildAddress(br);
    conn.clientId = br.clientId.empty() ? ("huayan-" + br.brokerId) : br.clientId;

    int rc = MQTTClient_create(&conn.client, conn.address.c_str(),
                              conn.clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTCLIENT_SUCCESS) {
        m_status[br.brokerId].state     = ConnectionState::error;
        m_status[br.brokerId].adapterId = br.brokerId;
        ++m_status[br.brokerId].errorCount;
        m_status[br.brokerId].detail = "MQTTClient_create failed";
        return m_status[br.brokerId];
    }

    MQTTClient_setCallbacks(conn.client, this, connLost, msgArrived, nullptr);

    MQTTClient_connectOptions opts = MQTTClient_connectOptions_initializer;
    opts.connectTimeout    = 3;     // 秒：无 broker 时快速失败，避免单测挂起
    opts.keepAliveInterval = 20;

    rc = MQTTClient_connect(conn.client, &opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        MQTTClient_destroy(&conn.client);
        m_status[br.brokerId].state     = ConnectionState::error;
        m_status[br.brokerId].adapterId = br.brokerId;
        ++m_status[br.brokerId].errorCount;
        m_status[br.brokerId].detail = "connect failed (no broker / refused)";
        return m_status[br.brokerId];
    }

    m_connections[br.brokerId]        = conn;
    m_status[br.brokerId].state       = ConnectionState::connected;
    m_status[br.brokerId].adapterId   = br.brokerId;
    m_status[br.brokerId].lastConnected = nowSec();
    m_status[br.brokerId].detail.clear();

    // 已注册的订阅在重连后重新订阅
    for (const auto& kv : m_topics) {
        if (kv.second.brokerId == br.brokerId && kv.second.direction == "sub") {
            MQTTClient_subscribe(conn.client, kv.second.topic.c_str(),
                                kv.second.qos);
        }
    }
    return m_status[br.brokerId];
}

AdapterStatus MqttRepository::disconnect(std::string_view brokerId) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_connections.find(std::string(brokerId));
    if (it != m_connections.end() && it->second.client) {
        MQTTClient_disconnect(it->second.client, 1000);
        MQTTClient_destroy(&it->second.client);
        m_connections.erase(it);
    }
    auto& s = m_status[std::string(brokerId)];
    s.state     = ConnectionState::disconnected;
    s.adapterId = std::string(brokerId);
    return s;
}

void MqttRepository::publish(const MqttMessage& m) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto msg = m;
    msg.timestamp = nowSec();
    m_messages[m.topicId].push_back(msg);   // 本地保存，供无 broker 时检索

    auto tit = m_topics.find(m.topicId);
    if (tit != m_topics.end()) {
        auto cit = m_connections.find(tit->second.brokerId);
        if (cit != m_connections.end() && cit->second.client) {
            MQTTClient_message pub = MQTTClient_message_initializer;
            pub.payload     = const_cast<void*>(static_cast<const void*>(msg.payload.data()));
            pub.payloadlen = static_cast<int>(msg.payload.size());
            pub.qos        = tit->second.qos;
            pub.retained   = 0;
            MQTTClient_deliveryToken token;
            MQTTClient_publishMessage(cit->second.client,
                                     tit->second.topic.c_str(), &pub, &token);
        }
    }
}

std::vector<MqttMessage> MqttRepository::getMessages(std::string_view tid) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_messages.find(std::string(tid));
    return it != m_messages.end() ? it->second : std::vector<MqttMessage>{};
}

AdapterStatus MqttRepository::getStatus(std::string_view bid) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_status.find(std::string(bid));
    return it != m_status.end() ? it->second : AdapterStatus{std::string(bid)};
}

// ── 回调 ──

void MqttRepository::storeMessage(std::string_view topic,
                                 const void* payload, int len) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_topicNameToId.find(std::string(topic));
    if (it == m_topicNameToId.end()) return;
    MqttMessage m;
    m.topicId   = it->second;
    m.payload.assign(static_cast<const char*>(payload),
                    static_cast<size_t>(len));
    m.timestamp = nowSec();
    m_messages[m.topicId].push_back(m);
}

int MqttRepository::msgArrived(void* context, char* topicName, int /*topicLen*/,
                               MQTTClient_message* msg) {
    auto* self = static_cast<MqttRepository*>(context);
    if (self && msg) {
        self->storeMessage(topicName, msg->payload, msg->payloadlen);
    }
    MQTTClient_freeMessage(&msg);
    MQTTClient_free(topicName);
    return 1;
}

void MqttRepository::connLost(void* context, char* cause) {
    auto* self = static_cast<MqttRepository*>(context);
    if (self) {
        std::lock_guard<std::recursive_mutex> lock(self->m_mutex);
        for (auto& kv : self->m_status) {
            kv.second.state = ConnectionState::error;
            ++kv.second.errorCount;
        }
    }
    (void)cause;
    if (cause) MQTTClient_free(cause);
}

}  // namespace huayan::infrastructure::adapter
