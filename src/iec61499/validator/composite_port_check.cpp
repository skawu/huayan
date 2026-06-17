#include "composite_port_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

#include <QHash>
#include <QSet>

/// @brief 递归收集 CompositeFB 子节点中的所有内部连接
static void collectInternalConnections(
    const FunctionBlock *fb,
    QSet<QString> &connectedEventInputs,
    QSet<QString> &connectedEventOutputs,
    QSet<QString> &connectedDataInputs,
    QSet<QString> &connectedDataOutputs)
{
    const auto *composite = qobject_cast<const CompositeFunctionBlock *>(fb);
    if (!composite) return;

    // 收集此 CompositeFB 内部的连接
    for (const auto &ec : composite->eventConnections) {
        connectedEventOutputs.insert(
            ec.sourceBlock + QStringLiteral("::") + ec.sourcePort);
        connectedEventInputs.insert(
            ec.targetBlock + QStringLiteral("::") + ec.targetPort);
    }
    for (const auto &dc : composite->dataConnections) {
        connectedDataOutputs.insert(
            dc.sourceBlock + QStringLiteral("::") + dc.sourcePort);
        connectedDataInputs.insert(
            dc.targetBlock + QStringLiteral("::") + dc.targetPort);
    }

    // 递归检查嵌套 CompositeFB
    for (const auto *child : composite->children) {
        if (child && child->fbType() == FBType::COMPOSITE)
            collectInternalConnections(child, connectedEventInputs,
                                       connectedEventOutputs,
                                       connectedDataInputs,
                                       connectedDataOutputs);
    }
}

/// @brief 检查 CompositeFB 中的单个子 FB
static void checkChildFB(const FunctionBlock *fb,
                         const QString &parentName,
                         const QSet<QString> &connectedInputs,
                         const QSet<QString> &connectedOutputs,
                         bool isEvent,
                         ValidationResult &result)
{
    if (isEvent) {
        for (const auto &port : fb->eventInputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedInputs.contains(key)) {
                result.addError(
                    QStringLiteral("CompositeFB child event input not connected"),
                    parentName,
                    QStringLiteral("Child FB '%1' event input '%2' has no connection")
                        .arg(fb->name(), port.name));
            }
        }
        for (const auto &port : fb->eventOutputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedOutputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("CompositeFB child event output not used"),
                    parentName,
                    QStringLiteral("Child FB '%1' event output '%2' is not connected")
                        .arg(fb->name(), port.name));
            }
        }
    } else {
        for (const auto &port : fb->dataInputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedInputs.contains(key)) {
                result.addError(
                    QStringLiteral("CompositeFB child data input not connected"),
                    parentName,
                    QStringLiteral("Child FB '%1' data input '%2' has no connection")
                        .arg(fb->name(), port.name));
            }
        }
        for (const auto &port : fb->dataOutputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedOutputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("CompositeFB child data output not used"),
                    parentName,
                    QStringLiteral("Child FB '%1' data output '%2' is not connected")
                        .arg(fb->name(), port.name));
            }
        }
    }
}

ValidationResult CompositePortCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    for (const auto *fb : network.functionBlocks) {
        if (!fb || fb->fbType() != FBType::COMPOSITE) continue;

        QSet<QString> evInputs, evOutputs, dataInputs, dataOutputs;
        collectInternalConnections(fb, evInputs, evOutputs,
                                   dataInputs, dataOutputs);

        const auto *composite = qobject_cast<const CompositeFunctionBlock *>(fb);
        if (!composite) continue;

        for (const auto *child : composite->children) {
            if (!child) continue;

            checkChildFB(child, fb->name(), evInputs, evOutputs,
                         true, result);
            checkChildFB(child, fb->name(), dataInputs, dataOutputs,
                         false, result);
        }
    }

    return result;
}
