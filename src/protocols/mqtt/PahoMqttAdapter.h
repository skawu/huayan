#pragma once

#include "huayan/protocols/IProtocolAdapter.h"
#include "../../gateways/adapters/mqtt/HyMqttAdapter.h"

#include <string>

namespace huayan::protocols {

/// @brief MQTT 适配器（ADR-006 最小安全起步）
///
/// wrapper over 既有网关实现 Huayan::Gateway::Adapters::HyMqttAdapter
/// （定义于 src/gateways/adapters/mqtt），实现 Qt-free canonical 契约
/// huayan::protocols::IProtocolAdapter。传输连接 / 断开已委托底层适配器；
/// 点位 ↔ topic 映射与读写路由为后续 Atomic Task（当前 readTag / writeTag
/// 返回 false，诚实标注未接线）。
class PahoMqttAdapter : public IProtocolAdapter {
public:
    PahoMqttAdapter();
    ~PahoMqttAdapter() override;

    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    bool readTag(const std::string &tagName) override;
    bool writeTag(const std::string &tagName,
                  const Huayan::Core::HyValue &value) override;
    void configure(const ProtocolAdapterConfig &config) override;
    void setListener(IProtocolAdapterListener *listener) override;
    std::string adapterType() const override;

private:
    Huayan::Gateway::Adapters::HyMqttAdapter m_adapter;
    bool m_connected = false;
    IProtocolAdapterListener *m_listener = nullptr;
    ProtocolAdapterConfig m_config;
};

} // namespace huayan::protocols
