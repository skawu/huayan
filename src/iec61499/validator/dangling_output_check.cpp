#include "dangling_output_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

ValidationResult DanglingOutputCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    // 收集所有被连接引用的数据输出端口
    QSet<QString> connectedDataOutputs;
    for (const auto &dc : network.dataConnections) {
        connectedDataOutputs.insert(
            dc.sourceBlock + QStringLiteral("::") + dc.sourcePort);
    }

    // 收集所有被连接引用的事件输出端口
    QSet<QString> connectedEventOutputs;
    for (const auto &ec : network.eventConnections) {
        connectedEventOutputs.insert(
            ec.sourceBlock + QStringLiteral("::") + ec.sourcePort);
    }

    for (const auto *fb : network.functionBlocks) {
        if (!fb) continue;

        // 检查数据输出端口
        for (const auto &port : fb->dataOutputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedDataOutputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("Data output port is not connected (dangling)"),
                    fb->name(),
                    QStringLiteral("Port '%1' on FB '%2' has no outgoing data connection")
                        .arg(port.name, fb->name()));
            }
        }

        // 检查事件输出端口
        for (const auto &port : fb->eventOutputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedEventOutputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("Event output port is not connected (dangling)"),
                    fb->name(),
                    QStringLiteral("Port '%1' on FB '%2' has no outgoing event connection")
                        .arg(port.name, fb->name()));
            }
        }
    }

    return result;
}
