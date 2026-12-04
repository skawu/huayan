pragma ComponentBehavior: Bound

// P23 构建、发布与证据。
// #1177：本页原为 452 行界面演示（Timer 假三阶段进度、首次必失败、占位 SHA-256、
// 三个并不存在的运行包制品）。按 HY-UX-DES-002「未实现页面使用明确占位状态，
// 不伪造业务数据或已交付能力」重写：正式发布链明确标注未接线，另提供
// 试验性 JSON 运行包导出；该路径不等同正式 RuntimePackage 制品接纳/激活。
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
    property var exportResult: ({})
    property bool exporting: false

    function defaultTarget() {
        const src = root.projectFilePath
        if (!src || src.length === 0) return ""
        const s = String(src)
        const dot = s.lastIndexOf(".")
        return (dot > 0 ? s.substring(0, dot) : s) + "-trial-runtime-package.json"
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

    FileDialog {
        id: exportFileDialog
        title: "导出试验性运行包（非正式发布）"
        fileMode: FileDialog.SaveFile
        nameFilters: ["试验运行包 JSON (*.json)", "所有文件 (*)"]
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
        // 按既有合同未在本动作内接线；下方仅导出供简化 Runtime --package 测试使用的 JSON 文件。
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
                text: "当前可用：导出供简化 Runtime --package 入口测试的 huayan-runtime-package/1.0 JSON 文件（含 contentHash），"
                      + "与 CLI --export-runtime-package 导出使用相同转换路径。"
                      + "\n正式发布尚未完成：本页未实现 Release Baseline、RuntimeSnapshot、正式 RuntimePackage 依赖闭包、"
                      + "受控接纳/激活或签名链路。此文件不得作为正式生产运行包或现场发布验收通过的证据。"
                color: HyPrototypeTheme.textPrimary
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        // ── 已实现能力：试验性 JSON 导出；不是正式 RuntimePackage 发布 ──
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
                    text: "试验性运行包导出（非正式发布）"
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
                        placeholderText: "目标 .json 路径"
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
                        text: root.exporting ? "导出中…" : "导出试验包"
                        enabled: !root.exporting && root.projectFilePath.length > 0
                        onClicked: root.runExport(targetField.text)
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
                                if (!r.ok && !r.error) return "尚未导出。保存工程后填写 JSON 目标路径，点击「导出试验包」。"
                                if (!r.ok) return "失败：" + (r.error || "未知错误")
                                return "导出成功：已生成试验性 JSON 文件（含 contentHash）。这不代表正式 RuntimePackage 接纳、激活或工业应用运行验收通过。"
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
                            Text { Layout.fillWidth: true; wrapMode: Text.Wrap; text: root.exportResult.path || ""; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                            Label { text: "大小"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text { text: (root.exportResult.size || 0) + " bytes"; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                            Label { text: "contentHash"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WrapAnywhere
                                text: root.exportResult.contentHash || ""
                                font.pixelSize: 11
                                font.family: "Consolas"
                                color: HyPrototypeTheme.textPrimary
                            }
                            Label { text: "类型"; color: HyPrototypeTheme.textSecondary; font.pixelSize: 11 }
                            Text { text: root.exportResult.documentType || ""; font.pixelSize: 11; font.family: HyPrototypeTheme.bodyFont }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Component.onCompleted: targetField.text = root.defaultTarget()
}
