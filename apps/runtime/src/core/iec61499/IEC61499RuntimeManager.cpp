#include "core/iec61499/IEC61499RuntimeManager.h"

#include "core/project/projectdocument.h"
#include "DeviceModel.h"
#include "FunctionBlock.h"
#include "Serializer.h"

#include <QJsonDocument>
#include <QDebug>
#include <QTimer>

IEC61499RuntimeManager::IEC61499RuntimeManager(QObject *parent)
    : QObject(parent)
    , m_cycleTimer(new QTimer(this))
{
    m_cycleTimer->setInterval(100);
    connect(m_cycleTimer, &QTimer::timeout, this, &IEC61499RuntimeManager::onCycleTick);
}

IEC61499RuntimeManager::~IEC61499RuntimeManager()
{
    stop();
}

bool IEC61499RuntimeManager::loadFromProject(const ProjectDocument &document)
{
    // 1. 断开旧块的信号连接
    for (auto *block : m_blocks)
        disconnectBlockSignals(block);
    m_blocks.clear();

    // 2. Serializer::deserialize() 将 document.deviceModel (QJsonObject) 转换为 DeviceModel*
    QJsonDocument doc(document.deviceModel);
    DeviceModel *model = Serializer::deserialize(doc, nullptr);

    if (!model) {
        qWarning() << "IEC61499RuntimeManager: failed to deserialize DeviceModel";
        emit deviceLoaded(false);
        return false;
    }

    m_deviceModel.reset(model);

    // 3. 遍历 DeviceModel -> Resources -> FBNetworks -> FunctionBlocks
    for (Resource *resource : model->resources) {
        if (!resource)
            continue;

        FBNetwork *network = resource->fbNetwork();
        if (!network)
            continue;

        for (FunctionBlock *fb : network->functionBlocks) {
            if (!fb)
                continue;

            BasicFunctionBlock *basic = qobject_cast<BasicFunctionBlock *>(fb);
            if (basic) {
                m_blocks.insert(basic->name(), basic);
                connectBlockSignals(basic);
            }
        }
    }

    qDebug() << "IEC61499RuntimeManager: loaded device model with"
             << m_blocks.size() << "basic function blocks";

    emit deviceLoaded(true);
    return true;
}

bool IEC61499RuntimeManager::loadFromDeviceModel(DeviceModel *model)
{
    if (!model) {
        qWarning() << "IEC61499RuntimeManager: loadFromDeviceModel received null model";
        emit deviceLoaded(false);
        return false;
    }

    for (auto *block : m_blocks)
        disconnectBlockSignals(block);
    m_blocks.clear();

    m_deviceModel.reset(model);

    for (Resource *resource : model->resources) {
        if (!resource)
            continue;

        FBNetwork *network = resource->fbNetwork();
        if (!network)
            continue;

        for (FunctionBlock *fb : network->functionBlocks) {
            if (!fb)
                continue;

            BasicFunctionBlock *basic = qobject_cast<BasicFunctionBlock *>(fb);
            if (basic) {
                m_blocks.insert(basic->name(), basic);
                connectBlockSignals(basic);
            }
        }
    }

    qDebug() << "IEC61499RuntimeManager: loaded device model (direct) with"
             << m_blocks.size() << "basic function blocks";

    emit deviceLoaded(true);
    return true;
}

void IEC61499RuntimeManager::start()
{
    m_cycleTimer->start();
    qDebug() << "IEC61499RuntimeManager: started (event-driven, cycle timer 100ms)";
}

void IEC61499RuntimeManager::stop()
{
    m_cycleTimer->stop();
    qDebug() << "IEC61499RuntimeManager: stopped";
}

DeviceModel *IEC61499RuntimeManager::deviceModel() const
{
    return m_deviceModel.get();
}

void IEC61499RuntimeManager::sendEvent(const QString &blockName, const QString &eventName)
{
    m_visitedBlocks.clear();
    m_currentRoutingDepth = 0;
    sendEventInternal(blockName, eventName);
}

void IEC61499RuntimeManager::sendEventInternal(const QString &blockName,
                                                const QString &eventName)
{
    if (m_currentRoutingDepth > kMaxRoutingDepth) {
        qWarning() << "IEC61499RuntimeManager: max routing depth exceeded at"
                    << blockName << eventName;
        return;
    }

    const QString visitKey = blockName + QStringLiteral(":") + eventName;
    if (m_visitedBlocks.contains(visitKey)) {
        qDebug() << "IEC61499RuntimeManager: cycle detected, skipping"
                 << visitKey;
        return;
    }
    m_visitedBlocks.insert(visitKey);

    auto it = m_blocks.constFind(blockName);
    if (it == m_blocks.constEnd())
        return;

    m_currentRoutingDepth++;
    BasicFunctionBlock *block = it.value();
    m_engine.onEvent(block, eventName);
    emit blockEvent(blockName, eventName);
    m_currentRoutingDepth--;
}

void IEC61499RuntimeManager::routeEventToTargets(const QString &sourceBlock,
                                                  const QString &sourcePort)
{
    if (!m_deviceModel)
        return;

    for (Resource *resource : m_deviceModel->resources) {
        if (!resource)
            continue;

        FBNetwork *network = resource->fbNetwork();
        if (!network)
            continue;

        for (const auto &conn : network->eventConnections) {
            if (conn.sourceBlock == sourceBlock && conn.sourcePort == sourcePort)
                sendEventInternal(conn.targetBlock, conn.targetPort);
        }
    }
}

void IEC61499RuntimeManager::propagateDataToTargets(const QString &sourceBlock,
                                                     const QString &sourcePort,
                                                     const QVariant &value)
{
    if (!m_deviceModel)
        return;

    for (Resource *resource : m_deviceModel->resources) {
        if (!resource)
            continue;

        FBNetwork *network = resource->fbNetwork();
        if (!network)
            continue;

        for (const auto &conn : network->dataConnections) {
            if (conn.sourceBlock == sourceBlock && conn.sourcePort == sourcePort) {
                setBlockDataInput(conn.targetBlock, conn.targetPort, value);
            }
        }
    }
}

void IEC61499RuntimeManager::setBlockDataInput(const QString &blockName,
                                                const QString &portName,
                                                const QVariant &value)
{
    auto it = m_blocks.constFind(blockName);
    if (it == m_blocks.constEnd())
        return;

    BasicFunctionBlock *block = it.value();
    block->setDataInput(portName, value);
}

void IEC61499RuntimeManager::connectBlockSignals(BasicFunctionBlock *block)
{
    const QString name = block->name();
    connect(block, &BasicFunctionBlock::outputEventTriggered,
            this, [this, name](const QString &eventName) {
        m_visitedBlocks.insert(name + QStringLiteral(":") + eventName);
        routeEventToTargets(name, eventName);
    });
    connect(block, &BasicFunctionBlock::dataOutputChanged,
            this, [this, name](const QString &portName, const QVariant &value) {
        propagateDataToTargets(name, portName, value);
    });
}

void IEC61499RuntimeManager::disconnectBlockSignals(BasicFunctionBlock *block)
{
    disconnect(block, &BasicFunctionBlock::outputEventTriggered, nullptr, nullptr);
    disconnect(block, &BasicFunctionBlock::dataOutputChanged, nullptr, nullptr);
}

void IEC61499RuntimeManager::setCycleInterval(int ms)
{
    if (ms > 0) {
        m_cycleTimer->setInterval(ms);
    } else {
        m_cycleTimer->stop();
    }
}

void IEC61499RuntimeManager::onCycleTick()
{
    for (auto it = m_blocks.constBegin(); it != m_blocks.constEnd(); ++it) {
        sendEvent(it.key(), QStringLiteral("TICK"));
    }
}
