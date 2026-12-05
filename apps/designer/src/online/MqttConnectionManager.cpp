#include "MqttConnectionManager.h"

#include <QUrl>
#include <QHostAddress>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcMqtt, "huayan.mqtt")

// ── MQTT v3.1.1 控制包类型 ──
enum MqttPacketType : quint8 {
    CONNECT     = 0x10,
    CONNACK     = 0x20,
    PUBLISH     = 0x30,
    PUBACK      = 0x40,
    SUBSCRIBE   = 0x80,
    SUBACK      = 0x90,
    UNSUBSCRIBE = 0xA0,
    UNSUBACK    = 0xB0,
    PINGREQ     = 0xC0,
    PINGRESP    = 0xD0,
    DISCONNECT  = 0xE0
};

// ── 编码辅助 ──
static QByteArray encodeRemainingLength(int length)
{
    QByteArray encoded;
    do {
        quint8 digit = length % 128;
        length /= 128;
        if (length > 0)
            digit |= 0x80;
        encoded.append(digit);
    } while (length > 0);
    return encoded;
}

static QByteArray encodeUTF8(const QString &str)
{
    QByteArray utf8 = str.toUtf8();
    QByteArray result;
    result.append(static_cast<quint8>(utf8.size() >> 8));
    result.append(static_cast<quint8>(utf8.size() & 0xFF));
    result.append(utf8);
    return result;
}

static quint16 readUint16(const QByteArray &data, int offset)
{
    return (static_cast<quint8>(data[offset]) << 8)
         | static_cast<quint8>(data[offset + 1]);
}

// ── 构造函数 ──
MqttConnectionManager::MqttConnectionManager(QObject *parent)
    : QObject(parent)
    , m_clientId(QStringLiteral("huayan-designer-%1").arg(reinterpret_cast<quintptr>(this), 0, 16))
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &MqttConnectionManager::onReconnectTimer);

    connect(m_socket, &QTcpSocket::connected, this, &MqttConnectionManager::onSocketConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &MqttConnectionManager::onSocketDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &MqttConnectionManager::onSocketErrorOccurred);
    connect(m_socket, &QTcpSocket::readyRead, this, &MqttConnectionManager::onReadyRead);
}

MqttConnectionManager::~MqttConnectionManager()
{
    if (m_state == Connected) {
        sendDisconnectPacket();
    }
    m_socket->abort();
}

// ── 属性设置 ──
void MqttConnectionManager::setBrokerUri(const QString &uri)
{
    if (m_brokerUri == uri)
        return;
    m_brokerUri = uri;

    // 解析 URI: tcp://host:port 或 ssl://host:port
    QUrl url(uri);
    m_host = url.host();
    m_port = url.port(1883);
    m_useSsl = (url.scheme().toLower() == QStringLiteral("ssl"));
    if (m_host.isEmpty()) {
        // 尝试解析为 host:port 格式
        int colonIdx = uri.lastIndexOf(':');
        if (colonIdx > 0) {
            m_host = uri.left(colonIdx);
            bool ok = false;
            quint16 port = uri.mid(colonIdx + 1).toUShort(&ok);
            if (ok) m_port = port;
        } else {
            m_host = uri;
        }
    }
    qCDebug(lcMqtt) << "Broker URI set:" << uri << "-> host:" << m_host << "port:" << m_port;
    emit brokerUriChanged();
}

void MqttConnectionManager::setClientId(const QString &id)
{
    if (m_clientId == id)
        return;
    m_clientId = id;
    emit clientIdChanged();
}

void MqttConnectionManager::setAutoReconnect(bool enabled)
{
    if (m_autoReconnect == enabled)
        return;
    m_autoReconnect = enabled;
    if (!enabled) {
        m_reconnectTimer->stop();
    }
    emit autoReconnectChanged();
}

// ── 连接管理 ──
void MqttConnectionManager::connectToBroker()
{
    if (m_state == Connected) {
        qCDebug(lcMqtt) << "Already connected, disconnecting first";
        disconnectFromBroker();
    }

    if (m_host.isEmpty()) {
        setLastError(QStringLiteral("Broker URI not set"));
        return;
    }

    setConnectionState(Connecting);
    m_readBuffer.clear();

    qCDebug(lcMqtt) << "Connecting to" << m_host << ":" << m_port;
    m_socket->connectToHost(m_host, m_port);
}

void MqttConnectionManager::disconnectFromBroker()
{
    if (m_state == Connected) {
        sendDisconnectPacket();
    }
    m_reconnectTimer->stop();
    m_socket->disconnectFromHost();
    setConnectionState(Disconnected);
}

// ── MQTT 操作 ──
void MqttConnectionManager::subscribe(const QString &topic, int qos)
{
    if (m_state != Connected) {
        setLastError(QStringLiteral("Not connected"));
        return;
    }

    quint16 packetId = m_packetId++;
    QByteArray packet;
    packet.append(static_cast<char>(SUBSCRIBE | 0x02)); // with packetId
    QByteArray payload;
    payload.append(static_cast<char>(packetId >> 8));
    payload.append(static_cast<char>(packetId & 0xFF));
    payload.append(encodeUTF8(topic));
    payload.append(static_cast<quint8>(qos & 0x03));

    packet.append(encodeRemainingLength(payload.size()));
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();

    m_subscribedTopics.insert(topic);
    qCDebug(lcMqtt) << "Subscribed to" << topic << "QoS" << qos;
}

void MqttConnectionManager::unsubscribe(const QString &topic)
{
    if (m_state != Connected) {
        setLastError(QStringLiteral("Not connected"));
        return;
    }

    quint16 packetId = m_packetId++;
    QByteArray packet;
    packet.append(static_cast<char>(UNSUBSCRIBE | 0x02));
    QByteArray payload;
    payload.append(static_cast<char>(packetId >> 8));
    payload.append(static_cast<char>(packetId & 0xFF));
    payload.append(encodeUTF8(topic));

    packet.append(encodeRemainingLength(payload.size()));
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();

    m_subscribedTopics.remove(topic);
    qCDebug(lcMqtt) << "Unsubscribed from" << topic;
}

void MqttConnectionManager::publish(const QString &topic, const QString &payload, int qos, bool retain)
{
    if (m_state != Connected) {
        setLastError(QStringLiteral("Not connected"));
        return;
    }

    QByteArray content = payload.toUtf8();

    quint8 header = PUBLISH;
    if (retain) header |= 0x01;
    header |= static_cast<quint8>((qos & 0x03) << 1);

    QByteArray variableHeader = encodeUTF8(topic);
    if (qos > 0) {
        quint16 packetId = m_packetId++;
        variableHeader.append(static_cast<char>(packetId >> 8));
        variableHeader.append(static_cast<char>(packetId & 0xFF));
    }

    QByteArray packet;
    packet.append(static_cast<char>(header));
    packet.append(encodeRemainingLength(variableHeader.size() + content.size()));
    packet.append(variableHeader);
    packet.append(content);

    m_socket->write(packet);
    m_socket->flush();
    qCDebug(lcMqtt) << "Published to" << topic << "(" << content.size() << "bytes)";
}

void MqttConnectionManager::testBrokerReachability(const QString &uri)
{
    QString host;
    quint16 port = 1883;

    QUrl url(uri);
    host = url.host();
    port = url.port(1883);
    if (host.isEmpty()) {
        int colonIdx = uri.lastIndexOf(':');
        if (colonIdx > 0) {
            host = uri.left(colonIdx);
            bool ok = false;
            quint16 p = uri.mid(colonIdx + 1).toUShort(&ok);
            if (ok) port = p;
        } else {
            host = uri;
        }
    }

    // 使用临时 socket 测试 TCP 握手
    auto *testSocket = new QTcpSocket(this);
    connect(testSocket, &QTcpSocket::connected, this, [this, testSocket, uri]() {
        bool reachable = true;
        setBrokerReachable(reachable);
        emit reachabilityTestComplete(reachable, uri);
        testSocket->deleteLater();
    });
    connect(testSocket, &QTcpSocket::errorOccurred, this, [this, testSocket, uri](QAbstractSocket::SocketError) {
        bool reachable = false;
        setBrokerReachable(reachable);
        emit reachabilityTestComplete(reachable, uri);
        testSocket->deleteLater();
    });
    testSocket->connectToHost(host, port);
}

// ── Socket 槽 ──
void MqttConnectionManager::onSocketConnected()
{
    qCDebug(lcMqtt) << "TCP connected, sending MQTT CONNECT";
    sendConnectPacket();
}

void MqttConnectionManager::onSocketDisconnected()
{
    qCDebug(lcMqtt) << "Socket disconnected";
    const bool wasConnected = (m_state == Connected);
    setConnectionState(Disconnected);
    emit disconnected();

    // A broker may close the TCP connection normally (FIN) without emitting a
    // socket error. Reconnect based on whether we were connected, not on the
    // state we just assigned (which is always Disconnected here).
    if (m_autoReconnect && wasConnected) {
        scheduleReconnect();
    }
}

void MqttConnectionManager::onSocketErrorOccurred(QAbstractSocket::SocketError error)
{
    QString errorStr = m_socket->errorString();
    qCWarning(lcMqtt) << "Socket error:" << error << errorStr;
    setLastError(errorStr);
    setConnectionState(Disconnected);

    if (m_autoReconnect) {
        scheduleReconnect();
    }
}

void MqttConnectionManager::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());

    // 解析 MQTT 包
    while (m_readBuffer.size() >= 2) {
        quint8 header = static_cast<quint8>(m_readBuffer[0]);
        quint8 packetType = header & 0xF0;

        // 解码剩余长度
        int multiplier = 1;
        int remainingLength = 0;
        int pos = 1;
        bool valid = true;
        while (pos < m_readBuffer.size()) {
            quint8 digit = static_cast<quint8>(m_readBuffer[pos]);
            remainingLength += (digit & 0x7F) * multiplier;
            multiplier *= 128;
            ++pos;
            if ((digit & 0x80) == 0) break;
            if (multiplier > 128 * 128 * 128) {
                valid = false;
                break;
            }
        }
        if (!valid || pos > m_readBuffer.size()) {
            // 不完整的可变长度编码，等待更多数据
            break;
        }

        int totalPacketSize = pos + remainingLength;
        if (m_readBuffer.size() < totalPacketSize) {
            // 数据不足，等待更多
            break;
        }

        QByteArray packet = m_readBuffer.left(totalPacketSize);
        m_readBuffer.remove(0, totalPacketSize);

        // 根据包类型处理
        switch (packetType) {
        case CONNACK:
            handleConnAck(packet.mid(pos));
            break;
        case PINGRESP:
            handlePingResp();
            break;
        case SUBACK:
            handleSubAck(packet.mid(pos));
            break;
        case PUBLISH:
            handlePublish(packet.mid(pos), header);
            break;
        default:
            qCDebug(lcMqtt) << "Unhandled packet type:" << Qt::hex << packetType;
            break;
        }
    }
}

void MqttConnectionManager::onReconnectTimer()
{
    if (m_state == Connected || m_host.isEmpty()) return;
    qCDebug(lcMqtt) << "Reconnect attempt" << (m_reconnectAttempt + 1);
    setConnectionState(Connecting);
    m_socket->connectToHost(m_host, m_port);
}

// ── MQTT 协议 ──
void MqttConnectionManager::sendConnectPacket()
{
    QByteArray packet;
    packet.append(static_cast<char>(CONNECT));

    // 可变头部: 协议名 + 协议级别 + 连接标志 + Keep Alive
    QByteArray variableHeader;
    variableHeader.append(encodeUTF8(QStringLiteral("MQTT")));
    variableHeader.append(static_cast<quint8>(4)); // MQTT v3.1.1

    quint8 connectFlags = 0x02; // Clean Session
    if (!m_clientId.isEmpty())
        connectFlags |= 0x02; // Clean Session

    variableHeader.append(connectFlags);
    variableHeader.append(static_cast<quint8>(m_keepAliveSec >> 8));
    variableHeader.append(static_cast<quint8>(m_keepAliveSec & 0xFF));

    // Payload: ClientId
    QByteArray payload;
    payload.append(encodeUTF8(m_clientId));

    packet.append(encodeRemainingLength(variableHeader.size() + payload.size()));
    packet.append(variableHeader);
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();
    qCDebug(lcMqtt) << "CONNECT packet sent, clientId:" << m_clientId;
}

void MqttConnectionManager::sendDisconnectPacket()
{
    QByteArray packet;
    packet.append(static_cast<char>(DISCONNECT));
    packet.append(static_cast<char>(0x00)); // 剩余长度 = 0
    m_socket->write(packet);
    m_socket->flush();
}

void MqttConnectionManager::sendPingReq()
{
    QByteArray packet;
    packet.append(static_cast<char>(PINGREQ));
    packet.append(static_cast<char>(0x00));
    m_socket->write(packet);
    m_socket->flush();
}

void MqttConnectionManager::handleConnAck(const QByteArray &data)
{
    if (data.size() < 2) return;
    // bool sessionPresent = data[0] & 0x01;
    quint8 returnCode = static_cast<quint8>(data[1]);

    if (returnCode == 0) {
        qCDebug(lcMqtt) << "MQTT connected successfully";
        setConnectionState(Connected);
        setLastError(QString());
        resetReconnectBackoff();
        emit connected();

        // 重新订阅之前的主题
        for (const auto &topic : m_subscribedTopics) {
            subscribe(topic);
        }
    } else {
        QString errorMsg;
        switch (returnCode) {
        case 1: errorMsg = QStringLiteral("Connection refused: unacceptable protocol version"); break;
        case 2: errorMsg = QStringLiteral("Connection refused: identifier rejected"); break;
        case 3: errorMsg = QStringLiteral("Connection refused: server unavailable"); break;
        case 4: errorMsg = QStringLiteral("Connection refused: bad user name or password"); break;
        case 5: errorMsg = QStringLiteral("Connection refused: not authorized"); break;
        default: errorMsg = QStringLiteral("Connection refused: unknown reason (%1)").arg(returnCode); break;
        }
        qCWarning(lcMqtt) << errorMsg;
        setLastError(errorMsg);
        setConnectionState(Disconnected);
        m_socket->disconnectFromHost();
    }
}

void MqttConnectionManager::handlePingResp()
{
    // PINGRESP 无额外内容
    qCDebug(lcMqtt) << "PINGRESP received";
}

void MqttConnectionManager::handleSubAck(const QByteArray &data)
{
    if (data.size() < 3) return;
    // packetId ignored for now
    // quint16 packetId = readUint16(data, 0);
    // Return codes after packetId
    for (int i = 2; i < data.size(); ++i) {
        quint8 returnCode = static_cast<quint8>(data[i]);
        if (returnCode == 0x80) {
            qCWarning(lcMqtt) << "Subscription rejected for topic at index" << (i - 2);
        }
    }
    qCDebug(lcMqtt) << "SUBACK processed";
}

void MqttConnectionManager::handlePublish(const QByteArray &data, quint8 header)
{
    int pos = 0;
    int topicLen = readUint16(data, pos);
    pos += 2;
    QString topic = QString::fromUtf8(data.mid(pos, topicLen));
    pos += topicLen;

    quint8 qos = (header >> 1) & 0x03;
    if (qos > 0) {
        pos += 2; // skip packetId
    }

    QString payload = QString::fromUtf8(data.mid(pos));
    qCDebug(lcMqtt) << "Message received on" << topic << ":" << payload.left(80);
    emit messageReceived(topic, payload);

    // 如果是 QoS 1，回复 PUBACK
    if (qos == 1) {
        // PUBACK 在此简化处理
    }
}

// ── 内部状态 ──
void MqttConnectionManager::setConnectionState(ConnectionState state)
{
    if (m_state == state) return;
    m_state = state;
    emit connectionStateChanged();
}

void MqttConnectionManager::setLastError(const QString &error)
{
    if (m_lastError == error) return;
    m_lastError = error;
    emit lastErrorChanged();
}

void MqttConnectionManager::setBrokerReachable(bool reachable)
{
    if (m_brokerReachable == reachable) return;
    m_brokerReachable = reachable;
    emit brokerReachableChanged();
}

void MqttConnectionManager::resetReconnectBackoff()
{
    m_reconnectAttempt = 0;
    m_reconnectTimer->stop();
}

void MqttConnectionManager::scheduleReconnect()
{
    if (!m_autoReconnect || m_host.isEmpty()) return;

    int delay = qMin(
        INITIAL_RECONNECT_DELAY_MS * (1 << m_reconnectAttempt),
        MAX_RECONNECT_DELAY_MS);
    m_reconnectAttempt++;
    qCDebug(lcMqtt) << "Scheduling reconnect in" << delay << "ms (attempt" << m_reconnectAttempt << ")";
    m_reconnectTimer->start(delay);
}
