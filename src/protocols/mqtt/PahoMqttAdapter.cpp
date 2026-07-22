#include "PahoMqttAdapter.h"

namespace huayan::protocols {

PahoMqttAdapter::PahoMqttAdapter() = default;
PahoMqttAdapter::~PahoMqttAdapter() = default;

bool PahoMqttAdapter::connect()
{
    m_adapter.start();
    m_connected = true;
    if (m_listener)
        m_listener->onConnected();
    return true;
}

void PahoMqttAdapter::disconnect()
{
    m_adapter.stop();
    m_connected = false;
    if (m_listener)
        m_listener->onDisconnected();
}

bool PahoMqttAdapter::isConnected() const
{
    return m_connected;
}

bool PahoMqttAdapter::readTag(const std::string & /*tagName*/)
{
    // 点位 → topic 映射尚未接线（ADR-006 最小安全起步）。
    // 传输连接已委托 HyMqttAdapter；值路由为后续 Atomic Task。
    return false;
}

bool PahoMqttAdapter::writeTag(const std::string & /*tagName*/,
                               const Huayan::Core::HyValue & /*value*/)
{
    // HyMqttAdapter 当前 API 未暴露出站写入入口；映射与下发为后续 Atomic Task。
    return false;
}

void PahoMqttAdapter::configure(const ProtocolAdapterConfig &config)
{
    // 注：HyMqttAdapter 当前 start/stop 接口不直接接受 broker 配置，
    // 配置先就地保存，待底层适配器补齐 configure 入口后接入。
    (void)config;
}

void PahoMqttAdapter::setListener(IProtocolAdapterListener *listener)
{
    m_listener = listener;
}

std::string PahoMqttAdapter::adapterType() const
{
    return "mqtt";
}

} // namespace huayan::protocols
