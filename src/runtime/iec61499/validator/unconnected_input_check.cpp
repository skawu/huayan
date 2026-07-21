#include "unconnected_input_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

ValidationResult UnconnectedInputCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    // 收集所有被连接引用的数据输入端口
    // Key: "FBName::PortName"
    QSet<QString> connectedInputs;
    for (const auto &dc : network.dataConnections) {
        connectedInputs.insert(
            dc.targetBlock + QStringLiteral("::") + dc.targetPort);
    }

    // 收集所有被连接引用的事件输入端口
    QSet<QString> connectedEventInputs;
    for (const auto &ec : network.eventConnections) {
        connectedEventInputs.insert(
            ec.targetBlock + QStringLiteral("::") + ec.targetPort);
    }

    for (const auto *fb : network.functionBlocks) {
        if (!fb) continue;

        // 检查数据输入端口
        for (const auto &port : fb->dataInputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedInputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("Data input port is not connected"),
                    fb->name(),
                    QStringLiteral("Port '%1' on FB '%2' has no incoming data connection")
                        .arg(port.name, fb->name()));
            }
        }

        // 检查事件输入端口
        for (const auto &port : fb->eventInputs) {
            const QString key = fb->name() + QStringLiteral("::") + port.name;
            if (!connectedEventInputs.contains(key)) {
                result.addWarning(
                    QStringLiteral("Event input port is not connected"),
                    fb->name(),
                    QStringLiteral("Port '%1' on FB '%2' has no incoming event connection")
                        .arg(port.name, fb->name()));
            }
        }
    }

    return result;
}
