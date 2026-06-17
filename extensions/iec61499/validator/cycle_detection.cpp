#include "cycle_detection.h"

#include "../DeviceModel.h"
#include "../FunctionBlock.h"

#include <QHash>
#include <QSet>
#include <QStringList>

ValidationResult CycleDetection::validate(const FBNetwork &network)
{
    ValidationResult result;

    // 构建有向图: FB 名称 → [目标 FB 名称列表]
    QHash<QString, QStringList> graph;
    QSet<QString> allNodes;

    for (const auto *fb : network.functionBlocks) {
        if (fb) allNodes.insert(fb->name());
    }

    for (const auto &ec : network.eventConnections) {
        if (!ec.sourceBlock.isEmpty() && !ec.targetBlock.isEmpty()) {
            // 只考虑两端都在网络中的连接
            if (allNodes.contains(ec.sourceBlock)
                && allNodes.contains(ec.targetBlock)) {
                graph[ec.sourceBlock].append(ec.targetBlock);
            }
        }
    }

    // DFS 三色标记法: 0=未访问, 1=访问中（灰色）, 2=已完成（黑色）
    QHash<QString, int> color;
    for (const auto &node : allNodes)
        color[node] = 0;

    QStringList cyclePath;
    auto dfs = [&](auto &&self, const QString &node,
                   QHash<QString, QString> &parent) -> bool {
        color[node] = 1; // 灰色 — 访问中

        for (const auto &neighbor : graph.value(node)) {
            if (color.value(neighbor, 0) == 0) {
                parent[neighbor] = node;
                if (self(self, neighbor, parent))
                    return true;
            } else if (color.value(neighbor, 0) == 1) {
                // 找到了回边 — 有环
                cyclePath.clear();
                cyclePath.prepend(neighbor);
                QString cur = node;
                while (cur != neighbor) {
                    cyclePath.prepend(cur);
                    cur = parent.value(cur);
                }
                cyclePath.prepend(neighbor);
                return true;
            }
        }

        color[node] = 2; // 黑色 — 完成
        return false;
    };

    // 对每个未访问节点运行 DFS
    for (const auto &node : allNodes) {
        if (color.value(node, 0) == 0) {
            QHash<QString, QString> parent;
            if (dfs(dfs, node, parent)) {
                result.addWarning(
                    QStringLiteral("Event cycle dependency detected"),
                    {},
                    QStringLiteral("Cycle path: %1")
                        .arg(cyclePath.join(QStringLiteral(" → "))));
                return result; // 找到一个环就停止
            }
        }
    }

    return result;
}
