#include "FunctionBlock.h"
#include "FBTypeRegistry.h"

#include <QDebug>

CompositeFunctionBlock::CompositeFunctionBlock(const CompositeFBTypeDefinition &def, QObject *parent)
    : FunctionBlock(parent)
    , m_definition(def)
{
    m_fbType = FBType::COMPOSITE;

    // Set event input ports from type definition
    for (const auto &p : def.meta.eventInputs) {
        EventPort port;
        port.name   = p.name;
        port.isInput = true;
        eventInputs.append(port);
    }

    // Set event output ports from type definition
    for (const auto &p : def.meta.eventOutputs) {
        EventPort port;
        port.name   = p.name;
        port.isInput = false;
        eventOutputs.append(port);
    }

    // Set data input ports from type definition
    for (const auto &p : def.meta.dataInputs) {
        VariantDataPort port;
        port.name   = p.name;
        port.isInput = true;
        dataInputs.append(port);
    }

    // Set data output ports from type definition
    for (const auto &p : def.meta.dataOutputs) {
        VariantDataPort port;
        port.name   = p.name;
        port.isInput = false;
        dataOutputs.append(port);
    }
}

bool CompositeFunctionBlock::initialize()
{
    // 1. Create child FB instances from type definitions
    for (const auto &child : m_definition.internalNetwork.children) {
        FunctionBlock *fb = FBTypeRegistry::instance().create(child.typeName);
        if (!fb) {
            qWarning() << "CompositeFunctionBlock::initialize: unknown type" << child.typeName;
            return false;
        }
        fb->setObjectName(child.instanceName);
        fb->setParent(this);
        children.append(fb);
    }

    // 2. Wire event connections
    for (const auto &conn : m_definition.internalNetwork.eventConnections) {
        EventConnection ec;
        ec.sourceBlock = conn.sourceBlock;
        ec.sourcePort  = conn.sourcePort;
        ec.targetBlock = conn.targetBlock;
        ec.targetPort  = conn.targetPort;
        eventConnections.append(ec);
    }

    // 3. Wire data connections
    for (const auto &conn : m_definition.internalNetwork.dataConnections) {
        DataConnection dc;
        dc.sourceBlock = conn.sourceBlock;
        dc.sourcePort  = conn.sourcePort;
        dc.targetBlock = conn.targetBlock;
        dc.targetPort  = conn.targetPort;
        dataConnections.append(dc);
    }

    return true;
}
