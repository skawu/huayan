#pragma once
#include "ModbusRepository.h"
#include <memory>
namespace huayan::infrastructure::adapter {
class ModbusServiceImpl {
public:
    explicit ModbusServiceImpl(std::shared_ptr<ModbusRepository> r):m_repo(std::move(r)){}
    domain::adapter::ModbusDevice addDevice(std::string_view host,int slave,bool tcp);
    domain::adapter::ModbusRegister addRegister(std::string_view devId,int addr,int fc,std::string_view dt,double scale=1.0);
    void write(std::string_view regId,double val);
    std::optional<domain::adapter::ModbusValue> read(std::string_view regId)const;
    std::vector<domain::adapter::ModbusValue> readDevice(std::string_view devId)const;
    domain::adapter::AdapterStatus status(std::string_view devId)const;
    void connect(std::string_view devId);
private:
    std::shared_ptr<ModbusRepository> m_repo;
};
}
