pragma ComponentBehavior: Bound

// alarmRules：告警规则当前没有 Designer 权威编辑命令，canonical content.monitoring.alarmRules
// 仅作为工程事实只读显示。不得用本地数组、模拟当前值或伪求值冒充规则编辑器。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    property bool simulationPreviewEnabled: false
    property var shellRoot: null

    function realRuleCount() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return 0
        const doc = projectDocumentController.editingDocument || {}
        const rules = ((doc.project || {}).alarmRules) || []
        return rules.length
    }

    HyCapabilityUnavailablePage {
        anchors.fill: parent
        shellRoot: root.shellRoot
        title: "告警规则"
        reason: "Designer 当前没有告警规则的权威编辑命令与持久化提交路径，不能新增、修改或启用/停用规则；也不会用模拟当前值做伪求值。工程内已有规则保持只读，避免误改 canonical content.monitoring.alarmRules。"
        facts: [
            { label: "工程规则", value: root.realRuleCount() + " 条（只读投影）" },
            { label: "编辑能力", value: "不可用：无权威编辑命令" },
            { label: "模拟求值", value: "已移除，不展示未经证实的状态" }
        ]
        primaryActionText: "前往工程校验"
        primaryActionIntent: "validation"
    }
}
