pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../theme" as Theme

// S0 read-only Reference Pump Runner. The controls act on the existing
// MqttDataBridge/IRuntimeMessagingPort, never on a mock tag cache.
// Package admission/activation is owned separately by #1437; reference
// fixture availability must not be mislabeled as production admission.
Item {
    id: root
    signal closeRequested()

    readonly property var tokens: Theme.HyDesignTokens
    property string actionMessage: ""
    property bool connectRequested: false
    property bool selectedPackageMonitoring: false
    readonly property bool activeSessionConnected:
        selectedPackageMonitoring && s0TrialBundle.connected && mqttDataBridge.connected
    property string activePackageDigest: ""
    property url selectedPackageUrl: ""
    property bool restorationRequested: false
    property bool startupResumeAuthorized: false
    property bool quickStartPending: false
    property bool planStartRequested: false
    // Loading the page observes the durable activation state but never starts
    // an MQTT session unless the operator previously opted into auto-resume.
    Component.onCompleted: root.refreshLocalState(true)

    function refreshLocalState(startupCheck) {
        if (!runtimePackageOperator.available) {
            actionMessage = "本地 Runtime 引擎不可用，请使用包含运行引擎的完整安装包。"
            return
        }
        if (runtimePackageOperator.busy)
            return
        // Explicit durable-state reinspection invalidates an existing page
        // session until recover + run-plan re-admit the selected package.
        // Otherwise a failed recovery could leave old MQTT monitoring active.
        if (selectedPackageMonitoring || connectRequested)
            stopConnection(false)
        restorationRequested = true
        startupResumeAuthorized = startupCheck === true
                                  && runtimePackageOperator.autoResumeEnabled
        runtimePackageOperator.inspectEnvironment("local-runtime")
    }

    function beginActivePlan() {
        if (runtimePackageOperator.busy)
            return
        planStartRequested = true
        runtimePackageOperator.loadActivePlan("local-runtime")
    }

    function quickStartReferencePump() {
        if (runtimePackageOperator.busy || quickStartPending)
            return
        if (!runtimePackageOperator.available || !runtimePackageOperator.bundledPumpAvailable
            || !s0TrialBundle.admissible || mqttDataBridge.mockMode) {
            actionMessage = "无法一键启动：本地运行引擎、参考泵包或真实 MQTT 运行能力未就绪。"
            return
        }
        const endpoint = brokerAddress.text.trim()
        if (!validEndpoint(endpoint)) {
            actionMessage = "请先输入有效的现场 Broker 地址，再启动参考泵。"
            return
        }
        // Reuse an unchanged authoritative site configuration. Creating a
        // pointless binding revision would make the active package stale.
        stopConnection(false)
        quickStartPending = true
        if (!runtimePackageOperator.environmentConfigured
            || runtimePackageOperator.configuredEndpoint !== endpoint) {
            actionMessage = "正在保存现场环境..."
            runtimePackageOperator.configureMqtt("local-runtime", endpoint)
        } else if (!runtimePackageOperator.activationUsable
                   || runtimePackageOperator.activePackageId !== "s0-reference-pump") {
            actionMessage = "正在校验和激活内置参考泵运行包..."
            runtimePackageOperator.activateBundledReferencePump("local-runtime")
        } else {
            actionMessage = "正在装配已激活的 S0 运行计划..."
            root.beginActivePlan()
        }
    }

    function validEndpoint(text) {
        // Only the transport scheme supported by the real MQTT adapter.
        // The user explicitly supplies a site-local endpoint; no silent localhost.
        var m = /^tcp:\/\/([A-Za-z0-9_.-]+|\[[0-9a-fA-F:]+\]):([0-9]{1,5})$/.exec(text)
        if (!m)
            return false
        var port = Number(m[2])
        return port > 0 && port <= 65535
    }

    function requestVerifiedSession() {
        const endpoint = brokerAddress.text.trim()
        if (!validEndpoint(endpoint)) {
            actionMessage = "请填写有效的现场 MQTT 地址。"
            return
        }
        if (!runtimePackageOperator.environmentConfigured
            || runtimePackageOperator.configuredEndpoint !== endpoint) {
            actionMessage = "现场 MQTT 地址尚未保存或已修改。请先保存现场环境并重新激活运行包，或使用一键启动参考泵。"
            return
        }
        if (!runtimePackageOperator.activationUsable) {
            actionMessage = "尚无已验证的活动运行包，请先激活参考泵。"
            return
        }
        beginActivePlan()
    }

    function startConnection(plan) {
        // Only an independently approved snapshot and exact site binding may
        // establish an S0 live session; direct URL input is not authorization.
        if (!plan || plan.contract !== "huayan.runtime-s0-execution-plan/1"
            || !plan.packageDigest || !plan.mqttEndpoint) {
            actionMessage = "未取得有效运行计划，拒绝直接连接现场 MQTT。"
            return false
        }
        const endpoint = plan.mqttEndpoint
        if (!s0TrialBundle.admissible) {
            actionMessage = "参考工程不可用，请检查安装包。"
            return false
        }
        if (mqttDataBridge.mockMode) {
            actionMessage = "当前处于仿真模式。真实监测需使用实际 MQTT 连接。"
            return false
        }
        if (!validEndpoint(endpoint)) {
            actionMessage = "请输入有效地址，例如 tcp://192.168.1.10:1883"
            return false
        }

        // Disconnect explicitly before switching sources so last-known samples
        // become stale and never masquerade as values from the new broker.
        mqttDataBridge.disconnectFromBroker()
        // The S0 projection is armed only by this exact approved run-plan,
        // never by generic dashboard MQTT activity or a typed broker URL.
        // Arm only through the Qt/C++ bridge which has received an exact,
        // independently validated run-plan from the Runtime engine.
        if (plan.packageDigest !== runtimePackageOperator.executionPlan.packageDigest
            || plan.bindingDigest !== runtimePackageOperator.executionPlan.bindingDigest
            || plan.mqttEndpoint !== runtimePackageOperator.executionPlan.mqttEndpoint
            || !runtimePackageOperator.beginApprovedMonitoring()) {
            actionMessage = "运行计划已变更或尚未获得 Runtime 引擎授权，拒绝连接。"
            return false
        }
        mqttDataBridge.brokerUrl = endpoint
        connectRequested = true
        actionMessage = "连接请求已提交；等待实际 MQTT 会话反馈。"
        mqttDataBridge.connectToBroker()
        return true
    }

    function stopConnection(userInitiated) {
        // Closing the monitor or pressing Stop revokes this page's one-click
        // chain. In-flight durable engine commits may finish, but no later
        // operation may start MQTT on behalf of a closed page.
        quickStartPending = false
        planStartRequested = false
        restorationRequested = false
        startupResumeAuthorized = false
        selectedPackageMonitoring = false
        activePackageDigest = ""
        s0TrialBundle.stopPackageSession()
        mqttDataBridge.disconnectFromBroker()
        connectRequested = false
        if (userInitiated === true) {
            // An explicit operator stop overrides a previously stored auto-
            // resume preference; later restarts must not reverse the stop.
            runtimePackageOperator.setAutoResumeEnabled(false)
        }
        actionMessage = "已断开；最后观测值仅作为历史值保留。"
    }

    FolderDialog {
        id: packageFolderDialog
        title: "选择包含 manifest.json 的 RuntimePackage 文件夹"
        onAccepted: root.selectedPackageUrl = selectedFolder
    }

    Connections {
        target: runtimePackageOperator
        function onOperationFinished(operation, succeeded) {
            if (operation === "environment") {
                // The source endpoint is a nonsecret, fully resolved Local
                // Runtime setting. Never replace an address being edited.
                if (succeeded && runtimePackageOperator.environmentConfigured
                    && !brokerAddress.editedByUser)
                    brokerAddress.text = runtimePackageOperator.configuredEndpoint
                if (root.restorationRequested) {
                    // One QProcess is the operator's exclusive execution seam.
                    runtimePackageOperator.recover()
                    return
                }
            }
            if (operation === "configure-mqtt") {
                root.actionMessage = succeeded
                    ? "现场环境已保存（修订 " + runtimePackageOperator.environmentRevision
                      + "）。若先前激活过运行包，请重新激活以匹配新环境。"
                    : "保存现场环境失败，请查看下方 Runtime 引擎错误详情。"
            } else if (operation === "activate") {
                root.actionMessage = succeeded
                    ? "运行包已通过准入并激活。下一步点击「开始运行已激活参考泵」。"
                    : "运行包激活失败：请检查包完整性、依赖和已保存的现场环境。"
            } else if (operation === "run-plan" && !succeeded) {
                // A rejected replacement plan revokes the old monitor too.
                // Merely clearing the UI badge would leave a real MQTT session
                // and previously armed S0 bridge alive behind the failure.
                root.stopConnection(false)
                root.actionMessage = "启动被拒绝：运行包或现场环境未通过一致性校验。请重新检查和激活。"
            }
            if (operation === "recover" && root.restorationRequested) {
                root.restorationRequested = false
                const mayAutoResume = root.startupResumeAuthorized
                root.startupResumeAuthorized = false
                if (succeeded && runtimePackageOperator.status === "active_recovered") {
                    root.actionMessage = "已恢复上次激活的 RuntimePackage 记录。"
                    if (mayAutoResume)
                        root.beginActivePlan()
                } else if (runtimePackageOperator.status === "no_active") {
                    root.actionMessage = "当前没有已激活运行包，可先激活内置参考泵。"
                } else {
                    root.actionMessage = "持久化恢复失败，请检查运行包及现场环境版本。"
                }
            }
            if (root.quickStartPending) {
                if (!succeeded) {
                    root.quickStartPending = false
                    return
                }
                if (operation === "configure-mqtt") {
                    root.actionMessage = "现场环境已保存，正在激活参考泵..."
                    runtimePackageOperator.activateBundledReferencePump("local-runtime")
                } else if (operation === "activate") {
                    root.actionMessage = "运行包已激活，正在读取并校验运行计划..."
                    root.beginActivePlan()
                } else if (operation === "run-plan") {
                    // executionPlanReady is a separate authoritative signal
                    // emitted after the successful operation result.
                    root.quickStartPending = false
                }
            }
        }
        function onExecutionPlanReady(plan) {
            if (!root.planStartRequested) return
            root.planStartRequested = false
            // The engine admitted and reconciled this exact immutable snapshot
            // and site binding; the UI starts only its existing real MQTT port.
            // No ProjectDocument or QML-created binding becomes Runtime truth.
            root.selectedPackageMonitoring = false
            root.activePackageDigest = ""
            brokerAddress.text = plan.mqttEndpoint
            if (root.startConnection(plan)) {
                root.selectedPackageMonitoring = true
                root.activePackageDigest = plan.packageDigest
            }
        }
    }

    Connections {
        target: mqttDataBridge
        function onBrokerUrlChanged() {
            // MqttDataBridge is shared with legacy Runtime dashboard consumers.
            // Other pages may not silently retarget a verified S0 run-plan to
            // a different broker while its monitor still claims "connected".
            if (root.selectedPackageMonitoring
                && mqttDataBridge.brokerUrl
                   !== runtimePackageOperator.executionPlan.mqttEndpoint) {
                root.stopConnection(false)
                root.actionMessage = "共享 MQTT 数据源已被修改；参考泵会话已停止，请重新校验运行计划。"
            }
        }
        function onRuntimeConnectionStateChanged(state) {
            if (!root.selectedPackageMonitoring && !root.connectRequested)
                return
            if (mqttDataBridge.connected) {
                root.connectRequested = false
                root.actionMessage = "MQTT 已连接，等待参考泵实时数据。"
                // Store an endpoint hint only after a verified real connection.
                // This does not create or alter a Runtime EnvironmentBindingSet.
                s0TrialBundle.rememberBrokerEndpoint(mqttDataBridge.brokerUrl)
            } else if (state === 4) {
                root.connectRequested = false
                root.actionMessage = "MQTT 连接失败；Runtime 将自动重试，可点击断开停止重试。"
            } else if (state === 1) {
                root.connectRequested = false
                root.actionMessage = mqttDataBridge.reconnectScheduled
                                     ? "连接中断，正在自动重试；已有测量值已标记过期。"
                                     : "MQTT 已断开，已有测量值现为历史值。"
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: root.tokens.pageSurfaceDeep
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.max(480, scroll.availableWidth - 56)
            x: 28
            y: 24
            spacing: 20

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    Text {
                        text: "REFERENCE PUMP  /  S0"
                        color: root.tokens.pageAccentCyan
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Text {
                        text: "参考泵 · 实时运行监测"
                        color: root.tokens.pageTextPrimary
                        font.pixelSize: 25
                        font.bold: true
                    }

                    Text {
                        text: "只读监测 · 4 个测点 · 现场 MQTT 数据源"
                        color: root.tokens.pageTextSecondary
                        font.pixelSize: 13
                    }
                }

                Button {
                    text: "关闭监测"
                    onClicked: root.closeRequested()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: startGuide.implicitHeight + 32
                radius: root.tokens.radiusLg
                color: root.tokens.colorBgPanel
                border.color: root.tokens.colorBorder

                ColumnLayout {
                    id: startGuide
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "首次使用 · 四步启动"
                            color: root.tokens.pageTextPrimary
                            font.bold: true
                            font.pixelSize: 17
                            Layout.fillWidth: true
                        }
                        Button {
                            text: root.quickStartPending ? "启动处理中..." : "一键启动参考泵"
                            enabled: !root.quickStartPending
                                     && runtimePackageOperator.available
                                     && runtimePackageOperator.bundledPumpAvailable
                                     && s0TrialBundle.admissible
                                     && !mqttDataBridge.mockMode
                                     && !runtimePackageOperator.busy
                                     && root.validEndpoint(brokerAddress.text.trim())
                            onClicked: root.quickStartReferencePump()
                        }
                        Button {
                            text: "重新检查本地状态"
                            enabled: runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                                     && !root.quickStartPending
                            onClicked: root.refreshLocalState()
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 16
                        rowSpacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "01  安装就绪"
                                color: root.tokens.pageTextPrimary
                                font.bold: true
                            }
                            Text {
                                text: !runtimePackageOperator.available
                                      ? "缺少本地 Runtime 引擎"
                                      : !runtimePackageOperator.bundledPumpAvailable
                                        ? "缺少内置参考泵运行包"
                                        : !s0TrialBundle.admissible
                                          ? "参考工程未正确加载" : "已发现所需本地组件"
                                color: runtimePackageOperator.available
                                       && runtimePackageOperator.bundledPumpAvailable
                                       && s0TrialBundle.admissible
                                       ? root.tokens.pageSuccess : root.tokens.pageWarning
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "02  现场环境"
                                color: root.tokens.pageTextPrimary
                                font.bold: true
                            }
                            Text {
                                text: runtimePackageOperator.environmentConfigured
                                      ? "已保存环境绑定 · 修订 " +
                                        runtimePackageOperator.environmentRevision
                                      : "尚无已确认的现场配置"
                                color: runtimePackageOperator.environmentConfigured
                                       ? root.tokens.pageSuccess : root.tokens.pageWarning
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "03  激活运行包"
                                color: root.tokens.pageTextPrimary
                                font.bold: true
                            }
                            Text {
                                text: runtimePackageOperator.activationUsable
                                      ? "运行包已激活 · " + runtimePackageOperator.activePackageId
                                      : "尚无可用的已激活运行包"
                                color: runtimePackageOperator.activationUsable
                                       ? root.tokens.pageSuccess : root.tokens.pageTextSecondary
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "04  真实监测"
                                color: root.tokens.pageTextPrimary
                                font.bold: true
                            }
                            Text {
                                text: root.selectedPackageMonitoring
                                      ? (root.activeSessionConnected
                                         ? "所选运行包已连接 MQTT，等待或接收真实样本"
                                         : (mqttDataBridge.reconnectScheduled || root.connectRequested)
                                           ? "所选运行包连接中或自动重试"
                                           : "所选运行包尚未连通现场 MQTT")
                                      : "尚未启动已激活运行包的监测"
                                color: root.selectedPackageMonitoring && root.activeSessionConnected
                                       ? root.tokens.pageSuccess : root.tokens.pageTextSecondary
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "输入现场 MQTT 地址后可一键执行环境保存、运行包激活和监测启动；也可在下方分步操作。已有相同配置和可用激活时会直接复用，不会无故增加环境修订。连接成功仍需收到真实样本才算有实时数据。"
                        color: root.tokens.pageTextMuted
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: connectionPanel.implicitHeight + 36
                radius: root.tokens.radiusLg
                color: root.tokens.colorBgPanel
                border.color: root.tokens.colorBorder

                ColumnLayout {
                    id: connectionPanel
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 18
                    spacing: 14

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "本地 Runtime · MQTT 连接"
                            color: root.tokens.pageTextPrimary
                            font.pixelSize: 16
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            implicitWidth: connectionLabel.implicitWidth + 22
                            implicitHeight: 28
                            radius: 14
                            color: root.activeSessionConnected
                                   ? root.tokens.colorBgPanelAlt : root.tokens.pageSurfaceRaised
                            Text {
                                id: connectionLabel
                                anchors.centerIn: parent
                                text: root.activeSessionConnected ? "● 已连接" :
                                      (root.selectedPackageMonitoring && mqttDataBridge.reconnectScheduled)
                                      ? "○ 重连中" :
                                      root.connectRequested ? "○ 连接中" : "○ 未连接"
                                color: root.activeSessionConnected
                                       ? root.tokens.pageSuccess : root.tokens.pageTextSecondary
                                font.pixelSize: 12
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "输入现场 Broker 地址后连接。监测页不使用默认地址，也不生成模拟测量值。"
                        color: root.tokens.pageTextSecondary
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        TextField {
                            id: brokerAddress
                            property bool editedByUser: false
                            Layout.fillWidth: true
                            Layout.minimumWidth: 220
                            placeholderText: "tcp://192.168.1.10:1883"
                            text: s0TrialBundle.preferredBrokerEndpoint
                            selectByMouse: true
                            color: root.tokens.pageTextPrimary
                            onAccepted: root.requestVerifiedSession()
                            onTextEdited: {
                                editedByUser = true
                                // Manual source changes must not keep the former
                                // immutable package's active-monitoring label.
                                if (root.selectedPackageMonitoring
                                    && text.trim() !==
                                       runtimePackageOperator.executionPlan.mqttEndpoint) {
                                    root.stopConnection(false)
                                    root.actionMessage =
                                        "现场地址已修改，原监测会话已停止。请保存环境并重新校验运行包。"
                                }
                            }
                            background: Rectangle {
                                color: root.tokens.pageSurfaceRaised
                                border.color: brokerAddress.activeFocus
                                              ? root.tokens.pageAccentCyan : root.tokens.colorBorder
                                radius: root.tokens.radiusSm
                            }
                        }

                        Button {
                            text: root.activeSessionConnected ? "重新连接" : "连接"
                            enabled: s0TrialBundle.admissible && runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                            onClicked: root.requestVerifiedSession()
                        }

                        Button {
                            text: "断开"
                            enabled: root.activeSessionConnected || root.connectRequested
                                     || (root.selectedPackageMonitoring
                                         && mqttDataBridge.reconnectScheduled)
                            onClicked: root.stopConnection(true)
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Text {
                            Layout.fillWidth: true
                            text: "上次成功连接的地址仅用于预填。重启后仍需手动连接。"
                            color: root.tokens.pageTextMuted
                            wrapMode: Text.WordWrap
                            font.pixelSize: 11
                        }
                        Button {
                            text: "清除记住地址"
                            enabled: s0TrialBundle.preferredBrokerEndpoint.length > 0
                            onClicked: {
                                s0TrialBundle.forgetBrokerEndpoint()
                                brokerAddress.text = ""
                                root.actionMessage = "已清除本机记住的 MQTT 地址。"
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.actionMessage.length > 0 ? root.actionMessage :
                              "就绪。请填写 MQTT 地址并点击连接。"
                        color: root.tokens.pageAccentSoft
                        wrapMode: Text.WordWrap
                        font.pixelSize: 12
                    }
                }
            }

            // RuntimePackage management is intentionally independent from the
            // reference-pump MQTT connection. Activation is a durable selected
            // artifact, not proof that the application executor has started.
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: packagePanel.implicitHeight + 36
                radius: root.tokens.radiusLg
                color: root.tokens.colorBgPanel
                border.color: root.tokens.colorBorder

                ColumnLayout {
                    id: packagePanel
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 18
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "运行包与现场环境"
                            color: root.tokens.pageTextPrimary
                            font.pixelSize: 16
                            font.bold: true
                        }
                        Text {
                            text: runtimePackageOperator.available ? "本地引擎就绪" : "运行包引擎未安装"
                            color: runtimePackageOperator.available
                                   ? root.tokens.pageSuccess : root.tokens.pageWarning
                            font.pixelSize: 12
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "先保存现场 MQTT 环境，随后激活内置参考泵或选择其他有效运行包；最后点击「开始运行已激活参考泵」。"
                        color: root.tokens.pageTextSecondary
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "运行环境"
                            color: root.tokens.pageTextSecondary
                            font.pixelSize: 12
                        }
                        Text {
                            text: "local-runtime"
                            color: root.tokens.pageTextPrimary
                            font.pixelSize: 13
                            font.bold: true
                            Layout.fillWidth: true
                        }
                        Button {
                            text: "保存现场 MQTT 环境"
                            enabled: runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                                     && root.validEndpoint(brokerAddress.text.trim())
                            onClicked: {
                                root.stopConnection()
                                runtimePackageOperator.configureMqtt(
                                    "local-runtime", brokerAddress.text.trim())
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Text {
                            Layout.fillWidth: true
                            text: root.selectedPackageUrl.toString().length > 0
                                  ? root.selectedPackageUrl.toString()
                                  : "尚未选择 RuntimePackage 文件夹"
                            color: root.tokens.pageTextSecondary
                            elide: Text.ElideMiddle
                            font.pixelSize: 12
                        }
                        Button {
                            text: "激活内置参考泵"
                            enabled: runtimePackageOperator.available
                                     && runtimePackageOperator.bundledPumpAvailable
                                     && !runtimePackageOperator.busy
                            onClicked: {
                                root.stopConnection()
                                runtimePackageOperator.activateBundledReferencePump(
                                    "local-runtime")
                            }
                        }
                        Button {
                            text: "选择运行包"
                            enabled: !runtimePackageOperator.busy
                            onClicked: packageFolderDialog.open()
                        }
                        Button {
                            text: "校验并激活"
                            enabled: runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                                     && root.selectedPackageUrl.toString().length > 0
                            onClicked: {
                                root.stopConnection()
                                runtimePackageOperator.activatePackage(
                                    "local-runtime", root.selectedPackageUrl)
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "读取持久化激活状态"
                            enabled: runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                            onClicked: root.refreshLocalState()
                        }
                        Text {
                            Layout.fillWidth: true
                            text: runtimePackageOperator.busy
                                  ? "正在执行 " + runtimePackageOperator.operation + " ..."
                                  : runtimePackageOperator.status === "activated"
                                    ? "运行包激活记录已提交"
                                    : runtimePackageOperator.status === "active_recovered"
                                      ? "已恢复激活记录"
                                      : runtimePackageOperator.status === "plan_ready"
                                      ? "S0 运行计划已校验，正在连接现场数据源"
                                    : runtimePackageOperator.status === "environment_saved"
                                        ? "现场环境已保存"
                                        : runtimePackageOperator.status === "runtime_root_busy"
                                          ? "本机 Runtime 正被另一进程操作"
                                        : runtimePackageOperator.status === "runtime_root_lock_failed"
                                          ? "Runtime 数据根独占锁不可用"
                                        : runtimePackageOperator.status === "idle"
                                          ? "待操作" : runtimePackageOperator.status
                            color: runtimePackageOperator.status === "activated"
                                   || runtimePackageOperator.status === "active_recovered"
                                   || runtimePackageOperator.status === "environment_saved"
                                   ? root.tokens.pageSuccess : root.tokens.pageTextSecondary
                            font.pixelSize: 12
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: runtimePackageOperator.detail.length > 0
                        text: runtimePackageOperator.detail
                        color: root.tokens.pageAccentSoft
                        wrapMode: Text.WrapAnywhere
                        font.pixelSize: 11
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "开始运行已激活参考泵"
                            enabled: runtimePackageOperator.available
                                     && !runtimePackageOperator.busy
                                     && s0TrialBundle.admissible
                            onClicked: root.beginActivePlan()
                        }
                        Text {
                            Layout.fillWidth: true
                            text: root.selectedPackageMonitoring
                                  ? (root.activeSessionConnected
                                     ? "已接入所选运行包的现场监测会话"
                                     : "已装配运行计划，正在等待 MQTT 连接")
                                  : "未启动所选运行包的监测会话"
                            color: root.selectedPackageMonitoring && root.activeSessionConnected
                                   ? root.tokens.pageSuccess : root.tokens.pageTextSecondary
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: root.selectedPackageMonitoring
                        text: "活动包摘要: " + root.activePackageDigest
                        color: root.tokens.pageTextMuted
                        font.pixelSize: 10
                        elide: Text.ElideMiddle
                    }

                    CheckBox {
                        id: autoResumeCheckbox
                        text: "下次打开 Runtime 时自动恢复只读参考泵监测"
                        checked: runtimePackageOperator.autoResumeEnabled
                        enabled: runtimePackageOperator.available
                        onToggled: runtimePackageOperator.setAutoResumeEnabled(checked)
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "默认关闭自动连接。勾选后，启动时先重新校验已激活包及环境版本，只有生成有效运行计划才连接现场 MQTT。"
                        color: root.tokens.pageTextMuted
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "只有已校验的非空 S0 RuntimeSnapshot 和匹配现场绑定才可开始运行；连接成功后，仍需收到真实样本才显示实时值。"
                        color: root.tokens.pageWarningSoft
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: "实时测点"
                    color: root.tokens.pageTextPrimary
                    font.bold: true
                    font.pixelSize: 18
                    Layout.fillWidth: true
                }
                Text {
                    text: s0TrialBundle.admissible ? "参考工程已加载" : "参考工程不可用"
                    color: s0TrialBundle.admissible
                           ? root.tokens.pageSuccessSoft : root.tokens.pageDangerSoft
                    font.pixelSize: 12
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: s0TrialBundle.metricsView

                    delegate: Rectangle {
                        id: metricCard
                        required property var modelData
                        property var metric: modelData
                        Layout.fillWidth: true
                        Layout.minimumWidth: 210
                        implicitHeight: 185
                        radius: root.tokens.radiusLg
                        color: root.tokens.colorBgPanel
                        border.color: root.tokens.colorBorder

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 18
                            spacing: 9

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: metricCard.metric.description || metricCard.metric.tagName
                                    color: root.tokens.pageTextSecondary
                                    font.pixelSize: 14
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: metricCard.metric.freshness === "fresh" ? "实时" :
                                          metricCard.metric.freshness === "stale" ? "已过期" : "无数据"
                                    color: metricCard.metric.freshness === "fresh"
                                           ? root.tokens.pageSuccess :
                                           metricCard.metric.freshness === "stale"
                                           ? root.tokens.pageWarning : root.tokens.pageTextMuted
                                    font.pixelSize: 12
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: metricCard.metric.freshness === "no-data"
                                          || metricCard.metric.value === "--" ? "--" :
                                          metricCard.metric.dataType === "bool"
                                          ? (metricCard.metric.tagName === "pump.running"
                                             ? (metricCard.metric.value === "true" ? "运行" : "停止")
                                             : (metricCard.metric.value === "true" ? "故障" : "正常"))
                                          : metricCard.metric.value
                                    color: metricCard.metric.freshness !== "fresh"
                                           ? root.tokens.pageTextMuted : root.tokens.pageTextPrimary
                                    font.pixelSize: 30
                                    font.bold: true
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: metricCard.metric.unit || ""
                                    color: root.tokens.pageTextSecondary
                                    font.pixelSize: 14
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "样本质量"
                                    color: root.tokens.pageTextMuted
                                    font.pixelSize: 11
                                }
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignRight
                                    text: metricCard.metric.sampleQuality === "good" ? "Good" :
                                          metricCard.metric.sampleQuality === "bad" ? "Bad" :
                                          metricCard.metric.sampleQuality === "uncertain" ? "Uncertain" : "Unknown"
                                    color: metricCard.metric.sampleQuality === "good"
                                           ? root.tokens.pageSuccess :
                                           metricCard.metric.sampleQuality === "bad"
                                           ? root.tokens.pageDangerSoft :
                                           metricCard.metric.sampleQuality === "uncertain"
                                           ? root.tokens.pageWarning : root.tokens.pageTextMuted
                                    font.pixelSize: 11
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: metricCard.metric.tagName
                                color: root.tokens.pageTextMuted
                                font.pixelSize: 11
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.activeSessionConnected
                      ? "已连接不等于已有实时测量。测点收到真实样本且未过期才显示实时；Uncertain 会独立标明样本质量。"
                      : "未连接时不显示模拟值；如果曾接收到数据，断线后保留最后值并明确标记为已过期。"
                color: root.tokens.pageTextSecondary
                wrapMode: Text.WordWrap
                font.pixelSize: 12
            }

            Item {
                Layout.fillWidth: true
                implicitHeight: 20
            }
        }
    }
}
