#include "runtime/HeadlessRuntimeManager.h"

#include "DeviceModel.h"
#include "FunctionBlock.h"
#include "Serializer.h"

#include <QDebug>
#include <QTimer>

HeadlessRuntimeManager::HeadlessRuntimeManager(QObject *parent)
    : QObject(parent)
    , m_cycleTimer(new QTimer(this))
{
    m_cycleTimer->setInterval(100);
    connect(m_cycleTimer, &QTimer::timeout, this, &HeadlessRuntimeManager::onCycleTick);
}

HeadlessRuntimeManager::~HeadlessRuntimeManager()
{
    stop();
}

bool HeadlessRuntimeManager::loadFromDeviceModel(DeviceModel *model)
{
    if (!model) {
        qWarning() << "HeadlessRuntimeManager: loadFromDeviceModel received null model";
        emit deviceLoaded(false);
        return false;
    }

    for (auto *block : blocks_)
        disconnectBlockSignals(block);
    blocks_.clear();

    deviceModel_.reset(model);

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
                blocks_.insert(basic->name(), basic);
                connectBlockSignals(basic);
            }
        }
    }

    qInfo() << "HeadlessRuntimeManager: loaded device model (direct) with"
            << blocks_.size() << "basic function blocks";

    emit deviceLoaded(true);
    return true;
}

void HeadlessRuntimeManager::start()
{
    m_cycleTimer->start();
    qInfo() << "HeadlessRuntimeManager: started (event-driven, cycle timer 100ms)";
}

void HeadlessRuntimeManager::stop()
{
    m_cycleTimer->stop();
    qInfo() << "HeadlessRuntimeManager: stopped";
}

int HeadlessRuntimeManager::blockCount() const
{
    return blocks_.size();
}

void HeadlessRuntimeManager::setCycleInterval(int ms)
{
    if (ms > 0) {
        m_cycleTimer->setInterval(ms);
    } else {
        m_cycleTimer->stop();
    }
}

void HeadlessRuntimeManager::sendEventInternal(const QString &blockName,
                                               const QString &eventName)
{
    if (m_currentRoutingDepth > kMaxRoutingDepth) {
        qWarning() << "HeadlessRuntimeManager: max routing depth exceeded at"
                   << blockName << eventName;
        return;
    }

    const QString visitKey = blockName + QStringLiteral(":") + eventName;
    if (m_visitedBlocks.contains(visitKey)) {
        qDebug() << "HeadlessRuntimeManager: cycle detected, skipping" << visitKey;
        return;
    }
    m_visitedBlocks.insert(visitKey);

    auto it = blocks_.constFind(blockName);
    if (it == blocks_.constEnd())
        return;

    m_currentRoutingDepth++;
    BasicFunctionBlock *block = it.value();
    engine_.onEvent(block, eventName);
    emit blockEvent(blockName, eventName);
    m_currentRoutingDepth--;
}

void HeadlessRuntimeManager::routeEventToTargets(const QString &sourceBlock,
                                                  const QString &sourcePort)
{
    if (!deviceModel_)
        return;

    for (Resource *resource : deviceModel_->resources) {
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

void HeadlessRuntimeManager::propagateDataToTargets(const QString &sourceBlock,
                                                     const QString &sourcePort,
                                                     const QVariant &value)
{
    if (!deviceModel_)
        return;

    for (Resource *resource : deviceModel_->resources) {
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

void HeadlessRuntimeManager::setBlockDataInput(const QString &blockName,
                                                const QString &portName,
                                                const QVariant &value)
{
    auto it = blocks_.constFind(blockName);
    if (it == blocks_.constEnd())
        return;

    BasicFunctionBlock *block = it.value();
    block->setDataInput(portName, value);
}

void HeadlessRuntimeManager::connectBlockSignals(BasicFunctionBlock *block)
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

void HeadlessRuntimeManager::disconnectBlockSignals(BasicFunctionBlock *block)
{
    disconnect(block, &BasicFunctionBlock::outputEventTriggered, nullptr, nullptr);
    disconnect(block, &BasicFunctionBlock::dataOutputChanged, nullptr, nullptr);
}

void HeadlessRuntimeManager::onCycleTick()
{
    for (auto it = blocks_.constBegin(); it != blocks_.constEnd(); ++it) {
        sendEventInternal(it.key(), QStringLiteral("TICK"));
    }
}
