#include "OpcuaServiceImpl.h"
namespace huayan::infrastructure::adapter {
auto OpcuaServiceImpl::addEndpoint(std::string_view url)->domain::adapter::OpcuaEndpoint{domain::adapter::OpcuaEndpoint ep;ep.url=std::string(url);return m_repo->addEndpoint(ep);}
auto OpcuaServiceImpl::addNode(std::string_view epId,std::string_view id,int ns)->domain::adapter::OpcuaNode{domain::adapter::OpcuaNode n;n.endpointId=std::string(epId);n.identifier=std::string(id);n.namespaceIndex=ns;return m_repo->addNode(n);}
void OpcuaServiceImpl::write(std::string_view nid,std::string_view val){domain::adapter::OpcuaValue v;v.nodeId=std::string(nid);v.value=std::string(val);m_repo->writeValue(v);}
auto OpcuaServiceImpl::read(std::string_view nid)const->std::optional<domain::adapter::OpcuaValue>{return m_repo->readValue(nid);}
auto OpcuaServiceImpl::status(std::string_view epId)const->domain::adapter::AdapterStatus{return m_repo->getStatus(epId);}
void OpcuaServiceImpl::connect(std::string_view epId){m_repo->connect(epId);}
auto OpcuaServiceImpl::disconnect(std::string_view epId)->domain::adapter::AdapterStatus{return m_repo->disconnect(epId);}
}
