#include "MqttServiceImpl.h"
namespace huayan::infrastructure::adapter {
auto MqttServiceImpl::addBroker(std::string_view host,int port)->domain::adapter::MqttBroker{domain::adapter::MqttBroker b;b.host=host;b.port=port;return m_repo->addBroker(b);}
auto MqttServiceImpl::subscribe(std::string_view bid,std::string_view topic,int qos)->domain::adapter::MqttTopic{domain::adapter::MqttTopic t;t.brokerId=std::string(bid);t.topic=std::string(topic);t.qos=qos;t.direction="sub";return m_repo->addTopic(t);}
void MqttServiceImpl::publish(std::string_view tid,std::string_view payload){domain::adapter::MqttMessage m;m.topicId=std::string(tid);m.payload=payload;m_repo->publish(m);}
auto MqttServiceImpl::messages(std::string_view tid)const->std::vector<domain::adapter::MqttMessage>{return m_repo->getMessages(tid);}
auto MqttServiceImpl::status(std::string_view bid)const->domain::adapter::AdapterStatus{return m_repo->getStatus(bid);}
void MqttServiceImpl::connect(std::string_view bid){m_repo->connect(bid);}
auto MqttServiceImpl::disconnect(std::string_view bid)->domain::adapter::AdapterStatus{return m_repo->disconnect(bid);}
}
