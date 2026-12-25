pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 验证错误/警告/信息面板
///
/// 显示 Validator 运行后的所有验证结果，按严重程度分栏显示。
/// 支持一键重新验证和清除结果。
import Huayan.DesignSystem 1.0
Rectangle {
    // #1177 配色收敛：原直接引用 Runtime 深色令牌层（深蓝），与已冻结的
    // 浅色 DesignSystem 割裂。Runtime 主令牌层不可改，故在组件内做浅色门面：
    // 保留既有键名，值全部来自唯一事实源 HyTokens。
    property var tokens: ({
        colorAccent: HyTokens.brandPrimary,
        colorBgBase: HyTokens.surfaceCanvas,
        colorBgPanelAlt: HyTokens.surfacePanelAlt,
        pageAccentStrong: HyTokens.brandPrimaryHover,
        pageDangerSoft: HyTokens.stateCritical,
        pageSurfaceAlarmDeep: HyTokens.stateCritical,
        pageSurfaceDeep: HyTokens.surfacePanel,
        pageSurfacePanelRaised: HyTokens.borderSubtle,
        pageSurfaceRaised: HyTokens.surfacePanelAlt,
        pageSurfaceWarnDeep: HyTokens.stateWarning,
        pageTextPrimary: HyTokens.textPrimary,
        pageTextSecondary: HyTokens.textSecondary,
        pageWarning: HyTokens.stateWarning
    })
    id: root

    // ── Properties ──
    property var controller: null
    // Empty result after a completed validation is not "never validated".
    readonly property bool validationRan: root.controller ? !!root.controller.validationRan : false

    // Validation results from controller (bound when a controller is wired; falls back to empty).
    // Handles both property (array, live) and legacy function controllers (device-model editor stub).
    property var validationErrors: root.controller
        ? (typeof root.controller.validationErrors === "function"
            ? root.controller.validationErrors() : root.controller.validationErrors)
        : []
    property var validationWarnings: root.controller
        ? (typeof root.controller.validationWarnings === "function"
            ? root.controller.validationWarnings() : root.controller.validationWarnings)
        : []
    property var validationInfos: root.controller
        ? (typeof root.controller.validationInfos === "function"
            ? root.controller.validationInfos() : root.controller.validationInfos)
        : []

    function canLocate(issue) {
        return !!(root.controller && typeof root.controller.canLocateIssue === "function"
            && root.controller.canLocateIssue(issue))
    }
    function locateLabel(issue) {
        return root.canLocate(issue) ? "↩ " + root.controller.issueLocationLabel(issue) : ""
    }

    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.pageSurfaceDeep
    property color panelSoftColor: tokens.pageSurfaceRaised
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color accentSoftColor: tokens.colorBgPanelAlt
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color highlightColor: tokens.colorAccent
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    color: panelColor
    border.width: 1
    border.color: borderColor
    radius: 8

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // Toolbar
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "✓ 验证"
                color: inkColor
                font.pixelSize: 13
                font.bold: true
                font.family: root.headingFontFamily
            }

            Text {
                text: {
                    var e = root.validationErrors.length
                    var w = root.validationWarnings.length
                    var i = root.validationInfos.length
                    return e + " 错误  |  " + w + " 警告  |  " + i + " 信息"
                }
                color: root.validationErrors.length > 0 ? tokens.pageDangerSoft : mutedInkColor
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            Button {
                id: runValidationButton
                text: "⟳ 运行验证"
                flat: true
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitHeight: 26
                background: Rectangle {
                    color: runValidationButton.hovered
                           ? Qt.darker(root.accentSoftColor, 1.1)
                           : root.accentSoftColor
                    radius: 4
                    border.width: 1
                    border.color: root.accentColor
                }
                contentItem: Text {
                    text: runValidationButton.text
                    color: root.accentColor
                    font: runValidationButton.font
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.controller) {
                        root.controller.runValidation()
                    }
                }
            }
        }

        // Tab bar for severity filter
        TabBar {
            id: severityTabBar
            Layout.fillWidth: true
            implicitHeight: 26
            background: Rectangle {
                color: "transparent"
            }

            TabButton {
                id: errorsTab
                text: "错误"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 56
                implicitHeight: 24
                background: Rectangle {
                    // #1177 G4/validation：0 错误时用中性浅面，仅 ≥1 错误才红色，避免「错误(0)」红条误导。
                    color: errorsTab.checked
                        ? (root.validationErrors.length > 0 ? tokens.pageSurfaceAlarmDeep : tokens.pageSurfaceRaised)
                        : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: errorsTab.text + " (" + root.validationErrors.length + ")"
                    color: errorsTab.checked
                        ? (root.validationErrors.length > 0 ? HyTokens.textOnAccent : root.mutedInkColor)
                        : root.mutedInkColor
                    font: errorsTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                id: warningsTab
                text: "警告"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 56
                implicitHeight: 24
                background: Rectangle {
                    // #1177 G4/validation：0 警告时中性，仅 ≥1 警告才琥珀色。
                    color: warningsTab.checked
                        ? (root.validationWarnings.length > 0 ? tokens.pageSurfaceWarnDeep : tokens.pageSurfaceRaised)
                        : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: warningsTab.text + " (" + root.validationWarnings.length + ")"
                    color: warningsTab.checked
                        ? (root.validationWarnings.length > 0 ? HyTokens.textOnAccent : root.mutedInkColor)
                        : root.mutedInkColor
                    font: warningsTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                id: infosTab
                text: "信息"
                font.pixelSize: 10
                font.family: root.bodyFontFamily
                implicitWidth: 56
                implicitHeight: 24
                background: Rectangle {
                    color: infosTab.checked ? tokens.pageSurfaceRaised : "transparent"
                    radius: 4
                }
                contentItem: Text {
                    text: infosTab.text + " (" + root.validationInfos.length + ")"
                    color: infosTab.checked ? root.highlightColor : root.mutedInkColor
                    font: infosTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Issue list
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StackLayout {
                anchors.fill: parent
                currentIndex: severityTabBar.currentIndex

                // Errors
                ListView {
                    id: errorList
                    model: root.validationErrors
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        id: errorRow
                        required property var modelData
                        readonly property bool sourceConflict: modelData.code === "PRESENTATION_BINDING_SOURCE_CONFLICT"
                        width: ListView.view.width
                        implicitHeight: errorRow.sourceConflict ? 74 : 48
                        color: tokens.pageSurfaceDeep
                        radius: 4
                        border.width: 1
                        border.color: tokens.pageSurfaceAlarmDeep

                        MouseArea {
                            anchors.fill: parent
                            enabled: root.canLocate(modelData)
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: root.controller.jumpToIssue(modelData)
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 2

                            Text {
                                text: modelData.message || ""
                                color: tokens.pageDangerSoft
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Text {
                                text: root.locateLabel(modelData)
                                color: root.accentColor
                                font.pixelSize: 9
                                font.family: root.bodyFontFamily
                                visible: root.canLocate(modelData) && !errorRow.sourceConflict
                                Layout.fillWidth: true
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                visible: errorRow.sourceConflict
                                spacing: 6
                                Button {
                                    objectName: "conflictKeepTagButton"
                                    text: "保留点位绑定"
                                    font.pixelSize: 10
                                    Layout.preferredWidth: 96
                                    Layout.preferredHeight: 22
                                    onClicked: {
                                        if (root.controller && root.controller.resolveBindingSourceConflict)
                                            root.controller.resolveBindingSourceConflict(modelData, "keepTag")
                                    }
                                }
                                Button {
                                    objectName: "conflictKeepMemberButton"
                                    text: "保留成员引用"
                                    font.pixelSize: 10
                                    Layout.preferredWidth: 96
                                    Layout.preferredHeight: 22
                                    onClicked: {
                                        if (root.controller && root.controller.resolveBindingSourceConflict)
                                            root.controller.resolveBindingSourceConflict(modelData, "keepMember")
                                    }
                                }
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }

                // Warnings
                ListView {
                    id: warningList
                    model: root.validationWarnings
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 48
                        color: tokens.pageSurfaceDeep
                        radius: 4
                        border.width: 1
                        border.color: tokens.pageSurfaceWarnDeep

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 2

                            Text {
                                text: modelData.message || ""
                                color: tokens.pageWarning
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Text {
                                text: root.locateLabel(modelData)
                                color: root.accentColor
                                font.pixelSize: 9
                                font.family: root.bodyFontFamily
                                visible: root.canLocate(modelData)
                                Layout.fillWidth: true
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: root.canLocate(modelData)
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: root.controller.jumpToIssue(modelData)
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }

                // Info
                ListView {
                    id: infoList
                    model: root.validationInfos
                    spacing: 4
                    clip: true

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: 48
                        color: tokens.colorBgBase
                        radius: 4
                        border.width: 1
                        border.color: tokens.pageSurfacePanelRaised

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 2

                            Text {
                                text: modelData.message || ""
                                color: root.highlightColor
                                font.pixelSize: 11
                                font.family: root.bodyFontFamily
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Text {
                                text: root.locateLabel(modelData)
                                color: root.accentColor
                                font.pixelSize: 9
                                font.family: root.bodyFontFamily
                                visible: root.canLocate(modelData)
                                Layout.fillWidth: true
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: root.canLocate(modelData)
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: root.controller.jumpToIssue(modelData)
                        }
                    }

                    ScrollBar.vertical: ScrollBar {
                        active: true
                        policy: ScrollBar.AsNeeded
                    }
                }
            }

            // Empty selected tab must not hide real issues in other severities.
            // Keep the guidance outside StackLayout: StackLayout would hide every
            // non-current child and make an empty-severity hint invisible.
            Column {
                objectName: "validationSeverityEmptyHint"
                anchors.centerIn: parent
                z: 1
                spacing: 8
                visible: (root.validationErrors.length + root.validationWarnings.length
                          + root.validationInfos.length) > 0
                         && ((severityTabBar.currentIndex === 0 && root.validationErrors.length === 0)
                             || (severityTabBar.currentIndex === 1 && root.validationWarnings.length === 0)
                             || (severityTabBar.currentIndex === 2 && root.validationInfos.length === 0))
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: severityTabBar.currentIndex === 0 ? "本次验证没有错误"
                          : severityTabBar.currentIndex === 1 ? "本次验证没有警告"
                          : "本次验证没有信息项"
                    color: root.inkColor
                    font.pixelSize: 15
                    font.bold: true
                    font.family: root.headingFontFamily
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "其他结果：" + root.validationErrors.length + " 错误、"
                          + root.validationWarnings.length + " 警告、"
                          + root.validationInfos.length + " 信息。请选择上方标签查看。"
                    color: root.mutedInkColor
                    font.pixelSize: 12
                    font.family: root.bodyFontFamily
                }
            }
        }

        // Placeholder when no validation has been run
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.validationErrors.length === 0
                     && root.validationWarnings.length === 0
                     && root.validationInfos.length === 0
            color: "transparent"

            Column {
                anchors.centerIn: parent
                spacing: 6

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "◎"
                    color: mutedInkColor
                    font.pixelSize: 24
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    objectName: "validationEmptyResultMessage"
                    text: root.validationRan ? "验证完成：未发现问题" : "尚未运行验证"
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.bodyFontFamily
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.validationRan ? "当前工程没有错误、警告或信息项。"
                          : "点击「运行验证」检查当前工程"
                    color: mutedInkColor
                    font.pixelSize: 10
                    font.family: root.bodyFontFamily
                }
            }
        }
    }
}
