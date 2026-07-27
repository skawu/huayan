#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <MQTTClient.h>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::adapter {

struct MqttConnection {
    MQTTClient     client{nullptr};
    std::string    address;
    std::string    clientId;
};

class MqttRepository {
public:
    domain::adapter::MqttBroker addBroker(const domain::adapter::MqttBroker& b);
    domain::adapter::MqttTopic addTopic(const domain::adapter::MqttTopic& t);
    void publish(const domain::adapter::MqttMessage& m);
    std::vector<domain::adapter::MqttMessage> getMessages(std::string_view topicId) const;
    domain::adapter::AdapterStatus getStatus(std::string_view brokerId) const;
    domain::adapter::AdapterStatus connect(std::string_view brokerId);
    domain::adapter::AdapterStatus disconnect(std::string_view brokerId);
    static std::string makeId(std::string_view p);
    static int64_t nowSec();

private:
    static int  msgArrived(void* context, char* topicName, int topicLen,
                           MQTTClient_message* msg);
    static void connLost(void* context, char* cause);
    void storeMessage(std::string_view topic, const void* payload, int len);

    // recursive_mutex：connect 等方法持锁期间会调用同样加锁的 getStatus，
    // std::mutex 会触发递归加锁（MSVC Debug 抛 resource_deadlock_would_occur），同 #886。
    mutable std::recursive_mutex m_mutex;
    std::map<std::string, domain::adapter::MqttBroker> m_brokers;
    std::map<std::string, domain::adapter::MqttTopic> m_topics;
    std::map<std::string, std::vector<domain::adapter::MqttMessage>> m_messages;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;
    std::map<std::string, MqttConnection> m_connections;   // brokerId → 真实连接
    std::map<std::string, std::string> m_topicNameToId;     // topic 名称 → topicId
};

}  // namespace huayan::infrastructure::adapter
