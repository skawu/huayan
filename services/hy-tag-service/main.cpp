#include <QCommandLineParser>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHttpServer>
#include <QHttpServerResponse>
#include <QTcpServer>
#include <QWebSocket>

#include "tags/HyTagService.h"
#include "tags/HyTagValue.h"
#include "messaging/bus/HyEmbeddedBus.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <set>
#include <vector>

using namespace Huayan::Tags;
using namespace Huayan::Messaging;
using namespace Huayan::Core;

class WebSocketSessionManager : public HyTagValueListener {
public:
    void addSession(QWebSocket* socket)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_sessions.insert(socket);
    }

    void removeSession(QWebSocket* socket)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_sessions.erase(socket);
    }

    void onTagValueChanged(const std::string& tagId, const HyValue& value,
                           std::chrono::system_clock::time_point timestamp) override
    {
        QJsonObject obj;
        obj["tagId"] = QString::fromStdString(tagId);
        obj["timestamp"] = QString::number(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                timestamp.time_since_epoch()).count());

        if (const auto* b = std::get_if<bool>(&value)) {
            obj["value"] = *b;
            obj["type"] = "Bool";
        } else if (const auto* i = std::get_if<std::int64_t>(&value)) {
            obj["value"] = static_cast<qint64>(*i);
            obj["type"] = "Int";
        } else if (const auto* d = std::get_if<double>(&value)) {
            obj["value"] = *d;
            obj["type"] = "Double";
        } else if (const auto* s = std::get_if<std::string>(&value)) {
            obj["value"] = QString::fromStdString(*s);
            obj["type"] = "String";
        } else {
            obj["value"] = QJsonValue::Null;
            obj["type"] = "Null";
        }

        QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Compact);

        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto* session : m_sessions) {
            session->sendTextMessage(QString::fromUtf8(payload));
        }
    }

private:
    std::mutex m_mutex;
    std::set<QWebSocket*> m_sessions;
};

static QJsonObject tagInfoToJson(const TagInfo& info, const HyValue& currentValue)
{
    QJsonObject obj;
    obj["id"] = QString::fromStdString(info.id);
    obj["type"] = QString::fromStdString(info.type);
    obj["unit"] = QString::fromStdString(info.unit);
    obj["description"] = QString::fromStdString(info.description);

    if (const auto* b = std::get_if<bool>(&currentValue)) {
        obj["value"] = *b;
    } else if (const auto* i = std::get_if<std::int64_t>(&currentValue)) {
        obj["value"] = static_cast<qint64>(*i);
    } else if (const auto* d = std::get_if<double>(&currentValue)) {
        obj["value"] = *d;
    } else if (const auto* s = std::get_if<std::string>(&currentValue)) {
        obj["value"] = QString::fromStdString(*s);
    } else {
        obj["value"] = QJsonValue::Null;
    }

    if (info.lastTimestamp.time_since_epoch().count() > 0) {
        obj["lastTimestamp"] = QString::number(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                info.lastTimestamp.time_since_epoch()).count());
    }

    return obj;
}

static QJsonObject tagValueToJson(const std::string& tagId, const HyTagValue& tv, const TagInfo* info)
{
    QJsonObject obj;
    obj["tagId"] = QString::fromStdString(tagId);

    if (const auto* b = std::get_if<bool>(&tv.value)) {
        obj["value"] = *b;
    } else if (const auto* i = std::get_if<std::int64_t>(&tv.value)) {
        obj["value"] = static_cast<qint64>(*i);
    } else if (const auto* d = std::get_if<double>(&tv.value)) {
        obj["value"] = *d;
    } else if (const auto* s = std::get_if<std::string>(&tv.value)) {
        obj["value"] = QString::fromStdString(*s);
    } else {
        obj["value"] = QJsonValue::Null;
    }

    obj["quality"] = QString::fromStdString(tv.quality);
    obj["timestamp"] = QString::number(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            tv.timestamp.time_since_epoch()).count());

    if (info) {
        obj["type"] = QString::fromStdString(info->type);
        obj["unit"] = QString::fromStdString(info->unit);
        obj["description"] = QString::fromStdString(info->description);
    }

    return obj;
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("hy-tag-service");
    QCoreApplication::setApplicationVersion("1.0.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Huayan Tag Service - REST API for tag management");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption portOption(
        QStringList{"p", "port"},
        "HTTP server port (default: 8080)",
        "port",
        "8080");
    parser.addOption(portOption);

    parser.process(app);

    int port = parser.value(portOption).toInt();
    if (port <= 0 || port > 65535) {
        port = 8080;
    }

    HyEmbeddedBus bus;
    HyTagService tagService;
    WebSocketSessionManager wsManager;
    std::vector<std::unique_ptr<QWebSocket>> webSocketSessions;

    tagService.setBus(&bus);
    tagService.addListener(&wsManager);
    bus.addListener(&tagService);

    QHttpServer httpServer;

    httpServer.route("/api/v1/tags", QHttpServerRequest::Method::Post,
        [&tagService](const QHttpServerRequest& request) {
            QJsonDocument doc = QJsonDocument::fromJson(request.body());
            if (doc.isNull() || !doc.isObject()) {
                return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
            }

            QJsonObject obj = doc.object();
            const std::string id = obj.value("id").toString().toStdString();
            const std::string type = obj.value("type").toString().toStdString();
            const std::string unit = obj.value("unit").toString().toStdString();
            const std::string desc = obj.value("description").toString().toStdString();

            if (id.empty()) {
                return QHttpServerResponse(QHttpServerResponse::StatusCode::BadRequest);
            }

            if (!tagService.registerTag(id, type, unit, desc)) {
                return QHttpServerResponse(QHttpServerResponse::StatusCode::Conflict);
            }

            TagInfo info = tagService.tagInfo(id);
            HyValue currentValue = tagService.value(id);
            QJsonObject responseObj = tagInfoToJson(info, currentValue);

            return QHttpServerResponse(responseObj, QHttpServerResponse::StatusCode::Created);
        });

    httpServer.route("/api/v1/tags", QHttpServerRequest::Method::Get,
        [&tagService](const QHttpServerRequest&) {
            QJsonArray arr;
            for (const auto& id : tagService.listTags()) {
                HyTagValue tv = tagService.tagValue(id);
                TagInfo info = tagService.tagInfo(id);
                arr.append(tagValueToJson(id, tv, &info));
            }

            QJsonObject body;
            body["tags"] = arr;
            body["count"] = arr.size();

            return QHttpServerResponse(body, QHttpServerResponse::StatusCode::Ok);
        });

    httpServer.route("/api/v1/tags/<arg>", QHttpServerRequest::Method::Get,
        [&tagService](const QString& idStr, const QHttpServerRequest&) {
            const std::string id = idStr.toStdString();
            if (!tagService.hasTag(id)) {
                return QHttpServerResponse(QHttpServerResponse::StatusCode::NotFound);
            }

            HyTagValue tv = tagService.tagValue(id);
            TagInfo info = tagService.tagInfo(id);
            QJsonObject obj = tagValueToJson(id, tv, &info);

            return QHttpServerResponse(obj, QHttpServerResponse::StatusCode::Ok);
        });

    httpServer.addWebSocketUpgradeVerifier(
        &httpServer,
        [](const QHttpServerRequest& request) {
            if (request.url().path() == "/api/v1/tags/stream") {
                return QHttpServerWebSocketUpgradeResponse::accept();
            }
            return QHttpServerWebSocketUpgradeResponse::passToNext();
        });

    QObject::connect(&httpServer, &QAbstractHttpServer::newWebSocketConnection, [&]() {
        while (httpServer.hasPendingWebSocketConnections()) {
            auto socket = httpServer.nextPendingWebSocketConnection();
            if (!socket) {
                continue;
            }
            auto* raw = socket.get();
            wsManager.addSession(raw);
            QObject::connect(raw, &QWebSocket::disconnected,
                [&wsManager, &webSocketSessions, raw]() {
                    wsManager.removeSession(raw);
                    webSocketSessions.erase(
                        std::remove_if(webSocketSessions.begin(), webSocketSessions.end(),
                            [raw](const std::unique_ptr<QWebSocket>& item) {
                                return item.get() == raw;
                            }),
                        webSocketSessions.end());
                });
            webSocketSessions.push_back(std::move(socket));
        }
    });

    QTcpServer tcpServer;
    if (!tcpServer.listen(QHostAddress::Any, static_cast<quint16>(port))) {
        std::cerr << "Failed to start TCP server on port " << port << '\n';
        return 1;
    }

    httpServer.bind(&tcpServer);

    std::cout << "hy-tag-service running on port " << port
              << " (WebSocket at /api/v1/tags/stream)\n";

    return app.exec();
}
