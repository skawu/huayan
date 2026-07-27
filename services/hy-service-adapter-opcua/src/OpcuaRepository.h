#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <open62541/client_config_default.h>
#include <open62541/client_highlevel.h>
#include <open62541/statuscodes.h>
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
    std::optional<domain::adapter::OpcuaEndpoint> getEndpoint(std::string_view id) const;
    domain::adapter::OpcuaNode addNode(const domain::adapter::OpcuaNode& n);
    void writeValue(const domain::adapter::OpcuaValue& v);
    std::optional<domain::adapter::OpcuaValue> readValue(std::string_view nodeId);
    domain::adapter::AdapterStatus getStatus(std::string_view epId) const;
    domain::adapter::AdapterStatus connect(std::string_view epId);
    domain::adapter::AdapterStatus disconnect(std::string_view epId);
    static std::string makeId(std::string_view p);
    static int64_t nowSec();

private:
    static UA_NodeId parseNodeId(std::string_view identifier, int ns);
    void markError(std::string_view epId, std::string_view detail);

    // recursive_mutex：connect 等方法持锁期间会调用同样加锁的 getStatus/markError，
    // std::mutex 会触发递归加锁（MSVC Debug 抛 resource_deadlock_would_occur），同 #886。
    mutable std::recursive_mutex m_mutex;
    std::map<std::string, domain::adapter::OpcuaEndpoint> m_endpoints;
    std::map<std::string, domain::adapter::OpcuaNode> m_nodes;
    std::map<std::string, domain::adapter::OpcuaValue> m_values;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;
    std::map<std::string, UA_Client*> m_clients;   // endpointId → 真实客户端
};

}  // namespace huayan::infrastructure::adapter
