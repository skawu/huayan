#ifndef MQTTCONNECTIONMANAGER_H
#define MQTTCONNECTIONMANAGER_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHash>
#include <QSet>

/// @brief  Designer 在线模式的 MQTT 连接管理器。
///
/// 轻量 MQTT 客户端，使用 QTcpSocket 实现基础 MQTT v3.1.1 协议交互。
/// 提供连接状态、自动重连、主题订阅/发布能力。
/// 后续可替换为 paho-mqtt-cpp 完整实现（与 Forwarder 统一）。
///
/// 所有可观测状态通过 Q_PROPERTY 暴露给 QML。
class MqttConnectionManager : public QObject
{
    Q_OBJECT

    /// MQTT broker URI，格式 "tcp://host:port" 或 "ssl://host:port"
    Q_PROPERTY(QString brokerUri READ brokerUri WRITE setBrokerUri NOTIFY brokerUriChanged)
    /// 客户端标识符
    Q_PROPERTY(QString clientId READ clientId WRITE setClientId NOTIFY clientIdChanged)
    /// 连接状态：0=Disconnected, 1=Connecting, 2=Connected
    Q_PROPERTY(int connectionState READ connectionState NOTIFY connectionStateChanged)
    /// 最后错误消息
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    /// broker 是否可达（通过 TCP 握手检测，无需完整 MQTT 连接）
    Q_PROPERTY(bool brokerReachable READ brokerReachable NOTIFY brokerReachableChanged)
    /// 自动重连已启用
    Q_PROPERTY(bool autoReconnect READ autoReconnect WRITE setAutoReconnect NOTIFY autoReconnectChanged)

public:
    enum ConnectionState {
        Disconnected = 0,
        Connecting   = 1,
        Connected    = 2
    };
    Q_ENUM(ConnectionState)

    explicit MqttConnectionManager(QObject *parent = nullptr);
    ~MqttConnectionManager() override;

    // ── Q_PROPERTY accessors ──
    QString brokerUri() const { return m_brokerUri; }
    void setBrokerUri(const QString &uri);

    QString clientId() const { return m_clientId; }
    void setClientId(const QString &id);

    int connectionState() const { return static_cast<int>(m_state); }
    QString lastError() const { return m_lastError; }
    bool brokerReachable() const { return m_brokerReachable; }
    bool autoReconnect() const { return m_autoReconnect; }
    void setAutoReconnect(bool enabled);

    // ── Q_INVOKABLE ──
    /// 连接到 MQTT broker。如果已连接则先断开。
    Q_INVOKABLE void connectToBroker();
    /// 断开连接
    Q_INVOKABLE void disconnectFromBroker();
    /// 订阅主题（仅 Connected 状态有效）
    Q_INVOKABLE void subscribe(const QString &topic, int qos = 0);
    /// 取消订阅
    Q_INVOKABLE void unsubscribe(const QString &topic);
    /// 发布消息
    Q_INVOKABLE void publish(const QString &topic, const QString &payload, int qos = 0, bool retain = false);
    /// 测试 broker 可达性（TCP 握手）
    Q_INVOKABLE void testBrokerReachability(const QString &uri);

signals:
    void brokerUriChanged();
    void clientIdChanged();
    void connectionStateChanged();
    void lastErrorChanged();
    void brokerReachableChanged();
    void autoReconnectChanged();

    /// 收到订阅主题的消息
    void messageReceived(const QString &topic, const QString &payload);
    /// 连接成功
    void connected();
    /// 连接断开（主动或异常）
    void disconnected();
    /// broker 可达性检测结果
    void reachabilityTestComplete(bool reachable, const QString &uri);

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketErrorOccurred(QAbstractSocket::SocketError error);
    void onReadyRead();
    void onReconnectTimer();

private:
    void setConnectionState(ConnectionState state);
    void setLastError(const QString &error);
    void setBrokerReachable(bool reachable);

    // MQTT 协议辅助
    void sendConnectPacket();
    void sendDisconnectPacket();
    void sendPingReq();
    void handleConnAck(const QByteArray &data);
    void handlePingResp();
    void handleSubAck(const QByteArray &data);
    void handlePublish(const QByteArray &data, quint8 header);
    void resetReconnectBackoff();
    void scheduleReconnect();

    // ── 成员 ──
    QString m_brokerUri;
    QString m_host;
    quint16 m_port = 1883;
    bool m_useSsl = false;
    QString m_clientId;
    ConnectionState m_state = Disconnected;
    QString m_lastError;
    bool m_brokerReachable = false;
    bool m_autoReconnect = true;

    QTcpSocket *m_socket = nullptr;

    // MQTT 会话
    quint16 m_packetId = 1;
    QSet<QString> m_subscribedTopics;
    bool m_cleanSession = true;
    quint16 m_keepAliveSec = 60;

    // 重连
    QTimer *m_reconnectTimer;
    int m_reconnectAttempt = 0;
    static constexpr int MAX_RECONNECT_DELAY_MS = 30000;   // 30s
    static constexpr int INITIAL_RECONNECT_DELAY_MS = 1000; // 1s

    // 接收缓冲区
    QByteArray m_readBuffer;
};

#endif // MQTTCONNECTIONMANAGER_H
