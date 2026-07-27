#pragma once
#include "MqttRepository.h"
#include <memory>
namespace huayan::infrastructure::adapter {
class MqttServiceImpl {
public:explicit MqttServiceImpl(std::shared_ptr<MqttRepository> r):m_repo(std::move(r)){}
    domain::adapter::MqttBroker addBroker(std::string_view host,int port);
    domain::adapter::MqttTopic subscribe(std::string_view brokerId,std::string_view topic,int qos);
    void publish(std::string_view topicId,std::string_view payload);
    std::vector<domain::adapter::MqttMessage> messages(std::string_view topicId)const;
    domain::adapter::AdapterStatus status(std::string_view brokerId)const;
    void connect(std::string_view brokerId);
    domain::adapter::AdapterStatus disconnect(std::string_view brokerId);
private:std::shared_ptr<MqttRepository> m_repo;
};}
