#include "hymqttdiagnosis.h"
#include "MqttRepository.h"

#include <QStringDecoder>
#include <QRegularExpression>
#include <QVariant>
#include <chrono>
#include <cmath>
#include <thread>

namespace huayan::designer {
namespace {
using domain::adapter::ConnectionState;
using domain::adapter::MqttBroker;
using domain::adapter::MqttTopic;
using infrastructure::adapter::MqttRepository;

QVariantMap resultIdentity(const MqttDiagnosisRequest& r)
{
    return {{QStringLiteral("projectId"), r.projectId},
            {QStringLiteral("revision"), r.revision},
            {QStringLiteral("connectionId"), r.connectionId},
            {QStringLiteral("dataSourceId"), r.sourceId},
            {QStringLiteral("pointId"), r.pointId},
            {QStringLiteral("tagPath"), r.tagPath},
            {QStringLiteral("valueType"), r.valueType},
            {QStringLiteral("origin"), QStringLiteral("unverified")},
            {QStringLiteral("quality"), QStringLiteral("unverified")}};
}

bool parseObservation(const std::string& payload, const QString& type, QVariant& value)
{
    // Existing wire contract is a raw UTF-8 scalar, not a fabricated JSON
    // envelope. Reject malformed encoding and non-finite/out-of-range numbers.
    if (payload.size() > 64 * 1024) return false;
    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString raw = decoder.decode(QByteArrayView(payload.data(), static_cast<qsizetype>(payload.size())));
    if (decoder.hasError()) return false;
    const QString text = raw.trimmed();
    if (type == QStringLiteral("string")) {
        value = raw;
        return true;
    }
    if (type == QStringLiteral("bool")) {
        if (text == QStringLiteral("true")) { value = true; return true; }
        if (text == QStringLiteral("false")) { value = false; return true; }
        return false;
    }
    if (type == QStringLiteral("int")) {
        static const QRegularExpression integer(QStringLiteral("^[+-]?[0-9]+$"));
        bool ok = false;
        const auto n = text.toLongLong(&ok, 10);
        if (!integer.match(text).hasMatch() || !ok ||
            n < -9007199254740991LL || n > 9007199254740991LL) return false;
        value = n;
        return true;
    }
    if (type == QStringLiteral("double")) {
        bool ok = false;
        const double n = text.toDouble(&ok);
        if (!ok || !std::isfinite(n)) return false;
        value = n;
        return true;
    }
    return false;
}
} // namespace

QVariantMap diagnoseMqttEndpoint(const MqttDiagnosisRequest& r)
{
    using namespace std::chrono_literals;
    QVariantMap result = resultIdentity(r);
    const auto finish = [&](const char* status) {
        result.insert(QStringLiteral("status"), QString::fromLatin1(status));
        return result;
    };
    try {
        // Bounded observation buffer; no long-lived design-time cache.
        MqttRepository repo(1);
        MqttBroker broker;
        broker.brokerId = r.sourceId.toStdString();
        broker.host = r.host.toStdString();
        broker.port = r.port;
        broker.clientId = MqttRepository::makeId("hy-diag");
        if (repo.addBroker(broker).brokerId.empty()) return finish("invalid_source");
        MqttTopic topic;
        topic.brokerId = broker.brokerId;
        topic.topicId = r.pointId.toStdString();
        topic.topic = "huayan/v1/tags/" + r.tagPath.toStdString();
        topic.direction = "sub";
        topic.qos = 0;
        const bool sourceOnly = r.connectionId.isEmpty();
        if (!sourceOnly && repo.addTopic(topic).topicId.empty()) return finish("invalid_point");
        const auto connected = repo.connect(broker.brokerId);
        if (connected.state != ConnectionState::connected)
            return finish(connected.detail == "subscribe failed" ? "subscribe_failed" : "connect_failed");
        if (sourceOnly) {
            result.insert(QStringLiteral("observedAt"), static_cast<qlonglong>(connected.lastConnected));
            // CONNACK confirms only this point-in-time connection, not a live sample.
            result.insert(QStringLiteral("origin"), QStringLiteral("broker_handshake"));
            return finish("connection_verified");
        }

        const auto deadline = std::chrono::steady_clock::now() + 2s;
        do {
            const auto sample = repo.latestBrokerObservation(topic.topicId);
            if (sample) {
                result.insert(QStringLiteral("origin"), QStringLiteral("broker"));
                result.insert(QStringLiteral("observedAt"), static_cast<qlonglong>(sample->timestamp));
                result.insert(QStringLiteral("retained"), sample->retained);
                // The broker observation proves transport and type, not device
                // quality; no quality/field timestamp was supplied on the wire.
                result.insert(QStringLiteral("freshness"), sample->retained
                    ? QStringLiteral("retained") : QStringLiteral("received"));
                QVariant value;
                if (!parseObservation(sample->payload, r.valueType, value))
                    return finish("invalid_payload");
                result.insert(QStringLiteral("value"), value);
                return finish(sample->retained ? "retained_sample" : "observed");
            }
            if (repo.getStatus(broker.brokerId).state != ConnectionState::connected)
                return finish("connection_lost");
            std::this_thread::sleep_for(25ms);
        } while (std::chrono::steady_clock::now() < deadline);
        return finish(repo.getStatus(broker.brokerId).state == ConnectionState::connected
            ? "no_sample" : "connection_lost");
    } catch (...) {
        // Never surface raw payloads, addresses or transport credentials from
        // exceptions into the UI or an engineering file.
        return finish("diagnosis_failed");
    }
}

} // namespace huayan::designer
