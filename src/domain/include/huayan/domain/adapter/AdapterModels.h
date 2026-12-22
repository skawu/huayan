#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace huayan::domain::adapter {

// ── 通用适配器模型 ──

enum class ConnectionState { disconnected, connecting, connected, error };

struct AdapterStatus {
    std::string    adapterId;
    ConnectionState state{ConnectionState::disconnected};
    std::string    detail;
    int            errorCount{0};
    std::int64_t   lastConnected{0};
};

// ── Modbus ──

struct ModbusDevice {
    std::string deviceId;
    std::string host;         // IP:port 或串口路径
    int slaveId{1};
    bool tcp{true};
};

struct ModbusRegister {
    std::string registerId;
    std::string deviceId;
    int address{0};
    int functionCode{3};      // 3=holding register, 4=input register, 1=coil, 2=discrete input
    std::string dataType;     // int16/uint16/int32/float32
    double scale{1.0};
    double offset{0.0};
};

struct ModbusValue {
    std::string registerId;
    double value{0.0};
    bool valid{false};
    std::int64_t timestamp{0};
};

// ── OPC UA ──

struct OpcuaEndpoint {
    std::string endpointId;
    std::string url;          // opc.tcp://host:port
    std::string securityPolicy;
};

struct OpcuaNode {
    std::string nodeId;
    std::string endpointId;
    std::string identifier;   // ns=2;s=Temperature
    int namespaceIndex{0};
    std::string dataType;
    double scale{1.0};
};

struct OpcuaValue {
    std::string nodeId;
    std::string value;
    bool valid{false};
    std::int64_t timestamp{0};
};

// ── MQTT ──

struct MqttBroker {
    std::string brokerId;
    std::string host;
    int port{1883};
    std::string clientId;
    std::string topicPrefix;
};

struct MqttTopic {
    std::string topicId;
    std::string brokerId;
    std::string topic;
    int qos{0};
    std::string direction;    // pub / sub
    std::string dataType;
};

enum class MqttMessageOrigin { LocalCache, BrokerObservation };

struct MqttMessage {
    std::string topicId;
    std::string payload;
    std::int64_t timestamp{0};
    // These fields are assigned by the Adapter, not supplied by the caller.
    std::string brokerId;
    std::string topic;
    MqttMessageOrigin origin{MqttMessageOrigin::LocalCache};
    bool retained{false};
};

}  // namespace huayan::domain::adapter
