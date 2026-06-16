#include "OnlineConfigManager.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcOnlineCfg, "huayan.online.config")

// ── 构造函数 ──
OnlineConfigManager::OnlineConfigManager(QObject *parent)
    : QObject(parent)
{
    // 初始化 3 个示例数据源（V0.4.3: 做 demo 用，后续可由 MQTT 同步）
    DataSource ds1;
    ds1.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    ds1.name = QStringLiteral("PLC-1 Data Stream");
    ds1.type = QStringLiteral("mqtt");
    ds1.endpoint = QStringLiteral("tcp://localhost:1883/tags/line1/");
    ds1.status = 1;
    ds1.description = QStringLiteral("Line 1 Siemens S7-1200 via MQTT gateway");
    m_dataSources.append(ds1);

    DataSource ds2;
    ds2.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    ds2.name = QStringLiteral("OPC UA Server");
    ds2.type = QStringLiteral("opcua");
    ds2.endpoint = QStringLiteral("opc.tcp://10.0.0.50:4840");
    ds2.status = 0;
    ds2.description = QStringLiteral("Main plant OPC UA aggregation server");
    m_dataSources.append(ds2);

    DataSource ds3;
    ds3.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    ds3.name = QStringLiteral("Modbus RTU Gateway");
    ds3.type = QStringLiteral("modbus");
    ds3.endpoint = QStringLiteral("tcp://192.168.1.100:502");
    ds3.status = 2;
    ds3.description = QStringLiteral("Remote substation via Modbus TCP");
    m_dataSources.append(ds3);

    // 模拟 runtime 发现定时器（V0.8 替换为 MQTT _sys 主题发现）
    m_discoveryTimer = new QTimer(this);
    m_discoveryTimer->setSingleShot(true);
    connect(m_discoveryTimer, &QTimer::timeout, this, [this]() {
        // 添加一个模拟 runtime
        RuntimeInfo ri;
        ri.id = QStringLiteral("runtime-01");
        ri.name = QStringLiteral("Runtime Service (dev)");
        ri.host = QStringLiteral("localhost");
        ri.port = 1883;
        ri.online = true;
        ri.version = QStringLiteral("0.4.3");
        m_runtimes.clear();
        m_runtimes.append(ri);
        notifyRuntimeListChanged();
        emit runtimesScanned();
    });
}

OnlineConfigManager::~OnlineConfigManager()
{
}

// ── JSON 序列化 ──
QString OnlineConfigManager::dataSourcesJson() const
{
    QJsonArray arr;
    for (const auto &ds : m_dataSources) {
        QJsonObject obj;
        obj[QStringLiteral("id")]          = ds.id;
        obj[QStringLiteral("name")]        = ds.name;
        obj[QStringLiteral("type")]        = ds.type;
        obj[QStringLiteral("endpoint")]    = ds.endpoint;
        obj[QStringLiteral("status")]      = ds.status;
        obj[QStringLiteral("description")] = ds.description;
        arr.append(obj);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString OnlineConfigManager::runtimeListJson() const
{
    QJsonArray arr;
    for (const auto &ri : m_runtimes) {
        QJsonObject obj;
        obj[QStringLiteral("id")]      = ri.id;
        obj[QStringLiteral("name")]    = ri.name;
        obj[QStringLiteral("host")]    = ri.host;
        obj[QStringLiteral("port")]    = ri.port;
        obj[QStringLiteral("online")]  = ri.online;
        obj[QStringLiteral("version")] = ri.version;
        arr.append(obj);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

// ── Runtime 发现 ──
void OnlineConfigManager::scanRuntimes()
{
    qCDebug(lcOnlineCfg) << "Scanning runtimes via MQTT discovery...";
    // 向 MQTT 系统主题发送发现请求
    // _sys/huayan/runtime/discover/request
    // 目前用定时器模拟响应
    m_discoveryTimer->start(1500);
}

void OnlineConfigManager::setTargetRuntime(const QString &runtimeId)
{
    m_targetRuntimeId = runtimeId;
    qCDebug(lcOnlineCfg) << "Target runtime set to:" << runtimeId;
}

// ── 数据源 CRUD ──
QStringList OnlineConfigManager::dataSourceIds() const
{
    QStringList ids;
    for (const auto &ds : m_dataSources) {
        ids.append(ds.id);
    }
    return ids;
}

bool OnlineConfigManager::addDataSource(const QString &id, const QString &name,
                                        const QString &type, const QString &endpoint,
                                        const QString &description)
{
    // 检查重复 ID
    for (const auto &ds : m_dataSources) {
        if (ds.id == id) return false;
    }

    DataSource ds;
    ds.id = id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id;
    ds.name = name;
    ds.type = type;
    ds.endpoint = endpoint;
    ds.status = 0;
    ds.description = description;
    m_dataSources.append(ds);

    notifyDataSourcesChanged();
    qCDebug(lcOnlineCfg) << "DataSource added:" << ds.id << ds.name;
    return true;
}

bool OnlineConfigManager::updateDataSource(const QString &id, const QString &name,
                                           const QString &type, const QString &endpoint,
                                           const QString &description)
{
    int idx = dataSourceIndex(id);
    if (idx < 0) return false;

    auto &ds = m_dataSources[idx];
    ds.name = name;
    ds.type = type;
    ds.endpoint = endpoint;
    ds.description = description;
    notifyDataSourcesChanged();
    qCDebug(lcOnlineCfg) << "DataSource updated:" << id;
    return true;
}

bool OnlineConfigManager::removeDataSource(const QString &id)
{
    int idx = dataSourceIndex(id);
    if (idx < 0) return false;

    m_dataSources.removeAt(idx);
    notifyDataSourcesChanged();
    qCDebug(lcOnlineCfg) << "DataSource removed:" << id;
    return true;
}

void OnlineConfigManager::testDataSourceConnection(const QString &id)
{
    DataSource ds = findDataSource(id);
    if (ds.id.isEmpty()) {
        emit dataSourceTestComplete(id, false, QStringLiteral("DataSource not found"));
        return;
    }

    // TODO: V0.5 实现真实连接测试（通过 MQTT 或直接 TCP）
    // 目前模拟 1.5s 后成功
    QTimer::singleShot(1500, this, [this, id]() {
        emit dataSourceTestComplete(id, true, QStringLiteral("Connection successful"));
    });
}

// ── 部署 ──
void OnlineConfigManager::deployProject(const QString &projectJson)
{
    if (m_targetRuntimeId.isEmpty()) {
        setDeployMessage(QStringLiteral("No runtime target selected. Scan runtimes first or set target runtime."));
        setDeployState(DeployFailed);
        return;
    }

    setDeployState(Deploying);
    setDeployMessage(QStringLiteral("Deploying to runtime %1...").arg(m_targetRuntimeId));
    qCDebug(lcOnlineCfg) << "Deploying project to" << m_targetRuntimeId;

    // 解析 project JSON 进行基本验证
    QJsonDocument doc = QJsonDocument::fromJson(projectJson.toUtf8());
    if (doc.isNull() || !doc.isObject()) {
        setDeployMessage(QStringLiteral("Invalid project document: JSON parse failed"));
        setDeployState(DeployFailed);
        return;
    }

    // TODO: V0.5 通过 MQTT _sys/huayan/project/deploy/<runtime_id> 发送部署
    // 目前模拟 2s 部署成功
    QTimer::singleShot(2000, this, [this]() {
        setDeployMessage(QStringLiteral("Project deployed successfully to %1").arg(m_targetRuntimeId));
        setDeployState(DeploySuccess);
    });
}

void OnlineConfigManager::requestRuntimeStatus()
{
    // TODO: V0.5 通过 MQTT _sys/huayan/runtime/status/request 请求
    qCDebug(lcOnlineCfg) << "Runtime status requested";
}

QString OnlineConfigManager::dataSourceInfo(const QString &id) const
{
    DataSource ds = findDataSource(id);
    if (ds.id.isEmpty()) return QString();

    QJsonObject obj;
    obj[QStringLiteral("id")]          = ds.id;
    obj[QStringLiteral("name")]        = ds.name;
    obj[QStringLiteral("type")]        = ds.type;
    obj[QStringLiteral("endpoint")]    = ds.endpoint;
    obj[QStringLiteral("status")]      = ds.status;
    obj[QStringLiteral("description")] = ds.description;
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

// ── MQTT 消息处理器 ──
void OnlineConfigManager::handleMqttMessage(const QString &topic, const QString &payload)
{
    Q_UNUSED(payload)

    if (topic.startsWith(QStringLiteral("_sys/huayan/runtime/"))) {
        // runtime 系统消息处理
        // _sys/huayan/runtime/announce — runtime 上线通知
        // _sys/huayan/runtime/status — runtime 状态报告
        qCDebug(lcOnlineCfg) << "Runtime message on" << topic;
    } else if (topic.startsWith(QStringLiteral("_sys/huayan/project/deploy/"))) {
        // 部署响应
        qCDebug(lcOnlineCfg) << "Deploy response on" << topic;
    } else if (topic.startsWith(QStringLiteral("_sys/huayan/datasource/"))) {
        // 数据源配置响应
        qCDebug(lcOnlineCfg) << "DataSource message on" << topic;
    }
}

// ── 内部辅助 ──
void OnlineConfigManager::setRuntimeOnline(bool online)
{
    if (m_runtimeOnline == online) return;
    m_runtimeOnline = online;
    emit runtimeOnlineChanged();
}

void OnlineConfigManager::setDeployState(DeployState state)
{
    if (m_deployState == state) return;
    m_deployState = state;
    emit deployStateChanged();
}

void OnlineConfigManager::setDeployMessage(const QString &msg)
{
    if (m_deployMessage == msg) return;
    m_deployMessage = msg;
    emit deployMessageChanged();
}

void OnlineConfigManager::notifyDataSourcesChanged()
{
    emit dataSourcesChanged();
}

void OnlineConfigManager::notifyRuntimeListChanged()
{
    emit runtimeListChanged();
}

OnlineConfigManager::DataSource OnlineConfigManager::findDataSource(const QString &id) const
{
    for (const auto &ds : m_dataSources) {
        if (ds.id == id) return ds;
    }
    return DataSource();
}

int OnlineConfigManager::dataSourceIndex(const QString &id) const
{
    for (int i = 0; i < m_dataSources.size(); ++i) {
        if (m_dataSources[i].id == id) return i;
    }
    return -1;
}
