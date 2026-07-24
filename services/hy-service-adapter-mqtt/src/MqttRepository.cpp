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

MqttBroker MqttRepository::addBroker(const MqttBroker& b) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto br = b;
    br.brokerId = br.brokerId.empty() ? makeId("brk") : br.brokerId;
    m_brokers[br.brokerId] = br;
    m_status[br.brokerId].adapterId = br.brokerId;
    return br;
}

MqttTopic MqttRepository::addTopic(const MqttTopic& t) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto tp = t;
    tp.topicId = tp.topicId.empty() ? makeId("topic") : tp.topicId;
    m_topics[tp.topicId] = tp;
    return tp;
}

void MqttRepository::publish(const MqttMessage& m) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto msg = m;
    msg.timestamp = nowSec();
    m_messages[m.topicId].push_back(msg);
}

std::vector<MqttMessage> MqttRepository::getMessages(std::string_view tid) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_messages.find(std::string(tid));
    return it != m_messages.end() ? it->second : std::vector<MqttMessage>{};
}

AdapterStatus MqttRepository::getStatus(std::string_view bid) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_status.find(std::string(bid));
    return it != m_status.end() ? it->second : AdapterStatus{std::string(bid)};
}

void MqttRepository::setConnected(std::string_view bid, bool ok) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto& s = m_status[std::string(bid)];
    s.state = ok ? ConnectionState::connected : ConnectionState::error;
    if (ok) s.lastConnected = nowSec();
    else ++s.errorCount;
}

}  // namespace huayan::infrastructure::adapter
