#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace huayan::infrastructure::adapter {
class OpcuaRepository {
public:
    domain::adapter::OpcuaEndpoint addEndpoint(const domain::adapter::OpcuaEndpoint& ep);
    std::optional<domain::adapter::OpcuaEndpoint> getEndpoint(std::string_view id)const;
    domain::adapter::OpcuaNode addNode(const domain::adapter::OpcuaNode& n);
    void writeValue(const domain::adapter::OpcuaValue& v);
    std::optional<domain::adapter::OpcuaValue> readValue(std::string_view nodeId)const;
    domain::adapter::AdapterStatus getStatus(std::string_view epId)const;
    void setConnected(std::string_view epId,bool ok);
    static std::string makeId(std::string_view p); static int64_t nowSec();
private:
    mutable std::mutex m_mutex;
    std::map<std::string,domain::adapter::OpcuaEndpoint> m_endpoints;
    std::map<std::string,domain::adapter::OpcuaNode> m_nodes;
    std::map<std::string,domain::adapter::OpcuaValue> m_values;
    std::map<std::string,domain::adapter::AdapterStatus> m_status;
};
}
