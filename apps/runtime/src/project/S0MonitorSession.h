#pragma once

#include <map>
#include <string>
#include <vector>

#include "project/S0MonitorModel.h"

namespace huayan {
namespace runtime {
namespace s0 {

/// S0 monitoring connection state. The Trial Bundle truthfully reflects this:
/// while disconnected the last-known values are retained but flagged stale, and
/// no fabricated live values are shown (#2917: monitoring includes disconnect).
enum class S0ConnectionState { Connected, Disconnected };

/// User-facing view of one monitored metric.
/// 三轴分离（#2908 步骤②：质量/新鲜度/连接不可混淆）：
///   · freshness    —— 新鲜度：当前值是否是在连接态收到的新样本（good=新鲜；stale=断连保留值）；
///   · sampleQuality—— 数据质量：最后一次收到样本的质量（good/bad/uncertain/unknown）。
/// 二者独立：可能有"新到达但质量差"（freshness=good, sampleQuality=bad），
/// 也可能有"质量好但陈旧"（freshness=stale, sampleQuality=good）。
struct S0MetricView {
    std::string tagName;
    std::string dataType;      // "bool" | "double"
    std::string value;         // last received value (stringified)
    std::string freshness;     // "good" | "stale"
    std::string sampleQuality; // "good" | "bad" | "uncertain" | "unknown"
};

/// Per-session monitor state: last-known samples keyed by tag name + connection.
struct S0MonitorSession {
    S0ConnectionState connection = S0ConnectionState::Connected;
    std::map<std::string, S0MetricView> lastKnown;  // tagName -> view
};

/// Apply an incoming live sample. Honored only while Connected; samples
/// received during a disconnect are ignored (truthful monitoring). Records the
/// sample's own quality so 数据质量 stays independent from 新鲜度.
inline void s0ApplySample(S0MonitorSession& s,
                          const std::string& tagName,
                          const std::string& dataType,
                          const std::string& value,
                          const std::string& sampleQuality = "good")
{
    if (s.connection != S0ConnectionState::Connected) return;
    S0MetricView v;
    v.tagName = tagName;
    v.dataType = dataType;
    v.value = value;
    v.freshness = "good";
    v.sampleQuality = sampleQuality.empty() ? "unknown" : sampleQuality;
    s.lastKnown[tagName] = std::move(v);
}

/// Transition connection state. On disconnect every held view is flagged stale
/// (value retained); on reconnect views stay stale until a fresh sample arrives.
inline void s0SetConnection(S0MonitorSession& s, S0ConnectionState st)
{
    if (st == S0ConnectionState::Disconnected) {
        for (auto& kv : s.lastKnown) kv.second.freshness = "stale";
    }
    s.connection = st;
}

/// Derive the user-facing monitor view. Values are retained across disconnect;
/// quality reflects whether the latest sample arrived while connected.
[[nodiscard]] inline std::vector<S0MetricView> s0DeriveMonitorView(
    const S0MonitorSession& s)
{
    std::vector<S0MetricView> out;
    out.reserve(s.lastKnown.size());
    for (const auto& kv : s.lastKnown) out.push_back(kv.second);
    return out;
}

/// Trim trailing zeros so a double projects as e.g. "1.2" not "1.200000".
inline std::string s0FormatDouble(double v)
{
    std::string s = std::to_string(v);
    auto dot = s.find('.');
    if (dot != std::string::npos) {
        while (s.size() > dot + 1 && s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
    }
    return s;
}

/// Apply a typed tag value coming from the runtime controlled projection
/// (the `TagUpdate` delivered by `IRuntimeMessagingPort`). Routed by tagPath
/// against the bindings; bool tags render "true"/"false", double tags keep
/// their numeric value. Quality filtering is the caller's responsibility (the
/// runtime link drops non-Good samples). Honored only while Connected.
inline void s0ApplyTagValue(S0MonitorSession& s,
                            const std::vector<S0MqttBinding>& bindings,
                            const std::string& tagPath,
                            double value,
                            const std::string& sampleQuality = "good")
{
    if (s.connection != S0ConnectionState::Connected) return;
    for (const auto& b : bindings) {
        if (b.tagName == tagPath) {
            std::string v;
            if (b.dataType == "bool") v = (value != 0.0) ? "true" : "false";
            else v = s0FormatDouble(value);
            s0ApplySample(s, b.tagName, b.dataType, v, sampleQuality);
            return;
        }
    }
}

/// Route an incoming Local Runtime MQTT message into the monitor session.
/// `topic` is `huayan/v1/tags/<tagPath>` and `payload` is the raw value string.
/// Honored only while Connected; topics not present in `bindings` (e.g. stale
/// or foreign) are ignored. This is the wire-to-view edge of the truthful
/// monitoring path (#2917): what the runtime actually publishes is what the
/// Trial Bundle shows.
inline void s0IngestMqttMessage(S0MonitorSession& s,
                                const std::vector<S0MqttBinding>& bindings,
                                const std::string& topic,
                                const std::string& payload)
{
    if (s.connection != S0ConnectionState::Connected) return;
    for (const auto& b : bindings) {
        if (b.topic == topic) {
            s0ApplySample(s, b.tagName, b.dataType, payload, "good");
            return;
        }
    }
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
