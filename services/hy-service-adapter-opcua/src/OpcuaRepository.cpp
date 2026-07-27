#include "OpcuaRepository.h"
#include <chrono>
#include <random>
#include <sstream>
#include <stdexcept>

using namespace huayan::domain::adapter;

namespace huayan::infrastructure::adapter {

int64_t OpcuaRepository::nowSec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string OpcuaRepository::makeId(std::string_view p) {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream os;
    os << p << "_" << std::hex << rng();
    return os.str();
}

void OpcuaRepository::markError(std::string_view epId, std::string_view detail) {
    // 补锁：此前无锁写共享状态；recursive_mutex 下被持锁调用也安全
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto& s = m_status[std::string(epId)];
    s.state       = ConnectionState::error;
    s.adapterId  = std::string(epId);
    s.detail      = std::string(detail);
    ++s.errorCount;
}

UA_NodeId OpcuaRepository::parseNodeId(std::string_view identifier, int ns) {
    std::string s(identifier);
    int idx = ns;
    auto nsPos = s.find("ns=");
    if (nsPos != std::string::npos) {
        auto eq = s.find('=', nsPos);
        auto semi = s.find(';', eq);
        try {
            idx = std::stoi(s.substr(eq + 1, semi == std::string::npos
                                                  ? std::string::npos
                                                  : semi - eq - 1));
        } catch (...) { /* 保留显式 ns */ }
    }
    auto sPos = s.find("s=");
    auto iPos = s.find("i=");
    if (sPos != std::string::npos) {
        std::string name = s.substr(sPos + 2);
        return UA_NODEID_STRING(idx, name.data());
    }
    if (iPos != std::string::npos) {
        int num = 0;
        try { num = std::stoi(s.substr(iPos + 2)); } catch (...) {}
        return UA_NODEID_NUMERIC(idx, num);
    }
    return UA_NODEID_NUMERIC(idx, 0);
}

OpcuaEndpoint OpcuaRepository::addEndpoint(const OpcuaEndpoint& ep) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto e = ep;
    e.endpointId = e.endpointId.empty() ? makeId("ep") : e.endpointId;
    m_endpoints[e.endpointId] = e;
    m_status[e.endpointId].adapterId = e.endpointId;
    return e;
}

std::optional<OpcuaEndpoint> OpcuaRepository::getEndpoint(std::string_view id) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_endpoints.find(std::string(id));
    return it != m_endpoints.end() ? std::optional{it->second} : std::nullopt;
}

OpcuaNode OpcuaRepository::addNode(const OpcuaNode& n) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto nd = n;
    nd.nodeId = nd.nodeId.empty() ? makeId("node") : nd.nodeId;
    m_nodes[nd.nodeId] = nd;
    return nd;
}

AdapterStatus OpcuaRepository::connect(std::string_view epId) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_endpoints.find(std::string(epId));
    if (it == m_endpoints.end()) return getStatus(epId);

    UA_Client* client = UA_Client_new();
    UA_ClientConfig* cfg = UA_Client_getConfig(client);
    UA_ClientConfig_setDefault(cfg);

    UA_StatusCode rc = UA_Client_connect(client, it->second.url.c_str());
    if (rc != UA_STATUSCODE_GOOD) {
        UA_Client_delete(client);
        markError(epId, "connect failed (no OPC UA server)");
        return m_status[std::string(epId)];
    }

    m_clients[std::string(epId)] = client;
    auto& s = m_status[std::string(epId)];
    s.state         = ConnectionState::connected;
    s.adapterId   = std::string(epId);
    s.lastConnected = nowSec();
    s.detail.clear();
    return s;
}

AdapterStatus OpcuaRepository::disconnect(std::string_view epId) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_clients.find(std::string(epId));
    if (it != m_clients.end() && it->second) {
        UA_Client_disconnect(it->second);
        UA_Client_delete(it->second);
        m_clients.erase(it);
    }
    auto& s = m_status[std::string(epId)];
    s.state       = ConnectionState::disconnected;
    s.adapterId = std::string(epId);
    return s;
}

void OpcuaRepository::writeValue(const OpcuaValue& v) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto val = v;
    val.timestamp = nowSec();
    val.valid     = true;
    m_values[val.nodeId] = val;   // 本地缓存，供无服务器时检索

    auto nit = m_nodes.find(val.nodeId);
    if (nit == m_nodes.end()) return;
    auto cit = m_clients.find(nit->second.endpointId);
    if (cit == m_clients.end() || !cit->second) return;

    UA_Variant wv;
    UA_Variant_init(&wv);
    UA_String str = UA_STRING_ALLOC(val.value.data());
    UA_Variant_setScalar(&wv, &str, &UA_TYPES[UA_TYPES_STRING]);
    UA_NodeId nid = parseNodeId(nit->second.identifier,
                                 nit->second.namespaceIndex);
    UA_Client_writeValueAttribute(cit->second, nid, &wv);
    UA_Variant_clear(&wv);
    UA_String_clear(&str);
}

std::optional<OpcuaValue> OpcuaRepository::readValue(std::string_view nodeId) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto nit = m_nodes.find(std::string(nodeId));
    if (nit == m_nodes.end()) return std::nullopt;

    OpcuaValue v{std::string(nodeId)};
    auto cit = m_clients.find(nit->second.endpointId);
    if (cit != m_clients.end() && cit->second) {
        UA_Variant out;
        UA_Variant_init(&out);
        UA_NodeId nid = parseNodeId(nit->second.identifier,
                                     nit->second.namespaceIndex);
        UA_StatusCode rc = UA_Client_readValueAttribute(cit->second, nid, &out);
        if (rc == UA_STATUSCODE_GOOD && out.type) {
            if (out.type == &UA_TYPES[UA_TYPES_STRING]) {
                auto* str = static_cast<UA_String*>(out.data);
                v.value = std::string(reinterpret_cast<char*>(str->data), str->length);
            } else if (out.type == &UA_TYPES[UA_TYPES_DOUBLE]) {
                v.value = std::to_string(*static_cast<double*>(out.data));
            } else if (out.type == &UA_TYPES[UA_TYPES_INT32]) {
                v.value = std::to_string(*static_cast<int32_t*>(out.data));
            } else {
                v.value = "unsupported-type";
            }
            v.valid = true;
            UA_Variant_clear(&out);
        }
        m_values[std::string(nodeId)] = v;
        return v;
    }

    // 无连接回退到本地缓存
    auto vit = m_values.find(std::string(nodeId));
    return vit != m_values.end() ? std::optional{vit->second} : std::nullopt;
}

AdapterStatus OpcuaRepository::getStatus(std::string_view epId) const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_status.find(std::string(epId));
    return it != m_status.end() ? it->second : AdapterStatus{std::string(epId)};
}

}  // namespace huayan::infrastructure::adapter
