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

int main()
{
    auto repo=std::make_shared<ModbusRepository>();
    ModbusServiceImpl svc(repo);

    // ── 1. 设备/寄存器 CRUD（无需真实连接） ──
    auto dev=svc.addDevice("127.0.0.1:1502",1,true);
    C(!dev.deviceId.empty(),"device added");
    C(dev.tcp,"tcp mode");

    auto r1=svc.addRegister(dev.deviceId,40001,3,"int16");
    auto r2=svc.addRegister(dev.deviceId,40002,3,"int16",0.1);
    C(!r1.registerId.empty(),"reg1 created");
    C(r2.scale==0.1,"reg2 scale");

    // ── 2. 缓存读写（无连接时退化为本地缓存） ──
    svc.write(r1.registerId,42.0);
    auto v=svc.read(r1.registerId);
    C(v.has_value(),"read back has value");
    C(v->value==42.0,"read back 42");

    svc.write(r2.registerId,250.0);
    auto vals=svc.readDevice(dev.deviceId);
    C(vals.size()==2,"2 cached values");

    // ── 3. 连接管理（无真实服务器时不尝试实际 TCP 连接） ──
    auto st=svc.status(dev.deviceId);
    C(st.state==ConnectionState::disconnected,"initial disconnected");
    // 注：svc.connect() 需要真实 Modbus TCP 服务器，单元测试跳过
    // 集成测试应对接真实或模拟 Modbus 设备

    // ── 4. 值读写（缓存模式，无连接时退化为本地存储） ──
    auto v3=svc.read(r1.registerId);
    C(v3.has_value(),"cached read has value");
    C(v3->value==42.0,"cached value preserved");

    std::cout<<"Modbus adapter tests: "<<p<<" PASS, "<<f<<" FAIL"<<std::endl;
    return f>0?1:0;
}
