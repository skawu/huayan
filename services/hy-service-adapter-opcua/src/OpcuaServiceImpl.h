#pragma once
#include "OpcuaRepository.h"
#include <memory>
namespace huayan::infrastructure::adapter {
class OpcuaServiceImpl {
public:
    explicit OpcuaServiceImpl(std::shared_ptr<OpcuaRepository> r):m_repo(std::move(r)){}
    domain::adapter::OpcuaEndpoint addEndpoint(std::string_view url);
    domain::adapter::OpcuaNode addNode(std::string_view epId,std::string_view identifier,int ns);
    void write(std::string_view nodeId,std::string_view val);
    std::optional<domain::adapter::OpcuaValue> read(std::string_view nodeId)const;
    domain::adapter::AdapterStatus status(std::string_view epId)const;
    void connect(std::string_view epId);
    domain::adapter::AdapterStatus disconnect(std::string_view epId);
private:
    std::shared_ptr<OpcuaRepository> m_repo;
};
}
