#include "HyRuntimeContracts.h"

#include <chrono>
#include <cmath>
#include <limits>

namespace Huayan::Messaging {
namespace {

void setError(std::string* error, std::string text)
{
    if (error != nullptr) {
        *error = std::move(text);
    }
}

/// 读取必填字符串字段。缺失或类型不符一律失败。
bool requireString(const HyBusMessage& message,
                   const std::string& key,
                   bool allowEmpty,
                   std::string* out,
                   std::string* error)
{
    const auto it = message.payload.find(key);
    if (it == message.payload.end()) {
        setError(error, "受控消息缺少必填字段: " + key);
        return false;
    }
    const auto* value = std::get_if<std::string>(&it->second);
    if (value == nullptr) {
        setError(error, "受控消息字段类型不是字符串: " + key);
        return false;
    }
    if (!allowEmpty && value->empty()) {
        setError(error, "受控消息必填字段为空: " + key);
        return false;
    }
    *out = *value;
    return true;
}

/// 读取可选字符串字段。字段可以不存在，但存在时类型必须正确。
bool readOptionalString(const HyBusMessage& message,
                        const std::string& key,
                        std::string* out,
                        std::string* error)
{
    const auto it = message.payload.find(key);
    if (it == message.payload.end()) {
        out->clear();
        return true;
    }
    const auto* value = std::get_if<std::string>(&it->second);
    if (value == nullptr) {
        setError(error, "受控消息字段类型不是字符串: " + key);
        return false;
    }
    *out = *value;
    return true;
}

/// double -> int64 的安全转换：必须有限、整数、且在 int64 可表示范围内。
bool narrowToInt64(double value, std::int64_t* out, std::string* error, const std::string& key)
{
    if (!std::isfinite(value)) {
        setError(error, "受控消息字段不是有限数值（NaN/Inf）: " + key);
        return false;
    }
    double integral = 0.0;
    if (std::modf(value, &integral) != 0.0) {
        setError(error, "受控消息整型字段包含小数部分: " + key);
        return false;
    }
    // 2^63 无法用 int64 精确表示，使用严格小于上界的双精度比较。
    constexpr double kUpperExclusive = 9223372036854775808.0;
    constexpr double kLowerInclusive = -9223372036854775808.0;
    if (!(integral >= kLowerInclusive && integral < kUpperExclusive)) {
        setError(error, "受控消息整型字段超出 int64 范围: " + key);
        return false;
    }
    *out = static_cast<std::int64_t>(integral);
    return true;
}

/// 读取必填整型字段。允许 double 承载，但必须通过整数性与范围检查。
bool requireInt(const HyBusMessage& message,
                const std::string& key,
                std::int64_t* out,
                std::string* error)
{
    const auto it = message.payload.find(key);
    if (it == message.payload.end()) {
        setError(error, "受控消息缺少必填字段: " + key);
        return false;
    }
    if (const auto* value = std::get_if<std::int64_t>(&it->second)) {
        *out = *value;
        return true;
    }
    if (const auto* value = std::get_if<double>(&it->second)) {
        return narrowToInt64(*value, out, error, key);
    }
    setError(error, "受控消息字段类型不是整数: " + key);
    return false;
}

/// 读取必填浮点字段。拒绝 NaN / Inf。
bool requireFiniteDouble(const HyBusMessage& message,
                         const std::string& key,
                         double* out,
                         std::string* error)
{
    const auto it = message.payload.find(key);
    if (it == message.payload.end()) {
        setError(error, "受控消息缺少必填字段: " + key);
        return false;
    }
    double parsed = 0.0;
    if (const auto* value = std::get_if<double>(&it->second)) {
        parsed = *value;
    } else if (const auto* value = std::get_if<std::int64_t>(&it->second)) {
        parsed = static_cast<double>(*value);
    } else {
        setError(error, "受控消息字段类型不是数值: " + key);
        return false;
    }
    if (!std::isfinite(parsed)) {
        setError(error, "受控消息数值字段不是有限数（NaN/Inf）: " + key);
        return false;
    }
    *out = parsed;
    return true;
}

std::chrono::system_clock::time_point toTimePoint(std::int64_t millis)
{
    return std::chrono::system_clock::time_point(std::chrono::milliseconds(millis));
}

} // namespace

bool isValidTimestampMs(std::int64_t timestampMs)
{
    return timestampMs >= HyRuntimeSchema::kMinValidTimestampMs
        && timestampMs <= HyRuntimeSchema::kMaxValidTimestampMs;
}

bool isValidQualityCode(std::int64_t code)
{
    return code >= static_cast<std::int64_t>(HyRuntimeQuality::Good)
        && code <= static_cast<std::int64_t>(HyRuntimeQuality::Uncertain);
}

bool isValidSourceStateCode(std::int64_t code)
{
    return code >= static_cast<std::int64_t>(HyRuntimeSourceState::Disconnected)
        && code <= static_cast<std::int64_t>(HyRuntimeSourceState::Error);
}

bool isValidSourceAuthorityCode(std::int64_t code)
{
    return code >= static_cast<std::int64_t>(HyRuntimeSourceAuthority::Session)
        && code <= static_cast<std::int64_t>(HyRuntimeSourceAuthority::Mock);
}

std::string tagTopicFor(const std::string& tagPath)
{
    return std::string(HyRuntimeSchema::kTagTopicPrefix) + tagPath;
}

std::string tagPathFromTopic(const std::string& topic)
{
    const std::string prefix(HyRuntimeSchema::kTagTopicPrefix);
    if (topic.rfind(prefix, 0) != 0) {
        return {};
    }
    return topic.substr(prefix.size());
}

bool validateTagSample(const HyRuntimeTagSample& sample, std::string* error)
{
    if (sample.tagPath.empty()) {
        setError(error, "Tag 采样缺少 tagPath");
        return false;
    }
    if (!std::isfinite(sample.value)) {
        setError(error, "Tag 采样 value 不是有限数（NaN/Inf）: " + sample.tagPath);
        return false;
    }
    if (!isValidQualityCode(static_cast<std::int64_t>(sample.quality))) {
        setError(error, "Tag 采样质量码非法: " + sample.tagPath);
        return false;
    }
    if (!isValidTimestampMs(sample.timestampMs)) {
        setError(error, "Tag 采样时间戳非法: " + sample.tagPath);
        return false;
    }
    if (sample.source.empty()) {
        setError(error, "Tag 采样缺少 source（会话身份）: " + sample.tagPath);
        return false;
    }
    return true;
}

bool validateSourceStatus(const HyRuntimeSourceStatus& status, std::string* error)
{
    if (status.source.empty()) {
        setError(error, "数据源状态缺少 source");
        return false;
    }
    if (status.kind.empty()) {
        setError(error, "数据源状态缺少 kind: " + status.source);
        return false;
    }
    if (!isValidSourceStateCode(static_cast<std::int64_t>(status.state))) {
        setError(error, "数据源状态码非法: " + status.source);
        return false;
    }
    if (!isValidSourceAuthorityCode(static_cast<std::int64_t>(status.authority))) {
        setError(error, "数据源权威来源码非法: " + status.source);
        return false;
    }
    if (!isValidTimestampMs(status.timestampMs)) {
        setError(error, "数据源状态时间戳非法: " + status.source);
        return false;
    }
    return true;
}

HyBusMessage makeTagSampleMessage(const HyRuntimeTagSample& sample)
{
    HyBusMessage message;
    message.topic = tagTopicFor(sample.tagPath);
    message.schema = HyRuntimeSchema::kTagSample;
    message.timestamp = toTimePoint(sample.timestampMs);
    message.payload.emplace("tagPath", sample.tagPath);
    message.payload.emplace("value", sample.value);
    message.payload.emplace("quality", static_cast<std::int64_t>(sample.quality));
    message.payload.emplace("timestampMs", sample.timestampMs);
    message.payload.emplace("source", sample.source);
    return message;
}

HyBusMessage makeSourceStatusMessage(const HyRuntimeSourceStatus& status)
{
    HyBusMessage message;
    message.topic = std::string(HyRuntimeSchema::kSourceTopicPrefix) + status.source;
    message.schema = HyRuntimeSchema::kSourceStatus;
    message.timestamp = toTimePoint(status.timestampMs);
    message.payload.emplace("source", status.source);
    message.payload.emplace("kind", status.kind);
    message.payload.emplace("authority", static_cast<std::int64_t>(status.authority));
    message.payload.emplace("state", static_cast<std::int64_t>(status.state));
    message.payload.emplace("detail", status.detail);
    message.payload.emplace("timestampMs", status.timestampMs);
    return message;
}

bool tryReadTagSample(const HyBusMessage& message, HyRuntimeTagSample* out, std::string* error)
{
    if (out == nullptr) {
        setError(error, "tryReadTagSample: 输出参数为空");
        return false;
    }
    if (message.schema != HyRuntimeSchema::kTagSample) {
        setError(error, "受控消息 schema 不是 Tag 采样: " + message.schema);
        return false;
    }

    HyRuntimeTagSample sample;

    // tagPath 必填：优先使用 payload，缺失时才允许由主题还原。
    if (message.payload.find("tagPath") != message.payload.end()) {
        if (!requireString(message, "tagPath", /*allowEmpty=*/false, &sample.tagPath, error)) {
            return false;
        }
    } else {
        sample.tagPath = tagPathFromTopic(message.topic);
        if (sample.tagPath.empty()) {
            setError(error, "受控消息缺少必填字段: tagPath");
            return false;
        }
    }

    if (!requireFiniteDouble(message, "value", &sample.value, error)) {
        return false;
    }

    std::int64_t quality = 0;
    if (!requireInt(message, "quality", &quality, error)) {
        return false;
    }
    if (!isValidQualityCode(quality)) {
        setError(error, "受控消息质量码非法: " + std::to_string(quality));
        return false;
    }
    sample.quality = static_cast<HyRuntimeQuality>(quality);

    if (!requireInt(message, "timestampMs", &sample.timestampMs, error)) {
        return false;
    }
    if (!isValidTimestampMs(sample.timestampMs)) {
        setError(error, "受控消息时间戳非法: " + std::to_string(sample.timestampMs));
        return false;
    }

    if (!requireString(message, "source", /*allowEmpty=*/false, &sample.source, error)) {
        return false;
    }

    *out = sample;
    return true;
}

bool tryReadSourceStatus(const HyBusMessage& message,
                         HyRuntimeSourceStatus* out,
                         std::string* error)
{
    if (out == nullptr) {
        setError(error, "tryReadSourceStatus: 输出参数为空");
        return false;
    }
    if (message.schema != HyRuntimeSchema::kSourceStatus) {
        setError(error, "受控消息 schema 不是数据源状态: " + message.schema);
        return false;
    }

    HyRuntimeSourceStatus status;

    if (!requireString(message, "source", /*allowEmpty=*/false, &status.source, error)) {
        return false;
    }
    if (!requireString(message, "kind", /*allowEmpty=*/false, &status.kind, error)) {
        return false;
    }
    if (!readOptionalString(message, "detail", &status.detail, error)) {
        return false;
    }

    std::int64_t state = 0;
    if (!requireInt(message, "state", &state, error)) {
        return false;
    }
    if (!isValidSourceStateCode(state)) {
        setError(error, "受控消息数据源状态码非法: " + std::to_string(state));
        return false;
    }
    status.state = static_cast<HyRuntimeSourceState>(state);

    std::int64_t authority = 0;
    if (!requireInt(message, "authority", &authority, error)) {
        return false;
    }
    if (!isValidSourceAuthorityCode(authority)) {
        setError(error, "受控消息数据源权威来源码非法: " + std::to_string(authority));
        return false;
    }
    status.authority = static_cast<HyRuntimeSourceAuthority>(authority);

    if (!requireInt(message, "timestampMs", &status.timestampMs, error)) {
        return false;
    }
    if (!isValidTimestampMs(status.timestampMs)) {
        setError(error, "受控消息时间戳非法: " + std::to_string(status.timestampMs));
        return false;
    }

    *out = status;
    return true;
}

std::int64_t nowMillisSinceEpoch()
{
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

const char* qualityName(HyRuntimeQuality quality)
{
    switch (quality) {
    case HyRuntimeQuality::Good:
        return "Good";
    case HyRuntimeQuality::Uncertain:
        return "Uncertain";
    case HyRuntimeQuality::Bad:
        break;
    }
    return "Bad";
}

const char* sourceStateName(HyRuntimeSourceState state)
{
    switch (state) {
    case HyRuntimeSourceState::Disconnected:
        return "Disconnected";
    case HyRuntimeSourceState::Connecting:
        return "Connecting";
    case HyRuntimeSourceState::Connected:
        return "Connected";
    case HyRuntimeSourceState::Error:
        break;
    }
    return "Error";
}

const char* sourceAuthorityName(HyRuntimeSourceAuthority authority)
{
    switch (authority) {
    case HyRuntimeSourceAuthority::Session:
        return "Session";
    case HyRuntimeSourceAuthority::ExternalSource:
        return "ExternalSource";
    case HyRuntimeSourceAuthority::ProtocolDiagnostic:
        return "ProtocolDiagnostic";
    case HyRuntimeSourceAuthority::Mock:
        break;
    }
    return "Mock";
}

} // namespace Huayan::Messaging
