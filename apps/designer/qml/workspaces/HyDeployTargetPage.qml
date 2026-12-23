pragma ComponentBehavior: Bound

// deployTarget：部署环境未验证，不展示硬编码 ready、依赖锁、版本/通道或泵房发布说明。
// 真实发布仍由 publish 页消费已保存工程的正式发布链，本页只说明边界并给出真实入口。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    property var shellRoot: null

    function realTarget() {
        if (typeof projectDocumentController === "undefined" || !projectDocumentController) return ""
        const doc = projectDocumentController.editingDocument || {}
        const target = ((doc.project || {}).target)
        if (!target) return "工程未配置真实部署目标"
        if (typeof target === "string") return target
        return String(target.id || target.name || target.label || "工程已配置部署目标")
    }

    HyCapabilityUnavailablePage {
        anchors.fill: parent
        shellRoot: root.shellRoot
        title: "部署目标与发布配置"
        reason: "当前未验证任何部署环境，本页不展示硬编码目标就绪状态、依赖锁、版本通道或泵房发布说明。真实发布请在发布页使用已保存工程与受控签名包的正式链路；本页不触发发布、不伪造环境能力。"
        facts: [
            { label: "工程目标", value: root.realTarget() + "（只读投影）" },
            { label: "部署环境", value: "未验证：不展示 ready / 依赖锁 / 版本说明" },
            { label: "真实发布", value: "publish 页：导出 RuntimePackage + 受控签名包发布" }
        ]
        primaryActionText: "前往正式发布"
        primaryActionIntent: "publish"
    }
}
