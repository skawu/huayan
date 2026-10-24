#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include "project/S0TrialBundleMonitor.h"
#include "project/S0MonitorSession.h"

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

namespace huayan {
namespace runtime {
namespace s0 {

/// QML-facing bridge for the S0 Trial Bundle monitor (#2917 / #2908). Exposes the
/// deterministic S0TrialBundleMonitor to the Trial Bundle UI so a non-implementation
/// target user can truthfully monitor the approved reference pump (running / fault /
/// pressure / flow, including disconnect/reconnect) without any repo / source /
/// hidden-JSON repair.
///
/// Wiring to the runtime is done by the composition root: it feeds this bridge
/// from the runtime controlled projection (MqttDataBridge Qt signals) via
/// `applyProjection` / `setConnected`, so the S0 monitor tracks what the runtime
/// actually publishes. Direct `ingest` / `setConnected` remain for harness/tests.
class S0TrialBundleQmlBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool admissible READ admissible NOTIFY monitorChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY monitorChanged)
    Q_PROPERTY(QVariantList metricsView READ metricsView NOTIFY monitorChanged)

public:
    explicit S0TrialBundleQmlBridge(QObject* parent = nullptr) : QObject(parent) {}

    bool admissible() const { return m_monitor.admissible(); }
    bool connected() const {
        return m_monitor.session.connection == S0ConnectionState::Connected;
    }

    /// Live monitor view: each entry is a map
    /// { tagName, dataType, value, freshness, sampleQuality }.
    /// freshness    = "good" | "stale"（新鲜度）
    /// sampleQuality= "good" | "bad" | "uncertain" | "unknown"（数据质量）
    QVariantList metricsView() const {
        QVariantList out;
        for (const auto& v : m_monitor.view()) {
            QVariantMap m;
            m.insert(QStringLiteral("tagName"), QString::fromStdString(v.tagName));
            m.insert(QStringLiteral("dataType"), QString::fromStdString(v.dataType));
            m.insert(QStringLiteral("value"), QString::fromStdString(v.value));
            m.insert(QStringLiteral("freshness"), QString::fromStdString(v.freshness));
            m.insert(QStringLiteral("sampleQuality"), QString::fromStdString(v.sampleQuality));
            out.append(m);
        }
        return out;
    }

    /// Load the approved canonical reference project (JSON path) and build the
    /// monitor. Returns the admission result so the UI can gate on it.
    Q_INVOKABLE bool loadReferencePump(const QString& canonicalJsonPath);

    /// Direct sample feed (UI harness / tests). Routes by the Local Runtime MQTT
    /// topic scheme `huayan/v1/tags/<tagPath>`.
    Q_INVOKABLE void ingest(const QString& tag, const QString& value) {
        m_monitor.ingest("huayan/v1/tags/" + tag.toStdString(), value.toStdString());
        emit monitorChanged();
    }

    Q_INVOKABLE void setConnected(bool on) {
        m_monitor.setConnection(on ? S0ConnectionState::Connected
                                    : S0ConnectionState::Disconnected);
        emit monitorChanged();
    }

    /// Feed a typed tag projection from the runtime controlled surface — the
    /// `MqttDataBridge::tagUpdated` signal. Routes by `tagPath` against the monitor
    /// bindings. 三轴分离：不再丢弃非 Good 样本——记录其 sample-quality，让"数据质量"
    /// 与"新鲜度"在 UI 上分别呈现（质量差但新到达 ≠ 无更新；非 Good 样本在连接态仍算新鲜）。
    Q_INVOKABLE void applyProjection(const QString& tagPath, double value, int quality) {
        using huayan::runtime::messaging::TagQuality;
        std::string sq;
        switch (static_cast<TagQuality>(quality)) {
            case TagQuality::Good:     sq = "good";     break;
            case TagQuality::Bad:      sq = "bad";      break;
            case TagQuality::Uncertain:sq = "uncertain";break;
            default:                   sq = "unknown";  break;
        }
        s0ApplyTagValue(m_monitor.session, m_monitor.bindings,
                        tagPath.toStdString(), value, sq);
        emit monitorChanged();
    }

signals:
    void monitorChanged();

private:
    S0TrialBundleMonitor m_monitor;
};

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
