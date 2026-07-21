#ifndef HUAYAN_CORE_PROJECT_DATASOURCENODE_H
#define HUAYAN_CORE_PROJECT_DATASOURCENODE_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

/// @brief 数据源节点模型
///
/// 描述一个数据源（协议适配器）的连接配置和 tag 映射关系。
/// 对应 IProtocolAdapter 的配置参数，支持序列化为 ProjectDocument 的 dataSources 数组。
///
/// 支持的数据源类型：
/// - mock：仿真数据（无外部连接）
/// - static：静态 JSON 文件
/// - modbusTcp：Modbus TCP 协议
/// - modbusRtu：Modbus RTU 协议
/// - mqtt：MQTT 协议
/// - opcua：OPC UA 协议
///
class DataSourceNode
{
public:
    QString type;              ///< 数据源类型：mock / static / modbusTcp / modbusRtu / mqtt / opcua
    QString id;                ///< 唯一标识
    QString label;             ///< 显示标签
    bool enabled = true;       ///< 是否启用
    QVariantMap config;        ///< 协议特定配置（ModbusConfig / MqttConfig 等）
    QVariantList tagMappings;  ///< tag 映射表（每个元素为 QVariantMap）
    int pollingIntervalMs = 1000;  ///< 默认轮询间隔（毫秒）

    /// @brief 序列化为 JSON
    QJsonObject toJson() const;

    /// @brief 序列化为 QVariantMap
    QVariantMap toVariantMap() const;

    /// @brief 从 JSON 反序列化
    static DataSourceNode fromJson(const QJsonObject &json);

    /// @brief 从 QVariantMap 反序列化
    static DataSourceNode fromVariantMap(const QVariantMap &map);

    /// @brief 批量从 JSON 数组反序列化
    static QList<DataSourceNode> listFromJson(const QJsonArray &array);

    /// @brief 批量反序列化为 JSON 数组
    static QJsonArray listToJson(const QList<DataSourceNode> &nodes);

    /// @brief 检查数据源类型是否有效
    bool isValidType() const;

    /// @brief 获取支持的数据源类型列表
    static QStringList supportedTypes();
};

#endif // HUAYAN_CORE_PROJECT_DATASOURCENODE_H
