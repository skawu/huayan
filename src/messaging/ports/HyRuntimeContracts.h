#pragma once
/// Huayan 运行时受控投影契约（Issue #1187 / #1188）。
///
/// 本头文件定义 Adapter 层与 Runtime Qt 投影层之间唯一允许的数据形状。
/// 约束：
/// - 纯标准 C++，不得引入 Qt、QML 或任何协议库（paho / modbus / open62541）；
/// - Adapter 负责把协议报文翻译成 HyRuntimeTagSample / HyRuntimeSourceStatus；
/// - Qt 投影层只消费这两种受控消息，不感知协议。
///
/// Bus 主题沿用既有 MQTT 线上主题字符串，不引入新的对外 Topic 契约：
///   huayan/v1/tags/{area}/{device}/{tag}
/// 数据源状态使用平台内部主题 huayan/v1/sources/{source}。
///
/// 失败关闭（fail-closed，Issue #1188）：
/// - 必填字段缺失、类型不符、NaN/Inf、非法枚举值、非法时间戳一律 **失败**；
/// - 不得用默认值掩盖格式错误（例如把非法质量码静默改写成 Bad）；
/// - 每个失败路径都必须给出可读诊断字符串。

#include "../bus/HyBusMessage.h"

#include <cstdint>
#include <string>

namespace Huayan::Messaging {

/// Huayan 归一化质量码。
///
/// 注意：这是 **Huayan 平台内部归一化** 的三态质量，不等同于 OPC UA
/// StatusCode，也不等同于 Sparkplug B 的质量语义。外部协议数值到本枚举的
/// 映射由各 Adapter 显式完成，并且必须是可拒绝的（非法值报错而不是猜测）。
enum class HyRuntimeQuality : int {
    Good = 0,
    Bad = 1,
    Uncertain = 2,
};

/// 数据源会话状态。无 Broker 时必须是 Disconnected 或 Error，不得伪造 Connected。
enum class HyRuntimeSourceState : int {
    Disconnected = 0,
    Connecting = 1,
    Connected = 2,
    Error = 3,
};

/// 受控状态消息的 **权威来源**（Issue #1188 P0-2）。
///
/// 把“状态类型”与“协议类别”分开：`kind` 只描述 mqtt/modbus/opcua 协议类别，
/// **不承担权威判断**；谁有资格改变 Runtime 连接状态由 `authority` 决定。
///
/// 约定：
/// - `Session`            —— Adapter 的真实 connect/lost/fail/stop 会话回调。
///   只有 `Session` 且 source 为主会话来源时，Runtime `connected` 才允许变化；
/// - `ExternalSource`     —— `_sys/*` 外部业务报文的解码结果，**固定**，
///   不因报文中 `name` 字段获得 Session 权威；
/// - `ProtocolDiagnostic` —— 报文/编码/订阅等协议错误诊断，只写诊断、不改变连接状态；
/// - `Mock`               —— 显式启用的模拟数据源。
enum class HyRuntimeSourceAuthority : int {
    Session = 0,
    ExternalSource = 1,
    ProtocolDiagnostic = 2,
    Mock = 3,
};

/// 单个 Tag 采样点的受控投影形状。
struct HyRuntimeTagSample {
    std::string tagPath;
    double value = 0.0;
    HyRuntimeQuality quality = HyRuntimeQuality::Bad;
    std::int64_t timestampMs = 0;
    /// 采样来源标识（例如 "mqtt-broker"、"mock-feed"），供诊断面板区分真实/模拟。
    /// 必填：受控消息必须能追溯到具体会话身份。
    std::string source;
};

/// 数据源健康状态的受控投影形状。
struct HyRuntimeSourceStatus {
    std::string source;
    /// 来源类别："mqtt" / "modbus" / "opcua" / "mock"。必填。
    std::string kind;
    /// 权威来源（Issue #1188 P0-2）。必填；由 Adapter 显式设置，
    /// 不得从外部报文 `name` 推导出 `Session`。
    HyRuntimeSourceAuthority authority = HyRuntimeSourceAuthority::ExternalSource;
    HyRuntimeSourceState state = HyRuntimeSourceState::Disconnected;
    /// 失败原因；成功时可为空。协议错误必须在此显式暴露，不得静默吞掉。
    std::string detail;
    std::int64_t timestampMs = 0;
};

namespace HyRuntimeSchema {

/// 受控消息 schema 标识。
inline constexpr const char* kTagSample = "huayan.runtime.tag.sample.v1";
inline constexpr const char* kSourceStatus = "huayan.runtime.source.status.v1";

/// 主题前缀与订阅过滤器。
inline constexpr const char* kTagTopicPrefix = "huayan/v1/tags/";
inline constexpr const char* kTagTopicFilter = "huayan/v1/tags/#";
inline constexpr const char* kSourceTopicPrefix = "huayan/v1/sources/";
inline constexpr const char* kSourceTopicFilter = "huayan/v1/sources/#";

/// 合法时间戳区间（UTC 毫秒）。
/// 下界 2001-09-09T01:46:40Z，上界 2100-01-01T00:00:00Z。
/// 区间之外视为“明显无效时间戳”，必须拒绝而不是修正。
inline constexpr std::int64_t kMinValidTimestampMs = 1000000000000LL;
inline constexpr std::int64_t kMaxValidTimestampMs = 4102444800000LL;

} // namespace HyRuntimeSchema

/// 由 tagPath 组装受控 Bus 主题。
std::string tagTopicFor(const std::string& tagPath);

/// 由受控 Bus 主题还原 tagPath；主题不匹配时返回空串。
std::string tagPathFromTopic(const std::string& topic);

/// 校验受控采样是否满足契约。失败时通过 @p error 返回诊断。
bool validateTagSample(const HyRuntimeTagSample& sample, std::string* error = nullptr);

/// 校验受控数据源状态是否满足契约。失败时通过 @p error 返回诊断。
bool validateSourceStatus(const HyRuntimeSourceStatus& status, std::string* error = nullptr);

/// 判断时间戳是否落在合法区间。
bool isValidTimestampMs(std::int64_t timestampMs);

/// 判断整数值是否是合法的 Huayan 归一化质量码。
bool isValidQualityCode(std::int64_t code);

/// 判断整数值是否是合法的数据源状态码。
bool isValidSourceStateCode(std::int64_t code);

/// 判断整数值是否是合法的数据源权威来源码。
bool isValidSourceAuthorityCode(std::int64_t code);

/// 编码：受控采样 -> Bus 消息。
HyBusMessage makeTagSampleMessage(const HyRuntimeTagSample& sample);

/// 编码：受控数据源状态 -> Bus 消息。
HyBusMessage makeSourceStatusMessage(const HyRuntimeSourceStatus& status);

/// 解码：Bus 消息 -> 受控采样。任何必填字段缺失/非法一律返回 false。
bool tryReadTagSample(const HyBusMessage& message,
                      HyRuntimeTagSample* out,
                      std::string* error = nullptr);

/// 解码：Bus 消息 -> 受控数据源状态。任何必填字段缺失/非法一律返回 false。
bool tryReadSourceStatus(const HyBusMessage& message,
                         HyRuntimeSourceStatus* out,
                         std::string* error = nullptr);

/// 当前 UTC 毫秒时间戳。
std::int64_t nowMillisSinceEpoch();

/// 质量码与可读名互转（诊断/日志用）。
const char* qualityName(HyRuntimeQuality quality);
const char* sourceStateName(HyRuntimeSourceState state);
const char* sourceAuthorityName(HyRuntimeSourceAuthority authority);

} // namespace Huayan::Messaging
