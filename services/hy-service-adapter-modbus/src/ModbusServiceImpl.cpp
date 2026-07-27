#include "ModbusServiceImpl.h"
namespace huayan::infrastructure::adapter {
auto ModbusServiceImpl::addDevice(std::string_view h,int s,bool t)->domain::adapter::ModbusDevice{
    domain::adapter::ModbusDevice d; d.host=h; d.slaveId=s; d.tcp=t; return m_repo->addDevice(d);
}
auto ModbusServiceImpl::addRegister(std::string_view devId,int addr,int fc,std::string_view dt,double scale)->domain::adapter::ModbusRegister{
    domain::adapter::ModbusRegister r; r.deviceId=std::string(devId); r.address=addr; r.functionCode=fc;
    r.dataType=std::string(dt); r.scale=scale; return m_repo->addRegister(r);
}
void ModbusServiceImpl::write(std::string_view regId,double val){
    domain::adapter::ModbusValue v; v.registerId=std::string(regId); v.value=val; m_repo->writeValue(v);
}
auto ModbusServiceImpl::read(std::string_view regId)->std::optional<domain::adapter::ModbusValue>{return m_repo->readValue(regId);}
auto ModbusServiceImpl::readDevice(std::string_view devId)->std::vector<domain::adapter::ModbusValue>{return m_repo->readAll(devId);}
auto ModbusServiceImpl::status(std::string_view devId)const->domain::adapter::AdapterStatus{return m_repo->getStatus(devId);}
void ModbusServiceImpl::connect(std::string_view devId){m_repo->connect(devId);}
}  // namespace huayan::infrastructure::adapter
