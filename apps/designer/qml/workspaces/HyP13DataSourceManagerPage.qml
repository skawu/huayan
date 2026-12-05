pragma ComponentBehavior: Bound

// P13 数据源管理（#1177 第一阶段：目的建设页面）
// 职责：配置外部数据源连接定义——Designer 不直接控制现场设备（IA 基线）。
// 交互：真实工程数据源的新增、编辑、删除，保存后重开可恢复。
// Designer 只编辑连接定义，不进行现场连接或管理设备凭据。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    // Display projection of the active ProjectDocument editing authority.
    // Mutations are dispatched to the shell; this page owns no durable source list.
    property var hostShell: null
    property var projectDataSources: []
    property string feedback: ""
    property string pendingDeleteSourceId: ""
    readonly property bool hasProject: !!(hostShell && hostShell.projectReady)
    readonly property bool canEdit: hasProject && !readOnly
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
            host: (cfg.host !== undefined ? cfg.host : (cfg.endpoint !== undefined ? cfg.endpoint : "")),
            port: (typeof cfg.port === "number") ? cfg.port : 0,
            credential: "由 Adapter 安全管理",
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
    property bool simulationPreviewEnabled: true
    function protocolType(value) {
        const mapping = {
            "MQTT": "mqtt", "Modbus TCP": "modbusTcp",
            "Modbus RTU": "modbusRtu", "OPC UA": "opcua",
            "模拟": "mock", "静态": "static"
        }
        return mapping[String(value).trim()] || String(value).trim()
    }
    function updateField(id, field, value) {
        if (!canEdit || !hostShell) return false
        const ok = hostShell.updateProjectDataSource(id, field, value)
        feedback = ok ? "数据源已修改，请保存工程" : (hostShell.statusMessage || "数据源修改被拒绝")
        return ok
    }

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
    function addSource() {
        if (!canEdit || !hostShell) return ""
        const source = hostShell.createProjectDataSource()
        if (source && source.id) {
            selectedId = source.id
            feedback = "已新增连接定义，请配置后保存工程"
            return source.id
        }
        feedback = hostShell.statusMessage || "新增数据源失败"
        return ""
    }
    function removeSource(sourceId) {
        if (!canEdit || !hostShell) return false
        const removed = hostShell.deleteProjectDataSource(sourceId)
        feedback = removed ? "已删除连接定义，请保存工程"
            : (hostShell.statusMessage || "删除数据源失败")
        if (removed && selectedId === sourceId)
            selectedId = sources.length ? sources[0].id : ""
        return removed
    }
    function statusLabel(s) { return statusMeta[s] ? statusMeta[s].label : s }
    function statusColor(s) { return statusMeta[s] ? statusMeta[s].color : HyPrototypeTheme.textSecondary }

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
                    text: !root.hasProject ? "未打开工程" : (root.readOnly ? "只读" : "可编辑")
                    color: !root.canEdit ? HyPrototypeTheme.textSecondary : HyPrototypeTheme.primaryBlue
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: root.feedback.length > 0
            text: root.feedback
            color: HyPrototypeTheme.textSecondary
            wrapMode: Text.WordWrap
            font.pixelSize: 12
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
                            color: !root.canEdit ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                            Text {
                                anchors.centerIn: parent
                                text: "新增"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.canEdit
                                cursorShape: root.canEdit ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.addSource()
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

                            // Row selection is behind its Delete control, not over it.
                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.selectedId = modelData.id
                            }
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
                                    visible: root.canEdit
                                    text: "删除"
                                    color: HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        enabled: root.canEdit
                                        onClicked: {
                                            root.pendingDeleteSourceId = modelData.id
                                            deleteSourceDialog.open()
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // 空状态（#1177 目标 4：覆盖 empty）
                    Text {
                        Layout.fillWidth: true
                        Layout.topMargin: 20
                        visible: root.sources.length === 0
                        text: root.hasProject
                            ? "暂无数据源。点击「新增」创建第一个连接定义。"
                            : "请先新建或打开工程，再配置数据源。"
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
                                            readOnly: !root.canEdit || modelData.key === "credential"
                                                || modelData.key === "description"
                                            color: HyPrototypeTheme.textPrimary
                                            font.family: modelData.key === "host" || modelData.key === "port"
                                                ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
                                            font.pixelSize: 12
                                            selectByMouse: true
                                            property string editingSourceId: ""
                                            onActiveFocusChanged: {
                                                if (activeFocus) editingSourceId = root.selectedId
                                            }
                                            onEditingFinished: {
                                                const src = root.sources.find(function(d) {
                                                    return d.id === editingSourceId
                                                })
                                                if (!src || !root.canEdit) return
                                                const key = modelData.key
                                                const field = key === "name" ? "label"
                                                    : key === "host" ? "config.host"
                                                    : key === "port" ? "config.port"
                                                    : key === "protocol" ? "type" : ""
                                                if (!field) return
                                                const value = key === "protocol" ? root.protocolType(text) : text
                                                if (!root.updateField(src.id, field, value))
                                                    text = String(src[key])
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
                                    implicitWidth: enabledText.implicitWidth + 24
                                    implicitHeight: 30
                                    radius: HyPrototypeTheme.radiusSm
                                    color: root.canEdit && root.selectedSource()
                                        ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                                    Text {
                                        id: enabledText
                                        anchors.centerIn: parent
                                        text: root.selectedSource() && root.selectedSource().status === "enabled"
                                            ? "停用定义" : "启用定义"
                                        color: HyPrototypeTheme.onAccentText
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        enabled: root.canEdit && !!root.selectedSource()
                                        onClicked: {
                                            const src = root.selectedSource()
                                            if (src) root.updateField(src.id, "enabled", src.status !== "enabled")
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
                                    text: "仅保存连接定义；实际连接与凭据由 Runtime Adapter 管理。"
                                    color: HyPrototypeTheme.textSecondary
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 12
                                    wrapMode: Text.WordWrap
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: true
                                text: "未执行真实连接测试；启用定义不代表设备在线。"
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

    Dialog {
        id: deleteSourceDialog
        title: "确认删除数据源"
        modal: true
        anchors.centerIn: parent
        standardButtons: Dialog.Yes | Dialog.No
        Text {
            text: {
                let affected = 0
                const all = root.sources || []
                for (let i = 0; i < all.length; ++i) {
                    if (all[i] && all[i].id === root.pendingDeleteSourceId)
                        affected = (all[i].tagMappings || []).length
                }
                return affected > 0
                    ? ("删除当前连接定义？该源配置了 " + affected + " 个 tag 映射；"
                       + "若有图元绑定依赖这些点位，删除将被拒绝并提示先解除绑定。"
                       + "保存工程后才会写入文件。")
                    : "删除当前连接定义？保存工程后才会写入文件。"
            }
            color: HyPrototypeTheme.textPrimary
            wrapMode: Text.WordWrap
        }
        onAccepted: {
            const id = root.pendingDeleteSourceId
            root.pendingDeleteSourceId = ""
            if (id.length > 0) root.removeSource(id)
        }
        onRejected: root.pendingDeleteSourceId = ""
    }
}
