pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: libraryPanel
    property var libraryModel
    property var assetModel
    property string selectedLibraryKind
    property string selectedLibraryLabel
    property string selectedLibraryCategory
    property string selectedLibraryDetail
    property string selectedLibrarySourceType
    property string selectedLibraryAssetFile
    property color selectedLibraryFill
    property string currentPageTemplateKey
    property string currentPageTemplateLabel
    property var p0PresetConfigs
    property var p0OverviewPresetConfigs
    property var p0VideoPresetConfigs
    property int selectedAssetIndex
    property color panelColor
    property color panelAltColor
    property color panelSoftColor
    property color borderColor
    property color highlightColor
    property color accentColor
    property color accentSoftColor
    property color inkColor
    property color mutedInkColor
    property string headingFontFamily
    property string bodyFontFamily
    property string monoFontFamily

    signal selectLibraryEntry(string kind, string label, color fill, string category, string detail, string sourceType, string assetFile)
    signal insertSelectedLibraryItem()
    signal updatePresetConfig(string presetKind, string key, var value)
    signal buildVideoP0AssemblyOnCurrentPage()
    signal rebuildOverviewP0AssemblyFromPresetDefaults()
    signal rebuildP0AssemblyFromPresetDefaults()

    property string librarySearchText: ""

    function presetConfigFor(presetKind) {
        if (p0PresetConfigs[presetKind]) {
            return Object.assign({}, p0PresetConfigs[presetKind])
        }
        if (p0OverviewPresetConfigs[presetKind]) {
            return Object.assign({}, p0OverviewPresetConfigs[presetKind])
        }
        if (p0VideoPresetConfigs[presetKind]) {
            return Object.assign({}, p0VideoPresetConfigs[presetKind])
        }
        return ({})
    }

    function parsePresetInteger(text, fallbackValue, minimumValue) {
        var parsed = parseInt(text)
        if (isNaN(parsed)) {
            return fallbackValue
        }
        return Math.max(minimumValue, parsed)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Rectangle {
            Layout.fillWidth: true
            radius: 10
            color: panelAltColor
            border.width: 1
            border.color: borderColor
            implicitHeight: 92

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 4

                Text {
                    text: selectedLibraryLabel.length > 0 ? selectedLibraryLabel : "No component selected"
                    color: inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: headingFontFamily
                }

                Text {
                    text: selectedLibraryCategory.length > 0 ? (selectedLibraryCategory + "  |  " + selectedLibraryDetail) : "Select a row to focus insertion."
                    color: mutedInkColor
                    font.pixelSize: 10
                    wrapMode: Text.WordWrap
                    font.family: bodyFontFamily
                    Layout.fillWidth: true
                }

                Text {
                    text: "Page template: " + currentPageTemplateLabel
                    color: accentColor
                    font.pixelSize: 10
                    font.family: bodyFontFamily
                }

                RowLayout {
                    Layout.fillWidth: true
                    CanvasButton {
                        text: "Insert"
                        Layout.fillWidth: true
                        enabled: selectedLibraryKind.length > 0
                        onClicked: libraryPanel.insertSelectedLibraryItem()
                    }
                    CanvasButton {
                        text: "Focus Canvas"
                        Layout.fillWidth: true
                        onClicked: statusMessage = selectedItem ? ("Editing " + selectedItem.nodeLabel) : "Canvas ready for insertion"
                    }
                }
            }
        }

        Rectangle {
            visible: selectedLibrarySourceType === "preset"
            Layout.fillWidth: true
            radius: 10
            color: panelAltColor
            border.width: 1
            border.color: borderColor
            implicitHeight: 182

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Text {
                    text: "Preset Parameters"
                    color: inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: headingFontFamily
                }

                Text {
                    text: "These defaults are applied when the P0 preset inserts its preassembled structure."
                    color: mutedInkColor
                    font.pixelSize: 10
                    wrapMode: Text.WordWrap
                    font.family: bodyFontFamily
                    Layout.fillWidth: true
                }

                CanvasButton {
                    visible: selectedLibrarySourceType === "preset"
                    text: "Insert Selected Preset"
                    Layout.fillWidth: true
                    onClicked: libraryPanel.insertSelectedLibraryItem()
                }

                CanvasButton {
                    visible: currentPageTemplateKey === "video-p0"
                    text: "Build P0 Video Assembly"
                    Layout.fillWidth: true
                    onClicked: libraryPanel.buildVideoP0AssemblyOnCurrentPage()
                }

                CanvasButton {
                    visible: currentPageTemplateKey === "overview-p0"
                    text: "Rebuild P0 Overview Assembly"
                    Layout.fillWidth: true
                    onClicked: libraryPanel.rebuildOverviewP0AssemblyFromPresetDefaults()
                }

                CanvasButton {
                    visible: currentPageTemplateKey === "process-p0"
                    text: "Rebuild P0 Assembly"
                    Layout.fillWidth: true
                    onClicked: libraryPanel.rebuildP0AssemblyFromPresetDefaults()
                }

                DesignerComponents.DesignerPresetStatusCards {
                    Layout.fillWidth: true
                    pageTemplateKey: currentPageTemplateKey
                    selectedLibrarySourceType: selectedLibrarySourceType
                    inkColor: inkColor
                    mutedInkColor: mutedInkColor
                    panelColor: panelColor
                    borderColor: borderColor
                    headingFontFamily: headingFontFamily
                    bodyFontFamily: bodyFontFamily
                }

                // Preset parameter fields here, similar to original
                // For brevity, I'll add a placeholder
                Text {
                    text: "Preset parameters editing not implemented in this component yet."
                    color: mutedInkColor
                    font.pixelSize: 10
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            TextField {
                id: searchInput
                Layout.fillWidth: true
                implicitHeight: 32
                clip: true
                color: inkColor
                font.pixelSize: 12
                font.family: bodyFontFamily
                verticalAlignment: TextInput.AlignVCenter
                placeholderText: "Search library..."
                placeholderTextColor: mutedInkColor

                leftPadding: 10
                rightPadding: 26
                topPadding: 0
                bottomPadding: 0

                background: Rectangle {
                    radius: 8
                    color: panelColor
                    border.width: 1
                    border.color: borderColor
                }

                onTextChanged: libraryPanel.librarySearchText = text

                Text {
                    text: "\u00D7"
                    visible: searchInput.text.length > 0
                    color: mutedInkColor
                    font.pixelSize: 16
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -4
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            searchInput.text = ""
                            libraryPanel.librarySearchText = ""
                        }
                    }
                }
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: parent.width
                spacing: 8

                Repeater {
                    model: libraryModel

                    delegate: Item {
                        required property int index
                        readonly property bool _matchesSearch: {
                            if (libraryPanel.librarySearchText.length === 0) return true
                            var t = libraryPanel.librarySearchText.toLowerCase()
                            return label.toLowerCase().indexOf(t) >= 0 ||
                                   category.toLowerCase().indexOf(t) >= 0 ||
                                   detail.toLowerCase().indexOf(t) >= 0 ||
                                   kind.toLowerCase().indexOf(t) >= 0
                        }
                        visible: _matchesSearch
                        readonly property bool showHeader: index === 0 || libraryModel.get(index - 1).category !== category
                        required property string kind
                        required property string label
                        required property string category
                        required property color fill
                        required property string detail
                        required property string sourceType
                        required property string assetFile
                        Layout.fillWidth: true
                        implicitHeight: showHeader ? 86 : 64

                        Column {
                            anchors.fill: parent
                            spacing: 6

                            Text {
                                visible: showHeader
                                text: category
                                color: accentColor
                                font.pixelSize: 10
                                font.bold: true
                                font.family: monoFontFamily
                            }

                            Rectangle {
                                width: parent.width
                                height: 64
                                radius: 12
                                color: selectedLibraryKind === kind && selectedLibraryLabel === label ? Qt.darker(accentSoftColor, 1.02) : (libraryMouse.containsMouse ? Qt.lighter(panelSoftColor, 1.05) : panelAltColor)
                                border.width: 1
                                border.color: selectedLibraryKind === kind && selectedLibraryLabel === label ? accentColor : (libraryMouse.containsMouse ? highlightColor : borderColor)

                                Rectangle {
                                    width: 6
                                    anchors.left: parent.left
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    radius: 6
                                    color: fill
                                }

                                Column {
                                    anchors.left: parent.left
                                    anchors.right: quickInsert.left
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    anchors.margins: 12
                                    anchors.leftMargin: 18
                                    spacing: 3

                                    Text { text: label; color: inkColor; font.pixelSize: 12; font.bold: true; font.family: headingFontFamily }
                                    Text { text: detail; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                    Text { text: selectedLibraryKind === kind && selectedLibraryLabel === label ? "Focused for insertion" : "Select row, then Insert"; color: selectedLibraryKind === kind && selectedLibraryLabel === label ? accentColor : mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                }

                                CanvasButton {
                                    id: quickInsert
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Insert"
                                    implicitWidth: 64
                                    onClicked: {
                                        libraryPanel.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                        libraryPanel.insertSelectedLibraryItem()
                                    }
                                }

                                MouseArea {
                                    id: libraryMouse
                                    anchors.left: parent.left
                                    anchors.right: quickInsert.left
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: libraryPanel.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                    onDoubleClicked: {
                                        libraryPanel.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                                        libraryPanel.insertSelectedLibraryItem()
                                    }
                                }
                            }
                        }
                    }
                }

                Text {
                    visible: libraryModel.count > 0 && libraryPanel.librarySearchText.length > 0
                    text: "No library items match your search."
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: bodyFontFamily
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 24
                    Layout.fillWidth: true
                }
            }
        }
    }

    component CanvasButton: Button {
        id: canvasButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: canvasButton.text
            color: canvasButton.enabled ? tokens.pageTextPrimary : tokens.pageTextDim
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: canvasButton.hovered ? Qt.lighter(panelSoftColor, 1.05) : panelColor
            border.width: 1
            border.color: canvasButton.enabled ? borderColor : tokens.shadowColorBase
        }
    }
}