#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QNetworkProxy>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJSValue>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QRegularExpression>
#include <QSet>
#include <QLoggingCategory>
#include <QElapsedTimer>
#include <QUuid>

// Explicitly enabled local Ollama adapter. No tools, credentials, redirects or cloud endpoint.
class HyLocalDiagnosticModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
public:
    explicit HyLocalDiagnosticModel(QObject *parent = nullptr) : QObject(parent),
        model_(qEnvironmentVariable("HUAYAN_LOCAL_DIAGNOSTIC_MODEL")),
        enabled_(qEnvironmentVariable("HUAYAN_ENABLE_LOCAL_AI") == QStringLiteral("1")) {
        network_.setProxy(QNetworkProxy::NoProxy);
    }
    bool available() const {
        return enabled_ && QRegularExpression(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$"))
            .match(model_).hasMatch();
    }
    Q_INVOKABLE void analyze(const QVariantMap &evidence, QJSValue callback) {
        const auto requestId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (!callback.isCallable()) { qWarning("Huayan AI rejected: invalid callback"); return; }
        if (!available() || busy_) { qWarning("Huayan AI rejected: disabled or busy"); callback.call({QJSValue(QJSValue::NullValue)}); return; }
        const auto input = QJsonObject::fromVariantMap(evidence);
        const auto rows = input.value("evidence").toArray();
        if (input.value("schemaVersion").toString() != "huayan-engineering-diagnostic-evidence/1"
            || !input.value("complete").toBool() || rows.isEmpty() || rows.size() > 128) {
            callback.call({QJSValue(QJSValue::NullValue)}); return;
        }
        QJsonArray safe;
        QSet<QString> ids;
        for (const auto &v : rows) {
            const auto row = v.toObject();
            const auto id = row.value("evidenceId").toString();
            const auto code = row.value("code").toString();
            const auto level = row.value("level").toString();
            if (!QRegularExpression("^[E][0-9]{1,4}$").match(id).hasMatch()
                || !QRegularExpression("^[A-Z][A-Z0-9_]{0,95}$").match(code).hasMatch()
                || ids.contains(id) || (level != "error" && level != "warning")) {
                callback.call({QJSValue(QJSValue::NullValue)}); return;
            }
            ids.insert(id);
            safe.append(QJsonObject{{"evidenceId",id},{"code",code},{"level",level}});
        }
        QJsonObject payload{{"model",model_},
            {"stream",false},{"format","json"},
            {"prompt",QStringLiteral("Explain these design-time validation codes in Chinese. Do not invent project facts. Return JSON only: {\"suggestions\":[{\"text\":\"...\",\"evidenceIds\":[\"E1\"]}]}. Advisory only, no control or release approval. Evidence: ")
                + QString::fromUtf8(QJsonDocument(safe).toJson(QJsonDocument::Compact))}};
        QNetworkRequest req(QUrl(QStringLiteral("http://127.0.0.1:11434/api/generate")));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        busy_ = true;
        QElapsedTimer elapsed;
        elapsed.start();
        qInfo("Huayan local diagnostic request: id=%s evidence_count=%d", qPrintable(requestId), int(safe.size()));
        auto *reply = network_.post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
        reply->setReadBufferSize(65537);
        connect(reply, &QNetworkReply::readyRead, reply, [reply] {
            if (reply->bytesAvailable() > 65536) reply->abort();
        });
        QTimer::singleShot(30000, reply, [reply] { if (!reply->isFinished()) reply->abort(); });
        connect(reply, &QNetworkReply::finished, this, [this, reply, callback, elapsed, requestId]() mutable {
            busy_ = false;
            QJSValue result(QJSValue::NullValue);
            if (reply->error() == QNetworkReply::NoError && reply->bytesAvailable() <= 65536
                && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200) {
                const auto outer = QJsonDocument::fromJson(reply->readAll()).object();
                const auto inner = QJsonDocument::fromJson(outer.value("response").toString().toUtf8());
                if (inner.isObject()) {
                    // JSON string is parsed in the caller's own JS engine.
                    result = QJSValue(QString::fromUtf8(inner.toJson(QJsonDocument::Compact)));
                }
            }
            qInfo("Huayan local diagnostic response: id=%s parsed=%d elapsed_ms=%lld",
                  qPrintable(requestId), int(!result.isNull()), static_cast<long long>(elapsed.elapsed()));
            reply->deleteLater();
            callback.call({result});
        });
    }
private:
    QNetworkAccessManager network_;
    const QString model_;
    const bool enabled_;
    bool busy_ = false;
};
