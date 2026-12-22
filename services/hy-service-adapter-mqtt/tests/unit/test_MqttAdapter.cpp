#include "MqttRepository.h"
#include "MqttServiceImpl.h"
#include <huayan/domain/adapter/AdapterModels.h>
#include <cassert>
#include <iostream>
#include <memory>
#include <algorithm>
#include <chrono>
#include <thread>
using namespace huayan::domain::adapter;
using namespace huayan::infrastructure::adapter;
static int p=0,f=0;
#define C(c,m)do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)
namespace {
bool waitForRemote(MqttRepository& repo, const std::string& id, std::string_view payload) {
    for (int n = 0; n < 100; ++n) {
        const auto samples = repo.getMessages(id);
        if (std::any_of(samples.begin(), samples.end(), [&](const MqttMessage& value) {
            return value.origin == MqttMessageOrigin::BrokerObservation && value.payload == payload;
        })) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return false;
}

int twoBrokers(int portA, int portB, bool brokerLoss) {
    if (portA <= 0 || portB <= 0 || portA > 65535 || portB > 65535 || portA == portB) return 2;
    MqttRepository reader, writer;
    const auto add = [](MqttRepository& repo, const std::string& id, const int port) {
        MqttBroker broker;
        broker.brokerId = id;
        broker.host = "127.0.0.1";
        broker.port = port;
        return repo.addBroker(broker);
    };
    const auto registerTopic = [](MqttRepository& repo, const std::string& broker, const std::string& id,
                                  const std::string& direction) {
        MqttTopic topic;
        topic.brokerId = broker;
        topic.topicId = id;
        topic.topic = "huayan/diagnosis/temperature";
        topic.qos = 1;
        topic.direction = direction;
        return repo.addTopic(topic);
    };
    add(reader, "reader-A", portA);
    add(reader, "reader-B", portB);
    add(writer, "writer-A", portA);
    add(writer, "writer-B", portB);
    auto a = registerTopic(reader, "reader-A", "point-A", "sub");
    auto b = registerTopic(reader, "reader-B", "point-B", "sub");
    auto wa = registerTopic(writer, "writer-A", "publish-A", "pub");
    auto wb = registerTopic(writer, "writer-B", "publish-B", "pub");
    C(!a.topicId.empty() && !b.topicId.empty(), "same topic can be registered to distinct sources");
    C(reader.connect("reader-A").state == ConnectionState::connected, "actual broker A connected");
    C(reader.connect("reader-B").state == ConnectionState::connected, "actual broker B connected");
    C(writer.connect("writer-A").state == ConnectionState::connected, "independent publisher A connected");
    C(writer.connect("writer-B").state == ConnectionState::connected, "independent publisher B connected");
    if (f) return 1;

    auto publish = [&](const std::string& id, const std::string& payload) {
        MqttMessage message;
        message.topicId = id;
        message.payload = payload;
        writer.publish(message);
    };
    publish(wa.topicId, "11.25");
    publish(wb.topicId, "29.75");
    C(waitForRemote(reader, a.topicId, "11.25"), "real source A observed its own value");
    C(waitForRemote(reader, b.topicId, "29.75"), "real source B observed its own value");
    const auto as = reader.getMessages(a.topicId);
    const auto bs = reader.getMessages(b.topicId);
    auto sourceMatches = [](const std::vector<MqttMessage>& observations,
                            const std::string& broker, const std::string& value) {
        return !observations.empty() && std::all_of(observations.begin(), observations.end(),
            [&](const MqttMessage& msg) {
                return msg.brokerId == broker && msg.topic == "huayan/diagnosis/temperature"
                    && msg.origin == MqttMessageOrigin::BrokerObservation
                    && msg.payload == value && msg.timestamp > 0;
            });
    };
    C(sourceMatches(as, "reader-A", "11.25"), "no same-topic data crosses into source A");
    C(sourceMatches(bs, "reader-B", "29.75"), "no same-topic data crosses into source B");
    const auto cache = writer.getMessages(wa.topicId);
    C(!cache.empty() && cache.front().origin == MqttMessageOrigin::LocalCache,
      "local publish cache is explicitly not a broker observation");

    C(reader.disconnect("reader-A").state == ConnectionState::disconnected,
      "disconnect only source A");
    C(reader.getStatus("reader-B").state == ConnectionState::connected,
      "source B connection remains connected");
    publish(wb.topicId, "37.5");
    C(waitForRemote(reader, b.topicId, "37.5"), "source B remains live after A disconnect");
    C(reader.connect("reader-A").state == ConnectionState::connected, "source A reconnects");
    C(reader.getMessages(a.topicId).empty(), "new connection does not expose stale old observations");
    publish(wa.topicId, "18.0");
    C(waitForRemote(reader, a.topicId, "18.0"), "source A observes new session value");
    auto retarget = a;
    retarget.brokerId = "reader-B";
    C(reader.addTopic(retarget).topicId.empty(), "stable point identity cannot silently retarget");
    if (brokerLoss) {
        // The optional isolated test launcher stops only broker A after this marker.
        std::cout << "READY_FOR_BROKER_LOSS" << std::endl;
        for (int n = 0; n < 250 && reader.getStatus("reader-A").state != ConnectionState::error; ++n)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        C(reader.getStatus("reader-A").state == ConnectionState::error, "unexpected loss invalidates only A");
        C(reader.getStatus("reader-B").state == ConnectionState::connected, "unexpected A loss does not poison B");
        publish(wb.topicId, "44.0");
        C(waitForRemote(reader, b.topicId, "44.0"), "B still receives real traffic after A broker stops");
    }
    std::cout << "two-broker MQTT real-isolation tests: " << p << " PASS, " << f << " FAIL\n";
    return f ? 1 : 0;
}
}

int main(int argc, char** argv){
    if ((argc == 4 || argc == 5) && std::string_view(argv[1]) == "--two-brokers")
        return twoBrokers(std::stoi(argv[2]), std::stoi(argv[3]),
                          argc == 5 && std::string_view(argv[4]) == "--broker-loss");
    auto r=std::make_shared<MqttRepository>();MqttServiceImpl s(r);
    auto brk=s.addBroker("mqtt://127.0.0.1",1);
    C(!brk.brokerId.empty(),"broker added");
    C(s.status(brk.brokerId).state==ConnectionState::disconnected,"initial disconnected");

    // 注：s.connect() 需要真实 MQTT broker，单元测试跳过网络；
    // 无 broker 时 connect 应在 3s 内失败并返回 error 状态
    s.connect(brk.brokerId);
    C(s.status(brk.brokerId).state==ConnectionState::error,"connect failed without broker (no hang)");

    // 回归：connect 未知 brokerId 会在持锁下调 getStatus，
    // std::mutex 时递归加锁必崩（resource_deadlock_would_occur），recursive_mutex 后应正常返回
    auto unknown=r->connect("no-such-broker");
    C(unknown.state==ConnectionState::disconnected,"connect unknown broker no recursive-lock crash");

    // 订阅 + 发布（本地消息缓存路径，无需 broker）
    auto top=s.subscribe(brk.brokerId,"huayan/inst1/temperature",1);
    C(!top.topicId.empty(),"topic subbed");
    s.publish(top.topicId,R"({"val":42.0})");
    s.publish(top.topicId,R"({"val":43.0})");
    auto msgs=s.messages(top.topicId);
    C(msgs.size()==2,"2 messages cached");
    C(msgs.size() == 2 && msgs[0].payload.find("42")!=std::string::npos,"msg1 42");
    C(msgs.size() == 2 && msgs[0].origin == MqttMessageOrigin::LocalCache &&
      msgs[0].brokerId == brk.brokerId && msgs[0].topic == top.topic,"cache provenance explicit");

    // 断开（无连接时为幂等 no-op）
    auto st=s.disconnect(brk.brokerId);
    C(st.state==ConnectionState::disconnected,"disconnect idempotent");

    std::cout<<"MQTT adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;return f>0?1:0;
}
