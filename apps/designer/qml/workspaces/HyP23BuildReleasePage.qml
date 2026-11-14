pragma ComponentBehavior: Bound

// P23 构建、发布与证据。
// #1177：本页原为 452 行界面演示（Timer 假三阶段进度、首次必失败、占位 SHA-256、
// 三个并不存在的运行包制品）。按 HY-UX-DES-002「未实现页面使用明确占位状态，
// 不伪造业务数据或已交付能力」重写：另提供「工程文档副本导出」（真实文件、
// 真实大小、真实 SHA-256）。
// PR #3097 B3：正式目录包发布已接入真实 verify-only 正向链路——用户提供由
// 受控签名器（--sign-release）产出的已签名 release bundle，Designer 只用公钥
// 验签并交给 FormalRuntimePackageProducer + 原生 admit 独立接纳；Designer 全程
// 不加载任何签名私钥，手工操作者标签不能作为授权。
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
    property var publishSignedHandler: null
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
        // 真实正向链路：必须提供由受控签名器产出的已签名 release bundle。
        const b = String(bundleField.text || "").trim()
        if (b.length === 0) {
            root.exportResult = ({ ok: false, error: "请先选择受控签名器产出的已签名 bundle（*.json）" })
            return
        }
        const handler = root.publishSignedHandler || root.publishFormalHandler
        if (!handler) {
            root.exportResult = ({ ok: false, error: "正式发布命令未接线" })
            return
        }
        root.exporting = true
        try {
            root.exportResult = handler(t, b) || ({ ok: false, error: "正式发布未返回结果" })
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

    // 受控签名器（--sign-release）产出的已签名 release bundle。Designer 只验签，
    // 不接触任何签名私钥；没有 bundle 时正式发布必须保持拒绝。
    FileDialog {
        id: bundleFileDialog
        title: "选择已签名 release bundle（*.json）"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Signed release bundle (*.json)", "所有文件 (*)"]
        onAccepted: {
            const raw = bundleFileDialog.selectedFile.toString()
            const local = (typeof projectDocumentController !== "undefined"
                           && projectDocumentController
                           && typeof projectDocumentController.urlToLocalFile === "function")
                ? projectDocumentController.urlToLocalFile(raw) : raw
            bundleField.text = local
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

        // 边界说明：目录包生成不等于现场激活；正式发布必须携带受控签名器产出的
        // 已签名 bundle，Designer 只做公钥验签与独立接纳。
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
                text: "「兼容 JSON 导出」是旧版归档出口；「正式发布（目录包）」使用独立 Runtime 接纳的 #2966 目录格式。"
                      + "\n正式发布必须选择由受控签名器（--sign-release）产出的已签名 bundle；Designer 只用公钥验签，"
                      + "不持有签名私钥，手工操作者名称不能作为发布授权。"
                      + "\n目录包生成不等于现场激活；未完成的批准、环境绑定和运行验收仍保持未确认状态。"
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
                        Accessible.name: "运行包输出路径"
                        Accessible.description: "填写正式目录包的输出位置；发布操作会追加 -formal"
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
                        text: root.exporting ? "处理中…" : "正式发布（验签目录包）"
                        Accessible.name: "正式发布运行包"
                        Accessible.description: "验签并发布当前工程；要求先指定已签名发布 bundle"
                        enabled: !root.exporting && root.projectFilePath.length > 0
                        onClicked: root.runPublishFormal(targetField.text + "-formal")
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: bundleField
                        Layout.fillWidth: true
                        Accessible.name: "已签名发布凭证文件"
                        Accessible.description: "选择由受控签名器产出并绑定当前工程修订的 JSON bundle"
                        placeholderText: "受控签名器产出的已签名 release bundle（必填，*.json）"
                        font.pixelSize: 12
                    }
                    Button {
                        text: "选择 bundle…"
                        Accessible.name: "选择已签名发布凭证"
                        onClicked: bundleFileDialog.open()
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
                                if (!r.ok && !r.error) return "尚未生成产物。请先保存合法工程、选择输出路径；正式发布还需选择已签名 bundle。"
                                if (!r.ok) return "失败" + (r.errorCode ? "（" + r.errorCode + "）" : "") + "：" + (r.error || "未知错误")
                                if (r.packageDir) return "已验签正式目录包已生成并经独立 Runtime 接纳；尚未取得现场激活授权。"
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
