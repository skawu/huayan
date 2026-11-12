pragma ComponentBehavior: Bound

// P13 数据源管理（#1177 第一阶段：目的建设页面）
// 职责：配置外部数据源连接定义——Designer 不直接控制现场设备（IA 基线）。
// 参考泵工程贯穿：北翼中央泵房监控工程的 MQTT Broker + 模拟驱动两个数据源。
// 交互：列表选择、新增、删除、连接测试（模拟）、只读切换、状态目录演示。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // ── 真实工程数据源：由壳层注入 projectDataSources（来自唯一权威控制器），
    //    不再使用固定演示源。本地 sources 为可读写投影（原型编辑不回写 canonical，
    //    与 #1177 U4 模拟/真实边界一致）；无数据源时如实显示空状态。
    property var projectDataSources: []
    property var sources: []
    readonly property var normalizedSources: (root.projectDataSources || []).map(function (d) {
        const cfg = (d && d.config) || {}
        const protoLabel = {
            mock: "模拟", static: "静态", modbusTcp: "Modbus TCP",
            modbusRtu: "Modbus RTU", mqtt: "MQTT", opcua: "OPC UA"
        }
        const type = d ? d.type : ""
        return {
            id: (d && d.id) || "",
            name: (d && d.label) || (d && d.id) || "数据源",
            protocol: protoLabel[type] || (type || "未知"),
            host: cfg.host || cfg.endpoint || "—",
            port: (typeof cfg.port === "number") ? cfg.port : 0,
            credential: "—",
            // #1177 U4 边界：enabled 仅表示数据源已启用，不等于已建立真实连接；
            // 真实连接态须由 Adapter 验证后才可标“已连接”，原型不模拟连接测试。
            status: (d && d.enabled) ? "enabled" : "disabled",
            description: (d && d.tagMappings && d.tagMappings.length)
                ? ("绑定 " + d.tagMappings.length + " 个 tag 映射") : "无 tag 映射"
        }
    })
    onProjectDataSourcesChanged: root.sources = root.normalizedSources
    Component.onCompleted: root.sources = root.normalizedSources
    property string selectedId: sources.length > 0 ? sources[0].id : ""
    property bool readOnly: false
    // #1177 U4 边界：「连接测试（模拟）」只在全局「模拟预览」模式下可用；
    // REAL 模式下连接由 Adapter 真实建立，原型不模拟测试（与 P20 一致）。
    property bool simulationPreviewEnabled: true
    property string testResult: ""      // "" | "testing" | "ok" | "fail"
    property int testProgress: 0

    readonly property var statusMeta: ({
        "connected": { label: "已连接", color: HyPrototypeTheme.success },
        "enabled": { label: "已启用（未验证连接）", color: HyPrototypeTheme.textSecondary },
        "disabled": { label: "未启用", color: HyPrototypeTheme.textSecondary },
        "disconnected": { label: "未连接", color: HyPrototypeTheme.textSecondary },
        "error": { label: "错误", color: HyPrototypeTheme.dangerRed }
    })

    function selectedSource() {
        for (let i = 0; i < sources.length; ++i) {
            if (sources[i].id === selectedId) return sources[i]
        }
        return null
    }
    function statusLabel(s) { return statusMeta[s] ? statusMeta[s].label : s }
    function statusColor(s) { return statusMeta[s] ? statusMeta[s].color : HyPrototypeTheme.textSecondary }

    Timer {
        id: testTimer
        interval: 60
        repeat: true
        onTriggered: {
            root.testProgress += 1
            if (root.testProgress >= 12) {
                testTimer.stop()
                const src = root.selectedSource()
                root.testResult = (src && src.status === "error") ? "fail" : "ok"
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 6
        spacing: HyPrototypeTheme.spacingMd

        // ── 页头 ────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingMd

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "P13 · 数据源管理"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "配置外部数据源连接定义；Designer 不直接控制现场设备，连接语义由 Adapter 独占。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }

            Rectangle {
                implicitWidth: stateChipText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: stateChipText
                    anchors.centerIn: parent
                    text: root.readOnly ? "只读" : "可编辑"
                    color: root.readOnly ? HyPrototypeTheme.textSecondary : HyPrototypeTheme.primaryBlue
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 左：数据源列表 ──────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 380
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "数据源（" + root.sources.length + "）"
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: 64
                            implicitHeight: 26
                            radius: HyPrototypeTheme.radiusSm
                            color: root.readOnly ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                            Text {
                                anchors.centerIn: parent
                                text: "新增"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: !root.readOnly
                                cursorShape: !root.readOnly ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    const n = root.sources.length + 1
                                    const src = {
                                        id: "ds-new-" + n,
                                        name: "新数据源 " + n,
                                        protocol: "MQTT",
                                        host: "192.168.10." + (50 + n),
                                        port: 1883,
                                        credential: "—",
                                        status: "disconnected",
                                        description: "待配置"
                                    }
                                    const next = root.sources.slice()
                                    next.push(src)
                                    root.sources = next
                                    root.selectedId = src.id
                                    root.testResult = ""
                                }
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.sources
                        spacing: 6
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: ListView.view.width
                            height: 64
                            radius: HyPrototypeTheme.radiusMd
                            color: modelData.id === root.selectedId
                                ? HyPrototypeTheme.tableRowHover
                                : (index % 2 === 0 ? HyPrototypeTheme.bgLight : HyPrototypeTheme.panelLight)
                            border.color: modelData.id === root.selectedId
                                ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            border.width: 1

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 10

                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: root.statusColor(modelData.status)
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.name
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: modelData.protocol + " · " + modelData.host
                                              + (modelData.port > 0 ? ":" + modelData.port : "")
                                              + " · " + root.statusLabel(modelData.status)
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                                Text {
                                    visible: !root.readOnly
                                    text: "删除"
                                    color: HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            const next = []
                                            for (let i = 0; i < root.sources.length; ++i) {
                                                if (root.sources[i].id !== modelData.id) next.push(root.sources[i])
                                            }
                                            root.sources = next
                                            if (root.selectedId === modelData.id) {
                                                root.selectedId = next.length > 0 ? next[0].id : ""
                                            }
                                            root.testResult = ""
                                        }
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.selectedId = modelData.id
                            }
                        }
                    }

                    // 空状态（#1177 目标 4：覆盖 empty）
                    Text {
                        Layout.fillWidth: true
                        Layout.topMargin: 20
                        visible: root.sources.length === 0
                        text: "暂无数据源。点击「新增」创建第一个连接定义。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ── 右：检查器（连接定义表单）────────────────────────────────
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
                        text: root.selectedSource() ? "连接定义 · " + root.selectedSource().name : "连接定义"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    ScrollView {
                        id: inspectorScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true

                        ColumnLayout {
                            width: inspectorScroll.width
                            spacing: HyPrototypeTheme.spacingSm

                            Repeater {
                                model: root.selectedSource() ? [
                                    { key: "name", label: "名称" },
                                    { key: "protocol", label: "协议" },
                                    { key: "host", label: "主机" },
                                    { key: "port", label: "端口" },
                                    { key: "credential", label: "凭据" },
                                    { key: "description", label: "说明" }
                                ] : []
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: HyPrototypeTheme.spacingSm
                                    Text {
                                        Layout.preferredWidth: 64
                                        text: modelData.label
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true
                                        implicitHeight: 30
                                        radius: HyPrototypeTheme.radiusSm
                                        color: root.readOnly ? HyPrototypeTheme.panelLight : HyPrototypeTheme.bgLight
                                        border.color: HyPrototypeTheme.borderLight
                                        border.width: 1
                                        TextInput {
                                            anchors.fill: parent
                                            anchors.margins: 7
                                            text: {
                                                const src = root.selectedSource()
                                                return src ? String(src[modelData.key]) : ""
                                            }
                                            readOnly: root.readOnly
                                            color: HyPrototypeTheme.textPrimary
                                            font.family: modelData.key === "host" || modelData.key === "port"
                                                ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
                                            font.pixelSize: 12
                                            selectByMouse: true
                                            onTextEdited: {
                                                const src = root.selectedSource()
                                                if (!src || root.readOnly) return
                                                const next = root.sources.slice()
                                                for (let i = 0; i < next.length; ++i) {
                                                    if (next[i].id === src.id) {
                                                        const patch = {}
                                                        patch[modelData.key] = text
                                                        next[i] = Object.assign({}, next[i], patch)
                                                        break
                                                    }
                                                }
                                                root.sources = next
                                            }
                                        }
                                    }
                                }
                            }

                            // 状态与操作
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: HyPrototypeTheme.spacingSm
                                spacing: HyPrototypeTheme.spacingSm

                                Rectangle {
                                    implicitWidth: testBtnText.implicitWidth + 24
                                    implicitHeight: 30
                                    radius: HyPrototypeTheme.radiusSm
                                    color: (root.readOnly || !root.simulationPreviewEnabled || root.testResult === "testing" || !root.selectedSource())
                                        ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                                    Text {
                                        id: testBtnText
                                        anchors.centerIn: parent
                                        text: !root.simulationPreviewEnabled
                                            ? "测试连接（模拟禁用）"
                                            : (root.testResult === "testing"
                                                ? "测试中 " + Math.round(root.testProgress / 12 * 100) + "%"
                                                : "测试连接")
                                        color: HyPrototypeTheme.onAccentText
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: !root.readOnly && root.simulationPreviewEnabled && root.testResult !== "testing" && !!root.selectedSource()
                                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                        onClicked: {
                                            root.testResult = "testing"
                                            root.testProgress = 0
                                            testTimer.start()
                                        }
                                    }
                                }

                                Rectangle {
                                    implicitWidth: roBtnText.implicitWidth + 24
                                    implicitHeight: 30
                                    radius: HyPrototypeTheme.radiusSm
                                    color: HyPrototypeTheme.bgLight
                                    border.color: HyPrototypeTheme.borderLight
                                    border.width: 1
                                    Text {
                                        id: roBtnText
                                        anchors.centerIn: parent
                                        text: root.readOnly ? "切换为可编辑" : "切换为只读"
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.readOnly = !root.readOnly
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    visible: root.testResult === "ok" || root.testResult === "fail"
                                    text: root.testResult === "ok"
                                        ? "连接成功（模拟）： broker 可达，TLS 关闭。"
                                        : "连接失败（模拟）： 网关不可达——错误沿数据质量传播，不伪造 Good。"
                                    color: root.testResult === "ok"
                                        ? HyPrototypeTheme.success : HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    wrapMode: Text.WordWrap
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: !root.simulationPreviewEnabled
                                text: "真实接入模式：连接由 Adapter 真实建立，原型不执行模拟连接测试。"
                                color: HyPrototypeTheme.textSecondary
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }

                            // 状态目录（#1177 目标 4：loading/empty/error/offline/read-only/disabled/blocked 的可视说明）
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.topMargin: HyPrototypeTheme.spacingSm
                                implicitHeight: 44
                                radius: HyPrototypeTheme.radiusMd
                                color: HyPrototypeTheme.bgLight
                                border.color: HyPrototypeTheme.borderLight
                                border.width: 1
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 6
                                    Repeater {
                                        model: [
                                            { k: "loading", t: "加载中", c: HyPrototypeTheme.primaryBlue },
                                            { k: "empty", t: "空", c: HyPrototypeTheme.textSecondary },
                                            { k: "error", t: "错误", c: HyPrototypeTheme.dangerRed },
                                            { k: "offline", t: "离线", c: HyPrototypeTheme.textSecondary },
                                            { k: "read-only", t: "只读", c: HyPrototypeTheme.primaryBlueDark },
                                            { k: "disabled", t: "禁用", c: HyPrototypeTheme.borderLight },
                                            { k: "blocked", t: "阻塞", c: HyPrototypeTheme.warning }
                                        ]
                                        delegate: Rectangle {
                                            required property var modelData
                                            implicitWidth: chipText.implicitWidth + 14
                                            implicitHeight: 22
                                            radius: 11
                                            color: HyPrototypeTheme.bgLight
                                            border.color: modelData.c
                                            border.width: 1
                                            Text {
                                                id: chipText
                                                anchors.centerIn: parent
                                                text: modelData.t
                                                color: modelData.c
                                                font.family: HyPrototypeTheme.bodyFont
                                                font.pixelSize: 11
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
