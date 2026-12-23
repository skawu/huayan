pragma ComponentBehavior: Bound

// historyTrend：历史/趋势当前没有 Designer 权威编辑命令，canonical content.monitoring.trendConfigs
// 仅作为工程事实只读显示。不得绘制 mock 曲线或提供本地策略编辑。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    property bool simulationPreviewEnabled: false
    property var shellRoot: null

    function realTrendCount() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return 0
        const doc = projectDocumentController.editingDocument || {}
        const trends = ((doc.project || {}).trendConfigs) || []
        return trends.length
    }

    HyCapabilityUnavailablePage {
        anchors.fill: parent
        shellRoot: root.shellRoot
        title: "历史策略与趋势"
        reason: "Designer 当前没有历史策略与趋势的权威编辑命令，也没有历史服务/RTDB 读取契约；不会绘制模拟曲线或保存演示策略。工程内已有趋势配置保持只读，避免误改 canonical content.monitoring.trendConfigs。"
        facts: [
            { label: "工程趋势配置", value: root.realTrendCount() + " 条（只读投影）" },
            { label: "编辑能力", value: "不可用：无权威编辑命令" },
            { label: "模拟曲线", value: "已移除，不展示未经证实的历史数据" }
        ]
        primaryActionText: "前往工程校验"
        primaryActionIntent: "validation"
    }
}
