#ifndef ONLINECONFIGMANAGER_H
#define ONLINECONFIGMANAGER_H

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include <QTimer>

/// @brief Designer 在线模式的配置管理器。
///
/// 管理 runtime 服务状态、数据源配置增删改查、项目部署。
/// 与 MqttConnectionManager 协作，通过 MQTT 主题与 runtime/gateway 通信。
///
/// 所有可观测状态通过 Q_PROPERTY 暴露给 QML。
class OnlineConfigManager : public QObject
{
    Q_OBJECT

    /// runtime 服务是否在线
    Q_PROPERTY(bool runtimeOnline READ runtimeOnline NOTIFY runtimeOnlineChanged)
    /// 数据源列表（JSON 数组字符串，便于 QML 直接使用）
    Q_PROPERTY(QString dataSourcesJson READ dataSourcesJson NOTIFY dataSourcesChanged)
    /// 部署状态：0=Idle, 1=Deploying, 2=Success, 3=Failed
    Q_PROPERTY(int deployState READ deployState NOTIFY deployStateChanged)
    /// 部署消息
    Q_PROPERTY(QString deployMessage READ deployMessage NOTIFY deployMessageChanged)
    /// 最近检测到的 runtime 列表（JSON 数组字符串）
    Q_PROPERTY(QString runtimeListJson READ runtimeListJson NOTIFY runtimeListChanged)

public:
    enum DeployState {
        DeployIdle    = 0,
        Deploying     = 1,
        DeploySuccess = 2,
        DeployFailed  = 3
    };
    Q_ENUM(DeployState)

    struct DataSource {
        QString id;
        QString name;
        QString type;    // "mqtt", "opcua", "modbus", "plc"
        QString endpoint;
        int     status = 0; // 0=unknown, 1=online, 2=offline, 3=error
        QString description;
    };

    struct RuntimeInfo {
        QString id;
        QString name;
        QString host;
        int     port = 1883;
        bool    online = false;
        QString version;
    };

    explicit OnlineConfigManager(QObject *parent = nullptr);
    ~OnlineConfigManager() override;

    // ── Q_PROPERTY accessors ──
    bool runtimeOnline() const { return m_runtimeOnline; }
    QString dataSourcesJson() const;
    int deployState() const { return static_cast<int>(m_deployState); }
    QString deployMessage() const { return m_deployMessage; }
    QString runtimeListJson() const;

    // ── Q_INVOKABLE ──
    /// 扫描在线 runtime 服务（通过 MQTT 系统主题发现）
    Q_INVOKABLE void scanRuntimes();
    /// 设置当前目标 runtime ID
    Q_INVOKABLE void setTargetRuntime(const QString &runtimeId);
    /// 获取所有数据源
    Q_INVOKABLE QStringList dataSourceIds() const;
    /// 添加数据源
    Q_INVOKABLE bool addDataSource(const QString &id, const QString &name,
                                   const QString &type, const QString &endpoint,
                                   const QString &description = QString());
    /// 更新数据源
    Q_INVOKABLE bool updateDataSource(const QString &id, const QString &name,
                                      const QString &type, const QString &endpoint,
                                      const QString &description = QString());
    /// 移除数据源
    Q_INVOKABLE bool removeDataSource(const QString &id);
    /// 测试数据源连接
    Q_INVOKABLE void testDataSourceConnection(const QString &id);
    /// 部署当前 project 到目标 runtime
    Q_INVOKABLE void deployProject(const QString &projectJson);
    /// 请求 runtime 状态刷新
    Q_INVOKABLE void requestRuntimeStatus();
    /// 获取数据源信息的 JSON 字符串
    Q_INVOKABLE QString dataSourceInfo(const QString &id) const;

signals:
    void runtimeOnlineChanged();
    void dataSourcesChanged();
    void deployStateChanged();
    void deployMessageChanged();
    void runtimeListChanged();

    /// 扫描 runtime 完成
    void runtimesScanned();
    /// 数据源连接测试结果
    void dataSourceTestComplete(const QString &id, bool success, const QString &message);

public slots:
    /// 处理 MQTT 消息（由 MqttConnectionManager 连接）
    void handleMqttMessage(const QString &topic, const QString &payload);

private:
    void setRuntimeOnline(bool online);
    void setDeployState(DeployState state);
    void setDeployMessage(const QString &msg);
    void notifyDataSourcesChanged();
    void notifyRuntimeListChanged();
    DataSource findDataSource(const QString &id) const;
    int dataSourceIndex(const QString &id) const;

    // ── 成员 ──
    bool m_runtimeOnline = false;
    QList<DataSource> m_dataSources;
    DeployState m_deployState = DeployIdle;
    QString m_deployMessage;
    QList<RuntimeInfo> m_runtimes;
    QString m_targetRuntimeId;

    // 模拟发现/状态定时器（TODO: V0.8 替换为真实 MQTT 发现）
    QTimer *m_discoveryTimer = nullptr;
};

#endif // ONLINECONFIGMANAGER_H
