#include "HyMqttPayloadCodec.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

namespace Huayan::Adapters::Mqtt {
namespace {

using Huayan::Messaging::HyRuntimeQuality;
using Huayan::Messaging::HyRuntimeSourceAuthority;
using Huayan::Messaging::HyRuntimeSourceState;
using Huayan::Messaging::HyRuntimeSourceStatus;
using Huayan::Messaging::HyRuntimeTagSample;

constexpr const char* kSysPrefix = "_sys/";
constexpr const char* kSparkplugPrefix = "spBv1.0/";

/// 秒/毫秒判定阈值：小于 1e11 视为秒（约等于 5138 年之前的秒数）。
constexpr std::int64_t kSecondsThreshold = 100000000000LL;

void setError(std::string* error, std::string text)
{
    if (error != nullptr) {
        *error = std::move(text);
    }
}

bool startsWith(const std::string& text, const char* prefix)
{
    return text.rfind(prefix, 0) == 0;
}

std::string toLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return text;
}

bool parseJson(const std::string& payload, rapidjson::Document* doc, std::string* error)
{
    doc->Parse(payload.c_str(), payload.size());
    if (doc->HasParseError()) {
        setError(error, "MQTT 报文不是合法 JSON");
        return false;
    }
    if (!doc->IsObject()) {
        setError(error, "MQTT 报文 JSON 根节点不是对象");
        return false;
    }
    return true;
}

enum class FieldRead {
    Missing,
    Invalid,
    Ok,
};

/// 读取有限浮点字段。布尔按 1.0 / 0.0 处理（既有线上契约）。
FieldRead readFiniteDouble(const rapidjson::Value& root,
                           const char* key,
                           double* out,
                           std::string* error)
{
    const auto it = root.FindMember(key);
    if (it == root.MemberEnd()) {
        return FieldRead::Missing;
    }
    if (it->value.IsBool()) {
        *out = it->value.GetBool() ? 1.0 : 0.0;
        return FieldRead::Ok;
    }
    if (!it->value.IsNumber()) {
        setError(error, std::string("Tag 报文字段类型不是数值: ") + key);
        return FieldRead::Invalid;
    }
    const double value = it->value.GetDouble();
    if (!std::isfinite(value)) {
        setError(error, std::string("Tag 报文数值字段不是有限数（NaN/Inf）: ") + key);
        return FieldRead::Invalid;
    }
    *out = value;
    return FieldRead::Ok;
}

/// 读取整型字段。double 承载时必须是有限整数且落在 int64 范围内。
FieldRead readInt(const rapidjson::Value& root,
                  const char* key,
                  std::int64_t* out,
                  std::string* error)
{
    const auto it = root.FindMember(key);
    if (it == root.MemberEnd()) {
        return FieldRead::Missing;
    }
    if (it->value.IsInt64()) {
        *out = it->value.GetInt64();
        return FieldRead::Ok;
    }
    if (!it->value.IsNumber()) {
        setError(error, std::string("MQTT 报文字段类型不是整数: ") + key);
        return FieldRead::Invalid;
    }
    const double value = it->value.GetDouble();
    if (!std::isfinite(value)) {
        setError(error, std::string("MQTT 报文整型字段不是有限数（NaN/Inf）: ") + key);
        return FieldRead::Invalid;
    }
    double integral = 0.0;
    if (std::modf(value, &integral) != 0.0) {
        setError(error, std::string("MQTT 报文整型字段包含小数部分: ") + key);
        return FieldRead::Invalid;
    }
    constexpr double kUpperExclusive = 9223372036854775808.0;
    constexpr double kLowerInclusive = -9223372036854775808.0;
    if (!(integral >= kLowerInclusive && integral < kUpperExclusive)) {
        setError(error, std::string("MQTT 报文整型字段超出 int64 范围: ") + key);
        return FieldRead::Invalid;
    }
    *out = static_cast<std::int64_t>(integral);
    return FieldRead::Ok;
}

FieldRead readString(const rapidjson::Value& root,
                     const char* key,
                     std::string* out,
                     std::string* error)
{
    const auto it = root.FindMember(key);
    if (it == root.MemberEnd()) {
        return FieldRead::Missing;
    }
    if (!it->value.IsString()) {
        setError(error, std::string("MQTT 报文字段类型不是字符串: ") + key);
        return FieldRead::Invalid;
    }
    out->assign(it->value.GetString(), it->value.GetStringLength());
    return FieldRead::Ok;
}

/// 从 Huayan Tag 主题提取 tagPath；不属于 Tag 命名空间时返回空串。
std::string extractTagPath(const std::string& topic)
{
    const std::string prefix(Huayan::Messaging::HyRuntimeSchema::kTagTopicPrefix);
    if (!startsWith(topic, prefix.c_str())) {
        return {};
    }
    return topic.substr(prefix.size());
}

/// `_sys/` 状态文本 -> 数据源状态。未知文本一律拒绝。
bool mapSourceState(const std::string& status, HyRuntimeSourceState* out, std::string* error)
{
    const std::string lowered = toLower(status);
    if (lowered == "ok" || lowered == "online" || lowered == "connected") {
        *out = HyRuntimeSourceState::Connected;
        return true;
    }
    if (lowered == "starting" || lowered == "connecting") {
        *out = HyRuntimeSourceState::Connecting;
        return true;
    }
    if (lowered == "stopped" || lowered == "offline" || lowered == "disconnected") {
        *out = HyRuntimeSourceState::Disconnected;
        return true;
    }
    if (lowered == "error" || lowered == "failed" || lowered == "fault") {
        *out = HyRuntimeSourceState::Error;
        return true;
    }
    setError(error, "系统报文 status 取值非法: " + status);
    return false;
}

std::string inferSourceKind(const std::string& sourceName)
{
    const std::string lowered = toLower(sourceName);
    if (lowered.find("modbus") != std::string::npos) {
        return "modbus";
    }
    if (lowered.find("opcua") != std::string::npos || lowered.find("opc-ua") != std::string::npos) {
        return "opcua";
    }
    return "mqtt";
}

} // namespace

HyMqttTopicClass classifyTopic(const std::string& topic)
{
    if (startsWith(topic, kSparkplugPrefix)) {
        // Sparkplug B 是 protobuf 二进制编码，本 PR 明确不支持。
        return HyMqttTopicClass::UnsupportedEncoding;
    }
    if (startsWith(topic, kSysPrefix)) {
        return HyMqttTopicClass::SourceStatus;
    }
    if (startsWith(topic, Huayan::Messaging::HyRuntimeSchema::kTagTopicPrefix)) {
        return HyMqttTopicClass::TagData;
    }
    return HyMqttTopicClass::Unknown;
}

const char* topicClassName(HyMqttTopicClass topicClass)
{
    switch (topicClass) {
    case HyMqttTopicClass::TagData:
        return "TagData";
    case HyMqttTopicClass::SourceStatus:
        return "SourceStatus";
    case HyMqttTopicClass::UnsupportedEncoding:
        return "UnsupportedEncoding";
    case HyMqttTopicClass::Unknown:
        break;
    }
    return "Unknown";
}

bool mapExternalQualityCode(std::int64_t code, HyRuntimeQuality* out, std::string* error)
{
    if (out == nullptr) {
        setError(error, "mapExternalQualityCode: 输出参数为空");
        return false;
    }
    switch (code) {
    case 0:
        *out = HyRuntimeQuality::Good;
        return true;
    case 1:
        *out = HyRuntimeQuality::Bad;
        return true;
    case 2:
        *out = HyRuntimeQuality::Uncertain;
        return true;
    case 64:
        *out = HyRuntimeQuality::Uncertain;
        return true;
    case 192:
        *out = HyRuntimeQuality::Good;
        return true;
    default:
        break;
    }
    setError(error, "Tag 报文质量码不在受控映射表内: " + std::to_string(code));
    return false;
}

bool mapExternalQualityText(const std::string& text, HyRuntimeQuality* out, std::string* error)
{
    if (out == nullptr) {
        setError(error, "mapExternalQualityText: 输出参数为空");
        return false;
    }
    const std::string lowered = toLower(text);
    if (lowered == "good") {
        *out = HyRuntimeQuality::Good;
        return true;
    }
    if (lowered == "bad") {
        *out = HyRuntimeQuality::Bad;
        return true;
    }
    if (lowered == "uncertain") {
        *out = HyRuntimeQuality::Uncertain;
        return true;
    }
    setError(error, "Tag 报文质量文本非法: " + text);
    return false;
}

bool decodeTagSample(const std::string& topic,
                     const std::string& payload,
                     const std::string& sourceName,
                     HyRuntimeTagSample* out,
                     std::string* error)
{
    if (out == nullptr) {
        setError(error, "decodeTagSample: 输出参数为空");
        return false;
    }
    if (sourceName.empty()) {
        setError(error, "decodeTagSample: 缺少会话来源标识");
        return false;
    }

    switch (classifyTopic(topic)) {
    case HyMqttTopicClass::TagData:
        break;
    case HyMqttTopicClass::UnsupportedEncoding:
        setError(error,
                 "不支持的编码/协议: Sparkplug B（spBv1.0/）为 protobuf 二进制载荷，"
                 "Huayan 当前不支持，已丢弃: "
                     + topic);
        return false;
    case HyMqttTopicClass::SourceStatus:
        setError(error, "系统主题不属于 Tag 命名空间: " + topic);
        return false;
    case HyMqttTopicClass::Unknown:
        setError(error, "主题不属于 Tag 命名空间: " + topic);
        return false;
    }

    const std::string tagPath = extractTagPath(topic);
    if (tagPath.empty()) {
        setError(error, "主题缺少 tagPath 段: " + topic);
        return false;
    }

    rapidjson::Document doc;
    if (!parseJson(payload, &doc, error)) {
        return false;
    }

    // ── value（必填，有限数）────────────────────────────────────
    double value = 0.0;
    FieldRead valueRead = readFiniteDouble(doc, "value", &value, error);
    if (valueRead == FieldRead::Missing) {
        valueRead = readFiniteDouble(doc, "v", &value, error);
    }
    if (valueRead == FieldRead::Missing) {
        setError(error, "Tag 报文缺少必填字段 value");
        return false;
    }
    if (valueRead == FieldRead::Invalid) {
        return false;
    }

    // ── quality（必填：数值或文本至少一个，且二者不得冲突）──────
    // `quality`/`q` 允许承载数值码或质量文本；`qualityText`/`qt` 只允许文本。
    std::int64_t qualityCode = 0;
    std::string qualityText;
    FieldRead codeRead = FieldRead::Missing;
    FieldRead textRead = FieldRead::Missing;

    for (const char* key : {"quality", "q"}) {
        const auto it = doc.FindMember(key);
        if (it == doc.MemberEnd()) {
            continue;
        }
        if (it->value.IsString()) {
            textRead = readString(doc, key, &qualityText, error);
        } else {
            codeRead = readInt(doc, key, &qualityCode, error);
        }
        break;
    }
    if (codeRead == FieldRead::Invalid || textRead == FieldRead::Invalid) {
        return false;
    }

    if (textRead == FieldRead::Missing) {
        textRead = readString(doc, "qualityText", &qualityText, error);
        if (textRead == FieldRead::Missing) {
            textRead = readString(doc, "qt", &qualityText, error);
        }
        if (textRead == FieldRead::Invalid) {
            return false;
        }
    }

    if (codeRead == FieldRead::Missing && textRead == FieldRead::Missing) {
        setError(error, "Tag 报文缺少必填字段 quality");
        return false;
    }

    HyRuntimeQuality quality = HyRuntimeQuality::Bad;
    if (codeRead == FieldRead::Ok) {
        if (!mapExternalQualityCode(qualityCode, &quality, error)) {
            return false;
        }
    }
    if (textRead == FieldRead::Ok) {
        HyRuntimeQuality textQuality = HyRuntimeQuality::Bad;
        if (!mapExternalQualityText(qualityText, &textQuality, error)) {
            return false;
        }
        if (codeRead == FieldRead::Ok && textQuality != quality) {
            setError(error,
                     std::string("Tag 报文质量码与质量文本冲突: ")
                         + std::to_string(qualityCode) + " vs " + qualityText);
            return false;
        }
        quality = textQuality;
    }

    // ── timestamp（必填，且必须落在合法区间）────────────────────
    std::int64_t timestampMs = 0;
    FieldRead tsRead = readInt(doc, "timestampMs", &timestampMs, error);
    if (tsRead == FieldRead::Invalid) {
        return false;
    }
    if (tsRead == FieldRead::Missing) {
        std::int64_t raw = 0;
        FieldRead rawRead = readInt(doc, "timestamp", &raw, error);
        if (rawRead == FieldRead::Missing) {
            rawRead = readInt(doc, "ts", &raw, error);
        }
        if (rawRead == FieldRead::Invalid) {
            return false;
        }
        if (rawRead == FieldRead::Missing) {
            setError(error, "Tag 报文缺少必填字段 timestampMs");
            return false;
        }
        // 既有线上契约允许以秒为单位；小于阈值视为秒并换算成毫秒。
        timestampMs = (raw > 0 && raw < kSecondsThreshold) ? raw * 1000 : raw;
        tsRead = FieldRead::Ok;
    }
    if (!Huayan::Messaging::isValidTimestampMs(timestampMs)) {
        setError(error, "Tag 报文时间戳非法: " + std::to_string(timestampMs));
        return false;
    }

    HyRuntimeTagSample sample;
    sample.tagPath = tagPath;
    sample.value = value;
    sample.quality = quality;
    sample.timestampMs = timestampMs;
    sample.source = sourceName;

    if (!Huayan::Messaging::validateTagSample(sample, error)) {
        return false;
    }

    *out = sample;
    return true;
}

bool decodeSourceStatus(const std::string& topic,
                        const std::string& payload,
                        HyRuntimeSourceStatus* out,
                        std::string* error)
{
    if (out == nullptr) {
        setError(error, "decodeSourceStatus: 输出参数为空");
        return false;
    }

    if (classifyTopic(topic) != HyMqttTopicClass::SourceStatus) {
        setError(error, "主题不属于系统状态命名空间: " + topic);
        return false;
    }

    rapidjson::Document doc;
    if (!parseJson(payload, &doc, error)) {
        return false;
    }

    std::string name;
    if (readString(doc, "name", &name, error) != FieldRead::Ok || name.empty()) {
        setError(error, "系统报文缺少必填字段 name");
        return false;
    }

    std::string statusText;
    if (readString(doc, "status", &statusText, error) != FieldRead::Ok || statusText.empty()) {
        setError(error, "系统报文缺少必填字段 status");
        return false;
    }

    HyRuntimeSourceState state = HyRuntimeSourceState::Error;
    if (!mapSourceState(statusText, &state, error)) {
        return false;
    }

    std::string detail;
    if (readString(doc, "detail", &detail, error) == FieldRead::Invalid) {
        return false;
    }

    std::int64_t timestampMs = 0;
    const FieldRead tsRead = readInt(doc, "timestampMs", &timestampMs, error);
    if (tsRead == FieldRead::Invalid) {
        return false;
    }
    if (tsRead == FieldRead::Missing) {
        // 系统状态报文允许不带时间戳：使用本地接收时刻作为观测时间。
        timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    } else if (!Huayan::Messaging::isValidTimestampMs(timestampMs)) {
        setError(error, "系统报文时间戳非法: " + std::to_string(timestampMs));
        return false;
    }

    HyRuntimeSourceStatus status;
    status.source = name;
    status.kind = inferSourceKind(name);
    // Issue #1188 P0-2：`_sys/*` 外部业务报文**固定**为 ExternalSource，
    // 绝不因报文中 `name` 字段获得 Session 权威。Runtime `connected`
    // 只接受 “主 source + Session 权威” 的状态。
    status.authority = HyRuntimeSourceAuthority::ExternalSource;
    status.state = state;
    status.detail = detail;
    status.timestampMs = timestampMs;

    if (!Huayan::Messaging::validateSourceStatus(status, error)) {
        return false;
    }

    *out = status;
    return true;
}

std::string encodeTagCommand(double value, std::int64_t timestampMs)
{
    // 失败关闭：非有限值绝不编码成报文，返回空串由调用方判定为错误。
    if (!std::isfinite(value)) {
        return {};
    }
    if (!Huayan::Messaging::isValidTimestampMs(timestampMs)) {
        return {};
    }

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);

    writer.StartObject();
    writer.Key("value");
    writer.Double(value);
    writer.Key("quality");
    writer.Int(static_cast<int>(HyRuntimeQuality::Good));
    writer.Key("qualityText");
    writer.String("Good");
    writer.Key("timestampMs");
    writer.Int64(timestampMs);
    writer.EndObject();

    return std::string(buffer.GetString(), buffer.GetSize());
}

} // namespace Huayan::Adapters::Mqtt
