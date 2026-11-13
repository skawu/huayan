pragma ComponentBehavior: Bound

// P23 构建、发布与证据。
// #1177：本页原为 452 行界面演示（Timer 假三阶段进度、首次必失败、占位 SHA-256、
// 三个并不存在的运行包制品）。按 HY-UX-DES-002「未实现页面使用明确占位状态，
// 不伪造业务数据或已交付能力」重写：正式发布链明确标注未接线，另提供一项
// 真实可用的「工程文档副本导出」（真实文件、真实大小、真实 SHA-256）。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // 由壳注入：工程信息与真实导出命令（页面只发意图，落盘由 C++ 权威完成）。
    property string projectFilePath: ""
    property string projectName: ""
    property var exportHandler: null
    property var publishFormalHandler: null
    property var exportResult: ({})
    property bool exporting: false

    function defaultTarget() {
        const src = root.projectFilePath
        if (!src || src.length === 0) return ""
        const s = String(src)
        const dot = s.lastIndexOf(".")
        return (dot > 0 ? s.substring(0, dot) : s) + "-runtime-package.json"
    }

    function runExport(target) {
        const t = String(target || "").trim()
        if (t.length === 0) {
            root.exportResult = ({ ok: false, error: "请先填写目标路径" })
            return
        }
        if (!root.exportHandler) {
            root.exportResult = ({ ok: false, error: "导出命令未接线" })
            return
        }
        root.exporting = true
        try {
            root.exportResult = root.exportHandler(t) || ({ ok: false, error: "导出未返回结果" })
        } catch (e) {
            root.exportResult = ({ ok: false, error: "导出异常：" + e })
        } finally {
            root.exporting = false
        }
    }

    function runPublishFormal(targetDir) {
        const t = String(targetDir || "").trim()
        if (t.length === 0) {
            root.exportResult = ({ ok: false, error: "请先填写正式发布目录" })
            return
        }
        if (!root.publishFormalHandler) {
            root.exportResult = ({ ok: false, error: "正式发布命令未接线" })
            return
        }
        root.exporting = true
        try {
            root.exportResult = root.publishFormalHandler(t) || ({ ok: false, error: "正式发布未返回结果" })
        } catch (e) {
            root.exportResult = ({ ok: false, error: "正式发布异常：" + e })
        } finally {
            root.exporting = false
        }
    }

    FileDialog {
        id: exportFileDialog
        title: "选择兼容 JSON 导出文件路径"
        fileMode: FileDialog.SaveFile
        nameFilters: ["RuntimePackage (*.json)", "所有文件 (*)"]
        onAccepted: {
            const raw = exportFileDialog.selectedFile.toString()
            const local = (typeof projectDocumentController !== "undefined"
                           && projectDocumentController
                           && typeof projectDocumentController.urlToLocalFile === "function")
                ? projectDocumentController.urlToLocalFile(raw) : raw
            targetField.text = local
            root.exportResult = ({})
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        Label {
            text: "构建、发布与证据"
            color: HyPrototypeTheme.textPrimary
            font.pixelSize: 20
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        // 明确占位：签名 / 部署（Release Baseline → Snapshot → 接纳 / 激活）属生产写入，
        // 按既有合同未在本动作内接线；下方「发布运行包」已真实生成 RuntimePackage（含 contentHash）。
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: boundaryText.implicitHeight + 24
            radius: 8
            color: "#FFF7E6"
            border.width: 1
            border.color: "#E8C67A"
            Text {
                id: boundaryText
                anchors.fill: parent
                anchors.margins: 12
                wrapMode: Text.WordWrap
                text: "「发布运行包」保留旧版 JSON 兼容出口；「正式发布（目录包）」使用独立 Runtime 接纳的目录格式。"
                      + "\n目录包生成不等于已获授权的 Release Baseline、环境激活或现场发布；"
                      + "未完成的批准、环境绑定和运行验收必须保持未确认状态。"
                color: HyPrototypeTheme.textPrimary
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        // ── 真实能力：发布运行包（RuntimePackage） ──
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: HyPrototypeTheme.bgLight
            border.width: 1
            border.color: HyPrototypeTheme.borderLight

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                Label {
                    text: "发布运行包 RuntimePackage（真实产物）"
                    color: HyPrototypeTheme.textPrimary
                    font.pixelSize: 16
                    font.bold: true
                    font.family: HyPrototypeTheme.headingFont
                }
                Label {
                    Layout.fillWidth: true
                    text: "源工程：" + (root.projectFilePath.length > 0 ? root.projectFilePath : "（尚未打开工程）")
                    color: HyPrototypeTheme.textSecondary
                    font.pixelSize: 11
                    font.family: HyPrototypeTheme.bodyFont
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: targetField
                        Layout.fillWidth: true
                        placeholderText: "输出 JSON 文件路径（正式目录将追加 -formal）"
                        font.pixelSize: 12
                    }
                    Button {
                        text: "默认路径"
                        onClicked: { targetField.text = root.defaultTarget(); root.exportResult = ({}) }
                    }
                    Button {
                        text: "选择…"
                        onClicked: exportFileDialog.open()
                    }
                    Button {
                        text: root.exporting ? "处理中…" : "兼容 JSON 导出"
                        enabled: !root.exporting && root.projectFilePath.length > 0
                        onClicked: root.runExport(targetField.text)
                    }
                    Button {
                        text: root.exporting ? "处理中…" : "生成正式目录包（待激活）"
                        enabled: !root.exporting && root.projectFilePath.length > 0
                        onClicked: root.runPublishFormal(targetField.text + "-formal")
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: "#FAFBFC"
                    border.width: 1
                    border.color: HyPrototypeTheme.borderLight

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 6

                        Label {
                            text: "导出结果"
                            font.pixelSize: 14
                            font.bold: true
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.headingFont
                        }
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: {
                                const r = root.exportResult || {}
                                if (!r.ok && !r.error) return "尚未生成产物。请先保存合法工程并选择输出路径。"
                                if (!r.ok) return "失败：" + (r.error || "未知错误")
                                if (r.packageDir) return "正式目录包已生成；尚未取得现场激活授权。"
                                return "兼容 JSON 文件已导出；它不能替代正式目录包接纳与激活。"
                            }
                            color: (function () {
                                const r = root.exportResult || {}
                                if (r.ok) return HyPrototypeTheme.success
                                if (!r.error) return HyPrototypeTheme.textSecondary
                                return HyPrototypeTheme.dangerRed
                            })()
                            font.pixelSize: 12
                            font.family: HyPrototypeTheme.bodyFont
                        }
                        GridLayout {
                            columns: 2
                            columnSpacing: 12
                            rowSpacing: 4
                            visible: !!(root.exportResult && root.exportResult.ok)
                            Layout.fillWidth: true

                            Label { text: "路径"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text { Layout.fillWidth: true; wrapMode: Text.Wrap; text: root.exportResult.packageDir || root.exportResult.path || ""; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                            Label { text: root.exportResult.packageDir ? "Package ID" : "大小"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text { text: root.exportResult.packageDir ? (root.exportResult.packageId || "") : ((root.exportResult.size || 0) + " bytes"); font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                            Label { text: root.exportResult.packageDir ? "Package Digest" : "contentHash"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WrapAnywhere
                                text: root.exportResult.packageDigest || root.exportResult.contentHash || ""
                                font.pixelSize: 11
                                font.family: "Consolas"
                                color: HyPrototypeTheme.textPrimary
                            }
                            Label { text: "类型"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text { text: root.exportResult.packageDir ? "正式目录包（未激活）" : (root.exportResult.documentType || ""); font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Component.onCompleted: targetField.text = root.defaultTarget()
}
