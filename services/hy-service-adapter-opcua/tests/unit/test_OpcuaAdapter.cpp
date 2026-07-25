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
    auto ep=s.addEndpoint("opc.tcp://192.168.1.1:4840");
    C(!ep.endpointId.empty(),"endpoint added");
    s.connect(ep.endpointId);
    C(s.status(ep.endpointId).state==ConnectionState::connected,"connected");
    auto n=s.addNode(ep.endpointId,"ns=2;s=Temperature",2);
    C(!n.nodeId.empty(),"node added");
    s.write(n.nodeId,"25.5");
    auto v=s.read(n.nodeId);
    C(v.has_value()&&v->value=="25.5","read back");
    std::cout<<"OPC UA adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;return f>0?1:0;
}
