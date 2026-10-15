#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <utility>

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
    // UI-only convenience: last successful non-secret endpoint hint. It is NOT
    // a Runtime EnvironmentBindingSet and never activates a package/session.
    Q_PROPERTY(QString preferredBrokerEndpoint READ preferredBrokerEndpoint
               NOTIFY preferredBrokerEndpointChanged)

public:
    explicit S0TrialBundleQmlBridge(QObject* parent = nullptr) : QObject(parent) {
        // The UI starts disconnected: the operator must explicitly start a
        // real adapter session. The S0 model must not claim connectivity.
        m_monitor.setConnection(S0ConnectionState::Disconnected);
    }

    bool admissible() const { return m_monitor.admissible(); }
    bool connected() const {
        return m_packageSessionActive
            && m_monitor.session.connection == S0ConnectionState::Connected;
    }

    /// Always show the approved four monitored points. Before a real sample
    /// arrives, every value is "no-data", never a fabricated 0 or Good.
    /// A disconnect retains last-known values but marks them stale.
    QVariantList metricsView() const {
        QVariantList out;
        for (const auto& metric : m_monitor.model.metrics) {
            QVariantMap entry;
            entry.insert(QStringLiteral("tagName"), QString::fromStdString(metric.name));
            entry.insert(QStringLiteral("dataType"), QString::fromStdString(metric.dataType));
            entry.insert(QStringLiteral("description"), QString::fromStdString(metric.description));
            entry.insert(QStringLiteral("unit"), QString::fromStdString(metric.unit));
            const auto observed = m_monitor.session.lastKnown.find(metric.name);
            if (observed == m_monitor.session.lastKnown.end()) {
                entry.insert(QStringLiteral("value"), QStringLiteral("--"));
                entry.insert(QStringLiteral("quality"), QStringLiteral("no-data"));
                entry.insert(QStringLiteral("sampleQuality"), QStringLiteral("unknown"));
                entry.insert(QStringLiteral("freshness"), QStringLiteral("no-data"));
            } else {
                entry.insert(QStringLiteral("value"),
                             QString::fromStdString(observed->second.value));
                entry.insert(QStringLiteral("quality"),
                             QString::fromStdString(observed->second.quality));
                entry.insert(QStringLiteral("sampleQuality"),
                             QString::fromStdString(observed->second.sampleQuality));
                entry.insert(QStringLiteral("freshness"),
                             QString::fromStdString(observed->second.freshness));
            }
            out.append(entry);
        }
        return out;
    }

    /// Non-secret operator convenience only. Reading this preference never
    /// changes the active MQTT session or RuntimePackage environment selection.
    QString preferredBrokerEndpoint() const;
    Q_INVOKABLE bool rememberBrokerEndpoint(const QString& endpoint);
    Q_INVOKABLE void forgetBrokerEndpoint();

    /// Load the approved canonical reference project (JSON path) and build the
    /// monitor. Returns the admission result so the UI can gate on it.
    Q_INVOKABLE bool loadReferencePump(const QString& canonicalJsonPath);

    /// Direct sample feed (UI harness / tests). Routes by the Local Runtime MQTT
    /// topic scheme `huayan/v1/tags/<tagPath>`.
    Q_INVOKABLE void ingest(const QString& tag, const QString& value) {
        m_monitor.ingest("huayan/v1/tags/" + tag.toStdString(), value.toStdString());
        emit monitorChanged();
    }

    Q_INVOKABLE void setPackageSessionActive(bool active) {
        if (active == m_packageSessionActive) return;
        if (active) {
            // New verified package run: measurements from a former broker or
            // a generic dashboard session must never be inherited as live S0.
            m_monitor.session.lastKnown.clear();
        }
        m_packageSessionActive = active;
        m_monitor.setConnection(S0ConnectionState::Disconnected);
        emit monitorChanged();
    }

    Q_INVOKABLE void setConnected(bool on) {
        m_monitor.setConnection(on && m_packageSessionActive
                                    ? S0ConnectionState::Connected
                                    : S0ConnectionState::Disconnected);
        emit monitorChanged();
    }

    /// Project ONLY canonical ITagService current-state facts. This view does
    /// not have an independent sampling clock, transport broker or sample cache
    /// authority; it is updated after the canonical state emits its change.
    Q_INVOKABLE void applyCanonicalCurrentState(const QString& tagName,
                                                const QVariantMap& state) {
        if (!m_monitor.admissible() || !m_packageSessionActive) return;
        const auto name = tagName.toStdString();
        bool expected = false;
        for (const auto& binding : m_monitor.bindings) {
            if (binding.tagName == name) { expected = true; break; }
        }
        if (!expected) return;

        if (state.value(QStringLiteral("observation")).toString()
                != QStringLiteral("observed")
            || state.value(QStringLiteral("freshness")).toString()
                == QStringLiteral("never-observed")) {
            m_monitor.session.lastKnown.erase(name);
            emit monitorChanged();
            return;
        }
        S0MetricView view;
        view.tagName = name;
        const QString type = state.value(QStringLiteral("dataType")).toString();
        view.dataType = type.toStdString();
        const QVariant value = state.value(QStringLiteral("value"));
        if (type == QStringLiteral("bool"))
            view.value = value.toBool() ? "true" : "false";
        else if (type == QStringLiteral("double"))
            view.value = s0FormatDouble(value.toDouble());
        else
            view.value = "--";

        const QString quality = state.value(QStringLiteral("sampleQuality"))
                                    .toString();
        const QString freshness = state.value(QStringLiteral("freshness"))
                                      .toString();
        const QString connectivity = state.value(QStringLiteral("connectivity"))
                                         .toString();
        view.sampleQuality = (quality == QStringLiteral("good")
                              || quality == QStringLiteral("bad")
                              || quality == QStringLiteral("uncertain"))
                                 ? quality.toStdString() : "unknown";
        // Connectivity and temporal freshness are independent of quality.
        // Disconnect/Error must not render the last-known value as live.
        view.freshness = (freshness == QStringLiteral("fresh")
                          && connectivity == QStringLiteral("connected"))
                             ? "fresh" : "stale";
        view.quality = view.freshness == "stale" ? "stale" : view.sampleQuality;
        m_monitor.session.lastKnown[name] = std::move(view);
        emit monitorChanged();
    }

    /// Feed a typed tag projection from the runtime controlled surface — the
    /// `MqttDataBridge::tagUpdated` signal. Routes by `tagPath` against the monitor
    /// bindings; only `Good` quality is applied (the runtime link path drops
    /// non-Good samples). Connection state gates freshness (see S0MonitorSession).
    Q_INVOKABLE void applyProjection(const QString& tagPath, double value, int quality) {
        using huayan::runtime::messaging::TagQuality;
        if (quality == static_cast<int>(TagQuality::Good)) {
            s0ApplyTagValue(m_monitor.session, m_monitor.bindings,
                            tagPath.toStdString(), value);
        } else if (quality == static_cast<int>(TagQuality::Uncertain)) {
            // A newly accepted Uncertain observation carries a current value
            // and Fresh acquisition time in canonical ITagService; show that
            // value without confusing sample quality and temporal freshness.
            s0ApplyUncertainTagValue(m_monitor.session, m_monitor.bindings,
                                     tagPath.toStdString(), value);
        } else if (quality == static_cast<int>(TagQuality::Bad)) {
            // Bad wire quality must not overwrite the last usable value.
            s0ApplyTagQuality(m_monitor.session, m_monitor.bindings,
                              tagPath.toStdString(), "bad");
        } else {
            return;
        }
        emit monitorChanged();
    }

signals:
    void monitorChanged();
    void preferredBrokerEndpointChanged();

private:
    S0TrialBundleMonitor m_monitor;
    bool m_packageSessionActive{false};
};

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
