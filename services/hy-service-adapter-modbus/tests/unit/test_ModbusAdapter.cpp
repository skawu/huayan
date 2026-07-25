#include "ModbusRepository.h"
#include "ModbusServiceImpl.h"
#include <huayan/domain/adapter/AdapterModels.h>
#include <cassert>
#include <iostream>
#include <memory>
using namespace huayan::domain::adapter;
using namespace huayan::infrastructure::adapter;
static int p=0,f=0;
#define C(c,m) do{if(c)++p;else{++f;std::cerr<<"FAIL:"<<m<<std::endl;}}while(0)

int main(){
    auto repo=std::make_shared<ModbusRepository>();
    ModbusServiceImpl svc(repo);

    auto dev=svc.addDevice("192.168.1.1:502",1,true);
    C(!dev.deviceId.empty(),"device added");

    svc.connect(dev.deviceId);
    auto st=svc.status(dev.deviceId);
    C(st.state==ConnectionState::connected,"connected");

    auto r1=svc.addRegister(dev.deviceId,40001,3,"int16");
    auto r2=svc.addRegister(dev.deviceId,40002,3,"int16",0.1);
    C(!r1.registerId.empty(),"reg1 created");
    C(r2.scale==0.1,"reg2 scale");

    svc.write(r1.registerId,42.0);
    auto v=svc.read(r1.registerId);
    C(v.has_value()&&v->value==42.0,"read back 42");

    svc.write(r2.registerId,250.0);  // raw=250, scaled=25.0
    auto vals=svc.readDevice(dev.deviceId);
    C(vals.size()==2,"2 values");

    // disconnect
    repo->setConnected(dev.deviceId,false);
    auto st2=svc.status(dev.deviceId);
    C(st2.state==ConnectionState::error,"error after disconnect");

    std::cout<<"Modbus adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;
    return f>0?1:0;
}
