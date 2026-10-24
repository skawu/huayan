#pragma once

#include <functional>
#include <string>

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

#include "project/S0MonitorSession.h"
#include "project/S0TrialBundleMonitor.h"

namespace huayan {
namespace runtime {
namespace s0 {

/// S0 Trial Bundle runtime link: wires the `S0TrialBundleMonitor` to the
/// runtime messaging port. The Trial Bundle consumes ONLY the controlled
/// `TagUpdate`/`ConnectionState` projections (#1187: no MQTT parsing in the
/// UI). Each sample carries its own sample-quality into the monitor (三轴分离，
/// #2908 步骤②：非 Good 不再丢弃，而是记录质量，与新鲜度分别呈现)；the port's
/// connection state drives the monitor's disconnect/reconnect.
///
/// Usage:
///   auto monitor = S0TrialBundleMonitor::fromDocument(doc);
///   S0TrialBundleRuntimeLink link(monitor);
///   link.attach(runtimePort);   // subscribes via the controlled projections
struct S0TrialBundleRuntimeLink {
    explicit S0TrialBundleRuntimeLink(S0TrialBundleMonitor& monitor)
        : m_monitor(monitor) {}

    void attach(huayan::runtime::messaging::IRuntimeMessagingPort& port)
    {
        namespace msg = huayan::runtime::messaging;
        port.setTagSink([this](const msg::TagUpdate& u) {
            // 三轴分离（#2908 步骤②）：不再丢弃非 Good 样本——记录其 sample-quality，
            // 让"数据质量"与"新鲜度"在 UI 上分别呈现（质量差但新到达 ≠ 无更新）。
            std::string sq;
            switch (static_cast<msg::TagQuality>(u.quality)) {
                case msg::TagQuality::Good:      sq = "good";     break;
                case msg::TagQuality::Bad:       sq = "bad";      break;
                case msg::TagQuality::Uncertain: sq = "uncertain";break;
                default:                         sq = "unknown";  break;
            }
            s0ApplyTagValue(m_monitor.session, m_monitor.bindings, u.tagPath, u.value, sq);
        });
        port.setStateSink([this](msg::ConnectionState st) {
            m_monitor.setConnection(st == msg::ConnectionState::Connected
                ? S0ConnectionState::Connected
                : S0ConnectionState::Disconnected);
        });
    }

private:
    S0TrialBundleMonitor& m_monitor;
};

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
