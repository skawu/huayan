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
struct S0MetricView {
    std::string tagName;
    std::string dataType;   // "bool" | "double"
    std::string value;      // last known value (stringified)
    std::string quality;    // derived view status ("good" | "uncertain" | "stale")
    std::string sampleQuality; // "good" | "bad" | "uncertain" | "unknown"
    std::string freshness;     // "fresh" | "stale" | "no-data"
};

/// Per-session monitor state: last-known samples keyed by tag name + connection.
struct S0MonitorSession {
    S0ConnectionState connection = S0ConnectionState::Connected;
    std::map<std::string, S0MetricView> lastKnown;  // tagName -> view
};

/// Apply an incoming live sample. Honored only while Connected; samples
/// received during a disconnect are ignored (truthful monitoring).
inline void s0ApplySample(S0MonitorSession& s,
                          const std::string& tagName,
                          const std::string& dataType,
                          const std::string& value)
{
    if (s.connection != S0ConnectionState::Connected) return;
    S0MetricView v;
    v.tagName = tagName;
    v.dataType = dataType;
    v.value = value;
    v.quality = "good";
    v.sampleQuality = "good";
    v.freshness = "fresh";
    s.lastKnown[tagName] = std::move(v);
}

/// Transition connection state. On disconnect every held view is flagged stale
/// (value retained); on reconnect views stay stale until a fresh sample arrives.
inline void s0SetConnection(S0MonitorSession& s, S0ConnectionState st)
{
    if (st == S0ConnectionState::Disconnected) {
        for (auto& kv : s.lastKnown) {
            kv.second.quality = "stale";
            if (kv.second.freshness != "no-data")
                kv.second.freshness = "stale";
        }
    }
    s.connection = st;
}

/// A Bad/Uncertain wire sample does not replace the last valid value. The
/// sample quality axis reflects the new failure while that retained value is
/// stale (or absent if no valid sample has ever arrived).
inline void s0ApplyInvalidQuality(S0MonitorSession& s,
                                 const std::string& tagName,
                                 const std::string& dataType,
                                 const std::string& sampleQuality)
{
    if (s.connection != S0ConnectionState::Connected) return;
    auto it = s.lastKnown.find(tagName);
    if (it == s.lastKnown.end()) {
        S0MetricView missing;
        missing.tagName = tagName;
        missing.dataType = dataType;
        missing.value = "--";
        missing.quality = "stale";
        missing.sampleQuality = sampleQuality;
        missing.freshness = "no-data";
        s.lastKnown.emplace(tagName, std::move(missing));
    } else {
        it->second.sampleQuality = sampleQuality;
        it->second.quality = "stale";
        if (it->second.freshness != "no-data")
            it->second.freshness = "stale";
    }
}

/// Derive the user-facing monitor view. Values are retained across disconnect;
/// sample quality and last-value freshness remain separate axes.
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
                            double value)
{
    if (s.connection != S0ConnectionState::Connected) return;
    for (const auto& b : bindings) {
        if (b.tagName == tagPath) {
            std::string v;
            if (b.dataType == "bool") v = (value != 0.0) ? "true" : "false";
            else v = s0FormatDouble(value);
            s0ApplySample(s, b.tagName, b.dataType, v);
            return;
        }
    }
}

/// An Uncertain observation is still a new accepted value in the canonical
/// Runtime TagService. It must update the derived monitor value/freshness while
/// keeping sample-quality=uncertain (never mislabel it Good or Stale).
inline void s0ApplyUncertainTagValue(S0MonitorSession& s,
                                    const std::vector<S0MqttBinding>& bindings,
                                    const std::string& tagPath,
                                    double value)
{
    if (s.connection != S0ConnectionState::Connected) return;
    s0ApplyTagValue(s, bindings, tagPath, value);
    auto it = s.lastKnown.find(tagPath);
    if (it != s.lastKnown.end()) {
        it->second.sampleQuality = "uncertain";
        it->second.quality = "uncertain";
        it->second.freshness = "fresh";
    }
}

/// Project source quality independently from the last valid value/freshness.
/// The caller passes only a verified Bad or Uncertain quality token.
inline void s0ApplyTagQuality(S0MonitorSession& s,
                              const std::vector<S0MqttBinding>& bindings,
                              const std::string& tagPath,
                              const std::string& quality)
{
    if (quality != "bad" && quality != "uncertain") return;
    for (const auto& b : bindings) {
        if (b.tagName == tagPath) {
            s0ApplyInvalidQuality(s, b.tagName, b.dataType, quality);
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
            s0ApplySample(s, b.tagName, b.dataType, payload);
            return;
        }
    }
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
