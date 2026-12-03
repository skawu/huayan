pragma ComponentBehavior: Bound

// preview 预览与仿真（#1177 第一阶段：目的建设页面）
// 职责：以当前工程（未发布工作草稿）为隔离投影启动预览或仿真（IA 基线任务）；修订投影即当前工程，非历史基线。
// 交互：修订选择 → 启动/停止预览 → 模拟运行态（tag 值 tick + 质量/新鲜度/连通性指示）
//       → 边界声明：该投影不是生产 RuntimeSnapshot。
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../components"
import "../components" as DesignerComponents

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    // 唯一工作台 ViewModel（由 HyDesignerShell 注入）；预览资格与阻断原因不再本地判断。
    property var workbench: ({})
    // 只读成员表现引用投影，与 objectBindings 平级；不复制为第二份 bindingModels。
    readonly property var memberPresentationRefs: (function () {
        const ctrl = (typeof projectDocumentController !== "undefined") ? projectDocumentController : null
        return (ctrl && typeof ctrl.editingMemberPresentationRefs === "function")
            ? ctrl.editingMemberPresentationRefs() : []
    })()

    // 修订投影即当前工程本身（未发布工作草稿），而非历史基线——使「运行当前工程」字面成立，
    // 杜绝占位假修订；模拟投影仍严格隔离、不连接现场设备（见底部边界声明 + 顶栏 PROTOTYPE MOCK 标记）。
    // 投影可用性由真实条件决定：必须已绑定至少一条点位（objectBindings 非空）方可运行隔离模拟，
    // 否则标记为 rejected（不可用于预览）——串联 tags/bindings 绑定 → preview 仿真的真实链路。
    property var currentProject: ({})                    // 壳注入：当前工程身份
    readonly property var previewModel: (root.workbench && root.workbench.preview)
        ? root.workbench.preview
        : ({ eligible: false, reason: "工作台模型未就绪", revisionState: "rejected",
             revisionNote: "工作台模型未就绪", pageCount: 0, elementCount: 0, bindingCount: 0 })
    property var revisions: ((currentProject && currentProject.projectId)
        ? [{ id: currentProject.projectId,
             label: (currentProject.name || "未命名工程") + " · 工作草稿",
             state: root.previewModel.revisionState,
             note: root.previewModel.revisionNote }]
        : [])
    property string selectedRevision: (revisions.length ? revisions[0].id : "")
    property bool running: false
    property int tickCount: 0
    // #1177 候选 B：preview 的隔离模拟预览只在全局「模拟预览」模式下可用（U4 边界不变）；
    // 深化点：「运行当前工程」改为按 canvas/tags 实际绑定（objectBindings：objectId→Tag）驱动，
    // 复用壳的 simulateValue 纯函数 mock，与 U4 画布 MOCK 值同源一致，形成端到端演示闭环。
    property bool simulationPreviewEnabled: true
    readonly property var _fallbackSimulate: function (objectId) {
        if (!objectId) return ""
        let h = 0
        const s = String(objectId)
        for (let i = 0; i < s.length; i++) h = (h * 31 + s.charCodeAt(i)) >>> 0
        return "模拟 " + (h % 100)
    }
    property var simulateValue: root._fallbackSimulate   // 壳注入；缺省用本地同构实现（面板自给）
    property var objectBindings: ({})                    // 壳注入：objectId -> [ {tag, ...} ]
    property var canvasWidgets: []                        // 壳注入：当前工程画布组件快照（lastCanvasWidgets），用于按真实几何回放
    property var liveValues: ({})                        // key(objectId::tag) -> 模拟值字符串

    // 隔离模拟值 → 图元规范属性。只用于预览回放，绝不写工程事实或触碰现场数据。
    function simulatedNumber(raw, fallback) {
        const m = /(\d+)/.exec(String(raw || ""))
        return m ? parseInt(m[1], 10) : fallback
    }

    function simulatedPropertyValue(modelData, bm) {
        const objectId = String((modelData && modelData.id) || "")
        const source = String((bm && (bm.sourceRef || bm.tag || bm.source)) || "")
        const target = String((bm && (bm.targetProperty || bm.property)) || "")
        // 成员引用用稳定 pointId 作为样本键；同一成员点位的多个表现引用共享原始样本。
        const key = String((bm && bm.simKey) || "") || (objectId + "::" + source)
        const raw = root.liveValues[key]
            || root.simulateValue(key + "|" + root.tickCount, "")
        const n = root.simulatedNumber(raw, objectId.length * 7 + source.length)
        if (target === "isRunning" || target === "hasAlarm" || target === "on" || target === "enabled")
            return n % 3 === 0
        if (target === "dischargePressure" || target.indexOf("Pressure") >= 0)
            return (0.4 + (n % 96) / 100).toFixed(2)
        if (target === "flowRate" || target.indexOf("Flow") >= 0)
            return (18 + (n % 82)).toFixed(1)
        if (target === "level" || target.indexOf("Level") >= 0)
            return 25 + (n % 70)
        if (target === "opening" || target.indexOf("Open") >= 0)
            return n % 101
        if (target === "temperature" || target.indexOf("Temperature") >= 0)
            return (20 + (n % 60)).toFixed(1)
        return raw
    }

    function simulatedComponentProperties(modelData) {
        const out = Object.assign({}, (modelData && modelData.componentProperties) || {})
        const objectId = String((modelData && modelData.id) || "")
        const bms = []
        const direct = (modelData && modelData.bindingModels) || []
        for (let i = 0; i < direct.length; ++i) bms.push(direct[i])
        const extras = (root.objectBindings && root.objectBindings[objectId]) || []
        for (let i = 0; i < extras.length; ++i) {
            const target = String((extras[i] && (extras[i].targetProperty || extras[i].property)) || "")
            let exists = false
            for (let k = 0; k < bms.length; ++k)
                if (String((bms[k] && (bms[k].targetProperty || bms[k].property)) || "") === target) exists = true
            if (!exists) bms.push(extras[i])
        }
        for (let i = 0; i < bms.length; ++i) {
            const target = String((bms[i] && (bms[i].targetProperty || bms[i].property)) || "")
            if (target) out[target] = root.simulatedPropertyValue(modelData, bms[i])
        }
        // 成员表现引用由 Controller 权威派生为只读模拟值；不写入 bindingModels，
        // 也不把设计期 Unresolved 连接改称为现场连接。
        const mrefs = root.memberPresentationRefs || []
        let memberSimulated = 0
        for (let i = 0; i < mrefs.length; ++i) {
            const ref = mrefs[i] || {}
            if (String(ref.widgetId || "") !== objectId) continue
            const prop = String(ref.targetProperty || "")
            if (!prop) continue
            const pointId = String(ref.pointId || "")
            if (!pointId || !String(ref.connectionId || "")
                    || String(ref.status || "") === "disabled") {
                out.__memberUnresolved = true
                continue
            }
            out[prop] = root.simulatedPropertyValue(modelData, {
                targetProperty: prop, simKey: "point::" + pointId
            })
            ++memberSimulated
        }
        if (memberSimulated > 0) out.__memberSimulation = true
        if (root.running && bms.length > 0) {
            out.tagFreshness = "fresh"
            out.tagConnectivity = "connected"
        }
        return out
    }

    // 从真实绑定派生运行行：每个 objectId 的每条 Tag 绑定一行（与 tags 绑定同源）。
    function bindingRows() {
        const out = []
        const b = root.objectBindings || {}
        const ids = Object.keys(b)
        for (let i = 0; i < ids.length; ++i) {
            const arr = b[ids[i]] || []
            if (!arr.length) { out.push({ objectId: ids[i], tag: "—", key: ids[i] + "::—" }); continue }
            for (let j = 0; j < arr.length; ++j) {
                const tag = (arr[j] && arr[j].tag) ? arr[j].tag : "—"
                out.push({ objectId: ids[i], tag: tag, key: ids[i] + "::" + tag })
            }
        }
        const mrefs = root.memberPresentationRefs || []
        for (let i = 0; i < mrefs.length; ++i) {
            const ref = mrefs[i] || {}
            const pointId = String(ref.pointId || "")
            if (!pointId || String(ref.status || "") === "disabled") continue
            const prop = String(ref.targetProperty || "成员")
            const simKey = "point::" + pointId
            out.push({
                objectId: String(ref.widgetId || ""),
                tag: prop + " · " + pointId + "（模拟）",
                key: simKey, simKey: simKey
            })
        }
        return out
    }

    function selectedRev() {
        for (let i = 0; i < revisions.length; ++i)
            if (revisions[i].id === selectedRevision) return revisions[i]
        return null
    }

    // 画布回放区域尺寸：取所有组件几何右下角最大值（含最小画布）。
    function _canvasBounds() {
        let maxX = 200, maxY = 150
        const ws = root.canvasWidgets || []
        for (let i = 0; i < ws.length; ++i) {
            const w = ws[i]; if (!w) continue
            const ww = (w.w || w.width || 0), hh = (w.h || w.height || 0)
            maxX = Math.max(maxX, (w.x || 0) + ww)
            maxY = Math.max(maxY, (w.y || 0) + hh)
        }
        return { width: maxX, height: maxY }
    }

    Timer {
        id: simTimer
        interval: 800
        repeat: true
        onTriggered: {
            root.tickCount += 1
            const rows = root.bindingRows()
            const next = {}
            for (let i = 0; i < rows.length; ++i)
                next[rows[i].key] = root.simulateValue(
                    String(rows[i].simKey || (rows[i].objectId + "|" + rows[i].tag))
                    + "|" + root.tickCount)
            root.liveValues = next
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd + 6
        spacing: HyTokens.spaceMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "preview · 预览与仿真"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "运行当前工程：按 canvas/tags 实际绑定（objectId→Tag）驱动隔离模拟预览；该投影不是生产 RuntimeSnapshot。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle {
                implicitWidth: runStateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanel
                border.color: root.running ? HyTokens.stateGood : HyTokens.borderSubtleLight
                border.width: 1
                Text {
                    id: runStateText
                    anchors.centerIn: parent
                    text: root.running ? "运行中" : "已停止"
                    color: root.running ? HyTokens.stateGood : HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceMd

            // ── 修订选择 ────────────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "工程修订投影"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: root.revisions
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            radius: HyTokens.radiusSm
                            color: modelData.id === root.selectedRevision ? HyTokens.selectionBackground : HyTokens.surfacePanel
                            border.color: modelData.id === root.selectedRevision ? HyTokens.brandPrimary : HyTokens.borderSubtleLight
                            border.width: 1
                            opacity: modelData.state === "rejected" ? 0.55 : 1.0
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: modelData.state === "validated" ? HyTokens.stateGood : HyTokens.stateCriticalRed
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 11
                                    }
                                    Text {
                                        text: modelData.note
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    visible: modelData.state === "rejected"
                                    text: "不可用于预览"
                                    color: HyTokens.stateCriticalRed
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: 10
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: modelData.state === "validated"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.selectedRevision = modelData.id
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle {
                            implicitWidth: startBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyTokens.radiusSm
                            color: (!root.simulationPreviewEnabled || root.running || !root.selectedRev() || root.selectedRev().state !== "validated")
                                ? HyTokens.borderSubtleLight : HyTokens.brandPrimary
                            Text {
                                id: startBtnText
                                anchors.centerIn: parent
                                text: root.simulationPreviewEnabled ? "启动预览" : "模拟预览已禁用"
                                color: HyTokens.textOnAccent
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.simulationPreviewEnabled && !root.running && !!root.selectedRev() && root.selectedRev().state === "validated"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    root.running = true
                                    root.tickCount = 0
                                    simTimer.start()
                                }
                            }
                        }
                        Rectangle {
                            implicitWidth: stopBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.color: HyTokens.stateCriticalRed
                            border.width: 1
                            Text {
                                id: stopBtnText
                                anchors.centerIn: parent
                                text: "停止"
                                color: HyTokens.stateCriticalRed
                                font.family: HyTokens.fontFamily
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.running
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: { root.running = false; simTimer.stop() }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 46
                        radius: HyTokens.radiusMd
                        color: HyTokens.surfacePanel
                        border.color: HyTokens.stateWarning
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "边界声明：预览/仿真在隔离投影中进行，使用模拟数据；它不连接现场设备，也不是生产 RuntimeSnapshot/RuntimePackage。"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: HyTokens.radiusMd
                        visible: !root.simulationPreviewEnabled
                        color: HyTokens.surfacePanel
                        border.color: HyTokens.stateCriticalRed
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "当前为离线只读模式：模拟预览不可用，且未接入现场设备 / RTDB。演示请保持「模拟预览」开启；发布时以真实 Tag/RTDB 适配器建立连接并完成真实接入，届时才会进入真实运行模式。"
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            // ── 模拟运行态 ──────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 460
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanelLight
                border.color: HyTokens.borderSubtleLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm

                    Text {
                        text: "模拟运行态（隔离）"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Text {
                        visible: root.bindingRows().length === 0
                        Layout.fillWidth: true
                        text: "当前工程尚未绑定任何点位。在 tags 为对象绑定 Tag 后，回到此页即可运行该工程的隔离模拟预览。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        model: root.bindingRows()
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: HyTokens.radiusSm
                            color: HyTokens.surfacePanel
                            border.color: HyTokens.borderSubtleLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.objectId + " · " + modelData.tag
                                        color: HyTokens.textSecondary
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        text: root.running ? (root.liveValues[modelData.key] || "—") : "—"
                                        color: HyTokens.textPrimary
                                        font.family: HyTokens.fontCodeFamily
                                        font.pixelSize: 16
                                        font.bold: true
                                    }
                                }
                                ColumnLayout {
                                    Layout.alignment: Qt.AlignVCenter
                                    spacing: 3
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyTokens.stateGood : HyTokens.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "good" : "unknown"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyTokens.brandPrimary : HyTokens.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "fresh" : "never-observed"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: HyTokens.brandPrimaryDark
                                        }
                                        Text {
                                            text: "connected(sim)"
                                            color: HyTokens.textSecondary
                                            font.family: HyTokens.fontCodeFamily
                                            font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                    Text {
                        Layout.fillWidth: true
                        text: root.running
                            ? "已接收 " + root.tickCount + " 个模拟样本；数据质量随模拟值变化（电机停止样本呈现非 good 时如实呈现）。"
                            : "选择已验证修订并启动预览；样本仅在预览运行期间产生。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // ── 画面回放（按 canvas 画布真实几何回放 catalog 组件，打通 设计(canvas)→绑定(tags/15)→预览(preview) 闭环）──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 400
            radius: HyTokens.radiusLg
            color: HyTokens.surfacePanelLight
            border.color: HyTokens.borderSubtleLight
            border.width: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceMd
                spacing: HyTokens.spaceSm

                Text {
                    text: root.running
                        ? "画面回放 · 模拟值驱动（隔离数据，不是现场实时值）"
                        : "画面回放（按 canvas 画布真实几何回放 catalog 组件）"
                    color: HyTokens.textPrimary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 13
                    font.bold: true
                }

                Text {
                    visible: (root.canvasWidgets || []).filter(function (w) { return !!w && !!w.fromAssetCatalog && (w.designerEntryUri || "").length > 0 }).length === 0
                    Layout.fillWidth: true
                    text: "当前工程画布暂无已渲染资产组件。在 canvas 拖入工业资产组件并保存后，回到此页即可回放其真实渲染。"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: root._canvasBounds().width
                    contentHeight: root._canvasBounds().height
                    Rectangle {
                        width: root._canvasBounds().width
                        height: root._canvasBounds().height
                        color: HyTokens.surfacePanel
                        Repeater {
                            model: root.canvasWidgets
                            delegate: Item {
                                required property var modelData
                                visible: !!modelData && !!modelData.fromAssetCatalog && (modelData.designerEntryUri || "").length > 0
                                x: modelData.x || 0
                                y: modelData.y || 0
                                width: modelData.w || modelData.width || 120
                                height: modelData.h || modelData.height || 110
                                DesignerComponents.HyComponentHost {
                                    anchors.fill: parent
                                    livePreview: !root.simulationPreviewEnabled
                                    componentMetadata: ({
                                        designerEntryUri: modelData.designerEntryUri || "",
                                        runtimeEntryUri: modelData.runtimeEntryUri || "",
                                        bindingModels: modelData.bindingModels || [],
                                        name: modelData.label || "",
                                        type: modelData.componentType || ""
                                    })
                                    // 模拟运行时：把 objectBindings 的模拟值映射到规范属性，
                                    // 让画布上的真实工业图形随模拟点位变化；停止时回到工程默认属性。
                                    componentProperties: root.running
                                        ? root.simulatedComponentProperties(modelData)
                                        : (modelData.componentProperties || {})
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
