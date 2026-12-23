#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <MQTTClient.h>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::adapter {

class MqttRepository {
public:
    explicit MqttRepository(size_t maxMessagesPerTopic = 0) : m_maxMessagesPerTopic(maxMessagesPerTopic) {}
    ~MqttRepository();
    MqttRepository(const MqttRepository&) = delete;
    MqttRepository& operator=(const MqttRepository&) = delete;
    domain::adapter::MqttBroker addBroker(const domain::adapter::MqttBroker& b);
    domain::adapter::MqttTopic addTopic(const domain::adapter::MqttTopic& t);
    void publish(const domain::adapter::MqttMessage& m);
    std::vector<domain::adapter::MqttMessage> getMessages(std::string_view topicId) const;
    std::optional<domain::adapter::MqttMessage> latestBrokerObservation(std::string_view topicId) const;
    domain::adapter::AdapterStatus getStatus(std::string_view brokerId) const;
    domain::adapter::AdapterStatus connect(std::string_view brokerId);
    domain::adapter::AdapterStatus disconnect(std::string_view brokerId);
    static std::string makeId(std::string_view p);
    static int64_t nowSec();

private:
    struct ConnectionContext {
        MqttRepository* repository;
        std::string brokerId;
    };
    struct MqttConnection {
        MQTTClient client{nullptr};
        std::shared_ptr<ConnectionContext> context;
    };
    static int  msgArrived(void* context, char* topicName, int topicLen,
                           MQTTClient_message* msg);
    static void connLost(void* context, char* cause);
    void storeMessage(const ConnectionContext& context, std::string_view topic,
                      const void* payload, int len, bool retained);
    void connectionLost(const ConnectionContext& context);
    // Caller holds transport mutex. Invalidate callback identity before
    // disconnect/destroy; no state mutex may be held across a Paho call.
    void closeTransport(const std::string& brokerId);
    void setError(const std::string& brokerId, std::string detail);
    void appendMessageLocked(domain::adapter::MqttMessage message);

    const size_t m_maxMessagesPerTopic;
    mutable std::mutex m_mutex; // topic definitions, status and observations
    std::mutex m_transportMutex; // serializes synchronous Paho operations
    std::map<std::string, domain::adapter::MqttBroker> m_brokers;
    std::map<std::string, domain::adapter::MqttTopic> m_topics;
    std::map<std::string, std::vector<domain::adapter::MqttMessage>> m_messages;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;
    std::map<std::string, MqttConnection> m_connections; // protected by transport mutex
    std::map<std::string, const ConnectionContext*> m_activeContexts; // protected by state mutex
};

}  // namespace huayan::infrastructure::adapter
