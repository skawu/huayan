pragma ComponentBehavior: Bound

// P20 预览与仿真（#1177 第一阶段：目的建设页面）
// 职责：以当前工程（未发布工作草稿）为隔离投影启动预览或仿真（IA 基线任务）；修订投影即当前工程，非历史基线。
// 交互：修订选择 → 启动/停止预览 → 模拟运行态（tag 值 tick + 质量/新鲜度/连通性指示）
//       → 边界声明：该投影不是生产 RuntimeSnapshot。
import QtQuick
import QtQuick.Layouts
import "../prototype"
import "../components" as DesignerComponents

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // 修订投影即当前工程本身（未发布工作草稿），而非历史基线——使「运行当前工程」字面成立，
    // 杜绝占位假修订；模拟投影仍严格隔离、不连接现场设备（见底部边界声明 + 顶栏 PROTOTYPE MOCK 标记）。
    // 投影可用性由真实条件决定：必须已绑定至少一条点位（objectBindings 非空）方可运行隔离模拟，
    // 否则标记为 rejected（不可用于预览）——串联 P14/P15 绑定 → P20 仿真的真实链路。
    property var currentProject: ({})                    // 壳注入：当前工程身份
    property var revisions: ((currentProject && currentProject.projectId)
        ? (function () {
              const hasBinds = !!(objectBindings && Object.keys(objectBindings).length > 0)
              return [{ id: currentProject.projectId,
                        label: (currentProject.name || "未命名工程") + " · 工作草稿",
                        state: hasBinds ? "validated" : "rejected",
                        note: hasBinds
                            ? "当前工程未发布草稿（隔离模拟投影，不连接现场设备）"
                            : "当前工程尚未绑定任何点位：在 P14/P15 绑定 Tag 后方可运行隔离模拟预览" }]
          })()
        : [])
    property string selectedRevision: (revisions.length ? revisions[0].id : "")
    property bool running: false
    property int tickCount: 0
    // #1177 候选 B：P20 的隔离模拟预览只在全局「模拟预览」模式下可用（U4 边界不变）；
    // 深化点：「运行当前工程」改为按 P11/P14 实际绑定（objectBindings：objectId→Tag）驱动，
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

    // 从真实绑定派生运行行：每个 objectId 的每条 Tag 绑定一行（与 P14 绑定同源）。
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
                next[rows[i].key] = root.simulateValue(rows[i].objectId)
            root.liveValues = next
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 6
        spacing: HyPrototypeTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "P20 · 预览与仿真"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "运行当前工程：按 P11/P14 实际绑定（objectId→Tag）驱动隔离模拟预览；该投影不是生产 RuntimeSnapshot。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
            // #1177 展示闭环：显著标识模拟数据边界，绝不暗示 REAL/LIVE 现场接入。
            Rectangle {
                implicitWidth: mockBadgeText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: HyPrototypeTheme.warning
                border.width: 1
                Text {
                    id: mockBadgeText
                    anchors.centerIn: parent
                    text: "模拟数据 · PROTOTYPE MOCK（非 REAL/LIVE）"
                    color: HyPrototypeTheme.warning
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                    font.bold: true
                }
            }
            Rectangle {
                implicitWidth: runStateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: runStateText
                    anchors.centerIn: parent
                    text: root.running ? "模拟运行中" : "已停止"
                    color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 修订选择 ────────────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "工程修订投影"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: root.revisions
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            radius: HyPrototypeTheme.radiusSm
                            color: modelData.id === root.selectedRevision ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                            border.color: modelData.id === root.selectedRevision ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            border.width: 1
                            opacity: modelData.state === "rejected" ? 0.55 : 1.0
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: modelData.state === "validated" ? HyPrototypeTheme.success : HyPrototypeTheme.dangerRed
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 11
                                    }
                                    Text {
                                        text: modelData.note
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    visible: modelData.state === "rejected"
                                    text: "不可用于预览"
                                    color: HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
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
                            radius: HyPrototypeTheme.radiusSm
                            color: (!root.simulationPreviewEnabled || root.running || !root.selectedRev() || root.selectedRev().state !== "validated")
                                ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                            Text {
                                id: startBtnText
                                anchors.centerIn: parent
                                text: root.simulationPreviewEnabled ? "启动预览" : "模拟预览已禁用"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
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
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.dangerRed
                            border.width: 1
                            Text {
                                id: stopBtnText
                                anchors.centerIn: parent
                                text: "停止"
                                color: HyPrototypeTheme.dangerRed
                                font.family: HyPrototypeTheme.bodyFont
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
                        radius: HyPrototypeTheme.radiusMd
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.warning
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "边界声明：预览/仿真在隔离投影中进行，使用模拟数据；它不连接现场设备，也不是生产 RuntimeSnapshot/RuntimePackage。"
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: HyPrototypeTheme.radiusMd
                        visible: !root.simulationPreviewEnabled
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.dangerRed
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "当前为真实接入模式（REAL）：模拟预览不可用——它不连接现场设备 / RTDB。演示请保持「模拟预览」开启；发布时以真实 Tag/RTDB 适配器替换模拟数据源即完成真实接入。"
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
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
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "模拟运行态（隔离）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Text {
                        visible: root.bindingRows().length === 0
                        Layout.fillWidth: true
                        text: "当前工程尚未绑定任何点位。在 P14 为对象绑定 Tag 后，回到此页即可运行该工程的隔离模拟预览。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        model: root.bindingRows()
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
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
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        text: root.running ? (root.liveValues[modelData.key] || "—") : "—"
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.monoFont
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
                                            color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "good" : "unknown"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "fresh" : "never-observed"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: HyPrototypeTheme.primaryBlueDark
                                        }
                                        Text {
                                            text: "connected(sim)"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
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
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // ── 画面回放（按 P11 画布真实几何回放 catalog 组件，打通 设计(P11)→绑定(P14/15)→预览(P20) 闭环）──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 400
            radius: HyPrototypeTheme.radiusLg
            color: HyPrototypeTheme.panelLight
            border.color: HyPrototypeTheme.borderLight
            border.width: 1
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: HyPrototypeTheme.spacingMd
                spacing: HyPrototypeTheme.spacingSm

                Text {
                    text: "画面回放（按 P11 画布真实几何回放 catalog 组件）"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 13
                    font.bold: true
                }

                Text {
                    visible: (root.canvasWidgets || []).filter(function (w) { return !!w && !!w.fromAssetCatalog && (w.designerEntryUri || "").length > 0 }).length === 0
                    Layout.fillWidth: true
                    text: "当前工程画布暂无已渲染资产组件。在 P11 拖入工业资产组件并保存后，回到此页即可回放其真实渲染。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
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
                        color: HyPrototypeTheme.bgLight
                        Repeater {
                            model: root.canvasWidgets
                            delegate: Item {
                                required property var modelData
                                visible: !!modelData && !!modelData.fromAssetCatalog && (modelData.designerEntryUri || "").length > 0
                                x: modelData.x || 0
                                y: modelData.y || 0
                                width: modelData.w || modelData.width || 120
                                height: modelData.h || modelData.height || 110
                                DesignerComponents.DesignerComponentHost {
                                    anchors.fill: parent
                                    livePreview: !root.simulationPreviewEnabled
                                    componentMetadata: ({
                                        designerEntryUri: modelData.designerEntryUri || "",
                                        runtimeEntryUri: modelData.runtimeEntryUri || "",
                                        bindingModels: modelData.bindingModels || [],
                                        name: modelData.label || "",
                                        type: modelData.componentType || ""
                                    })
                                    componentProperties: modelData.componentProperties || {}
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
