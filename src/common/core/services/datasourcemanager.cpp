#include "datasourcemanager.h"
#include "runtimedatabridge.h"

#include <QTimer>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>

DataSourceManager::DataSourceManager(RuntimeDataBridge *bridge, QObject *parent)
    : QObject(parent)
    , m_bridge(bridge)
{
}

DataSourceManager::~DataSourceManager()
{
    stopAll();

    // Clean up adapter entries (adapters are parented to this, so Qt handles deletion)
    m_entries.clear();
}

bool DataSourceManager::loadFromNodes(const std::vector<CanonicalDataSourceNode> &nodes)
{
    if (nodes.empty())
        return false;

    for (const auto &node : nodes) {
        if (!node.enabled)
            continue;

        const QString type = QString::fromStdString(node.type);
        IProtocolAdapter *adapter = ProtocolAdapterRegistry::createAdapter(type);
        if (!adapter) {
            qWarning() << "DataSourceManager: unknown adapter type" << type
                       << "for data source" << QString::fromStdString(node.id);
            emit adapterError(QString::fromStdString(node.id),
                              QStringLiteral("Unknown adapter type: %1").arg(type));
            continue;
        }

        adapter->setParent(this);
        // canonical 以 JSON 文本保存 config，转换回 Qt 结构供适配器使用
        const QVariantMap config = QJsonDocument::fromJson(QByteArray(
            node.config.data(), static_cast<int>(node.config.size()))).object().toVariantMap();
        adapter->configure(config);

        AdapterEntry entry;
        entry.node = node;
        entry.adapter = adapter;
        entry.pollTimer = new QTimer(this);
        entry.pollTimer->setInterval(node.pollingIntervalMs);

        m_entries.append(entry);
    }

    return !m_entries.isEmpty();
}

bool DataSourceManager::startAll()
{
    if (m_entries.isEmpty())
        return false;

    for (auto &entry : m_entries) {
        startAdapter(QString::fromStdString(entry.node.id));
    }

    emit allStarted();
    return true;
}

void DataSourceManager::stopAll()
{
    for (const auto &entry : m_entries) {
        if (entry.pollTimer && entry.pollTimer->isActive())
            entry.pollTimer->stop();
        if (entry.adapter && entry.adapter->isConnected())
            entry.adapter->disconnect();
    }

    emit allStopped();
}

bool DataSourceManager::startAdapter(const QString &dsId)
{
    for (auto &entry : m_entries) {
        if (QString::fromStdString(entry.node.id) != dsId)
            continue;
        if (!entry.adapter)
            return false;

        // Stop any existing polling before reconnect
        if (entry.pollTimer->isActive())
            entry.pollTimer->stop();

        // Connect to device
        if (!entry.adapter->connect()) {
            qWarning() << "DataSourceManager: failed to connect adapter" << dsId;
            emit adapterError(dsId, QStringLiteral("Failed to connect"));
            return false;
        }

        // Connect bridge quality signals
        if (m_bridge)
            m_bridge->connectProtocolQuality(entry.adapter);

        // Connect adapter signals (tagValueReceived, etc.)
        setupAdapterSignals(entry);

        // Set up poll timer: iterate tag mappings and read each tag
        const QString id = dsId;
        IProtocolAdapter *adapter = entry.adapter;
        QVariantList tagMappings;
        for (const auto &m : entry.node.tagMappings) {
            const QJsonObject obj = QJsonDocument::fromJson(
                QByteArray(m.data(), static_cast<int>(m.size()))).object();
            tagMappings.append(obj.toVariantMap());
        }

        QObject::disconnect(entry.pollTimer, &QTimer::timeout, nullptr, nullptr);
        QObject::connect(entry.pollTimer, &QTimer::timeout, this,
            [this, id, adapter, tagMappings]() {
                Q_UNUSED(this)
                for (const auto &mapping : tagMappings) {
                    const QVariantMap map = mapping.toMap();
                    const QString tagName = map.value(QStringLiteral("tagName")).toString();
                    if (!tagName.isEmpty())
                        adapter->readTag(tagName);
                }
            });

        entry.pollTimer->start();

        qInfo() << "DataSourceManager: started adapter" << dsId
                << "type" << QString::fromStdString(entry.node.type)
                << "interval" << entry.node.pollingIntervalMs << "ms";
        return true;
    }

    qWarning() << "DataSourceManager: adapter not found" << dsId;
    return false;
}

void DataSourceManager::stopAdapter(const QString &dsId)
{
    for (auto &entry : m_entries) {
        if (QString::fromStdString(entry.node.id) != dsId)
            continue;
        if (entry.pollTimer && entry.pollTimer->isActive())
            entry.pollTimer->stop();
        if (entry.adapter && entry.adapter->isConnected())
            entry.adapter->disconnect();
        return;
    }
}

QList<IProtocolAdapter *> DataSourceManager::adapters() const
{
    QList<IProtocolAdapter *> result;
    result.reserve(m_entries.size());
    for (const auto &entry : m_entries) {
        if (entry.adapter)
            result.append(entry.adapter);
    }
    return result;
}

IProtocolAdapter *DataSourceManager::adapterById(const QString &dsId) const
{
    for (const auto &entry : m_entries) {
        if (QString::fromStdString(entry.node.id) == dsId)
            return entry.adapter;
    }
    return nullptr;
}

QVariantMap DataSourceManager::currentValues() const
{
    QVariantMap result;
    for (auto it = m_currentValues.constBegin(); it != m_currentValues.constEnd(); ++it)
        result.insert(it.key(), it.value());
    return result;
}

void DataSourceManager::setupAdapterSignals(AdapterEntry &entry)
{
    IProtocolAdapter *adapter = entry.adapter;
    if (!adapter)
        return;

    // Tag value received → update internal cache
    QObject::connect(adapter, &IProtocolAdapter::tagValueReceived, this,
        [this](const QString &tagName, const QVariant &value) {
            m_currentValues[tagName] = value;
        });

    // Connection state signals
    QObject::connect(adapter, &IProtocolAdapter::connected, this, [this]() {
        // Individual adapter state tracked via adapter itself
    });

    QObject::connect(adapter, &IProtocolAdapter::disconnected, this, [this]() {
        // Individual adapter state tracked via adapter itself
    });

    QObject::connect(adapter, &IProtocolAdapter::connectionError, this,
        [this](const QString &error) {
            qWarning() << "DataSourceManager: adapter connection error:" << error;
        });
}
