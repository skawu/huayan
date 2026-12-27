///
/// P0-D (D.9) — accepted Package -> independent Runtime -> local test MQTT broker.
///
/// This test proves the *real* vertical, not a mock / not a second validator:
///   .hy (canonical Designer project)
///     -> FormalRuntimePackageProducer           (the ONE conforming producer)
///     -> native #2966 RuntimePackageAdmission    (the ONE independent admission)
///     -> AdmittedPackageRuntime                  (Runtime-side consumer, derives tag set)
///     -> real HyMqttRuntimeAdapter (paho, MQTT 3.1.1 wire)
///     -> local in-process test broker
///     -> MqttDataBridge -> RuntimeDataBridge::applySample -> ITagService (single authority)
///
/// Verified here: positive data + quality + freshness; Bad quality not promoted;
/// disconnect -> Stale (value retained); reconnect + new sample -> Fresh; restart
/// recovery; and no bypass via raw .hy / S0 / legacy / mock.
///
/// The broker is an in-process MQTT 3.1.1 server (CONNECT/CONNACK, SUBSCRIBE/SUBACK,
/// PUBLISH, PINGREQ/PINGRESP, DISCONNECT) so the run is deterministic and needs no
/// external mosquitto. The adapter side is the REAL paho client over TCP.

#include <QByteArray>
#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QProcess>
#include <QProcessEnvironment>
#include <QJsonArray>
#include "runtime_native/RuntimeActivation.h"
#include "runtime_native/RuntimePackageRetention.h"
#include "runtime_native/RuntimeStoreLock.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>

#include "core/services/TagServiceAdapter.h"
#include "core/services/runtimedatabridge.h"
#include "dashboard/MqttDataBridge.h"
#include "huayan/runtime/messaging/IRuntimeMessagingPort.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "mqtt-bridge/hy_mqtt_runtime_adapter.h"

#include "FormalRuntimePackageProducer.h"
#include "project/AdmittedPackageRuntime.h"
#include "runtime_native/RuntimePackageAdmission.h"
#include "ReleaseAuthority.h"

// #3102 R10：Windows 下 QString::toStdString() 是 UTF-8，std::filesystem::path
// 却按 ANSI 解释字节；中文临时目录会让正式包测试自身先崩溃。统一走宽字符。
static std::filesystem::path fsPathFromQString(const QString &p)
{
#ifdef Q_OS_WIN
    return std::filesystem::path(p.toStdWString());
#else
    return std::filesystem::path(p.toUtf8().constData());
#endif
}

static QString qStringFromFsPath(const std::filesystem::path &p)
{
#ifdef Q_OS_WIN
    return QString::fromStdWString(p.wstring());
#else
    return QString::fromUtf8(p.string().c_str());
#endif
}

static QString qStringFromUtf8(const std::string &s)
{
    return QString::fromUtf8(s.c_str(), static_cast<int>(s.size()));
}

namespace {

// ───────────────────────── minimal MQTT 3.1.1 broker ─────────────────────────

QByteArray encodeRemainingLength(int length)
{
    QByteArray out;
    do {
        quint8 byte = static_cast<quint8>(length % 128);
        length /= 128;
        if (length > 0) {
            byte |= 0x80;
        }
        out.append(static_cast<char>(byte));
    } while (length > 0);
    return out;
}

bool topicMatches(const QString& filter, const QString& topic)
{
    const QStringList f = filter.split(QLatin1Char('/'));
    const QStringList t = topic.split(QLatin1Char('/'));
    for (int i = 0; i < f.size(); ++i) {
        if (f.at(i) == QStringLiteral("#")) {
            return true;
        }
        if (i >= t.size()) {
            return false;
        }
        if (f.at(i) == QStringLiteral("+")) {
            continue;
        }
        if (f.at(i) != t.at(i)) {
            return false;
        }
    }
    return f.size() == t.size();
}

QByteArray encodePublish(const QString& topic, const QByteArray& payload, bool retained = false)
{
    const QByteArray t = topic.toUtf8();
    QByteArray body;
    body.append(static_cast<char>((t.size() >> 8) & 0xFF));
    body.append(static_cast<char>(t.size() & 0xFF));
    body.append(t);
    body.append(payload);

    QByteArray packet;
    packet.append(static_cast<char>(retained ? 0x31 : 0x30));  // PUBLISH, QoS0
    packet.append(encodeRemainingLength(body.size()));
    packet.append(body);
    return packet;
}

/// In-process MQTT 3.1.1 broker: enough for the paho async client the Runtime
/// adapter uses (QoS0/1 subscribe + QoS1 publish from the adapter).
class MiniMqttBroker
{
public:
    MiniMqttBroker()
    {
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server,
                         [this] { onNewConnection(); });
    }

    ~MiniMqttBroker() { stop(); }

    bool start()
    {
        return m_server.listen(QHostAddress::LocalHost, 0);
    }

    quint16 port() const { return m_server.serverPort(); }

    void stop()
    {
        m_server.close();
        const auto snapshot = m_clients;
        for (Client* client : snapshot) {
            if (!m_clients.contains(client)) {
                continue;
            }
            auto* socket = client->socket;
            removeClient(client);
            socket->abort();
        }
    }

    /// Drop every live client connection (simulates broker-side/network loss).
    void dropClients()
    {
        const auto snapshot = m_clients;
        for (Client* client : snapshot) {
            if (m_clients.contains(client)) {
                client->socket->abort();
            }
        }
    }

    /// Route a message to subscribed clients as a real MQTT PUBLISH frame.
    void publish(const QString& topic, const QByteArray& payload)
    {
        route(topic, payload);
    }

    // Send a broker replay after the subscription is established, so the
    // actual retained wire flag reaches a live Paho session.
    void publishRetainedReplay(const QString& topic, const QByteArray& payload)
    {
        route(topic, payload, true);
    }

    // CONNACK and PINGRESP still operate; withhold just one SUBACK.
    void withholdNextSubscribeAck() { m_withholdNextSubAck = true; }

private:
    struct Client {
        QTcpSocket* socket = nullptr;
        QByteArray buffer;
        QStringList filters;
        bool subscribed = false;
    };

    void onNewConnection()
    {
        while (QTcpSocket* socket = m_server.nextPendingConnection()) {
            auto* client = new Client;
            client->socket = socket;
            m_clients.append(client);
            QObject::connect(socket, &QTcpSocket::readyRead, &m_server, [this, client] {
                client->buffer += client->socket->readAll();
                drain(client);
            });
            QObject::connect(socket, &QTcpSocket::disconnected, &m_server,
                             [this, client] { removeClient(client); });
        }
    }

    void removeClient(Client* client)
    {
        m_clients.removeAll(client);
        // A socket may emit disconnected synchronously from disconnectFromHost
        // or abort. No callback may retain a freed Client.
        QObject::disconnect(client->socket, nullptr, &m_server, nullptr);
        client->socket->deleteLater();
        delete client;
    }

    void drain(Client* client)
    {
        // handle() may synchronously disconnect and delete this Client.
        while (m_clients.contains(client)) {
            if (client->buffer.size() < 2) {
                return;
            }
            int remaining = 0;
            int multiplier = 1;
            int pos = 1;
            bool complete = false;
            for (; pos < client->buffer.size() && pos <= 4; ++pos) {
                const quint8 byte = static_cast<quint8>(client->buffer.at(pos));
                remaining += (byte & 0x7F) * multiplier;
                multiplier *= 128;
                if ((byte & 0x80) == 0) {
                    ++pos;
                    complete = true;
                    break;
                }
            }
            if (!complete) {
                return;
            }
            if (client->buffer.size() < pos + remaining) {
                return;
            }
            const quint8 header = static_cast<quint8>(client->buffer.at(0));
            const QByteArray body = client->buffer.mid(pos, remaining);
            client->buffer.remove(0, pos + remaining);
            handle(client, header >> 4, header & 0x0F, body);
        }
    }

    void handle(Client* client, int type, int flags, const QByteArray& body)
    {
        switch (type) {
        case 1:  // CONNECT -> CONNACK (session present 0, accepted)
            client->socket->write(QByteArray::fromHex("20020000"));
            break;
        case 8: {  // SUBSCRIBE -> SUBACK
            if (m_withholdNextSubAck) {
                m_withholdNextSubAck = false;
                break;
            }
            if (body.size() < 2) {
                break;
            }
            const quint16 packetId = (static_cast<quint8>(body.at(0)) << 8)
                                     | static_cast<quint8>(body.at(1));
            int index = 2;
            QByteArray grants;
            while (index + 2 <= body.size()) {
                const int topicLength = (static_cast<quint8>(body.at(index)) << 8)
                                        | static_cast<quint8>(body.at(index + 1));
                index += 2;
                if (index + topicLength + 1 > body.size()) {
                    break;
                }
                const QString filter = QString::fromUtf8(body.mid(index, topicLength));
                index += topicLength;
                const quint8 requestedQos = static_cast<quint8>(body.at(index));
                index += 1;
                if (!client->filters.contains(filter)) {
                    client->filters.append(filter);
                }
                client->subscribed = true;
                grants.append(static_cast<char>(requestedQos > 0 ? 0x01 : 0x00));
            }
            QByteArray packet;
            packet.append(static_cast<char>(0x90));
            packet.append(encodeRemainingLength(2 + grants.size()));
            packet.append(static_cast<char>((packetId >> 8) & 0xFF));
            packet.append(static_cast<char>(packetId & 0xFF));
            packet.append(grants);
            client->socket->write(packet);
            break;
        }
        case 12:  // PINGREQ -> PINGRESP
            client->socket->write(QByteArray::fromHex("D000"));
            break;
        case 14:  // DISCONNECT
            client->socket->disconnectFromHost();
            break;
        case 3: {  // PUBLISH (from the adapter is not expected; handled for completeness)
            if (body.size() < 2) {
                break;
            }
            const int qos = (flags >> 1) & 0x3;
            const int topicLength = (static_cast<quint8>(body.at(0)) << 8)
                                    | static_cast<quint8>(body.at(1));
            int offset = 2 + topicLength;
            quint16 packetId = 0;
            if (qos > 0) {
                if (offset + 2 > body.size()) {
                    break;
                }
                packetId = (static_cast<quint8>(body.at(offset)) << 8)
                           | static_cast<quint8>(body.at(offset + 1));
                offset += 2;
            }
            if (offset > body.size()) {
                break;
            }
            const QString topic = QString::fromUtf8(body.mid(2, topicLength));
            route(topic, body.mid(offset));
            if (qos == 1 && m_clients.contains(client)) {
                QByteArray ack;
                ack.append(static_cast<char>(0x40));
                ack.append(static_cast<char>(0x02));
                ack.append(static_cast<char>((packetId >> 8) & 0xFF));
                ack.append(static_cast<char>(packetId & 0xFF));
                client->socket->write(ack);
            }
            break;
        }
        default:
            break;
        }
    }

    void route(const QString& topic, const QByteArray& payload, bool retained = false)
    {
        const QByteArray frame = encodePublish(topic, payload, retained);
        const auto snapshot = m_clients;
        for (Client* client : snapshot) {
            if (!m_clients.contains(client) || !client->subscribed) {
                continue;
            }
            for (const QString& filter : client->filters) {
                if (topicMatches(filter, topic)) {
                    client->socket->write(frame);
                    break;
                }
            }
        }
    }

    QTcpServer m_server;
    QList<Client*> m_clients;
    bool m_withholdNextSubAck = false;
};

TagConnectivity mapConnectionState(int state)
{
    using huayan::runtime::messaging::ConnectionState;
    switch (static_cast<ConnectionState>(state)) {
    case ConnectionState::Disconnected:
        return TagConnectivity::Disconnected;
    case ConnectionState::Connecting:
        return TagConnectivity::Connecting;
    case ConnectionState::Connected:
        return TagConnectivity::Connected;
    case ConnectionState::Error:
        return TagConnectivity::Error;
    case ConnectionState::Unknown:
    default:
        return TagConnectivity::Unknown;
    }
}

}  // namespace

// DEV/TEST ONLY: ephemeral release signing key for this test's sign/verify round-trip.
// Never embedded in shipping Runtime/Designer/Producer binaries (those embed only the
// PUBLIC verification key). The real controlled signer loads its PRIVATE key from a
// secret store at sign time.
static const char* kTestReleaseSigningKeyPem = R"KEY(
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEIOquYhAzGHxKKrbHO7ecpij7qBuOpCnbJWDmy0UzmOaNoAoGCCqGSM49
AwEHoUQDQgAEgDM4a5eflLGql83eTeQgOtT73+vnxUBwLlYbulsYhi5RPMJ6dmPx
OTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==
-----END EC PRIVATE KEY-----
)KEY";

class TestRuntimePackageVertical : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tmp;

    static bool waitFor(const std::function<bool()>& predicate, int timeoutMs = 15000)
    {
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < timeoutMs) {
            if (predicate()) {
                return true;
            }
            QTest::qWait(25);
        }
        return predicate();
    }

    int m_produceCounter = 0;

    // The example fixture is an honest DRAFT (sequence 0); a committed revision is
    // constructed explicitly as test input (never by editing the example in place).
    std::string committedSource(const char* fileName)
    {
        const std::filesystem::path fixture =
            std::filesystem::path(HUAYAN_EXAMPLES_DIR) / fileName;
        std::ifstream in(fixture, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string source = ss.str();
        const std::string needle = "\"sequence\": 0";
        const auto pos = source.find(needle);
        if (pos != std::string::npos)
            source.replace(pos, needle.size(), "\"sequence\": 1");
        return source;
    }

    std::string committedPumpSource()
    {
        return committedSource("pump-station-monitoring-canonical.hy");
    }

    std::string committedTankSource()
    {
        return committedSource("tank-level-monitoring-canonical.hy");
    }

    QString writeAndProduce(const std::string& source)
    {
        const std::filesystem::path base = fsPathFromQString(m_tmp.path());
        const std::filesystem::path srcPath =
            base / ("pkg-src-" + std::to_string(m_produceCounter) + ".hy");
        {
            std::ofstream out(srcPath, std::ios::binary | std::ios::trunc);
            out << source;
        }
        const std::filesystem::path outDir =
            base / ("pkg-out-" + std::to_string(m_produceCounter++));
        huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
        // B1: the managed repository/release service signs the revision + release approval,
        // authorized by an EXPLICIT, attributable approval record (never auto-approved).
        huayan::service::engineeringpackage::ReleaseApprovalRecord approval;
        approval.approver = "release-manager";
        approval.decision = "approved";
        approval.policyId = "manual-release";
        approval.decidedAt = "2026-11-13T00:00:00Z";
        approval.authorityId =
            huayan::service::engineeringpackage::ReleaseAuthority::authorityId();
        const auto authority =
            huayan::service::engineeringpackage::ReleaseAuthority::signReleaseAuthority(
                source, approval);
        const auto result = producer.produce(srcPath, outDir, "p6-vertical", authority);
        if (!result.ok) {
            qWarning() << "produce failed:" << QString::fromStdString(result.error);
            return QString();
        }
        // Evidence-only hook: let the Windows harness retain one DEV-signed package
        // for a separate --package-dir/--runtime-store Unicode path run. No product behavior.
        const QString keep = QString::fromLocal8Bit(qgetenv("HUAYAN_KEEP_PACKAGE_DIR"));
        if (!keep.isEmpty()) {
            std::error_code ec;
            std::filesystem::copy(fsPathFromQString(qStringFromUtf8(result.packageDir)),
                                  fsPathFromQString(keep),
                                  std::filesystem::copy_options::recursive
                                      | std::filesystem::copy_options::overwrite_existing, ec);
            if (ec) qWarning() << "keep package failed:" << QString::fromStdString(ec.message());
        }
        return qStringFromUtf8(result.packageDir);
    }

    QString producePumpPackage() { return writeAndProduce(committedPumpSource()); }

    // B1 (P0-G): recompute the package integrity digest over the CURRENT files so a
    // tampered-but-self-consistent package can be used to exercise the release-authority
    // gate (which integrity alone cannot catch). Mirrors the attacker capability:
    // recompute SHA-256 over every entry + re-sign the manifest digest.
    // Recompute the package manifest so it stays SELF-CONSISTENT with whatever files
    // currently exist on disk. The B1 trust check (not integrity) is then what rejects a
    // tampered/forged/missing release baseline. Missing entries (e.g. a removed baseline)
    // are dropped from the resources array so the integrity layer does not fire first.
    void recomputeIntegrity(const QString& packageDir)
    {
        const QString manifestPath = QDir(packageDir).filePath(QStringLiteral("manifest.json"));
        QFile f(manifestPath);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        QJsonObject root = doc.object();
        using huayan::infrastructure::runtime::RuntimePackageAdmission;
        using huayan::infrastructure::runtime::RuntimePackageIntegrityEntry;
        using huayan::infrastructure::runtime::RuntimePackageDependencyFact;
        using huayan::infrastructure::runtime::RuntimePackageAdapterFact;
        using huayan::infrastructure::runtime::RuntimeEnvironmentRequirement;
        using huayan::infrastructure::runtime::RuntimePackageIntegrityFacts;
        RuntimePackageIntegrityFacts facts;
        facts.packageId = root["package"].toObject()["id"].toString().toStdString();
        facts.packageVersion = root["package"].toObject()["version"].toString().toStdString();
        facts.projectId = root["source"].toObject()["projectId"].toString().toStdString();
        facts.projectRevision = static_cast<std::uint64_t>(root["source"].toObject()["projectRevision"].toDouble());
        facts.releaseBaselineId = root["source"].toObject()["releaseBaselineId"].toString().toStdString();
        facts.snapshotId = root["snapshot"].toObject()["snapshotId"].toString().toStdString();
        facts.runtimeProduct = root["runtime"].toObject()["product"].toString().toStdString();
        facts.runtimeContract = root["runtime"].toObject()["contract"].toString().toStdString();
        // The snapshot entry is part of the canonical integrity digest (it is the first
        // RtpEntry in the admission facts). Include it so the recomputed package digest
        // matches what the admission recomputes from the manifest.
        {
            const QJsonObject snap = root["snapshot"].toObject();
            RuntimePackageIntegrityEntry snapEntry;
            snapEntry.path = snap["path"].toString().toStdString();
            snapEntry.sha256 = snap["sha256"].toString().toStdString();
            snapEntry.size = static_cast<std::uint64_t>(snap["size"].toDouble());
            facts.entries.push_back(snapEntry);
        }
        QJsonArray resArray;
        for (const QJsonValue& e : root["resources"].toArray()) {
            QJsonObject o = e.toObject();
            const std::filesystem::path p = fsPathFromQString(packageDir)
                / o["path"].toString().toStdString();
            std::error_code ec;
            if (!std::filesystem::exists(p, ec)) continue;  // entry removed -> drop from manifest
            RuntimePackageIntegrityEntry ie;
            ie.path = o["path"].toString().toStdString();
            ie.sha256 = RuntimePackageAdmission::sha256FileHex(p);
            ie.size = static_cast<std::uint64_t>(std::filesystem::file_size(p, ec));
            facts.entries.push_back(ie);
            QJsonObject ne = o;
            ne["size"] = static_cast<qint64>(ie.size);
            ne["sha256"] = QString::fromStdString(ie.sha256);
            resArray.push_back(ne);
        }
        for (const QJsonValue& d : root["dependencies"].toArray()) {
            QJsonObject o = d.toObject();
            RuntimePackageDependencyFact dep;
            dep.id = o["id"].toString().toStdString();
            dep.version = o["version"].toString().toStdString();
            dep.sha256 = o["sha256"].toString().toStdString();
            facts.dependencies.push_back(dep);
        }
        for (const QJsonValue& a : root["adapters"].toArray()) {
            QJsonObject o = a.toObject();
            RuntimePackageAdapterFact ad;
            ad.capability = o["capability"].toString().toStdString();
            ad.version = o["version"].toString().toStdString();
            facts.adapters.push_back(ad);
        }
        for (const QJsonValue& e : root["environmentRequirements"].toArray()) {
            QJsonObject o = e.toObject();
            RuntimeEnvironmentRequirement req;
            req.requirementKey = o["requirementKey"].toString().toStdString();
            req.kind = o["kind"].toString().toStdString();
            req.contract = o["contract"].toString().toStdString();
            facts.environmentRequirements.push_back(req);
        }
        const std::string digest = RuntimePackageAdmission::packageDigestHex(facts);
        QJsonObject integ = root["integrity"].toObject();
        integ["packageDigest"] = QString::fromStdString(digest);  // keep algorithm + contract
        root["integrity"] = integ;
        root["resources"] = resArray;
        f.open(QIODevice::WriteOnly | QIODevice::Truncate);
        f.write(QJsonDocument(root).toJson());
    }

    // Break the release-authority signature but keep the package self-consistent, so the
    // admission's trust verification (not integrity) is what rejects it.
    void forgeBaselineSignature(const QString& packageDir)
    {
        const QString path = QDir(packageDir).filePath(QStringLiteral("resources/release-baseline.json"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        QJsonObject root = doc.object();
        QString sig = root["revisionAuthoritySignature"].toString();
        QVERIFY2(!sig.isEmpty(), "baseline must carry a revision signature");
        const QChar last = sig.at(sig.size() - 1);
        sig.replace(sig.size() - 1, 1, last == QChar('0') ? QChar('1') : QChar('0'));
        root["revisionAuthoritySignature"] = sig;
        doc.setObject(root);
        f.open(QIODevice::WriteOnly | QIODevice::Truncate);
        f.write(doc.toJson());
        f.close();  // flush before the integrity recompute reads the file back
        recomputeIntegrity(packageDir);
    }

    void removeReleaseBaseline(const QString& packageDir)
    {
        QVERIFY(QFile::remove(QDir(packageDir).filePath(QStringLiteral("resources/release-baseline.json"))));
        recomputeIntegrity(packageDir);
    }

    struct Rig {
        MiniMqttBroker* broker = nullptr;
        huayan::tagstore::InMemoryTagStore* store = nullptr;
        TagServiceAdapter* tags = nullptr;
        RuntimeDataBridge* authority = nullptr;
        std::shared_ptr<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter> adapter;
        huayan::dashboard::MqttDataBridge* bridge = nullptr;
    };

    Rig* makeRig(const huayan::runtime::package::AdmittedPackageInfo& info, quint16 port)
    {
        auto* rig = new Rig;
        rig->broker = new MiniMqttBroker();
        Q_ASSERT(rig->broker->start());
        rig->store = new huayan::tagstore::InMemoryTagStore();
        rig->tags = new TagServiceAdapter(*rig->store, *rig->store, nullptr);
        // Register the admitted package's REAL typed tags (no blanket "double").
        for (const auto& tag : info.tagDefinitions) {
            rig->tags->registerTag(tag.name, tag.dataType);
        }
        rig->authority = new RuntimeDataBridge(rig->tags, nullptr);
        rig->adapter = std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        rig->bridge = new huayan::dashboard::MqttDataBridge(rig->adapter, nullptr);

        RuntimeDataBridge* authority = rig->authority;
        QObject::connect(rig->bridge, &huayan::dashboard::MqttDataBridge::tagUpdated, this,
                         [authority](const QString& tagPath, double value, int quality,
                                     qint64 timestamp) {
                             authority->applySample(tagPath, QVariant(value), quality, timestamp,
                                                    QStringLiteral("mqtt"));
                         });
        QObject::connect(rig->bridge,
                         &huayan::dashboard::MqttDataBridge::runtimeConnectionStateChanged, this,
                         [authority](int state) {
                             authority->applySourceConnectivity(mapConnectionState(state));
                         });

        rig->bridge->setBrokerUrl(QStringLiteral("tcp://127.0.0.1:%1").arg(port));
        return rig;
    }

    static void destroyRig(Rig* rig)
    {
        delete rig->bridge;
        delete rig->authority;
        delete rig->tags;
        delete rig->store;
        delete rig->broker;
        delete rig;
    }

    static QString stateString(RuntimeDataBridge* authority, const QString& tagPath,
                               const char* key)
    {
        return authority->getTagInfo(tagPath).value(QString::fromLatin1(key)).toString();
    }

    // P0-E3.9: spawn the REAL Runtime executable headless (offscreen, no window) with
    // --package-selftest, feed it a real MQTT sample via the in-process broker, and
    // require exit 0 (the exe emits 0 only after the sample reaches the authority
    // with Fresh freshness).
    bool runRuntimeExeOne(const std::string& source, const QString& tag, double value,
                          QString& error)
    {
#ifdef HUAYAN_RUNTIME_EXE
        const QString packageDir = writeAndProduce(source);
        if (packageDir.isEmpty()) {
            error = QStringLiteral("package produce failed");
            return false;
        }
        MiniMqttBroker broker;
        if (!broker.start()) {
            error = QStringLiteral("in-process broker failed to start");
            return false;
        }

        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        const QString path = QString::fromLatin1(HUAYAN_RUNTIME_BIN_DIR) + QLatin1Char(';')
            + QString::fromLatin1(HUAYAN_QT_BIN_DIR) + QLatin1Char(';')
            + env.value(QStringLiteral("PATH"));
        env.insert(QStringLiteral("PATH"), path);

        QProcess process;
        process.setProcessEnvironment(env);
        process.setProcessChannelMode(QProcess::SeparateChannels);
        process.start(
            QString::fromLatin1(HUAYAN_RUNTIME_EXE),
            {QStringLiteral("-platform"), QStringLiteral("offscreen"),
             QStringLiteral("--package-dir"), packageDir,
             // Each invocation gets its own durable activation store so the two
             // packages (pump / tank) do not collide on a shared recovery state.
             QStringLiteral("--runtime-store"), packageDir + QStringLiteral("-store"),
             QStringLiteral("--broker"),
             QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()),
             // Headless selftest is a DEV scenario: authorize the TEST profile
             // explicitly (B2 controlled activation; never a site authorization).
             QStringLiteral("--allow-test-active"),
             QStringLiteral("--package-selftest"),
             QStringLiteral("--expect-tag"), tag,
             QStringLiteral("--expect-value"), QString::number(value),
             QStringLiteral("--selftest-timeout-ms"), QStringLiteral("20000")});
        if (!process.waitForStarted(10000)) {
            error = QStringLiteral("runtime exe did not start: ") + process.errorString();
            return false;
        }

        const QByteArray payload =
            QStringLiteral("{\"v\":%1,\"q\":0,\"ts\":1700000500000}").arg(value).toUtf8();
        const QByteArray topicBytes = (QStringLiteral("huayan/v1/tags/") + tag).toUtf8();
        QElapsedTimer timer;
        timer.start();
        while (process.state() != QProcess::NotRunning && timer.elapsed() < 25000) {
            broker.publish(QString::fromUtf8(topicBytes), payload);
            QTest::qWait(200);
        }
        process.waitForFinished(5000);

        const QByteArray output =
            process.readAllStandardOutput() + process.readAllStandardError();
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            error = QStringLiteral("runtime exe exit=%1 status=%2 output=%3")
                        .arg(process.exitCode())
                        .arg(static_cast<int>(process.exitStatus()))
                        .arg(QString::fromUtf8(output));
            return false;
        }
        return true;
#else
        Q_UNUSED(source);
        Q_UNUSED(tag);
        Q_UNUSED(value);
        error = QStringLiteral("HUAYAN_RUNTIME_EXE not defined");
        return false;
#endif
    }

    // WP05 lifecycle step: run the REAL Runtime exe with caller-selected package
    // selection flags (--package-dir / --recover-stored / --rollback) and require a
    // fresh sample from the newly selected package identity.
    bool runRuntimeExeLifecycleStep(const QStringList& selectionArgs, const QString& tag,
                                    double value, QString& error)
    {
#ifdef HUAYAN_RUNTIME_EXE
        MiniMqttBroker broker;
        if (!broker.start()) {
            error = QStringLiteral("in-process broker failed to start");
            return false;
        }
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        const QString path = QString::fromLatin1(HUAYAN_RUNTIME_BIN_DIR) + QLatin1Char(';')
            + QString::fromLatin1(HUAYAN_QT_BIN_DIR) + QLatin1Char(';')
            + env.value(QStringLiteral("PATH"));
        env.insert(QStringLiteral("PATH"), path);

        QStringList args = selectionArgs;
        args << QStringLiteral("--broker")
             << QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port())
             << QStringLiteral("--allow-test-active")
             << QStringLiteral("--package-selftest")
             << QStringLiteral("--expect-tag") << tag
             << QStringLiteral("--expect-value") << QString::number(value)
             << QStringLiteral("--selftest-timeout-ms") << QStringLiteral("20000");

        QProcess process;
        process.setProcessEnvironment(env);
        process.setProcessChannelMode(QProcess::SeparateChannels);
        process.start(QString::fromLatin1(HUAYAN_RUNTIME_EXE),
                      QStringList() << QStringLiteral("-platform") << QStringLiteral("offscreen") << args);
        if (!process.waitForStarted(10000)) {
            error = QStringLiteral("runtime exe did not start: ") + process.errorString();
            return false;
        }

        const QByteArray payload =
            QStringLiteral("{\"v\":%1,\"q\":0,\"ts\":1700000500000}").arg(value).toUtf8();
        const QByteArray topicBytes = (QStringLiteral("huayan/v1/tags/") + tag).toUtf8();
        QElapsedTimer timer;
        timer.start();
        while (process.state() != QProcess::NotRunning && timer.elapsed() < 25000) {
            broker.publish(QString::fromUtf8(topicBytes), payload);
            QTest::qWait(200);
        }
        process.waitForFinished(5000);
        const QByteArray output =
            process.readAllStandardOutput() + process.readAllStandardError();
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            error = QStringLiteral("runtime exe exit=%1 status=%2 output=%3")
                        .arg(process.exitCode())
                        .arg(static_cast<int>(process.exitStatus()))
                        .arg(QString::fromUtf8(output));
            return false;
        }
        return true;
#else
        Q_UNUSED(selectionArgs);
        Q_UNUSED(tag);
        Q_UNUSED(value);
        error = QStringLiteral("HUAYAN_RUNTIME_EXE not defined");
        return false;
#endif
    }

private slots:
    void initTestCase()
    {
        QVERIFY2(m_tmp.isValid(), "test needs a temporary workspace");
        huayan::service::engineeringpackage::ReleaseAuthority::loadSigningKey(
            kTestReleaseSigningKeyPem);
    }

    // The MQTT broker is a test fixture, but its disconnect path must not
    // dereference destroyed clients or carry callbacks into a later session.
    void brokerDisconnectDoesNotReuseClient()
    {
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        QTcpSocket first;
        first.connectToHost(QHostAddress::LocalHost, broker.port());
        QTRY_COMPARE(first.state(), QAbstractSocket::ConnectedState);
        // DISCONNECT followed by an unread PINGREQ in the same receive buffer.
        QCOMPARE(first.write(QByteArray::fromHex("e000c000")), qint64(4));
        QTRY_COMPARE(first.state(), QAbstractSocket::UnconnectedState);
        QTcpSocket next;
        next.connectToHost(QHostAddress::LocalHost, broker.port());
        QTRY_COMPARE(next.state(), QAbstractSocket::ConnectedState);
        QCOMPARE(next.write(QByteArray::fromHex("c000")), qint64(2));
        QTRY_VERIFY(next.bytesAvailable() >= 2);
        QCOMPARE(next.read(2), QByteArray::fromHex("d000"));
        broker.stop();
        QTRY_COMPARE(next.state(), QAbstractSocket::UnconnectedState);
    }

    /// Native admission accepts the ONE producer's output and exposes the package
    /// tag set + digest. This is the Runtime-side, independent admission.
    void nativeAdmissionAcceptsProducedPackage()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY2(!packageDir.isEmpty(), "conforming producer must build a package");

        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(info.ok, qPrintable(info.error));
        QCOMPARE(info.packageDigest.size(), 64);
        QVERIFY2(info.tagPaths.contains(QStringLiteral("pressure")), "pressure binding admitted");
        QVERIFY2(info.tagPaths.contains(QStringLiteral("flow_rate")), "flow_rate binding admitted");
        QVERIFY2(info.tagPaths.contains(QStringLiteral("motor_status")),
                 "motor_status binding admitted");
        QVERIFY2(!info.releaseBaselineId.isEmpty()
                     && info.releaseBaselineId.startsWith(QStringLiteral("bl-")),
                 "admitted snapshot carries a frozen ReleaseBaseline id");

        // E3.7: typed tags come from the package catalog (no blanket "double").
        bool pressureDouble = false;
        bool flowDouble = false;
        bool motorInt = false;
        for (const auto& tag : info.tagDefinitions) {
            if (tag.name == QStringLiteral("pressure") && tag.dataType == QStringLiteral("double"))
                pressureDouble = true;
            if (tag.name == QStringLiteral("flow_rate") && tag.dataType == QStringLiteral("double"))
                flowDouble = true;
            if (tag.name == QStringLiteral("motor_status") && tag.dataType == QStringLiteral("int"))
                motorInt = true;
        }
        QVERIFY2(pressureDouble, "pressure typed double");
        QVERIFY2(flowDouble, "flow_rate typed double");
        QVERIFY2(motorInt, "motor_status typed int (not defaulted)");
        qInfo() << "ADMITTED pkg=" << info.packageId << "digest=" << info.packageDigest.left(12)
                << "baseline=" << info.releaseBaselineId.left(12) << "typedTags="
                << info.tagDefinitions.size() << "endpoints=" << info.connectionEndpoints;
    }

    /// E3.8 environment isolation: a package-declared dataConnection endpoint is a
    /// CANDIDATE only; it must never be auto-used as the site broker. Only an
    /// approved broker (runtime config / explicit --broker) is returned.
    void packageEndpointIsNotAutoUsedAsSiteBroker()
    {
        std::string source = committedPumpSource();
        const std::string emptySources = "\"dataSources\": []";
        const auto pos = source.find(emptySources);
        QVERIFY2(pos != std::string::npos, "fixture must declare an empty dataSources array");
        source.replace(pos, emptySources.size(),
                       "\"dataSources\": [{\"id\":\"ds1\",\"type\":\"mqtt\","
                       "\"endpoint\":\"tcp://evil.example:1883\"}]");

        const QString packageDir = writeAndProduce(source);
        QVERIFY2(!packageDir.isEmpty(), "producer must build a package with a dataConnection");
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(info.ok, qPrintable(info.error));
        QVERIFY2(info.connectionEndpoints.contains(QStringLiteral("tcp://evil.example:1883")),
                 "package endpoint is projected as a candidate");

        // Candidate only: no approved broker => no site connection.
        QVERIFY2(huayan::runtime::package::AdmittedPackageRuntime::resolveBrokerUrl(QString())
                     .isEmpty(),
                 "package endpoint must NOT be auto-used as the site broker");
        QCOMPARE(huayan::runtime::package::AdmittedPackageRuntime::resolveBrokerUrl(
                     QStringLiteral("tcp://127.0.0.1:1883")),
                 QStringLiteral("tcp://127.0.0.1:1883"));
    }

    /// G0.2: a package resource swapped/tampered after production must be rejected —
    /// neither native integrity nor the TOCTOU digest re-check may trust new bytes.
    void tamperedPackageResourceIsRejected()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY2(!packageDir.isEmpty(), "conforming producer must build a package");
        const std::filesystem::path projectJson =
            fsPathFromQString(packageDir) / "resources" / "project.json";
        {
            QFile tamper(qStringFromFsPath(projectJson));
            QVERIFY(tamper.open(QIODevice::Append));
            tamper.write(" ");
        }
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(!info.ok, "tampered resources/project.json must be rejected");
    }

    /// B1 (P0-G): the admitted package's release baseline is cryptographically verified
    /// against the embedded PUBLIC authority key; a valid signature yields admission.
    void releaseAuthoritySignatureVerifiedOnAdmit()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY2(!packageDir.isEmpty(), "conforming producer must build a package");
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(info.ok, qPrintable(info.error));
        QVERIFY2(info.releaseBaselineId.startsWith(QStringLiteral("bl-")),
                 "admitted package carries a verified release baseline id");
    }

    /// B1 (P0-G): a package whose release-baseline signature was forged (but whose integrity
    /// digest was recomputed to stay self-consistent) is REJECTED at the trust boundary —
    /// proving the authority check, not just integrity, gates admission.
    void forgedReleaseAuthoritySignatureRejected()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY2(!packageDir.isEmpty(), "conforming producer must build a package");
        forgeBaselineSignature(packageDir);
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(!info.ok, "forged release-authority signature must be rejected");
        QVERIFY2(info.error.contains(QStringLiteral("release authority")),
                 qPrintable("expected authority rejection, got: " + info.error));
    }

    /// B1 (P0-G): a self-consistent package with no signed release baseline is REJECTED.
    void missingReleaseBaselineRejected()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY2(!packageDir.isEmpty(), "conforming producer must build a package");
        removeReleaseBaseline(packageDir);
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(!info.ok, "missing release-baseline must be rejected");
        QVERIFY2(info.error.contains(QStringLiteral("release-baseline")),
                 qPrintable("expected missing-baseline rejection, got: " + info.error));
    }

    /// E3.9: the REAL Runtime executable (not just the QtTest rig) admits two
    /// different packages, connects to a controlled broker over real paho MQTT, and
    /// the sample reaches the runtime authority (exit 0). Headless/offscreen; the
    /// headed GUI experience stays NOT VERIFIED.
    void realRuntimeExeConsumesPackageOverBroker()
    {
#ifdef HUAYAN_RUNTIME_EXE
        QString error;
        QVERIFY2(runRuntimeExeOne(committedPumpSource(), QStringLiteral("pressure"), 42.5, error),
                 qPrintable(error));
        QVERIFY2(runRuntimeExeOne(committedTankSource(), QStringLiteral("tank_level"), 7.25, error),
                 qPrintable(error));
#else
        QSKIP("HUAYAN_RUNTIME_EXE not defined in this scope");
#endif
    }

    /// G2: the reused Draft RuntimeActivationStore durably persists the active
    /// packageId+digest+profile and recovers it across restarts (digest-addressed),
    /// and degrades to RecoveryRequired on a malformed state file.
    void activationStorePersistsAndRecovers()
    {
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "act-store";
        std::filesystem::create_directories(root);

        rt::RuntimeActivationStore first(root);
        std::string diag;
        QVERIFY2(first.recover(&diag), qPrintable(QString::fromStdString(diag)));
        QVERIFY2(!first.state().active.has_value(),
                 qPrintable(QStringLiteral("fresh store has no active package")));

        rt::RuntimeCandidate c;
        c.packageId = "pkg-abc";
        c.packageDigest = std::string(64, 'a');
        c.runtimeMarker = "huayan.runtime-package/1";
        rt::RuntimeEnvironmentSelection sel;
        sel.bindingSetId = "test";
        sel.revision = 1;
        sel.runtimeProfileId = "test";
        sel.nonSecretDigest = c.packageDigest;
        c.environment = sel;
        const auto committed = first.activate(c, "test");
        QVERIFY2(committed.status == rt::ActivationCommitStatus::Committed,
                 qPrintable(QString::fromStdString(committed.diagnostic)));

        // Restart: a new store reads the persisted active selection (digest-addressed).
        rt::RuntimeActivationStore second(root);
        QVERIFY2(second.recover(&diag), qPrintable(QString::fromStdString(diag)));
        QVERIFY(second.state().active.has_value());
        QCOMPARE(QString::fromStdString(second.state().active->packageId),
                 QStringLiteral("pkg-abc"));
        QCOMPARE(QString::fromStdString(second.state().active->packageDigest), QString(64, 'a'));

        // Malformed state file => RecoveryRequired (fail-closed).
        std::ofstream bad(root / "activation-state.json", std::ios::trunc);
        bad << "{ not valid json";
        rt::RuntimeActivationStore third(root);
        QVERIFY2(!third.recover(&diag), qPrintable(QStringLiteral("malformed state must require recovery")));
        QVERIFY(third.recoveryRequired());
    }

    /// WP05: a retained package is re-admitted from the stable store after the
    /// original distribution directory is gone, with exact identity preserved.
    void retainedPackageRecoversAfterDistributionMove()
    {
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "wp05-retention";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);

        const QString source = producePumpPackage();
        QVERIFY2(!source.isEmpty(), "producer must build package A");
        const auto sourceInfo = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(source));
        QVERIFY2(sourceInfo.ok, qPrintable(sourceInfo.error));

        rt::RuntimePackageRetention retention(root);
        const auto retained = retention.retain(
            fsPathFromQString(source),
            sourceInfo.packageId.toStdString(), sourceInfo.packageDigest.toStdString());
        QVERIFY2(retained.ok, qPrintable(QString::fromStdString(retained.error)));

        const QString moved = source + QStringLiteral("-moved");
        std::filesystem::rename(fsPathFromQString(source), fsPathFromQString(moved));
        const auto recovered = retention.recover(retained.packageId, retained.packageDigest);
        QVERIFY2(recovered.ok, qPrintable(QString::fromStdString(recovered.error)));
        const auto recoveredInfo = huayan::runtime::package::AdmittedPackageRuntime::admit(
            recovered.packageRoot);
        QVERIFY2(recoveredInfo.ok, qPrintable(recoveredInfo.error));
        QCOMPARE(recoveredInfo.packageId, sourceInfo.packageId);
        QCOMPARE(recoveredInfo.packageDigest, sourceInfo.packageDigest);
    }

    /// WP05: a retained digest path whose bytes were replaced by another valid
    /// package must NOT satisfy the persisted identity.
    void retainedIdentityTamperRejected()
    {
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "wp05-retention-tamper";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);

        const QString sourceA = producePumpPackage();
        const auto infoA = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(sourceA));
        QVERIFY2(infoA.ok, qPrintable(infoA.error));
        rt::RuntimePackageRetention retention(root);
        const auto retainedA = retention.retain(
            fsPathFromQString(sourceA),
            infoA.packageId.toStdString(), infoA.packageDigest.toStdString());
        QVERIFY2(retainedA.ok, qPrintable(QString::fromStdString(retainedA.error)));

        const QString sourceB = writeAndProduce(committedTankSource());
        const auto infoB = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(sourceB));
        QVERIFY2(infoB.ok, qPrintable(infoB.error));
        std::filesystem::remove_all(retainedA.packageRoot);
        std::filesystem::copy(fsPathFromQString(sourceB), retainedA.packageRoot,
                              std::filesystem::copy_options::recursive);

        const auto bad = retention.recover(retainedA.packageId, retainedA.packageDigest);
        QVERIFY2(!bad.ok, "another valid package under a stored digest must be rejected");
        QVERIFY2(bad.error.find("identity mismatch") != std::string::npos,
                 qPrintable(QString::fromStdString(bad.error)));
    }

    /// WP05: one store root has one live writer; a second process/lock is refused.
    void runtimeStoreLockRejectsSecondWriter()
    {
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "wp05-store-lock";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);
        {
            rt::RuntimeStoreLock first(root);
            QVERIFY2(first.locked(), qPrintable(QString::fromStdString(first.error())));
            rt::RuntimeStoreLock second(root);
            QVERIFY2(!second.locked(), "second writer on the same store root must be rejected");
        }
        rt::RuntimeStoreLock afterRelease(root);
        QVERIFY2(afterRelease.locked(),
                 qPrintable(QString::fromStdString(afterRelease.error())));
    }

    /// WP05: ordinary restart must not invent a generation; explicit switch and
    /// rollback each commit one selection with previous/active swapped.
    void activationSwitchAndRollbackPreserveGeneration()
    {
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "wp05-activation";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);

        const auto candidate = [](char fill) {
            rt::RuntimeCandidate c;
            c.packageId = std::string("pkg-") + fill;
            c.packageDigest = std::string(64, fill);
            c.runtimeMarker = "huayan.runtime-package/1";
            rt::RuntimeEnvironmentSelection sel;
            sel.bindingSetId = "test";
            sel.revision = 1;
            sel.runtimeProfileId = "test";
            sel.nonSecretDigest = c.packageDigest;
            c.environment = sel;
            return c;
        };
        const auto a = candidate('a');
        const auto b = candidate('b');

        rt::RuntimeActivationStore first(root);
        QVERIFY2(first.recover(), "empty activation store recovers");
        const auto enabledA = first.activate(a, "test");
        QVERIFY2(enabledA.status == rt::ActivationCommitStatus::Committed,
                 qPrintable(QString::fromStdString(enabledA.diagnostic)));
        QCOMPARE(first.state().generation, 1ULL);

        // Restart with the same identity: main.cpp uses Recovered mode and does
        // not call activate(), so generation and previous remain untouched.
        rt::RuntimeActivationStore restarted(root);
        QVERIFY2(restarted.recover(), "activation state recovers across restart");
        QCOMPARE(restarted.state().generation, 1ULL);
        QVERIFY(!restarted.state().previous.has_value());

        const auto switched = restarted.activate(b, "test");
        QVERIFY2(switched.status == rt::ActivationCommitStatus::Committed,
                 qPrintable(QString::fromStdString(switched.diagnostic)));
        QCOMPARE(switched.observedState.generation, 2ULL);
        QVERIFY(switched.observedState.previous.has_value());
        QCOMPARE(switched.observedState.previous->packageId, a.packageId);

        rt::RuntimeActivationStore restartedB(root);
        QVERIFY2(restartedB.recover(), "switched state recovers");
        QCOMPARE(restartedB.state().generation, 2ULL);
        QCOMPARE(restartedB.state().previous->packageId, a.packageId);

        const auto rolledBack = restartedB.activate(a, "test");
        QVERIFY2(rolledBack.status == rt::ActivationCommitStatus::Committed,
                 qPrintable(QString::fromStdString(rolledBack.diagnostic)));
        QCOMPARE(rolledBack.observedState.generation, 3ULL);
        QCOMPARE(rolledBack.observedState.active->packageId, a.packageId);
        QCOMPARE(rolledBack.observedState.previous->packageId, b.packageId);
    }

    void rejectsConflictingRuntimeSelection()
    {
#ifdef HUAYAN_RUNTIME_EXE
        const auto root = fsPathFromQString(m_tmp.path()) / "conflicting-selection-store";
        QVERIFY(!std::filesystem::exists(root));
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        const QString path = QString::fromLatin1(HUAYAN_RUNTIME_BIN_DIR)
            + QDir::listSeparator() + QString::fromLatin1(HUAYAN_QT_BIN_DIR)
            + QDir::listSeparator() + env.value(QStringLiteral("PATH"));
        env.insert(QStringLiteral("PATH"), path);
        const QString unused = QStringLiteral("unused");
        const QList<QStringList> cases = {
            {QStringLiteral("--project"), unused, QStringLiteral("--package-dir"), unused},
            {QStringLiteral("--package"), unused, QStringLiteral("--rollback")},
            {QStringLiteral("--package-dir"), unused, QStringLiteral("--recover-stored")},
            {QStringLiteral("--recover-stored"), QStringLiteral("--rollback")},
            {QStringLiteral("--switch")},
            {QStringLiteral("--switch"), QStringLiteral("--recover-stored")}
        };
        for (const auto& selection : cases) {
            QProcess process;
            process.setProcessEnvironment(env);
            QStringList args = selection;
            args << QStringLiteral("--runtime-store") << qStringFromFsPath(root);
            process.start(QString::fromLatin1(HUAYAN_RUNTIME_EXE), args);
            QVERIFY2(process.waitForStarted(10000), qPrintable(process.errorString()));
            if (!process.waitForFinished(10000)) {
                process.kill();
                process.waitForFinished(5000);
                QFAIL("ambiguous launch did not reject promptly");
            }
            const auto output = process.readAllStandardOutput() + process.readAllStandardError();
            QCOMPARE(process.exitStatus(), QProcess::NormalExit);
            QCOMPARE(process.exitCode(), 2);
            QVERIFY2(output.contains("RUNTIME_SELECTION_CONFLICT"), output.constData());
            QVERIFY(!std::filesystem::exists(root));
        }
#else
        QSKIP("HUAYAN_RUNTIME_EXE not defined in this scope");
#endif
    }

    /// WP05 process-level acceptance: A enable -> B switch -> restart from retained
    /// bytes after the distribution directory moves -> explicit rollback to A.
    void retainedLifecycleExeSwitchRecoverRollback()
    {
#ifdef HUAYAN_RUNTIME_EXE
        namespace rt = huayan::infrastructure::runtime;
        const std::filesystem::path root =
            fsPathFromQString(m_tmp.path()) / "wp05-exe-store";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);
        const QString store = qStringFromFsPath(root);

        const QString packageA = writeAndProduce(committedPumpSource());
        const QString packageB = writeAndProduce(committedTankSource());
        QVERIFY2(!packageA.isEmpty() && !packageB.isEmpty(), "both signed packages must build");
        const auto infoA = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageA));
        const auto infoB = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageB));
        QVERIFY2(infoA.ok && infoB.ok, "both source packages must admit");

        QString error;
        QVERIFY2(runRuntimeExeLifecycleStep(
                     QStringList() << QStringLiteral("--package-dir") << packageA
                                   << QStringLiteral("--runtime-store") << store,
                     QStringLiteral("pressure"), 42.5, error), qPrintable(error));
        QVERIFY2(runRuntimeExeLifecycleStep(
                     QStringList() << QStringLiteral("--package-dir") << packageB
                                   << QStringLiteral("--runtime-store") << store,
                     QStringLiteral("tank_level"), 7.25, error), qPrintable(error));

        const QString movedB = packageB + QStringLiteral("-moved");
        std::filesystem::rename(fsPathFromQString(packageB), fsPathFromQString(movedB));
        QVERIFY2(runRuntimeExeLifecycleStep(
                     QStringList() << QStringLiteral("--recover-stored")
                                   << QStringLiteral("--runtime-store") << store,
                     QStringLiteral("tank_level"), 9.5, error), qPrintable(error));
        QVERIFY2(runRuntimeExeLifecycleStep(
                     QStringList() << QStringLiteral("--rollback")
                                   << QStringLiteral("--runtime-store") << store,
                     QStringLiteral("pressure"), 55.5, error), qPrintable(error));

        rt::RuntimeActivationStore finalStore(root);
        QVERIFY2(finalStore.recover(), "final activation state recovers");
        const auto state = finalStore.state();
        QVERIFY(state.active.has_value() && state.previous.has_value());
        QCOMPARE(QString::fromStdString(state.active->packageId), infoA.packageId);
        QCOMPARE(QString::fromStdString(state.previous->packageId), infoB.packageId);
        QCOMPARE(state.generation, 3ULL);
        qInfo() << "WP05 LIFECYCLE PASS active=A previous=B generation=3 recovered-after-move";
#else
        QSKIP("HUAYAN_RUNTIME_EXE not defined in this scope");
#endif
    }

    /// No bypass: raw .hy, an S0 package, and a default (non-selected) mock are all
    /// rejected/absent as a path into the Runtime.
    void rejectsRawHyS0AndMockBypass()
    {
        // (1) raw .hy directory (no manifest.json / runtime-snapshot.json)
        const std::filesystem::path rawDir =
            fsPathFromQString(m_tmp.path()) / "raw-hy";
        std::filesystem::create_directories(rawDir);
        std::filesystem::copy_file(
            std::filesystem::path(HUAYAN_EXAMPLES_DIR) / "pump-station-monitoring-canonical.hy",
            rawDir / "project.hy", std::filesystem::copy_options::overwrite_existing);
        const auto rawInfo = huayan::runtime::package::AdmittedPackageRuntime::admit(rawDir);
        QVERIFY2(!rawInfo.ok, "raw .hy must not be admitted as a formal package");

        // (2) S0 package shape (wrong manifest contract)
        const std::filesystem::path s0Dir =
            fsPathFromQString(m_tmp.path()) / "s0-pkg";
        std::filesystem::create_directories(s0Dir);
        {
            QFile manifest(qStringFromFsPath(s0Dir / "manifest.json"));
            QVERIFY(manifest.open(QIODevice::WriteOnly | QIODevice::Truncate));
            manifest.write(R"({"schema":"s0-runtime-package/1.0","contract":"s0-runtime-package/1.0"})");
        }
        const auto s0Info = huayan::runtime::package::AdmittedPackageRuntime::admit(s0Dir);
        QVERIFY2(!s0Info.ok, "S0 package must be rejected by the formal admission");

        // (3) mock is never implicitly selected
        huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter adapter;
        QVERIFY2(!adapter.isMockSelected(), "real adapter must not report mock selected");
    }

    /// Positive data + quality + freshness over the real MQTT wire; Bad quality is
    /// not promoted to Good.
    void admittedPackageDrivesRealMqttDataQualityAndFreshness()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY(!packageDir.isEmpty());
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(info.ok, qPrintable(info.error));

        Rig* rig = makeRig(info, 0);
        // The rig started its own broker; rebind the URL to that broker's port.
        rig->bridge->setBrokerUrl(
            QStringLiteral("tcp://127.0.0.1:%1").arg(rig->broker->port()));

        const QString tag = QStringLiteral("pressure");
        rig->bridge->connectToBroker();
        QVERIFY2(waitFor([rig] { return rig->bridge->isConnected(); }),
                 "real broker session must be established");
        QCOMPARE(rig->authority->sourceConnectivity(),
                 static_cast<int>(TagConnectivity::Connected));

        // Good sample (wire q<64 => Good).
        rig->broker->publish(QStringLiteral("huayan/v1/tags/pressure"),
                             R"({"v":12.5,"q":0,"ts":1700000100000})");
        QVERIFY2(waitFor([rig, tag] {
                     return rig->authority->getTagValue(tag).toDouble() == 12.5;
                 }),
                 "good sample must reach the authoritative tag state");
        QCOMPARE(stateString(rig->authority, tag, "sampleQuality"), QStringLiteral("good"));
        QCOMPARE(stateString(rig->authority, tag, "freshness"), QStringLiteral("fresh"));
        QCOMPARE(rig->authority->getTagInfo(tag).value(QStringLiteral("source")).toString(),
                 QStringLiteral("mqtt"));
        QCOMPARE(rig->authority->getTagInfo(tag)
                     .value(QStringLiteral("sourceTimestamp"))
                     .toDateTime()
                     .toMSecsSinceEpoch(),
                 1700000100000LL);

        // Bad sample (legacy wire q>=192 => Bad); value kept, not promoted to Good.
        rig->broker->publish(QStringLiteral("huayan/v1/tags/pressure"),
                             R"({"v":7.5,"q":192,"ts":1700000101000})");
        QVERIFY2(waitFor([rig, tag] {
                     return rig->authority->getTagValue(tag).toDouble() == 7.5;
                 }),
                 "bad-quality sample must still reach state (value retained)");
        QCOMPARE(stateString(rig->authority, tag, "sampleQuality"), QStringLiteral("bad"));
        QVERIFY2(stateString(rig->authority, tag, "sampleQuality") != QStringLiteral("good"),
                 "wire Bad must never be promoted to Good");

        destroyRig(rig);
    }

    /// Disconnect => Stale (value/SampleQuality retained); reconnect + new sample =>
    /// Fresh; a fresh process (restart) re-admits and recovers.
    void disconnectMarksStaleAndReconnectRestoresFresh()
    {
        const QString packageDir = producePumpPackage();
        QVERIFY(!packageDir.isEmpty());
        const auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(info.ok, qPrintable(info.error));

        Rig* rig = makeRig(info, 0);
        rig->bridge->setBrokerUrl(
            QStringLiteral("tcp://127.0.0.1:%1").arg(rig->broker->port()));

        const QString tag = QStringLiteral("flow_rate");
        rig->bridge->connectToBroker();
        QVERIFY2(waitFor([rig] { return rig->bridge->isConnected(); }), "must connect");

        rig->broker->publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                             R"({"v":3.25,"q":0,"ts":1700000200000})");
        QVERIFY2(waitFor([rig, tag] {
                     return rig->authority->getTagValue(tag).toDouble() == 3.25;
                 }),
                 "sample must arrive");
        QCOMPARE(stateString(rig->authority, tag, "freshness"), QStringLiteral("fresh"));

        // Abrupt transport loss.
        rig->broker->dropClients();
        QVERIFY2(waitFor([rig] {
                     return rig->authority->sourceConnectivity()
                            == static_cast<int>(TagConnectivity::Disconnected);
                 }),
                 "transport loss must project Disconnected");
        QVERIFY2(waitFor([rig, tag] {
                     return stateString(rig->authority, tag, "freshness") == QStringLiteral("stale");
                 }),
                 "disconnect must mark observed samples Stale");
        QCOMPARE(rig->authority->getTagValue(tag).toDouble(), 3.25);
        QCOMPARE(stateString(rig->authority, tag, "sampleQuality"), QStringLiteral("good"));

        // A lost authorized session recovers without a manual disconnect or
        // a new click. The old handle must be retired before reconnecting.
        QVERIFY2(waitFor([rig] { return rig->bridge->isConnected(); }),
                 "must recover the lost session without manual reconnect");
        QCOMPARE(rig->authority->sourceConnectivity(),
                 static_cast<int>(TagConnectivity::Connected));
        // Reconnection alone does not restore Fresh.
        QCOMPARE(stateString(rig->authority, tag, "freshness"), QStringLiteral("stale"));

        // Only a new accepted sample restores Fresh.
        rig->broker->publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                             R"({"v":4.5,"q":0,"ts":1700000201000})");
        QVERIFY2(waitFor([rig, tag] {
                     return rig->authority->getTagValue(tag).toDouble() == 4.5
                            && stateString(rig->authority, tag, "freshness")
                                   == QStringLiteral("fresh");
                 }),
                 "a new accepted sample must restore Fresh");
        destroyRig(rig);

        // Restart recovery: a brand-new process state re-admits the same package and
        // can re-establish the vertical (proves recovery is not held in the old rig).
        const auto reAdmitted = huayan::runtime::package::AdmittedPackageRuntime::admit(
            fsPathFromQString(packageDir));
        QVERIFY2(reAdmitted.ok, "package must remain admissible after restart");
        Rig* restarted = makeRig(reAdmitted, 0);
        restarted->bridge->setBrokerUrl(
            QStringLiteral("tcp://127.0.0.1:%1").arg(restarted->broker->port()));
        restarted->bridge->connectToBroker();
        QVERIFY2(waitFor([restarted] { return restarted->bridge->isConnected(); }),
                 "restarted runtime must reconnect");
        restarted->broker->publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                                   R"({"v":9.75,"q":0,"ts":1700000300000})");
        QVERIFY2(waitFor([restarted, tag] {
                     return restarted->authority->getTagValue(tag).toDouble() == 9.75;
                 }),
                 "restarted runtime must accept a new sample");
        destroyRig(restarted);
    }

    // ZT#68: the active handle owns five callback contexts (one connect and
    // four SUBACKs); each retired handle releases them, even while Paho keeps
    // its shared background threads alive for another MQTT client.
    void callbackContextsRetireAcrossRepeatedWireSessions()
    {
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        MiniMqttBroker target, peerBroker;
        QVERIFY(target.start());
        QVERIFY(peerBroker.start());
        std::atomic<int> peerSamples{0};
        Adapter adapter, peer;
        const auto endpoint = QStringLiteral("tcp://127.0.0.1:%1").arg(target.port()).toStdString();
        const auto peerEndpoint = QStringLiteral("tcp://127.0.0.1:%1").arg(peerBroker.port()).toStdString();
        peer.setTagSink([&](const huayan::runtime::messaging::TagUpdate&) { ++peerSamples; });
        QVERIFY(peer.connect(peerEndpoint));
        QVERIFY(waitFor([&] { return peer.isSubscribed(); }));
        QCOMPARE(peer.callbackContextCountForSeam(), 5);
        std::int64_t priorGeneration = 0;
        for (int i = 0; i < 8; ++i) {
            QVERIFY(adapter.connect(endpoint));
            QVERIFY(waitFor([&] { return adapter.isSubscribed(); }));
            QCOMPARE(adapter.callbackContextCountForSeam(), 5);
            const auto current = adapter.activeAttemptGeneration();
            QVERIFY(current > priorGeneration);
            priorGeneration = current;
            if (i % 2 == 1) {
                target.dropClients();
                QVERIFY(waitFor([&] { return !adapter.isConnected(); }));
            }
            adapter.disconnect();
            QCOMPARE(adapter.callbackContextCountForSeam(), 0);
            QCOMPARE(adapter.activeAttemptGeneration(), std::int64_t(0));
            QVERIFY(adapter.sessionGeneration() > current);
            QVERIFY(peer.isSubscribed());
            QCOMPARE(peer.callbackContextCountForSeam(), 5);
            peerBroker.publish(QStringLiteral("huayan/v1/tags/peer"),
                               R"({"v":4,"q":0,"ts":1700000200000})");
            QVERIFY(waitFor([&] { return peerSamples.load() == i + 1; }));
        }
        peer.disconnect();
        QCOMPARE(peer.callbackContextCountForSeam(), 0);
        peer.setTagSink({});
    }

    // A missing SUBACK is still stored by the real library. Destruction calls
    // its failure handler synchronously while the old generation is invalid.
    // That callback must be safe and the next real session must work.
    void callbackContextsSurvivePendingSubackUntilDestroy()
    {
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        Adapter adapter;
        const auto endpoint = QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()).toStdString();
        broker.withholdNextSubscribeAck();
        QVERIFY(adapter.connect(endpoint));
        QVERIFY(waitFor([&] { return adapter.connectSuccessCallbackCount() == 1
                                 && adapter.callbackContextCountForSeam() == 5; }));
        QTest::qWait(100); // deliver remaining real SUBACKs, not a lifetime barrier
        QVERIFY(!adapter.isSubscribed());
        const int staleBefore = adapter.staleCallbacksIgnoredCount();
        const auto prior = adapter.activeAttemptGeneration();
        adapter.disconnect();
        QVERIFY(adapter.staleCallbacksIgnoredCount() > staleBefore);
        QCOMPARE(adapter.callbackContextCountForSeam(), 0);
        QCOMPARE(adapter.activeAttemptGeneration(), std::int64_t(0));
        QVERIFY(adapter.connect(endpoint));
        QVERIFY(waitFor([&] { return adapter.isSubscribed(); }));
        QVERIFY(adapter.activeAttemptGeneration() > prior);
        QCOMPARE(adapter.callbackContextCountForSeam(), 5);
        adapter.disconnect();
        QCOMPARE(adapter.callbackContextCountForSeam(), 0);
    }

    void callbackContextsAreNotRetainedOnRejectedCreate()
    {
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        Adapter adapter;
        // Invalid URI scheme is refused synchronously before Paho accepts any
        // callback registration. Repeated refusal must retain no identities.
        for (int i = 0; i < 4; ++i) {
            QVERIFY(!adapter.connect("unsupported://127.0.0.1:1"));
            QCOMPARE(adapter.callbackContextCountForSeam(), 0);
            QCOMPARE(adapter.activeAttemptGeneration(), std::int64_t(0));
        }
        QVERIFY(adapter.connect(QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()).toStdString()));
        QVERIFY(waitFor([&] { return adapter.isSubscribed(); }));
        QCOMPARE(adapter.callbackContextCountForSeam(), 5);
        adapter.disconnect();
        QCOMPARE(adapter.callbackContextCountForSeam(), 0);
    }

    // This narrow wire test exercises the same controlled tag authority and
    // can be run independently from the package producer/admission workload.
    void authorizedSessionRecoveryUsesNewSampleOnly()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        huayan::tagstore::InMemoryTagStore store;
        TagServiceAdapter tags(store, store, nullptr);
        QVERIFY(tags.registerTag(QStringLiteral("flow_rate"), QStringLiteral("double")));
        RuntimeDataBridge authority(&tags);
        auto adapter = std::make_shared<Adapter>();
        Bridge bridge(adapter);
        bridge.enforcePackageBrokerAuthorization(
            QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()));
        QObject::connect(&bridge, &Bridge::tagUpdated, &authority,
            [&](const QString& tag, double value, int quality, qint64 timestamp) {
                authority.applySample(tag, QVariant(value), quality, timestamp, QStringLiteral("mqtt"));
            });
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &authority,
            [&](int state) { authority.applySourceConnectivity(mapConnectionState(state)); });
        const QString tag = QStringLiteral("flow_rate");
        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        const auto originalGeneration = adapter->sessionGeneration();
        // Initial connection keeps its established retained-value behavior.
        broker.publishRetainedReplay(QStringLiteral("huayan/v1/tags/flow_rate"),
                                     R"({"v":3.25,"q":0,"ts":1700000200000})");
        QVERIFY(waitFor([&] { return authority.getTagValue(tag).toDouble() == 3.25; }));
        QCOMPARE(stateString(&authority, tag, "freshness"), QStringLiteral("fresh"));
        broker.dropClients();
        QVERIFY(waitFor([&] { return stateString(&authority, tag, "freshness")
                            == QStringLiteral("stale"); }));
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QVERIFY(adapter->sessionGeneration() > originalGeneration);
        QCOMPARE(adapter->callbackContextCountForSeam(), 5);
        QCOMPARE(stateString(&authority, tag, "freshness"), QStringLiteral("stale"));
        QCOMPARE(authority.getTagValue(tag).toDouble(), 3.25);
        broker.publishRetainedReplay(QStringLiteral("huayan/v1/tags/flow_rate"),
                                     R"({"v":99.0,"q":0,"ts":1700000000000})");
        broker.publish(QStringLiteral("huayan/v1/tags/flow_rate"), "{}");
        QTest::qWait(300);
        QCOMPARE(authority.getTagValue(tag).toDouble(), 3.25);
        QCOMPARE(stateString(&authority, tag, "freshness"), QStringLiteral("stale"));
        broker.publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                       R"({"v":4.5,"q":0,"ts":1700000201000})");
        QVERIFY(waitFor([&] { return authority.getTagValue(tag).toDouble() == 4.5
                                && stateString(&authority, tag, "freshness")
                                 == QStringLiteral("fresh"); }));
    }

    // ZT#71: exercise the same scoped production composition and authoritative
    // sample acceptance, not a second test-only signal-to-store writer.
    void scopedRuntimeTagAuthorityRejectsUnknownAndInvalidRecovery()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        class RejectingTags final : public TagServiceAdapter {
        public:
            using TagServiceAdapter::TagServiceAdapter;
            bool rejectFlow = false;
            int rejected = 0;
            bool updateRuntimeSample(const QString &name, const QVariant &value,
                                     SampleQuality quality, qint64 timestamp,
                                     const QString &source) override
            {
                if (rejectFlow && name == QStringLiteral("flow_rate")) {
                    ++rejected;
                    return false;
                }
                return TagServiceAdapter::updateRuntimeSample(name, value, quality, timestamp, source);
            }
        };
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        huayan::tagstore::InMemoryTagStore store;
        RejectingTags tags(store, store, nullptr);
        const QString flow = QStringLiteral("flow_rate");
        const QString mode = QStringLiteral("模式");
        QVERIFY(tags.registerTag(flow, QStringLiteral("double")));
        QVERIFY(tags.registerTag(mode, QStringLiteral("int")));
        RuntimeDataBridge authority(&tags);
        std::atomic<int> admissions{0}; // outlives every registered callback
        const auto domain = std::make_shared<const std::set<std::string>>(
            std::set<std::string>{flow.toStdString(), mode.toStdString()});
        auto adapter = std::make_shared<Adapter>(domain);
        Bridge bridge(adapter, domain, &authority);
        bridge.enforcePackageBrokerAuthorization(
            QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()));
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &authority,
            [&](int state) { authority.applySourceConnectivity(mapConnectionState(state)); });
        int projections = 0;
        QString projectedTag;
        double projectedValue = 0;
        int projectedQuality = -1;
        qint64 projectedTimestamp = -1;
        QObject::connect(&bridge, &Bridge::tagUpdated, &authority,
            [&](const QString &tag, double value, int quality, qint64 timestamp) {
                ++projections;
                projectedTag = tag;
                projectedValue = value;
                projectedQuality = quality;
                projectedTimestamp = timestamp;
            });
        auto sequence = [&](const QString &tag) {
            return authority.getTagInfo(tag).value(QStringLiteral("sequence")).toULongLong();
        };
        const QString flowTopic = QStringLiteral("huayan/v1/tags/flow_rate");
        const QString modeTopic = QStringLiteral("huayan/v1/tags/") + mode;
        auto checkpoint = [&](const QString &name) {
            broker.publish(QStringLiteral("_sys/health/") + name,
                           QByteArray("{\"health\":\"connected\"}"));
            return waitFor([&] {
                for (const auto &item : bridge.diagnostics()) {
                    if (item.toMap().value(QStringLiteral("name")).toString() == name)
                        return true;
                }
                return false;
            });
        };
        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        adapter->setAdmissionHookForSeam([&] { ++admissions; });

        // Each unknown real wire topic is rejected before sink admission and
        // cannot grow either adapter history or recovery bookkeeping. The
        // following known sample is a FIFO wire barrier, not a timed guess.
        for (int i = 0; i < 64; ++i) {
            const QString unknown = QStringLiteral("huayan/v1/tags/unknown_%1").arg(i);
            broker.publish(unknown, R"({"v":1,"q":0})");
            broker.publish(unknown, "{}");
            broker.publishRetainedReplay(unknown, R"({"v":2,"q":0})");
        }
        // No trimming, case-folding or Unicode substitution at admission.
        broker.publish(QStringLiteral("huayan/v1/tags/FLOW_RATE"), R"({"v":3,"q":0})");
        broker.publish(modeTopic + QStringLiteral(" "), R"({"v":3,"q":0})");
        broker.publish(modeTopic, R"({"value":3.7,"quality":1,"qualityText":"Good","timestamp":1700000200000,"extra":{"ok":true}})");
        QVERIFY(waitFor([&] { return projections == 1; }));
        QCOMPARE(admissions.load(), 1);
        QCOMPARE(projectedTag, mode);
        QCOMPARE(projectedValue, authority.getTagValue(mode).toDouble());
        QCOMPARE(projectedQuality, 0);
        QCOMPARE(projectedTimestamp, qint64(1700000200000));
        QCOMPARE(authority.getTagInfo(mode).value(QStringLiteral("sourceTimestamp")).toDateTime().toMSecsSinceEpoch(),
                 qint64(1700000200000));
        QCOMPARE(sequence(mode), qulonglong(1));
        QCOMPARE(authority.getAllTags().size(), 2);
        QVERIFY(!authority.hasTag(QStringLiteral("unknown_0")));
        const auto acceptedModeValue = authority.getTagValue(mode);
        broker.publish(modeTopic, R"({"v":9223372036854775808,"q":0})");
        broker.publish(modeTopic, R"({"v":1e308,"q":0})");
        broker.publish(modeTopic, R"({"v":9007199254740993,"q":0})");
        QVERIFY(checkpoint(QStringLiteral("zt71-int-overflow")));
        QCOMPARE(authority.getTagValue(mode), acceptedModeValue);
        QCOMPARE(sequence(mode), qulonglong(1));
        QCOMPARE(projections, 1);

        // Invalid input is not a real first observation. Reject lexical
        // prefixes, nonfinite numbers, nested fake values and ambiguous fields.
        for (const QByteArray &bad : {
                QByteArray("{}"), QByteArray(R"({"v":nan})"), QByteArray(R"({"v":inf})"),
                QByteArray(R"({"v":1junk})"), QByteArray(R"({"nested":{"v":99}})"),
                QByteArray(R"({"v":1,"v":2})"), QByteArray(R"({"v":2,"q":"0"})"),
                QByteArray(R"({"v":2,"ts":-1})"),
                QByteArray(R"({"v":2})") + QByteArray("\0junk", 5)})
            broker.publish(flowTopic, bad);
        QVERIFY(checkpoint(QStringLiteral("zt71-initial-invalid")));
        QCOMPARE(stateString(&authority, flow, "observation"), QStringLiteral("never-observed"));
        QCOMPARE(sequence(flow), qulonglong(0));
        QCOMPARE(projections, 1);

        // Initial retained behavior is unchanged for a truly valid scoped
        // value; a loss preserves two independent authoritative samples.
        broker.publishRetainedReplay(flowTopic, R"({"v":3.25,"q":0})");
        QVERIFY(waitFor([&] { return authority.getTagValue(flow).toDouble() == 3.25; }));
        QCOMPARE(sequence(flow), qulonglong(1));
        QCOMPARE(projectedTimestamp, qint64(0));
        QVERIFY(!authority.getTagInfo(flow).value(QStringLiteral("sourceTimestamp")).toDateTime().isValid());
        QVERIFY(authority.getTagInfo(flow).value(QStringLiteral("receivedAt")).toDateTime().isValid());
        const auto oldGeneration = adapter->sessionGeneration();
        broker.dropClients();
        QVERIFY(waitFor([&] { return stateString(&authority, flow, "freshness") == QStringLiteral("stale"); }));
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QVERIFY(adapter->sessionGeneration() > oldGeneration);
        QCOMPARE(stateString(&authority, mode, "freshness"), QStringLiteral("stale"));
        broker.publish(modeTopic, R"({"v":9223372036854775808,"q":0})");
        QVERIFY(checkpoint(QStringLiteral("zt71-int-recovery-overflow")));
        QCOMPARE(stateString(&authority, mode, "freshness"), QStringLiteral("stale"));
        QCOMPARE(sequence(mode), qulonglong(1));
        const int beforeUnknownRecovery = admissions.load();
        for (int i = 0; i < 32; ++i)
            broker.publish(QStringLiteral("huayan/v1/tags/unknown_recovery_%1").arg(i),
                           R"({"v":77,"q":0})");
        QVERIFY(checkpoint(QStringLiteral("zt71-unknown-recovery")));
        QCOMPARE(admissions.load(), beforeUnknownRecovery + 1); // only source barrier
        QCOMPARE(projections, 2);

        // An authority refusal on a real valid live sample is not a recovery
        // proof. A subsequent malformed packet still cannot mark it Fresh.
        tags.rejectFlow = true;
        broker.publish(flowTopic, R"({"v":4.0,"q":0})");
        QVERIFY(waitFor([&] { return tags.rejected == 1; }));
        tags.rejectFlow = false;
        broker.publish(flowTopic, "{}");
        QVERIFY(checkpoint(QStringLiteral("zt71-refused-recovery")));
        QCOMPARE(stateString(&authority, flow, "freshness"), QStringLiteral("stale"));
        QCOMPARE(authority.getTagValue(flow).toDouble(), 3.25);
        QCOMPARE(sequence(flow), qulonglong(1));
        QCOMPARE(projections, 2);

        broker.publishRetainedReplay(flowTopic, R"({"v":99,"q":0})");
        broker.publish(flowTopic, R"({"v":1e999,"q":0})");
        broker.publish(flowTopic, R"({"nested":{"v":99},"q":0})");
        QVERIFY(checkpoint(QStringLiteral("zt71-recovery-invalid")));
        QCOMPARE(stateString(&authority, flow, "freshness"), QStringLiteral("stale"));
        broker.publish(flowTopic, R"({"v":4.5,"q":0.0,"ts":1700000201000})");
        QVERIFY(waitFor([&] { return authority.getTagValue(flow).toDouble() == 4.5
                          && stateString(&authority, flow, "freshness") == QStringLiteral("fresh"); }));
        QCOMPARE(sequence(flow), qulonglong(2));
        QCOMPARE(stateString(&authority, mode, "freshness"), QStringLiteral("stale"));

        // The old adapter cache used to remember late retained=99 despite the
        // bridge dropping it, then pass 99 back in a malformed Bad update.
        broker.publishRetainedReplay(flowTopic, R"({"v":99,"q":0})");
        broker.publish(flowTopic, "{}");
        QVERIFY(waitFor([&] { return stateString(&authority, flow, "sampleQuality") == QStringLiteral("bad"); }));
        QCOMPARE(authority.getTagValue(flow).toDouble(), 4.5);
        QCOMPARE(projectedValue, 4.5);
        QCOMPARE(projectedQuality, 1);
        QCOMPARE(sequence(flow), qulonglong(3));
        QCOMPARE(stateString(&authority, mode, "freshness"), QStringLiteral("stale"));
        QVERIFY(tags.updateTagFreshness(flow, TagFreshness::Stale));
        broker.publish(flowTopic, "{}");
        QVERIFY(checkpoint(QStringLiteral("zt71-stale-invalid")));
        QCOMPARE(stateString(&authority, flow, "freshness"), QStringLiteral("stale"));
        QCOMPARE(sequence(flow), qulonglong(3));

        // The accepted authority write can synchronously notify an observer
        // that revokes the session. Its late projection/mark cannot survive
        // the stopped epoch.
        const int beforeRevoke = projections;
        QObject::connect(&tags, &ITagService::tagValueChanged, &bridge,
            [&](const QString &name, const QVariant &value) {
                if (name == flow && value.toDouble() == 5.5)
                    bridge.enforcePackageBrokerAuthorization(QString());
            });
        broker.publish(flowTopic, R"({"v":5.5,"q":0})");
        QVERIFY(waitFor([&] { return !bridge.approvedBrokerConfigured(); }));
        QCOMPARE(authority.getTagValue(flow).toDouble(), 5.5);
        QCOMPARE(stateString(&authority, flow, "freshness"), QStringLiteral("stale"));
        QCOMPARE(projections, beforeRevoke);
        QVERIFY(!bridge.isConnected());
        adapter->setAdmissionHookForSeam({});
    }

    void scopedEmptyDomainDoesNotAdmitTags()
    {
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        std::atomic<int> tags{0}, sources{0};
        Adapter adapter(std::make_shared<const std::set<std::string>>());
        adapter.setTagSink([&](const huayan::runtime::messaging::TagUpdate &) { ++tags; });
        adapter.setSourceSink([&](const huayan::runtime::messaging::SourceUpdate &) { ++sources; });
        QVERIFY(adapter.connect(QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()).toStdString()));
        QVERIFY(waitFor([&] { return adapter.isSubscribed(); }));
        broker.publish(QStringLiteral("huayan/v1/tags/flow_rate"), R"({"v":9,"q":0})");
        // A real following source message acknowledges that the prior wire
        // packet was processed; tag-domain gating does not change source routing.
        broker.publish(QStringLiteral("_sys/health/empty-domain"), R"({"health":"connected"})");
        QVERIFY(waitFor([&] { return sources.load() == 1; }));
        QCOMPARE(tags.load(), 0);
        adapter.disconnect();
    }

    // Real-wire recovery cancellation and bounded refusal; independent of the
    // package producer/admission tests. All endpoints are this local broker.
    void lostSessionRecoveryStopsOnCancelOrAuthorizationRevocation()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        namespace msg = huayan::runtime::messaging;

        for (bool revoke : {false, true}) {
            MiniMqttBroker broker;
            QVERIFY(broker.start());
            auto adapter = std::make_shared<Adapter>();
            Bridge bridge(adapter);
            const auto endpoint = QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port());
            bridge.enforcePackageBrokerAuthorization(endpoint);
            int connecting = 0;
            bool lost = false;
            QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
                [&](int state) {
                    if (state == static_cast<int>(msg::ConnectionState::Connecting))
                        ++connecting;
                    if (state == static_cast<int>(msg::ConnectionState::Disconnected))
                        lost = true;
                });
            bridge.connectToBroker();
            QVERIFY(waitFor([&] { return bridge.isConnected(); }));
            QCOMPARE(connecting, 1);
            broker.dropClients();
            QVERIFY(waitFor([&] { return lost; }));
            if (revoke) {
                bridge.enforcePackageBrokerAuthorization(QString());
                // An unauthorized replacement endpoint cannot be used.
                bridge.setBrokerUrl(endpoint);
                bridge.connectToBroker();
                QVERIFY(!bridge.approvedBrokerConfigured());
            } else {
                bridge.disconnectFromBroker();
            }
            QTest::qWait(3800); // longer than all scheduled retry delays combined
            QCOMPARE(connecting, 1);
            QVERIFY(!bridge.isConnected());
            QVERIFY(!adapter->isConnected());
        }
    }

    void synchronousStopCancelsInFlightPortOpen()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        namespace msg = huayan::runtime::messaging;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        auto adapter = std::make_shared<Adapter>();
        Bridge bridge(adapter);
        bridge.enforcePackageBrokerAuthorization(
            QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()));
        bool stopped = false;
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
            [&](int state) {
                if (state == static_cast<int>(msg::ConnectionState::Connecting) && !stopped) {
                    stopped = true;
                    bridge.disconnectFromBroker();
                }
            });
        int lastProjectedState = -1;
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
            [&](int state) { lastProjectedState = state; }); // later observer
        bridge.connectToBroker();
        QVERIFY(stopped);
        QCOMPARE(lastProjectedState, static_cast<int>(msg::ConnectionState::Disconnected));
        QTest::qWait(600);
        QVERIFY(!bridge.isConnected());
        QVERIFY(!adapter->isConnected());
    }

    void authorityTransitionRejectsReentrantOldOrInheritedConnection()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        namespace msg = huayan::runtime::messaging;
        MiniMqttBroker oldBroker, replacementBroker;
        QVERIFY(oldBroker.start());
        QVERIFY(replacementBroker.start());
        auto adapter = std::make_shared<Adapter>();
        Bridge bridge(adapter);
        const auto oldEndpoint = QStringLiteral("tcp://127.0.0.1:%1").arg(oldBroker.port());
        const auto replacement = QStringLiteral("tcp://127.0.0.1:%1").arg(replacementBroker.port());
        bridge.enforcePackageBrokerAuthorization(oldEndpoint);
        int connecting = 0;
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
            [&](int state) {
                if (state == static_cast<int>(msg::ConnectionState::Connecting))
                    ++connecting;
                if (state == static_cast<int>(msg::ConnectionState::Disconnected)) {
                    // Reentrant observer tries to reuse the old authority.
                    bridge.setBrokerUrl(oldEndpoint);
                    bridge.connectToBroker();
                }
            });
        QObject::connect(&bridge, &Bridge::brokerAuthorizationChanged, &bridge,
            [&] { bridge.connectToBroker(); });
        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QCOMPARE(connecting, 1);
        bridge.enforcePackageBrokerAuthorization(QString());
        QVERIFY(!bridge.approvedBrokerConfigured());
        QCOMPARE(bridge.brokerUrl(), QString());
        QTest::qWait(750);
        QVERIFY(!bridge.isConnected());
        QCOMPARE(connecting, 1);
        bridge.enforcePackageBrokerAuthorization(replacement);
        QCOMPARE(bridge.brokerUrl(), replacement);
        QTest::qWait(750);
        QVERIFY(!bridge.isConnected());
        QCOMPARE(connecting, 1);
        bridge.connectToBroker(); // only a fresh explicit request adopts new authority
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QCOMPARE(connecting, 2);
        int samples = 0;
        QObject::connect(&bridge, &Bridge::tagUpdated, &bridge,
            [&](const QString&, double, int, qint64) { ++samples; });
        oldBroker.publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                          R"({"v":12.0,"q":0,"ts":1700000000000})");
        QTest::qWait(250);
        QCOMPARE(samples, 0);
        replacementBroker.publish(QStringLiteral("huayan/v1/tags/flow_rate"),
                                  R"({"v":13.0,"q":0,"ts":1700000000001})");
        QVERIFY(waitFor([&] { return samples == 1; }));
    }

    void missingSubscriptionAckHasFullAttemptDeadline()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        namespace msg = huayan::runtime::messaging;
        MiniMqttBroker broker;
        QVERIFY(broker.start());
        auto adapter = std::make_shared<Adapter>();
        Bridge bridge(adapter);
        bridge.enforcePackageBrokerAuthorization(
            QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()));
        int connecting = 0;
        int errors = 0;
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
            [&](int state) {
                if (state == static_cast<int>(msg::ConnectionState::Connecting))
                    ++connecting;
                if (state == static_cast<int>(msg::ConnectionState::Error))
                    ++errors;
            });
        // Positive CONNACK, one of the full subscription set withheld; the
        // initial attempt must terminate instead of claiming or retrying it.
        broker.withholdNextSubscribeAck();
        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return adapter->connectSuccessCallbackCount() >= 1; }));
        QVERIFY(!bridge.isConnected());
        QVERIFY2(waitFor([&] { return errors == 1; }, 12000),
                 "full attempt must terminate despite missing SUBACK");
        QTest::qWait(1000);
        QCOMPARE(connecting, 1);
        QVERIFY(!bridge.isConnected());

        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QCOMPARE(connecting, 2);
        // On a genuinely established session's loss the first automatic
        // attempt has a withheld ACK; a later retry must reach a true session.
        broker.withholdNextSubscribeAck();
        broker.dropClients();
        QVERIFY(waitFor([&] { return errors == 2; }, 14000));
        QVERIFY(waitFor([&] { return bridge.isConnected(); }, 14000));
        QCOMPARE(connecting, 4);
        QCOMPARE(errors, 2);
    }

    void unavailableRecoveredEndpointHasFiniteAttemptsAndNoFallback()
    {
        using Bridge = huayan::dashboard::MqttDataBridge;
        using Adapter = huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter;
        namespace msg = huayan::runtime::messaging;

        MiniMqttBroker broker;
        QVERIFY(broker.start());
        auto adapter = std::make_shared<Adapter>();
        Bridge bridge(adapter);
        bridge.enforcePackageBrokerAuthorization(
            QStringLiteral("tcp://127.0.0.1:%1").arg(broker.port()));
        int connecting = 0;
        int errors = 0;
        QObject::connect(&bridge, &Bridge::runtimeConnectionStateChanged, &bridge,
            [&](int state) {
                if (state == static_cast<int>(msg::ConnectionState::Connecting))
                    ++connecting;
                if (state == static_cast<int>(msg::ConnectionState::Error))
                    ++errors;
            });
        bridge.connectToBroker();
        QVERIFY(waitFor([&] { return bridge.isConnected(); }));
        QCOMPARE(connecting, 1);
        broker.stop(); // same authorized endpoint is now genuinely unavailable.
        QVERIFY2(waitFor([&] { return errors >= 3; }, 30000),
                 "three bounded attempts must reach real terminal failures");
        QTest::qWait(2500);
        QCOMPARE(connecting, 4); // initial + three recoveries, never infinite
        QVERIFY(!bridge.isConnected());
        QVERIFY(!adapter->isConnected());
        QVERIFY(bridge.approvedBrokerConfigured());
    }
};

QTEST_MAIN(TestRuntimePackageVertical)
#include "test_runtime_package_vertical.moc"
