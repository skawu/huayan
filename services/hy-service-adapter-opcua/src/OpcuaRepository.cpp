#include "OpcuaRepository.h"
#include <chrono>
#include <random>
#include <sstream>
using namespace huayan::domain::adapter;
namespace huayan::infrastructure::adapter {
int64_t OpcuaRepository::nowSec(){return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();}
std::string OpcuaRepository::makeId(std::string_view p){static thread_local std::mt19937 r(std::random_device{}());std::ostringstream o;o<<p<<"_"<<std::hex<<r();return o.str();}
OpcuaEndpoint OpcuaRepository::addEndpoint(const OpcuaEndpoint& ep){std::lock_guard<std::mutex> l(m_mutex);auto e=ep;e.endpointId=e.endpointId.empty()?makeId("ep"):e.endpointId;m_endpoints[e.endpointId]=e;m_status[e.endpointId].adapterId=e.endpointId;return e;}
std::optional<OpcuaEndpoint> OpcuaRepository::getEndpoint(std::string_view id)const{std::lock_guard<std::mutex> l(m_mutex);auto it=m_endpoints.find(std::string(id));return it!=m_endpoints.end()?std::optional{it->second}:std::nullopt;}
OpcuaNode OpcuaRepository::addNode(const OpcuaNode& n){std::lock_guard<std::mutex> l(m_mutex);auto nd=n;nd.nodeId=nd.nodeId.empty()?makeId("node"):nd.nodeId;m_nodes[nd.nodeId]=nd;return nd;}
void OpcuaRepository::writeValue(const OpcuaValue& v){std::lock_guard<std::mutex> l(m_mutex);auto val=v;val.timestamp=nowSec();val.valid=true;m_values[v.nodeId]=val;}
std::optional<OpcuaValue> OpcuaRepository::readValue(std::string_view nid)const{std::lock_guard<std::mutex> l(m_mutex);auto it=m_values.find(std::string(nid));return it!=m_values.end()?std::optional{it->second}:std::nullopt;}
AdapterStatus OpcuaRepository::getStatus(std::string_view epId)const{std::lock_guard<std::mutex> l(m_mutex);auto it=m_status.find(std::string(epId));return it!=m_status.end()?it->second:AdapterStatus{std::string(epId)};}
void OpcuaRepository::setConnected(std::string_view epId,bool ok){std::lock_guard<std::mutex> l(m_mutex);auto&s=m_status[std::string(epId)];s.state=ok?ConnectionState::connected:ConnectionState::error;if(ok)s.lastConnected=nowSec();else ++s.errorCount;}
}
