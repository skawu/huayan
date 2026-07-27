#include "MqttRepository.h"
#include "MqttServiceImpl.h"
#include <huayan/domain/adapter/AdapterModels.h>
#include <cassert>
#include <iostream>
#include <memory>
using namespace huayan::domain::adapter;
using namespace huayan::infrastructure::adapter;
static int p=0,f=0;
#define C(c,m)do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)
int main(){
    auto r=std::make_shared<MqttRepository>();MqttServiceImpl s(r);
    auto brk=s.addBroker("mqtt://10.0.0.1",1883);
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
    C(msgs[0].payload.find("42")!=std::string::npos,"msg1 42");

    // 断开（无连接时为幂等 no-op）
    auto st=s.disconnect(brk.brokerId);
    C(st.state==ConnectionState::disconnected,"disconnect idempotent");

    std::cout<<"MQTT adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;return f>0?1:0;
}
