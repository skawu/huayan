#include "connection_type_check.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

ValidationResult ConnectionTypeCheck::validate(const FBNetwork &network)
{
    ValidationResult result;

    // 构建 FB 名称到指针的快速查找表
    QHash<QString, const FunctionBlock *> fbMap;
    for (const auto *fb : network.functionBlocks) {
        if (fb)
            fbMap.insert(fb->name(), fb);
    }

    // 辅助: 检查端口是否在事件端口列表中
    auto isEventPort = [](const QList<EventPort> &ports,
                          const QString &portName) -> bool {
        for (const auto &p : ports) {
            if (p.name == portName) return true;
        }
        return false;
    };

    // 辅助: 在数据端口列表中查找端口
    auto findDataPort = [](const QList<VariantDataPort> &ports,
                           const QString &portName) -> const VariantDataPort * {
        for (const auto &p : ports) {
            if (p.name == portName) return &p;
        }
        return nullptr;
    };

    // ── 检查事件连接 ──────────────────────────────────────
    for (const auto &ec : network.eventConnections) {
        const auto *srcFb = fbMap.value(ec.sourceBlock, nullptr);
        const auto *tgtFb = fbMap.value(ec.targetBlock, nullptr);

        if (!srcFb || !tgtFb) {
            // 引用不存在的 FB — 这是另一个问题，但记录为 ERROR
            if (!srcFb) {
                result.addError(
                    QStringLiteral("EventConnection references unknown source FB"),
                    ec.sourceBlock,
                    QStringLiteral("sourceBlock '%1' not found in network")
                        .arg(ec.sourceBlock));
            }
            if (!tgtFb) {
                result.addError(
                    QStringLiteral("EventConnection references unknown target FB"),
                    ec.targetBlock,
                    QStringLiteral("targetBlock '%1' not found in network")
                        .arg(ec.targetBlock));
            }
            continue;
        }

        // 源端口必须是事件输出端口
        if (!isEventPort(srcFb->eventOutputs, ec.sourcePort)) {
            result.addError(
                QStringLiteral("EventConnection source port is not an event output"),
                ec.sourceBlock,
                QStringLiteral("Port '%1' on FB '%2' is not an event output")
                    .arg(ec.sourcePort, ec.sourceBlock));
        }

        // 目标端口必须是事件输入端口
        if (!isEventPort(tgtFb->eventInputs, ec.targetPort)) {
            result.addError(
                QStringLiteral("EventConnection target port is not an event input"),
                ec.targetBlock,
                QStringLiteral("Port '%1' on FB '%2' is not an event input")
                    .arg(ec.targetPort, ec.targetBlock));
        }
    }

    // ── 检查数据连接 ──────────────────────────────────────
    for (const auto &dc : network.dataConnections) {
        const auto *srcFb = fbMap.value(dc.sourceBlock, nullptr);
        const auto *tgtFb = fbMap.value(dc.targetBlock, nullptr);

        if (!srcFb || !tgtFb) {
            if (!srcFb) {
                result.addError(
                    QStringLiteral("DataConnection references unknown source FB"),
                    dc.sourceBlock,
                    QStringLiteral("sourceBlock '%1' not found in network")
                        .arg(dc.sourceBlock));
            }
            if (!tgtFb) {
                result.addError(
                    QStringLiteral("DataConnection references unknown target FB"),
                    dc.targetBlock,
                    QStringLiteral("targetBlock '%1' not found in network")
                        .arg(dc.targetBlock));
            }
            continue;
        }

        // 源端口必须是数据输出端口
        const auto *srcPort = findDataPort(srcFb->dataOutputs, dc.sourcePort);
        if (!srcPort) {
            result.addError(
                QStringLiteral("DataConnection source port is not a data output"),
                dc.sourceBlock,
                QStringLiteral("Port '%1' on FB '%2' is not a data output")
                    .arg(dc.sourcePort, dc.sourceBlock));
            continue;
        }

        // 目标端口必须是数据输入端口
        const auto *tgtPort = findDataPort(tgtFb->dataInputs, dc.targetPort);
        if (!tgtPort) {
            result.addError(
                QStringLiteral("DataConnection target port is not a data input"),
                dc.targetBlock,
                QStringLiteral("Port '%1' on FB '%2' is not a data input")
                    .arg(dc.targetPort, dc.targetBlock));
            continue;
        }

        // 类型一致性检查
        const int srcType = srcPort->value.typeId();
        const int tgtType = tgtPort->value.typeId();

        // QMetaType::UnknownType (0) 表示未初始化，跳过类型检查
        if (srcType != QMetaType::UnknownType
            && tgtType != QMetaType::UnknownType
            && srcType != tgtType) {
            result.addError(
                QStringLiteral("DataConnection type mismatch"),
                dc.sourceBlock,
                QStringLiteral("Source port '%1' type %2 ≠ target port '%3' type %4")
                    .arg(dc.sourcePort)
                    .arg(QString::fromLatin1(QMetaType(srcType).name()))
                    .arg(dc.targetPort)
                    .arg(QString::fromLatin1(QMetaType(tgtType).name())));
        }
    }

    return result;
}
