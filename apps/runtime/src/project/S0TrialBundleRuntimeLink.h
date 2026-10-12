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
/// UI). Good-quality samples are applied to the monitor; non-Good samples are
/// dropped; the port's connection state drives the monitor's disconnect/reconnect.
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
            if (u.quality != static_cast<int>(msg::TagQuality::Good)) return;
            s0ApplyTagValue(m_monitor.session, m_monitor.bindings, u.tagPath, u.value);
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
