#include "CompositeFBTypeDefinition.h"

bool InternalFBNetwork::isValid() const
{
    // children 列表不能为空（至少需要一个子 FB）
    if (children.isEmpty())
        return false;

    // 构建实例名集合用于验证连接引用
    QSet<QString> childNames;
    for (const auto &child : children)
        childNames.insert(child.instanceName);

    // 验证所有事件连接引用的实例名存在于 children 中
    for (const auto &conn : eventConnections) {
        if (!childNames.contains(conn.sourceBlock))
            return false;
        if (!childNames.contains(conn.targetBlock))
            return false;
    }

    // 验证所有数据连接引用的实例名存在于 children 中
    for (const auto &conn : dataConnections) {
        if (!childNames.contains(conn.sourceBlock))
            return false;
        if (!childNames.contains(conn.targetBlock))
            return false;
    }

    return true;
}

bool InternalFBNetwork::operator==(const InternalFBNetwork &other) const
{
    return children == other.children
        && eventConnections == other.eventConnections
        && dataConnections == other.dataConnections;
}

bool CompositeFBTypeDefinition::isValid() const
{
    // 元信息必须有效
    if (!meta.isValid())
        return false;

    // 类别必须为 "composite"
    if (meta.category != QStringLiteral("composite"))
        return false;

    // 内部网络必须有效
    if (!internalNetwork.isValid())
        return false;

    return true;
}

bool CompositeFBTypeDefinition::operator==(const CompositeFBTypeDefinition &other) const
{
    return meta == other.meta
        && internalNetwork == other.internalNetwork;
}
