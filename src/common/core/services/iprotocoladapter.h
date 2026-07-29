#ifndef HUAYAN_CORE_SERVICES_IPROTOCOLADAPTER_H
#define HUAYAN_CORE_SERVICES_IPROTOCOLADAPTER_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <QList>
#include <functional>

/// @brief 协议适配器接口
///
/// 定义设备协议驱动的统一抽象。V1.1 只定义接口，不实现具体协议驱动。
///
/// 架构位置：
///   ITagService ← IProtocolAdapter ← 物理设备 / 外部系统
///
/// V1.1 范围：
/// - 定义接口契约和接入位置
/// - 定义 Modbus/MQTT 配置参数模型
/// - 定义协议数据到 Tag 的映射策略
///
/// V1.1 不纳入：
/// - Modbus TCP/RTU 驱动实现 → V1.2+
/// - MQTT 客户端实现 → V1.2+
/// - OPC UA 适配器 → V2.0+
/// - 断线重连机制 → V1.2+
///
class HUAYANSHARED_EXPORT IProtocolAdapter : public QObject
{
    Q_OBJECT

public:
    explicit IProtocolAdapter(QObject *parent = nullptr) : QObject(parent) {}
    ~IProtocolAdapter() override = default;

    // ── 生命周期 ─────────────────────────────────────────────

    /// @brief 建立连接
    /// @return true 连接成功
    Q_INVOKABLE virtual bool connect() = 0;

    /// @brief 断开连接
    Q_INVOKABLE virtual void disconnect() = 0;

    /// @brief 检查连接状态
    /// @return true 已连接
    Q_INVOKABLE virtual bool isConnected() const = 0;

    // ── 数据操作 ─────────────────────────────────────────────

    /// @brief 读取点位值
    /// @param tagName 系统内 tag 名称
    /// @return true 读取请求已发送（结果通过信号返回）
    Q_INVOKABLE virtual bool readTag(const QString &tagName) = 0;

    /// @brief 写入点位值
    /// @param tagName 系统内 tag 名称
    /// @param value   要写入的值
    /// @return true 写入请求已发送（结果通过信号返回）
    Q_INVOKABLE virtual bool writeTag(const QString &tagName, const QVariant &value) = 0;

    // ── 配置 ─────────────────────────────────────────────────

    /// @brief 配置适配器
    /// @param config 适配器特定配置（ModbusConfig / MqttConfig 等）
    Q_INVOKABLE virtual void configure(const QVariantMap &config) = 0;

    /// @brief 获取适配器类型标识
    /// @return 如 "modbus", "mqtt"
    Q_INVOKABLE virtual QString adapterType() const = 0;

signals:
    /// @brief 连接成功
    void connected();

    /// @brief 断开连接
    void disconnected();

    /// @brief 连接错误
    /// @param error 错误描述
    void connectionError(const QString &error);

    /// @brief 收到点位值
    /// @param tagName tag 名称
    /// @param value   点位值
    void tagValueReceived(const QString &tagName, const QVariant &value);

    /// @brief 数据质量变化
    /// @param tagName    tag 名称
    /// @param quality    数据质量
    /// @param description 质量描述
    void tagQualityReceived(const QString &tagName, int quality, const QString &description);

    /// @brief 写入结果
    /// @param tagName tag 名称
    /// @param success 是否成功
    void tagValueWritten(const QString &tagName, bool success);
};

// ─────────────────────────────────────────────────────────────
//  Modbus 适配器配置参数
// ─────────────────────────────────────────────────────────────

/// @brief Modbus 寄存器类型
enum class ModbusRegisterType {
    Coil,              ///< 线圈（可读写，位）
    DiscreteInput,     ///< 离散输入（只读，位）
    HoldingRegister,   ///< 保持寄存器（可读写，16位）
    InputRegister      ///< 输入寄存器（只读，16位）
};

/// @brief Modbus 数据类型
enum class ModbusDataType {
    Bool,              ///< 布尔
    Int16,             ///< 有符号 16 位整数
    Uint16,            ///< 无符号 16 位整数
    Int32,             ///< 有符号 32 位整数
    Uint32,            ///< 无符号 32 位整数
    Float32            ///< 32 位浮点数
};

/// @brief Modbus 字节序
enum class ModbusByteOrder {
    BigEndian,         ///< 大端序（默认）
    LittleEndian       ///< 小端序
};

/// @brief Modbus 传输层协议
enum class ModbusTransport {
    Tcp,               ///< Modbus TCP
    Rtu                ///< Modbus RTU（串口）
};

/// @brief Modbus 点位映射
struct ModbusTagMapping {
    QString tagName;               ///< 系统内 tag 名称
    ModbusRegisterType registerType = ModbusRegisterType::HoldingRegister;  ///< 寄存器类型
    int address = 0;               ///< 寄存器地址（0-based）
    ModbusDataType dataType = ModbusDataType::Uint16;  ///< 数据类型
    ModbusByteOrder byteOrder = ModbusByteOrder::BigEndian;  ///< 字节序
    double scale = 1.0;            ///< 缩放系数
    double offset = 0.0;           ///< 偏移量
    bool readOnly = false;         ///< 是否只读
    int pollingIntervalMs = 1000;  ///< 轮询间隔（毫秒）
};

/// @brief Modbus 适配器配置
struct ModbusConfig {
    ModbusTransport transport = ModbusTransport::Tcp;  ///< 传输层协议
    QString host;                   ///< TCP 主机地址（TCP 模式）
    int port = 502;                 ///< TCP 端口（TCP 模式）
    QString serialPort;             ///< 串口名（RTU 模式）
    int baudRate = 9600;            ///< 波特率（RTU 模式）
    int dataBits = 8;               ///< 数据位（RTU 模式）
    QString stopBits = "1";         ///< 停止位（RTU 模式）
    QString parity = "none";        ///< 校验位（RTU 模式）
    int slaveId = 1;                ///< 从站 ID
    int timeoutMs = 1000;           ///< 超时时间（毫秒）
    int retryCount = 3;             ///< 重试次数
    int reconnectIntervalMs = 5000; ///< 重连间隔（毫秒）
    QList<ModbusTagMapping> tagMappings;  ///< tag 映射表
};

// ─────────────────────────────────────────────────────────────
//  MQTT 适配器配置参数
// ─────────────────────────────────────────────────────────────

/// @brief MQTT 服务质量
enum class MqttQoS {
    AtMostOnce  = 0,   ///< 至多一次
    AtLeastOnce = 1,   ///< 至少一次（默认）
    ExactlyOnce = 2    ///< 恰好一次
};

/// @brief MQTT 点位映射
struct MqttTagMapping {
    QString tagName;                 ///< 系统内 tag 名称
    QString topic;                   ///< MQTT 主题
    QString payloadPath;             ///< JSON 路径，如 "data.temperature"
    QString dataType = "string";     ///< 数据类型：string / number / boolean / json
    MqttQoS qos = MqttQoS::AtLeastOnce;  ///< QoS
    bool readOnly = false;           ///< 是否只读
    QString writeTopic;              ///< 写入主题（与 topic 不同时）
    QString writePayloadTemplate;    ///< 写入负载模板，如 '{"cmd": "set", "value": ${value}}'
};

/// @brief MQTT 适配器配置
struct MqttConfig {
    QString brokerUrl;               ///< Broker 地址，如 "tcp://192.168.1.100:1883"
    QString clientId;                ///< 客户端 ID
    QString username;                ///< 用户名
    QString password;                ///< 密码
    int keepAliveInterval = 60;      ///< 保活间隔（秒）
    bool cleanSession = true;        ///< 清洁会话
    int reconnectIntervalMs = 5000;  ///< 重连间隔（毫秒）
    MqttQoS defaultQos = MqttQoS::AtLeastOnce;  ///< 默认 QoS
    int timeoutMs = 5000;            ///< 超时时间（毫秒）
    QList<MqttTagMapping> tagMappings;  ///< tag 映射表
};

// ─────────────────────────────────────────────────────────────
//  协议适配器注册表
// ─────────────────────────────────────────────────────────────

/// @brief 协议适配器工厂函数类型
using ProtocolAdapterFactory = std::function<IProtocolAdapter*()>;

/// @brief 协议适配器注册表
///
/// 提供适配器类型的注册和创建能力，支持运行时动态加载协议驱动。
///
class ProtocolAdapterRegistry
{
public:
    /// @brief 注册适配器类型
    /// @param type    适配器类型标识（如 "modbus", "mqtt"）
    /// @param factory 工厂函数
    static void registerAdapter(const QString &type, ProtocolAdapterFactory factory);

    /// @brief 创建适配器实例
    /// @param type 适配器类型标识
    /// @return 适配器实例指针，未注册返回 nullptr
    static IProtocolAdapter *createAdapter(const QString &type);

    /// @brief 获取已注册的适配器类型列表
    /// @return 类型标识列表
    static QStringList availableAdapters();
};

#endif // HUAYAN_CORE_SERVICES_IPROTOCOLADAPTER_H