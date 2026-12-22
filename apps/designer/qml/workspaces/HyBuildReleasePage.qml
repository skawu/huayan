pragma ComponentBehavior: Bound

// publish 构建、发布与证据。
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
import Huayan.DesignSystem 1.0
import QtQuick.Dialogs
import "../components"

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // 由壳注入：工程信息与真实导出命令（页面只发意图，落盘由 C++ 权威完成）。
    property string projectFilePath: ""
    property string projectName: ""
    property bool projectDirty: false
    property var saveHandler: null
    property var exportHandler: null
    property var publishFormalHandler: null
    property var publishSignedHandler: null
    property var compatibilityResult: ({})
    property var formalResult: ({})
    property string resultMode: "formal"
    readonly property var exportResult: resultMode === "formal" ? formalResult : compatibilityResult
    property var projectionCheck: ({})
    property bool exporting: false
    property string boundProjectPath: ""
    property int projectEpoch: 0
    readonly property bool projectReady: boundProjectPath === projectFilePath && projectFilePath.length > 0

    function defaultTarget() {
        const src = root.projectFilePath
        if (!src || src.length === 0) return ""
        const s = String(src)
        const separator = Math.max(s.lastIndexOf("/"), s.lastIndexOf("\\"))
        const dot = s.lastIndexOf(".")
        return (dot > separator ? s.substring(0, dot) : s) + "-runtime-package.json"
    }

    // The compatibility JSON output is a FILE, while formal publication writes
    // a signed, admitted DIRECTORY package. Never append a directory suffix to
    // a .json filename: those are distinct outputs for distinct user intents.
    function defaultFormalDir() {
        const src = String(root.projectFilePath || "")
        if (src.length === 0) return ""
        const leafSeparator = Math.max(src.lastIndexOf("/"), src.lastIndexOf("\\"))
        const dot = src.lastIndexOf(".")
        const stem = dot > leafSeparator ? src.substring(0, dot) : src
        return stem + "-runtime-package"
    }

    function resetTargetsForProject() {
        // The two output destinations and release credential belong to the
        // currently opened project. A project switch must never silently
        // retain the previous project's signed bundle or output paths.
        root.boundProjectPath = root.projectFilePath
        targetField.text = root.defaultTarget()
        formalDirField.text = root.defaultFormalDir()
        bundleField.text = ""
        root.compatibilityResult = ({})
        root.formalResult = ({})
        root.projectionCheck = ({})
    }

    onProjectFilePathChanged: {
        root.projectEpoch += 1
        root.boundProjectPath = ""
        root.compatibilityResult = ({})
        root.formalResult = ({})
        root.projectionCheck = ({})
        root.resultMode = "formal"
        Qt.callLater(root.resetTargetsForProject)
    }
    onProjectDirtyChanged: {
        if (root.projectDirty) {
            root.projectEpoch += 1
            // A signed release bundle is tied to saved project facts/revision.
            // Re-select a valid bundle once the modified project is saved.
            bundleField.text = ""
            root.compatibilityResult = ({})
            root.formalResult = ({})
            root.projectionCheck = ({})
        }
    }

    function projectionFailureMessage(result) {
        const r = result || {}
        switch (r.errorCode || "") {
        case "PACKAGE_CANDIDATE_NOT_RELEASED":
            return "当前工程尚无可发布的保存修订。请保存工程后重新检查。"
        case "PACKAGE_PROJECTION_UNSUPPORTED_CONTENT":
        case "PACKAGE_PROJECTION_UNSUPPORTED_BINDING":
        case "PACKAGE_BINDING_OPTIONS_UNSUPPORTED":
        case "PACKAGE_BINDING_EXPRESSION_UNSUPPORTED":
        case "PACKAGE_BINDING_SOURCE_UNSUPPORTED":
            return "当前工程包含本版本尚不支持正式发布的配置。请保留工程内容。"
        case "PACKAGE_BINDING_TAG_UNRESOLVED":
        case "PACKAGE_BINDING_TARGET_DUPLICATE":
            return "工程存在未解析或冲突的数据绑定。请修正绑定后保存。"
        case "PACKAGE_PARAM_ERROR":
            return "无法读取已保存的工程。请确认文件仍然存在并可访问。"
        default:
            return "暂不能发布当前工程。请查看检查详情并核对工程状态。"
        }
    }

    function runProjectionCheck() {
        root.projectionCheck = ({})
        if (root.projectDirty || !root.projectReady) {
            root.projectionCheck = ({ ok: false, error: "请先保存当前工程" })
            return false
        }
        if (typeof projectDocumentController === "undefined" || !projectDocumentController
                || typeof projectDocumentController.checkReleaseProjection !== "function") {
            root.projectionCheck = ({ ok: false, error: "正式投影检查不可用" })
            return false
        }
        try {
            root.projectionCheck = projectDocumentController.checkReleaseProjection(root.projectFilePath)
                || ({ ok: false, error: "正式投影检查未返回结果" })
        } catch (e) {
            root.projectionCheck = ({ ok: false, error: "正式投影检查异常：" + e })
        }
        return root.projectionCheck.ok === true
    }

    function runExport(target) {
        root.resultMode = "compatibility"
        if (root.projectDirty || !root.projectReady) {
            root.compatibilityResult = ({ ok:false, error:"请先保存工程，再导出运行包" })
            return
        }
        const t = String(target || "").trim()
        if (t.length === 0) {
            root.compatibilityResult = ({ ok: false, error: "请先填写目标路径" })
            return
        }
        if (!root.exportHandler) {
            root.compatibilityResult = ({ ok: false, error: "导出命令未接线" })
            return
        }
        root.exporting = true
        try {
            root.compatibilityResult = root.exportHandler(t) || ({ ok: false, error: "导出未返回结果" })
        } catch (e) {
            root.compatibilityResult = ({ ok: false, error: "导出异常：" + e })
        } finally {
            root.exporting = false
        }
    }

    function runPublishFormal(targetDir) {
        root.resultMode = "formal"
        if (root.projectDirty || !root.projectFilePath) {
            root.formalResult = ({ ok:false, error:"请先保存工程，再选择与当前修订对应的发布凭证" })
            return
        }
        const t = String(targetDir || "").trim()
        if (t.length === 0) {
            root.formalResult = ({ ok: false, error: "请先填写正式发布目录" })
            return
        }
        // Recheck the saved source on every attempt; this is not signature/admission.
        if (!root.runProjectionCheck()) {
            root.formalResult = ({
                ok: false,
                errorCode: root.projectionCheck.errorCode || "",
                error: root.projectionFailureMessage(root.projectionCheck)
            })
            return
        }
        // 真实正向链路：必须提供由受控签名器产出的已签名 release bundle。
        const b = String(bundleField.text || "").trim()
        if (b.length === 0) {
            root.formalResult = ({ ok: false, error: "请先选择由发布管理员签发、与当前工程对应的发布凭证（*.json）" })
            return
        }
        const handler = root.publishSignedHandler
        if (!handler) {
            root.formalResult = ({ ok: false, error: "正式发布命令未接线" })
            return
        }
        root.exporting = true
        try {
            root.formalResult = handler(t, b) || ({ ok: false, error: "正式发布未返回结果" })
        } catch (e) {
            root.formalResult = ({ ok: false, error: "正式发布异常：" + e })
        } finally {
            root.exporting = false
        }
    }

    FileDialog {
        id: exportFileDialog
        property int openedEpoch: -1
        title: "选择兼容 JSON 导出文件路径"
        fileMode: FileDialog.SaveFile
        nameFilters: ["RuntimePackage (*.json)", "所有文件 (*)"]
        onAccepted: {
            if (openedEpoch !== root.projectEpoch || !root.projectReady || root.projectDirty) return
            const raw = exportFileDialog.selectedFile.toString()
            const local = (typeof projectDocumentController !== "undefined"
                           && projectDocumentController
                           && typeof projectDocumentController.urlToLocalFile === "function")
                ? projectDocumentController.urlToLocalFile(raw) : raw
            targetField.text = local
            root.compatibilityResult = ({})
        }
    }

    // 受控签名器（--sign-release）产出的已签名 release bundle。Designer 只验签，
    // 不接触任何签名私钥；没有 bundle 时正式发布必须保持拒绝。
    FolderDialog {
        id: formalOutputDirDialog
        property int openedEpoch: -1
        title: "选择正式运行包的父目录"
        onAccepted: {
            if (openedEpoch !== root.projectEpoch || !root.projectReady || root.projectDirty) return
            const raw = formalOutputDirDialog.selectedFolder.toString()
            const local = (typeof projectDocumentController !== "undefined"
                           && projectDocumentController
                           && typeof projectDocumentController.urlToLocalFile === "function")
                ? projectDocumentController.urlToLocalFile(raw) : raw
            const stem = root.defaultFormalDir()
            const leaf = stem.substring(Math.max(stem.lastIndexOf("/"), stem.lastIndexOf("\\")) + 1)
            if (local.length > 0 && leaf.length > 0) {
                const separator = local.endsWith("/") || local.endsWith("\\") ? "" : "/"
                formalDirField.text = local + separator + leaf
                root.formalResult = ({})
            }
            root.formalResult = ({})
        }
    }

    FileDialog {
        id: bundleFileDialog
        property int openedEpoch: -1
        title: "选择由发布管理员签发的发布凭证（*.json）"
        fileMode: FileDialog.OpenFile
        nameFilters: ["已签名发布凭证 (*.json)", "所有文件 (*)"]
        onAccepted: {
            if (openedEpoch !== root.projectEpoch || !root.projectReady || root.projectDirty) return
            const raw = bundleFileDialog.selectedFile.toString()
            const local = (typeof projectDocumentController !== "undefined"
                           && projectDocumentController
                           && typeof projectDocumentController.urlToLocalFile === "function")
                ? projectDocumentController.urlToLocalFile(raw) : raw
            bundleField.text = local
            root.formalResult = ({})
        }
    }

    ScrollView {
        id: releaseScroll
        anchors.fill: parent
        anchors.margins: 16
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
        width: releaseScroll.availableWidth
        spacing: 12

        Label {
            text: "运行包导出与发布"
            color: HyTokens.textPrimary
            font.pixelSize: 20
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        // 边界说明：目录包生成不等于现场激活；正式发布必须携带受控签名器产出的
        // 已签名 bundle，Designer 只做公钥验签与独立接纳。
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: boundaryText.implicitHeight + 24
            radius: 8
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.stateWarning
            Text {
                id: boundaryText
                anchors.fill: parent
                anchors.margins: 12
                wrapMode: Text.WordWrap
                text: "兼容 JSON：用于旧版数据交换，不等同于正式运行包。"
                      + "\n正式发布：先保存工程、检查正式投影兼容性，再申请审批与签名凭证，最后指定目录发布。"
                      + "\n运行包生成后仍需独立的环境授权与运行验收，不会自动连接现场设备。"
                color: HyTokens.textPrimary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
            }
        }

        // ── 真实能力：发布运行包（RuntimePackage） ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: releaseContent.implicitHeight + 28
            radius: 8
            color: HyTokens.surfacePanel
            border.width: 1
            border.color: HyTokens.borderSubtle

            ColumnLayout {
                id: releaseContent
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                Label {
                    text: "运行包输出"
                    color: HyTokens.textPrimary
                    font.pixelSize: 16
                    font.bold: true
                    font.family: HyTokens.fontFamily
                }
                Label {
                    Layout.fillWidth: true
                    text: "源工程：" + (root.projectFilePath.length > 0 ? root.projectFilePath : "（尚未打开工程）")
                    color: HyTokens.textSecondary
                    font.pixelSize: 11
                    font.family: HyTokens.fontFamily
                    wrapMode: Text.Wrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: root.projectDirty
                    Label {
                        Layout.fillWidth: true
                        text: "工程有未保存修改。保存后，请重新选择与当前工程对应的发布凭证。"
                        color: HyTokens.stateCritical
                        wrapMode: Text.WordWrap
                    }
                    Button {
                        text: "保存工程"
                        enabled: !!root.saveHandler && !root.exporting
                        onClicked: root.saveHandler()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: targetField
                        objectName: "compatibilityJsonPath"
                        Layout.fillWidth: true
                        Accessible.name: "兼容 JSON 导出路径"
                        Accessible.description: "只用于兼容 JSON 文件导出，不作为正式运行包目录"
                        placeholderText: "兼容 JSON 文件路径（非正式发布）"
                        font.pixelSize: 12
                    }
                    Button {
                        text: "默认路径"
                        onClicked: { targetField.text = root.defaultTarget(); root.compatibilityResult = ({}) }
                    }
                    Button {
                        text: "选择…"
                        enabled: root.projectReady && !root.projectDirty && !root.exporting
                        onClicked: { exportFileDialog.openedEpoch = root.projectEpoch; exportFileDialog.open() }
                    }
                    Button {
                        objectName: "runExport"
                        text: root.exporting ? "处理中…" : "兼容 JSON 导出"
                        enabled: !root.exporting && !root.projectDirty && root.projectReady
                        onClicked: root.runExport(targetField.text)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        objectName: "checkReleaseProjection"
                        text: "检查正式投影"
                        enabled: !root.exporting && !root.projectDirty && root.projectReady
                        onClicked: root.runProjectionCheck()
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: HyTokens.textPrimary
                        text: {
                            const r = root.projectionCheck || {}
                            if (r.ok === true) return "当前保存工程与正式投影 /1 兼容；仍需独立审批、签名及接纳。"
                            if (r.error) return root.projectionFailureMessage(r)
                            return "申请发布凭证前检查；不修改工程，不产生运行包。"
                        }
                        font.pixelSize: 12
                    }
                }

                TextArea {
                    objectName: "releaseProjectionDetails"
                    Layout.fillWidth: true
                    visible: !!root.projectionCheck.error
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WrapAnywhere
                    font.pixelSize: 12
                    text: {
                        const r = root.projectionCheck || {}
                        return (r.errorCode ? r.errorCode + " — " : "") + (r.error || "")
                    }
                    Accessible.name: "正式投影检查详情"
                }

                TextArea {
                    objectName: "checkedReleaseIdentity"
                    Layout.fillWidth: true
                    visible: root.projectionCheck.ok === true
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WrapAnywhere
                    font.pixelSize: 12
                    text: {
                        const r = root.projectionCheck || {}
                        if (r.ok !== true) return ""
                        return "已检查工程：" + r.projectId
                            + "\n修订：" + r.revisionId + "（" + r.revisionSequence + "）"
                            + "\n源摘要：" + r.sourceDigest
                    }
                    Accessible.name: "供审批方核对的已保存工程修订及源摘要"
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: bundleField
                        objectName: "signedBundlePath"
                        Layout.fillWidth: true
                        Accessible.name: "已签名发布凭证文件"
                        Accessible.description: "选择由受控签名器产出并绑定当前工程修订的 JSON bundle"
                        placeholderText: "发布管理员提供的已签名凭证（必填，*.json）"
                        font.pixelSize: 12
                    }
                    Button {
                        text: "选择凭证…"
                        Accessible.name: "选择已签名发布凭证"
                        enabled: root.projectReady && !root.projectDirty && !root.exporting
                        onClicked: { bundleFileDialog.openedEpoch = root.projectEpoch; bundleFileDialog.open() }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: formalDirField
                        objectName: "formalDirectory"
                        Layout.fillWidth: true
                        Accessible.name: "正式运行包输出目录"
                        Accessible.description: "请输入尚不存在的完整包目录；选择位置会使用工程名生成可编辑的子目录"
                        placeholderText: "完整包目录（必须尚不存在）"
                        font.pixelSize: 12
                    }
                    Button {
                        text: "默认目录"
                        onClicked: { formalDirField.text = root.defaultFormalDir(); root.formalResult = ({}) }
                    }
                    Button {
                        text: "选择位置…"
                        enabled: root.projectReady && !root.projectDirty && !root.exporting
                        onClicked: { formalOutputDirDialog.openedEpoch = root.projectEpoch; formalOutputDirDialog.open() }
                    }
                    Button {
                        objectName: "runPublishFormal"
                        text: root.exporting ? "处理中…" : "正式发布（验签目录包）"
                        Accessible.name: "正式发布运行包"
                        Accessible.description: "核验已签名凭证并生成独立目录包；不自动激活现场"
                        enabled: !root.exporting && !root.projectDirty && root.projectReady
                        onClicked: root.runPublishFormal(formalDirField.text)
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: resultContent.implicitHeight + 24
                    radius: 6
                    color: HyTokens.surfacePanelAlt
                    border.width: 1
                    border.color: HyTokens.borderSubtle

                    ColumnLayout {
                        id: resultContent
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 6

                        Label {
                            text: root.resultMode === "formal" ? "正式发布结果" : "兼容导出结果"
                            font.pixelSize: 14
                            font.bold: true
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                        }
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: {
                                const r = root.exportResult || {}
                                if (!r.ok && !r.error) return "尚未生成运行包。请先保存工程、选择输出位置；正式发布还需有效的已签名凭证。"
                                if (!r.ok) return "失败" + (r.errorCode ? "（" + r.errorCode + "）" : "") + "：" + (r.error || "未知错误")
                                if (r.packageDir) return "正式运行包已生成并通过接纳校验；尚未启动或激活 Runtime。"
                                return "兼容 JSON 文件已导出；它不能替代正式目录包接纳与激活。"
                            }
                            color: (function () {
                                const r = root.exportResult || {}
                                if (r.ok) return HyTokens.stateGood
                                if (!r.error) return HyTokens.textSecondary
                                return HyTokens.stateCritical
                            })()
                            font.pixelSize: 12
                            font.family: HyTokens.fontFamily
                        }
                        RowLayout {
                            Button { text: "正式发布结果"; checkable: true; checked: root.resultMode === "formal"; onClicked: root.resultMode = "formal" }
                            Button { text: "兼容导出结果"; checkable: true; checked: root.resultMode === "compatibility"; onClicked: root.resultMode = "compatibility" }
                        }
                        GridLayout {
                            columns: 2
                            columnSpacing: 12
                            rowSpacing: 4
                            visible: !!(root.exportResult && root.exportResult.ok)
                            Layout.fillWidth: true

                            Label { text: "路径"; color: HyTokens.textSecondary; font.pixelSize: 11 }
                            Text { Layout.fillWidth: true; wrapMode: Text.Wrap; text: root.exportResult.packageDir || root.exportResult.path || ""; font.pixelSize: 11; font.family: HyTokens.fontFamily }
                            Label { text: root.exportResult.packageDir ? "Package ID" : "大小"; color: HyTokens.textSecondary; font.pixelSize: 11 }
                            Text { text: root.exportResult.packageDir ? (root.exportResult.packageId || "") : ((root.exportResult.size || 0) + " bytes"); font.pixelSize: 11; font.family: HyTokens.fontFamily }
                            Label { text: root.exportResult.packageDir ? "Package Digest" : "contentHash"; color: HyTokens.textSecondary; font.pixelSize: 11 }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WrapAnywhere
                                text: root.exportResult.packageDigest || root.exportResult.contentHash || ""
                                font.pixelSize: 11
                                font.family: "Consolas"
                                color: HyTokens.textPrimary
                            }
                            Label { visible: !!root.exportResult.packageDir; text: "Baseline ID"; color: HyTokens.textSecondary; font.pixelSize: 11 }
                            Text { visible: !!root.exportResult.packageDir; Layout.fillWidth: true; wrapMode: Text.WrapAnywhere; text: root.exportResult.releaseBaselineId || ""; font.pixelSize: 11 }
                            Label { text: "类型"; color: HyTokens.textSecondary; font.pixelSize: 11 }
                            Text { text: root.exportResult.packageDir ? "正式目录包（未激活）" : (root.exportResult.documentType || ""); font.pixelSize: 11; font.family: HyTokens.fontFamily }
                        }
                    }
                }
            }
        }
    }

    }

    Component.onCompleted: root.resetTargetsForProject()
}
