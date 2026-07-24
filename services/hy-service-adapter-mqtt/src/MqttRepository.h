#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::adapter {

class MqttRepository {
public:
    domain::adapter::MqttBroker addBroker(const domain::adapter::MqttBroker& b);
    domain::adapter::MqttTopic addTopic(const domain::adapter::MqttTopic& t);
    void publish(const domain::adapter::MqttMessage& m);
    std::vector<domain::adapter::MqttMessage> getMessages(std::string_view topicId) const;
    domain::adapter::AdapterStatus getStatus(std::string_view brokerId) const;
    void setConnected(std::string_view brokerId, bool ok);
    static std::string makeId(std::string_view p);
    static int64_t nowSec();

private:
    mutable std::mutex m_mutex;
    std::map<std::string, domain::adapter::MqttBroker> m_brokers;
    std::map<std::string, domain::adapter::MqttTopic> m_topics;
    std::map<std::string, std::vector<domain::adapter::MqttMessage>> m_messages;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;
};

}  // namespace huayan::infrastructure::adapter
