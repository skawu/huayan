#include "OpcuaRepository.h"
#include "OpcuaServiceImpl.h"
#include <huayan/domain/adapter/AdapterModels.h>
#include <cassert>
#include <iostream>
#include <memory>
using namespace huayan::domain::adapter;
using namespace huayan::infrastructure::adapter;
static int p=0,f=0;
#define C(c,m)do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)
int main(){
    auto r=std::make_shared<OpcuaRepository>();OpcuaServiceImpl s(r);
    auto ep=s.addEndpoint("opc.tcp://10.0.0.2:4840");
    C(!ep.endpointId.empty(),"endpoint added");
    C(s.status(ep.endpointId).state==ConnectionState::disconnected,"initial disconnected");

    // 注：s.connect() 需要真实 OPC UA 服务器，单元测试跳过网络；
    // 无服务器时 connect 应返回 error 状态，避免单测挂起
    s.connect(ep.endpointId);
    C(s.status(ep.endpointId).state==ConnectionState::error,"connect failed without server");

    // 回归：connect 未知 endpointId 会在持锁下调 getStatus，
    // std::mutex 时递归加锁必崩（resource_deadlock_would_occur），recursive_mutex 后应正常返回
    auto unknown=r->connect("no-such-endpoint");
    C(unknown.state==ConnectionState::disconnected,"connect unknown endpoint no recursive-lock crash");

    // 节点 + 写/读（本地缓存路径，无需服务器）
    auto nd=s.addNode(ep.endpointId,"ns=2;s=Temperature",2);
    C(!nd.nodeId.empty(),"node added");
    s.write(nd.nodeId,"42.5");
    auto v=s.read(nd.nodeId);
    C(v.has_value(),"cached read has value");
    C(v->value=="42.5","cached value preserved");

    // 断开（无连接时幂等 no-op）
    auto st=s.disconnect(ep.endpointId);
    C(st.state==ConnectionState::disconnected,"disconnect idempotent");

    std::cout<<"OPC UA adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;return f>0?1:0;
}
