pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 功能块属性编辑面板
///
/// 显示当前选中 FB 的详细信息及可编辑属性。
/// 左侧显示端口列表（事件输入/输出，数据输入/输出），
/// 右侧显示选中端口的详细参数。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    // ── Properties ──
    property string selectedFBName: ""
    property var selectedFBDataInputs: []
    property var selectedFBDataOutputs: []
    property var selectedFBEventInputs: []
    property var selectedFBEventOutputs: []
    property var controller: null

    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.pageSurfaceDeep
    property color panelSoftColor: tokens.shadowColorBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color accentSoftColor: tokens.colorBgPanelAlt
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color highlightColor: tokens.colorAccent
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    // ── Validators for data value editing ──
    property IntValidator intValidator: IntValidator {
        bottom: -2147483647
        top: 2147483647
    }
    property DoubleValidator doubleValidator: DoubleValidator {
        bottom: -999999999.0
        top: 999999999.0
        decimals: 6
        notation: DoubleValidator.StandardNotation
    }

    color: panelColor
    border.width: 1
    border.color: borderColor
    radius: 8

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // Header
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            color: panelAltColor
            radius: 6
            border.width: 1
            border.color: borderColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Text {
                    text: "⚙"
                    color: accentColor
                    font.pixelSize: 14
                }

                Text {
                    text: root.selectedFBName.length > 0 ? root.selectedFBName : "未选择功能块"
                    color: root.selectedFBName.length > 0 ? inkColor : mutedInkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: root.headingFontFamily
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }
        }

        // Tab bar for port categories
        TabBar {
            id: portTabBar
            Layout.fillWidth: true
            visible: root.selectedFBName.length > 0
            implicitHeight: 28
            background: Rectangle {
                color: "transparent"
            }

            TabButton {
                text: "事件入"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "事件出"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "数据入"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "数据出"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 60
                implicitHeight: 26
                background: Rectangle {
                    color: parent.checked ? root.accentSoftColor : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.checked ? root.accentColor : root.mutedInkColor
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Port list content area
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.selectedFBName.length > 0

            StackLayout {
                anchors.fill: parent
                currentIndex: portTabBar.currentIndex

                // Tab 0: Event Inputs
                Item {
                    clip: true
                    ListView {
                        anchors.fill: parent
                        anchors.margins: 8
                        model: root.selectedFBEventInputs || []
                        delegate: Rectangle {
                            width: parent ? parent.width : 200
                            height: 32
                            color: "transparent"
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                x: 8
                                text: modelData.name || modelData
                                color: root.inkColor
                                font.pixelSize: 12
                                font.family: root.monoFontFamily
                            }
                        }
                    }
                }

                // Tab 1: Event Outputs
                Item {
                    clip: true
                    ListView {
                        anchors.fill: parent
                        anchors.margins: 8
                        model: root.selectedFBEventOutputs || []
                        delegate: Rectangle {
                            width: parent ? parent.width : 200
                            height: 32
                            color: "transparent"
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                x: 8
                                text: modelData.name || modelData
                                color: root.inkColor
                                font.pixelSize: 12
                                font.family: root.monoFontFamily
                            }
                        }
                    }
                }

                // Tab 2: Data Inputs
                ListView {
                    id: dataInputList
                    model: root.selectedFBDataInputs
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 36
                        color: panelAltColor
                        radius: 4
                        border.width: 1
                        border.color: borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: modelData.name || ""
                                    color: inkColor
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: modelData.comment || ""
                                    color: mutedInkColor
                                    font.pixelSize: 9
                                    font.family: root.bodyFontFamily
                                    elide: Text.ElideRight
                                }
                            }

                            TextField {
                                id: dataInField
                                text: modelData.defaultValue !== undefined && modelData.defaultValue !== null
                                      ? String(modelData.defaultValue) : ""
                                color: accentColor
                                font.pixelSize: 10
                                font.family: root.monoFontFamily
                                horizontalAlignment: TextField.AlignRight
                                implicitWidth: 80
                                padding: 4
                                leftPadding: 6
                                rightPadding: 6
                                background: Rectangle {
                                    color: panelSoftColor
                                    radius: 3
                                    border.width: 1
                                    border.color: borderColor
                                }
                                validator: {
                                    if (modelData.dataType === "int")
                                        return root.intValidator
                                    if (modelData.dataType === "double"
                                        || modelData.dataType === "real"
                                        || modelData.dataType === "float")
                                        return root.doubleValidator
                                    return null
                                }
                                onEditingFinished: {
                                    var typedVal = dataInField.text
                                    var dt = modelData.dataType || ""
                                    if (dt === "int") {
                                        typedVal = parseInt(dataInField.text, 10)
                                        if (isNaN(typedVal)) typedVal = 0
                                    } else if (dt === "double" || dt === "real" || dt === "float") {
                                        typedVal = parseFloat(dataInField.text)
                                        if (isNaN(typedVal)) typedVal = 0.0
                                    } else if (dt === "bool") {
                                        typedVal = (dataInField.text.toLowerCase() === "true"
                                                    || dataInField.text === "1")
                                    }
                                    modelData.defaultValue = typedVal
                                    if (root.controller && root.controller.runValidation)
                                        root.controller.runValidation()
                                }
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }

                // Tab 3: Data Outputs
                ListView {
                    id: dataOutputList
                    model: root.selectedFBDataOutputs
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 36
                        color: panelAltColor
                        radius: 4
                        border.width: 1
                        border.color: borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: modelData.name || ""
                                    color: inkColor
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: root.bodyFontFamily
                                }

                                Text {
                                    text: modelData.comment || ""
                                    color: mutedInkColor
                                    font.pixelSize: 9
                                    font.family: root.bodyFontFamily
                                    elide: Text.ElideRight
                                }
                            }

                            TextField {
                                id: dataOutField
                                text: modelData.defaultValue !== undefined && modelData.defaultValue !== null
                                      ? String(modelData.defaultValue) : ""
                                color: highlightColor
                                font.pixelSize: 10
                                font.family: root.monoFontFamily
                                horizontalAlignment: TextField.AlignRight
                                implicitWidth: 80
                                padding: 4
                                leftPadding: 6
                                rightPadding: 6
                                background: Rectangle {
                                    color: panelSoftColor
                                    radius: 3
                                    border.width: 1
                                    border.color: borderColor
                                }
                                validator: {
                                    if (modelData.dataType === "int")
                                        return root.intValidator
                                    if (modelData.dataType === "double"
                                        || modelData.dataType === "real"
                                        || modelData.dataType === "float")
                                        return root.doubleValidator
                                    return null
                                }
                                onEditingFinished: {
                                    var typedVal = dataOutField.text
                                    var dt = modelData.dataType || ""
                                    if (dt === "int") {
                                        typedVal = parseInt(dataOutField.text, 10)
                                        if (isNaN(typedVal)) typedVal = 0
                                    } else if (dt === "double" || dt === "real" || dt === "float") {
                                        typedVal = parseFloat(dataOutField.text)
                                        if (isNaN(typedVal)) typedVal = 0.0
                                    } else if (dt === "bool") {
                                        typedVal = (dataOutField.text.toLowerCase() === "true"
                                                    || dataOutField.text === "1")
                                    }
                                    modelData.defaultValue = typedVal
                                    if (root.controller && root.controller.runValidation)
                                        root.controller.runValidation()
                                }
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }
            }
        }

        // Placeholder when no FB selected
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.selectedFBName.length === 0
            color: "transparent"

            Column {
                anchors.centerIn: parent
                spacing: 8

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "◈"
                    color: mutedInkColor
                    font.pixelSize: 28
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "在设备树中选择一个功能块"
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.bodyFontFamily
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "以查看和编辑属性"
                    color: mutedInkColor
                    font.pixelSize: 10
                    font.family: root.bodyFontFamily
                }
            }
        }
    }
}
