pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

Item {
    id: propertiesPanel
    property var selectedItem
    property var selectedComponentMetadata
    property var selectedEditableMetadataFields
    property color panelColor
    property color panelAltColor
    property color borderColor
    property color inkColor
    property color mutedInkColor
    property color accentColor
    property color highlightColor
    property string headingFontFamily
    property string bodyFontFamily

    signal updateSelectedMetadataProperty(string fieldName, string fieldType, var rawValue, var fallbackValue)
    signal selectedItemLabelChanged(string label)

    function parseWholeNumber(text, fallbackValue) {
        var parsed = parseInt(text, 10)
        return isNaN(parsed) ? fallbackValue : parsed
    }

    function metadataDisplayLabel(fieldName) {
        var labels = ({
            "title": "标题",
            "label": "标签",
            "statusText": "状态文本",
            "subtitle": "副标题",
            "sectionTag": "分区标签",
            "cardWidth": "卡片宽度",
            "cardHeight": "卡片高度",
            "cardSpacing": "卡片间距",
            "items": "条目列表",
            "rows": "行数据",
            "summaryValue": "摘要值",
            "summaryLabel": "摘要标签"
        })
        return labels[fieldName] ? labels[fieldName] : fieldName
    }

    function metadataFieldChoices(fieldType) {
        if (!fieldType || String(fieldType).indexOf("choice:") !== 0) {
            return []
        }
        return String(fieldType).slice(7).split("|")
    }

    function selectedMetadataPropertyValue(fieldName, defaultValue) {
        if (!selectedItem) {
            return defaultValue
        }
        var properties = selectedItem.nodeData && selectedItem.nodeData.properties ? selectedItem.nodeData.properties : ({})
        if (properties[fieldName] !== undefined) {
            return properties[fieldName]
        }
        return defaultValue
    }

    Rectangle {
        anchors.fill: parent
        radius: 14
        color: panelAltColor
        border.width: 1
        border.color: borderColor

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Label {
                text: selectedComponentMetadata.designerGroup ? ("Selection  |  " + selectedComponentMetadata.designerGroup) : "Selection"
                font.bold: true
                color: inkColor
                font.pixelSize: 13
                font.family: headingFontFamily
            }

            Label {
                text: selectedItem ? selectedItem.nodeLabel : "No object selected"
                font.bold: true
                color: "white"
                font.pixelSize: 12
                font.family: headingFontFamily
            }

            Label {
                text: selectedComponentMetadata.title
                      ? (selectedComponentMetadata.title + "  |  " + selectedComponentMetadata.category)
                      : (selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.assetSource ? "Asset-backed node" : (selectedItem ? "Template / component node" : "Select a node to inspect"))
                color: accentColor
                font.pixelSize: 10
                font.family: bodyFontFamily
            }

            Label {
                visible: selectedEditableMetadataFields.length > 0
                text: "元数据字段"
                color: inkColor
                font.pixelSize: 11
                font.bold: true
                font.family: headingFontFamily
            }

            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                ColumnLayout {
                    width: parent.width
                    spacing: 6

                    Repeater {
                        model: selectedEditableMetadataFields

                        delegate: ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 6

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 26
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                                visible: index === 0 || selectedEditableMetadataFields[index - 1].group !== modelData.group

                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 10
                                    text: modelData.groupTitle
                                    color: accentColor
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.family: headingFontFamily
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 1
                                color: accentColor
                                opacity: 0.4
                                visible: index === 0 || selectedEditableMetadataFields[index - 1].group !== modelData.group
                            }

                            Label {
                                text: metadataDisplayLabel(modelData.name)
                                color: mutedInkColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                            }

                            DesignerComponents.StyledComboBox {
                                Layout.fillWidth: true
                                visible: String(modelData.fieldType).indexOf("choice:") === 0
                                enabled: selectedItem !== null
                                model: metadataFieldChoices(modelData.fieldType)
                                currentIndex: Math.max(0, metadataFieldChoices(modelData.fieldType).indexOf(String(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : ""))))
                                onActivated: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, currentText, modelData.defaultValue)
                            }

                            TextField {
                                Layout.fillWidth: true
                                visible: modelData.fieldType !== "bool" && modelData.fieldType !== "array" && String(modelData.fieldType).indexOf("choice:") !== 0
                                enabled: selectedItem !== null
                                text: String(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : ""))
                                color: inkColor
                                selectedTextColor: "#08111b"
                                selectionColor: highlightColor
                                background: Rectangle {
                                    radius: 10
                                    color: panelColor
                                    border.width: 1
                                    border.color: borderColor
                                }
                                onEditingFinished: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, text, modelData.defaultValue)
                            }

                            TextArea {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 72
                                visible: modelData.fieldType === "array"
                                enabled: selectedItem !== null
                                text: JSON.stringify(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : []))
                                color: inkColor
                                wrapMode: TextEdit.Wrap
                                selectByMouse: true
                                background: Rectangle {
                                    radius: 10
                                    color: panelColor
                                    border.width: 1
                                    border.color: borderColor
                                }
                                onActiveFocusChanged: if (!activeFocus) { updateSelectedMetadataProperty(modelData.name, modelData.fieldType, text, modelData.defaultValue) }
                            }

                            CheckBox {
                                visible: modelData.fieldType === "bool"
                                enabled: selectedItem !== null
                                checked: Boolean(selectedMetadataPropertyValue(modelData.name, modelData.defaultValue !== undefined ? modelData.defaultValue : false))
                                text: metadataDisplayLabel(modelData.name)
                                onToggled: updateSelectedMetadataProperty(modelData.name, modelData.fieldType, checked, modelData.defaultValue)
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            text: "位置与大小"
                            color: accentColor
                            font.pixelSize: 10
                            font.bold: true
                            font.family: headingFontFamily
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: accentColor
                        opacity: 0.4
                    }

                    Label { text: "Name"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? selectedItem.nodeLabel : ""
                        color: inkColor
                        selectedTextColor: "#08111b"
                        selectionColor: highlightColor
                        background: Rectangle {
                            radius: 10
                            color: panelColor
                            border.width: 1
                            border.color: borderColor
                        }
                        onEditingFinished: {
                            if (selectedItem && text.length > 0) {
                                selectedItemLabelChanged(text)
                            }
                        }
                    }

                    Label { text: "X"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? Math.round(selectedItem.x).toString() : "0"
                        color: inkColor
                        background: Rectangle {
                            radius: 10
                            color: panelColor
                            border.width: 1
                            border.color: borderColor
                        }
                        onEditingFinished: if (selectedItem) { selectedItem.x = parseWholeNumber(text, Math.round(selectedItem.x)) }
                    }

                    Label { text: "Y"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? Math.round(selectedItem.y).toString() : "0"
                        color: inkColor
                        background: Rectangle {
                            radius: 10
                            color: panelColor
                            border.width: 1
                            border.color: borderColor
                        }
                        onEditingFinished: if (selectedItem) { selectedItem.y = parseWholeNumber(text, Math.round(selectedItem.y)) }
                    }

                    Label { text: "Width"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? Math.round(selectedItem.width).toString() : "140"
                        color: inkColor
                        background: Rectangle {
                            radius: 10
                            color: panelColor
                            border.width: 1
                            border.color: borderColor
                        }
                        onEditingFinished: if (selectedItem) { selectedItem.width = parseWholeNumber(text, Math.round(selectedItem.width)) }
                    }

                    Label { text: "Height"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? Math.round(selectedItem.height).toString() : "92"
                        color: inkColor
                        background: Rectangle {
                            radius: 10
                            color: panelColor
                            border.width: 1
                            border.color: borderColor
                        }
                        onEditingFinished: if (selectedItem) { selectedItem.height = parseWholeNumber(text, Math.round(selectedItem.height)) }
                    }
                }
            }
        }
    }
}