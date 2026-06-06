#include "FBNetworkOps.h"

#include <algorithm>

// ── 功能块管理 ────────────────────────────────────────────────

bool FBNetworkOps::addFunctionBlock(FunctionBlock *fb)
{
    if (!fb || !network_)
        return false;

    // 名称唯一性校验
    const QString name = fb->name();
    if (findFunctionBlock(name))
        return false;

    network_->addFunctionBlock(fb);
    return true;
}

bool FBNetworkOps::removeFunctionBlock(const QString &name)
{
    if (!network_)
        return false;

    FunctionBlock *fb = findFunctionBlock(name);
    if (!fb)
        return false;

    // 清理引用该 FB 的所有连接
    auto removeFromEvent = [&](const QString &blockName) {
        network_->eventConnections.erase(
            std::remove_if(network_->eventConnections.begin(),
                           network_->eventConnections.end(),
                           [&](const EventConnection &c) {
                               return c.sourceBlock == blockName
                                      || c.targetBlock == blockName;
                           }),
            network_->eventConnections.end());
    };

    auto removeFromData = [&](const QString &blockName) {
        network_->dataConnections.erase(
            std::remove_if(network_->dataConnections.begin(),
                           network_->dataConnections.end(),
                           [&](const DataConnection &c) {
                               return c.sourceBlock == blockName
                                      || c.targetBlock == blockName;
                           }),
            network_->dataConnections.end());
    };

    removeFromEvent(name);
    removeFromData(name);

    // 移除 FB 并删除
    network_->functionBlocks.removeOne(fb);
    delete fb;
    return true;
}

FunctionBlock *FBNetworkOps::findFunctionBlock(const QString &name) const
{
    if (!network_)
        return nullptr;

    for (auto *fb : network_->functionBlocks) {
        if (fb && fb->name() == name)
            return fb;
    }
    return nullptr;
}

// ── 连接管理 ──────────────────────────────────────────────────

bool FBNetworkOps::addEventConnection(const QString &sourceBlock,
                                      const QString &sourcePort,
                                      const QString &targetBlock,
                                      const QString &targetPort)
{
    if (!network_)
        return false;

    FunctionBlock *srcFb = findFunctionBlock(sourceBlock);
    FunctionBlock *tgtFb = findFunctionBlock(targetBlock);
    if (!srcFb || !tgtFb)
        return false;

    // 校验端口类型：事件端口必须有 EventPort
    if (!hasEventPort(srcFb, sourcePort) || !hasEventPort(tgtFb, targetPort))
        return false;

    EventConnection conn;
    conn.sourceBlock = sourceBlock;
    conn.sourcePort  = sourcePort;
    conn.targetBlock = targetBlock;
    conn.targetPort  = targetPort;
    network_->eventConnections.append(conn);
    return true;
}

bool FBNetworkOps::addDataConnection(const QString &sourceBlock,
                                     const QString &sourcePort,
                                     const QString &targetBlock,
                                     const QString &targetPort)
{
    if (!network_)
        return false;

    FunctionBlock *srcFb = findFunctionBlock(sourceBlock);
    FunctionBlock *tgtFb = findFunctionBlock(targetBlock);
    if (!srcFb || !tgtFb)
        return false;

    // 校验端口类型：数据端口必须有 DataPort
    if (!hasDataPort(srcFb, sourcePort) || !hasDataPort(tgtFb, targetPort))
        return false;

    DataConnection conn;
    conn.sourceBlock = sourceBlock;
    conn.sourcePort  = sourcePort;
    conn.targetBlock = targetBlock;
    conn.targetPort  = targetPort;
    network_->dataConnections.append(conn);
    return true;
}

bool FBNetworkOps::removeConnection(const QString &sourceBlock,
                                    const QString &sourcePort,
                                    bool isEvent)
{
    if (!network_)
        return false;

    if (isEvent) {
        const auto it = std::remove_if(
            network_->eventConnections.begin(),
            network_->eventConnections.end(),
            [&](const EventConnection &c) {
                return c.sourceBlock == sourceBlock
                       && c.sourcePort == sourcePort;
            });
        if (it == network_->eventConnections.end())
            return false;
        network_->eventConnections.erase(it, network_->eventConnections.end());
    } else {
        const auto it = std::remove_if(
            network_->dataConnections.begin(),
            network_->dataConnections.end(),
            [&](const DataConnection &c) {
                return c.sourceBlock == sourceBlock
                       && c.sourcePort == sourcePort;
            });
        if (it == network_->dataConnections.end())
            return false;
        network_->dataConnections.erase(it, network_->dataConnections.end());
    }
    return true;
}

QList<ConnectionInfo> FBNetworkOps::getAllConnections() const
{
    QList<ConnectionInfo> result;
    if (!network_)
        return result;

    for (const auto &c : network_->eventConnections)
        result.append({c.sourceBlock, c.sourcePort,
                       c.targetBlock, c.targetPort, true});

    for (const auto &c : network_->dataConnections)
        result.append({c.sourceBlock, c.sourcePort,
                       c.targetBlock, c.targetPort, false});

    return result;
}

// ── 私有辅助 ──────────────────────────────────────────────────

bool FBNetworkOps::hasEventPort(const FunctionBlock *fb,
                                const QString &portName)
{
    if (!fb)
        return false;
    for (const auto &p : fb->eventInputs)
        if (p.name == portName) return true;
    for (const auto &p : fb->eventOutputs)
        if (p.name == portName) return true;
    return false;
}

bool FBNetworkOps::hasDataPort(const FunctionBlock *fb,
                               const QString &portName)
{
    if (!fb)
        return false;
    for (const auto &p : fb->dataInputs)
        if (p.name == portName) return true;
    for (const auto &p : fb->dataOutputs)
        if (p.name == portName) return true;
    return false;
}
