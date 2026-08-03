#pragma once
/// Huayan MQTT 报文编解码（Issue #1187 / #1188）。
///
/// 把 MQTT 线上 JSON 报文翻译成受控运行投影消息；线上主题字符串保持不变：
///   huayan/v1/tags/{area}/{device}/{tag}    —— Huayan JSON Tag 报文
///   _sys/discovery/#、_sys/health/#         —— Huayan JSON 系统状态报文
///
/// Sparkplug B（`spBv1.0/`）说明（Issue #1188）：
/// 真实 Sparkplug B 载荷是 **protobuf 二进制**，不是 JSON。本编解码器
/// **不支持 Sparkplug B**，遇到 `spBv1.0/` 主题必须显式返回“不支持的编码/协议”，
/// 绝不把其载荷当作 JSON 解析。实现 Sparkplug B 需要独立任务引入 protobuf 依赖，
/// 本文件不得声明任何 Sparkplug B 支持。
///
/// 失败关闭：必填字段缺失、类型错误、NaN/Inf、非法质量码/状态码、非法时间戳
/// 一律失败并给出诊断，不得用默认值掩盖。
///
/// 纯标准 C++：不得引入 Qt / QML 头文件。

#include "../../messaging/ports/HyRuntimeContracts.h"

#include <cstdint>
#include <string>

namespace Huayan::Adapters::Mqtt {

/// 线上主题分类。
enum class HyMqttTopicClass {
    /// Huayan JSON Tag 命名空间。
    TagData,
    /// Huayan JSON 系统状态命名空间（`_sys/`）。
    SourceStatus,
    /// 已知但当前不支持的编码/协议（例如 Sparkplug B 二进制）。
    UnsupportedEncoding,
    /// 未知主题。
    Unknown,
};

/// 主题分类。路由与诊断都必须基于本函数，不得凭猜测解析。
HyMqttTopicClass classifyTopic(const std::string& topic);

/// 主题分类可读名（诊断用）。
const char* topicClassName(HyMqttTopicClass topicClass);

/// 外部数值质量码 -> Huayan 归一化质量。
///
/// 受控映射表（唯一事实源）：
///   0   -> Good       （Huayan 归一化质量，线上 JSON 契约默认取值域）
///   1   -> Bad        （Huayan 归一化质量）
///   2   -> Uncertain  （Huayan 归一化质量）
///   64  -> Uncertain  （OPC UA 风格数值输入的兼容映射）
///   192 -> Good       （OPC UA 风格数值输入的兼容映射）
/// 其余数值（含 3、63、193、255、负数）一律 **拒绝**，不得猜测。
bool mapExternalQualityCode(std::int64_t code,
                            Huayan::Messaging::HyRuntimeQuality* out,
                            std::string* error);

/// 外部文本质量 -> Huayan 归一化质量。
/// 接受 "Good" / "Bad" / "Uncertain"（大小写不敏感），其余一律拒绝。
bool mapExternalQualityText(const std::string& text,
                            Huayan::Messaging::HyRuntimeQuality* out,
                            std::string* error);

/// 解析 Tag 数据报文。
/// - 主题不属于 Tag 命名空间 -> false；
/// - `spBv1.0/` 主题 -> false，错误信息为“不支持的编码/协议”；
/// - JSON 非法或必填字段缺失/非法 -> false。
bool decodeTagSample(const std::string& topic,
                     const std::string& payload,
                     const std::string& sourceName,
                     Huayan::Messaging::HyRuntimeTagSample* out,
                     std::string* error);

/// 解析 `_sys/` 服务发现与健康报文。
bool decodeSourceStatus(const std::string& topic,
                        const std::string& payload,
                        Huayan::Messaging::HyRuntimeSourceStatus* out,
                        std::string* error);

/// 编码控制命令 payload（写 Tag）。
/// 失败关闭：value 非有限或 timestampMs 非法时返回空串，调用方必须按错误处理。
std::string encodeTagCommand(double value, std::int64_t timestampMs);

} // namespace Huayan::Adapters::Mqtt
