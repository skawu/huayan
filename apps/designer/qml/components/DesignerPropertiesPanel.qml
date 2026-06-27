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
                                inkColor: propertiesPanel.inkColor
                                panelColor: propertiesPanel.panelColor
                                highlightColor: propertiesPanel.highlightColor
                                borderColor: propertiesPanel.borderColor
                                panelAltColor: propertiesPanel.panelAltColor
                                bodyFontFamily: propertiesPanel.bodyFontFamily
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


                    // ================================================
                    // Card 1: Base
                    // ================================================
                    Rectangle {
                        id: baseCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: true

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Base"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: baseCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: baseCardHeader.expanded = !baseCardHeader.expanded
                        }
                    }

                    ColumnLayout {
                        visible: baseCardHeader.expanded
                        Layout.fillWidth: true
                        spacing: 6

                        Label { text: "ID/\u540D\u79F0"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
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

                        Label { text: "\u6807\u9898 \u4E2D\u6587"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        TextField {
                            Layout.fillWidth: true
                            enabled: selectedItem !== null
                            text: {
                                if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.properties) return ""
                                return String(selectedItem.nodeData.properties.titleZh || "")
                            }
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
                                if (selectedItem) {
                                    if (!selectedItem.nodeData.properties) selectedItem.nodeData.properties = {}
                                    selectedItem.nodeData.properties.titleZh = text
                                }
                            }
                        }

                        Label { text: "\u6807\u9898 \u82F1\u6587"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        TextField {
                            Layout.fillWidth: true
                            enabled: selectedItem !== null
                            text: {
                                if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.properties) return ""
                                return String(selectedItem.nodeData.properties.titleEn || "")
                            }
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
                                if (selectedItem) {
                                    if (!selectedItem.nodeData.properties) selectedItem.nodeData.properties = {}
                                    selectedItem.nodeData.properties.titleEn = text
                                }
                            }
                        }

                        Label { text: "\u63CF\u8FF0"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        TextArea {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 72
                            enabled: selectedItem !== null
                            text: {
                                if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.properties) return ""
                                return String(selectedItem.nodeData.properties.description || "")
                            }
                            color: inkColor
                            wrapMode: TextEdit.Wrap
                            selectByMouse: true
                            background: Rectangle {
                                radius: 10
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                            }
                            onEditingFinished: {
                                if (selectedItem) {
                                    if (!selectedItem.nodeData.properties) selectedItem.nodeData.properties = {}
                                    selectedItem.nodeData.properties.description = text
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Label {
                                text: "\u663E\u793A"
                                color: mutedInkColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                            }

                            Switch {
                                id: visibleSwitch
                                enabled: selectedItem !== null
                                checked: selectedItem ? selectedItem.visible !== false : true

                                indicator: Rectangle {
                                    implicitWidth: 40
                                    implicitHeight: 22
                                    x: visibleSwitch.leftPadding
                                    y: visibleSwitch.topPadding + (visibleSwitch.availableHeight - height) / 2
                                    radius: 11
                                    color: visibleSwitch.checked ? accentColor : "#2a3a4a"
                                    border.width: 1
                                    border.color: visibleSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                    Rectangle {
                                        x: visibleSwitch.checked ? parent.width - width - 2 : 2
                                        y: 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: visibleSwitch.enabled ? "#e6f0fb" : "#5a6a7a"
                                        Behavior on x { NumberAnimation { duration: 120 } }
                                    }
                                }

                                onToggled: {
                                    if (selectedItem) selectedItem.visible = checked
                                }
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: "\u542F\u7528"
                                color: mutedInkColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                            }

                            Switch {
                                id: enabledSwitch
                                enabled: selectedItem !== null
                                checked: selectedItem ? selectedItem.enabled !== false : true

                                indicator: Rectangle {
                                    implicitWidth: 40
                                    implicitHeight: 22
                                    x: enabledSwitch.leftPadding
                                    y: enabledSwitch.topPadding + (enabledSwitch.availableHeight - height) / 2
                                    radius: 11
                                    color: enabledSwitch.checked ? accentColor : "#2a3a4a"
                                    border.width: 1
                                    border.color: enabledSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                    Rectangle {
                                        x: enabledSwitch.checked ? parent.width - width - 2 : 2
                                        y: 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: enabledSwitch.enabled ? "#e6f0fb" : "#5a6a7a"
                                        Behavior on x { NumberAnimation { duration: 120 } }
                                    }
                                }

                                onToggled: {
                                    if (selectedItem) selectedItem.enabled = checked
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Label {
                                text: "\u9501\u5B9A"
                                color: mutedInkColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                            }

                            Switch {
                                id: lockedSwitch
                                enabled: selectedItem !== null
                                checked: selectedItem ? selectedItem.nodeLocked === true : false

                                indicator: Rectangle {
                                    implicitWidth: 40
                                    implicitHeight: 22
                                    x: lockedSwitch.leftPadding
                                    y: lockedSwitch.topPadding + (lockedSwitch.availableHeight - height) / 2
                                    radius: 11
                                    color: lockedSwitch.checked ? accentColor : "#2a3a4a"
                                    border.width: 1
                                    border.color: lockedSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                    Rectangle {
                                        x: lockedSwitch.checked ? parent.width - width - 2 : 2
                                        y: 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: lockedSwitch.enabled ? "#e6f0fb" : "#5a6a7a"
                                        Behavior on x { NumberAnimation { duration: 120 } }
                                    }
                                }

                                onToggled: {
                                    if (selectedItem) selectedItem.nodeLocked = checked
                                }
                            }

                            Item { Layout.fillWidth: true }

                            ColumnLayout {
                                Layout.preferredWidth: 100
                                spacing: 2
                                Label { text: "Z\u5E8F"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                SpinBox {
                                    id: zIndexSpin
                                    Layout.fillWidth: true
                                    implicitHeight: 30
                                    from: -9999; to: 99999
                                    editable: true
                                    enabled: selectedItem !== null
                                    value: selectedItem ? Math.round(selectedItem.z) : 0

                                    contentItem: Text {
                                        text: zIndexSpin.textFromValue(zIndexSpin.value, zIndexSpin.locale)
                                        color: inkColor
                                        font.pixelSize: 11
                                        font.family: bodyFontFamily
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignLeft
                                        leftPadding: 8
                                    }
                                    background: Rectangle {
                                        radius: 8
                                        color: panelColor
                                        border.width: 1
                                        border.color: borderColor
                                    }
                                    onValueModified: if (selectedItem) { selectedItem.z = value; selectedItem.nodeZIndex = value }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "X"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                SpinBox {
                                    id: xSpin
                                    Layout.fillWidth: true
                                    implicitHeight: 30
                                    from: -9999; to: 99999
                                    editable: true
                                    enabled: selectedItem !== null
                                    value: selectedItem ? Math.round(selectedItem.x) : 0

                                    contentItem: Text {
                                        text: xSpin.textFromValue(xSpin.value, xSpin.locale)
                                        color: inkColor
                                        font.pixelSize: 11
                                        font.family: bodyFontFamily
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignLeft
                                        leftPadding: 8
                                    }
                                    background: Rectangle {
                                        radius: 8
                                        color: panelColor
                                        border.width: 1
                                        border.color: borderColor
                                    }
                                    onValueModified: if (selectedItem) selectedItem.x = value
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "Y"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                SpinBox {
                                    id: ySpin
                                    Layout.fillWidth: true
                                    implicitHeight: 30
                                    from: -9999; to: 99999
                                    editable: true
                                    enabled: selectedItem !== null
                                    value: selectedItem ? Math.round(selectedItem.y) : 0

                                    contentItem: Text {
                                        text: ySpin.textFromValue(ySpin.value, ySpin.locale)
                                        color: inkColor
                                        font.pixelSize: 11
                                        font.family: bodyFontFamily
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignLeft
                                        leftPadding: 8
                                    }
                                    background: Rectangle {
                                        radius: 8
                                        color: panelColor
                                        border.width: 1
                                        border.color: borderColor
                                    }
                                    onValueModified: if (selectedItem) selectedItem.y = value
                                }
                            }
                        }
                    }

                    // ================================================
                    // Card 2: Appearance
                    // ================================================
                    Rectangle {
                        id: appearanceCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: true

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Appearance"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: appearanceCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: appearanceCardHeader.expanded = !appearanceCardHeader.expanded
                        }
                    }

                    ColumnLayout {
                        visible: appearanceCardHeader.expanded
                        Layout.fillWidth: true
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "\u5BBD\u5EA6"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                SpinBox {
                                    id: wSpin
                                    Layout.fillWidth: true
                                    implicitHeight: 30
                                    from: 4; to: 99999
                                    editable: true
                                    enabled: selectedItem !== null
                                    value: selectedItem ? Math.round(selectedItem.width) : 140

                                    contentItem: Text {
                                        text: wSpin.textFromValue(wSpin.value, wSpin.locale)
                                        color: inkColor
                                        font.pixelSize: 11
                                        font.family: bodyFontFamily
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignLeft
                                        leftPadding: 8
                                    }
                                    background: Rectangle {
                                        radius: 8
                                        color: panelColor
                                        border.width: 1
                                        border.color: borderColor
                                    }
                                    onValueModified: if (selectedItem) selectedItem.width = value
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "\u9AD8\u5EA6"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                                SpinBox {
                                    id: hSpin
                                    Layout.fillWidth: true
                                    implicitHeight: 30
                                    from: 4; to: 99999
                                    editable: true
                                    enabled: selectedItem !== null
                                    value: selectedItem ? Math.round(selectedItem.height) : 92

                                    contentItem: Text {
                                        text: hSpin.textFromValue(hSpin.value, hSpin.locale)
                                        color: inkColor
                                        font.pixelSize: 11
                                        font.family: bodyFontFamily
                                        verticalAlignment: Text.AlignVCenter
                                        horizontalAlignment: Text.AlignLeft
                                        leftPadding: 8
                                    }
                                    background: Rectangle {
                                        radius: 8
                                        color: panelColor
                                        border.width: 1
                                        border.color: borderColor
                                    }
                                    onValueModified: if (selectedItem) selectedItem.height = value
                                }
                            }
                        }

                        Label { text: "\u5706\u89D2"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        SpinBox {
                            id: radiusSpin
                            Layout.fillWidth: true
                            implicitHeight: 30
                            from: 0; to: 999
                            editable: true
                            enabled: selectedItem !== null
                            value: selectedItem ? Math.round(selectedItem.radius) : 0

                            contentItem: Text {
                                text: radiusSpin.textFromValue(radiusSpin.value, radiusSpin.locale)
                                color: inkColor
                                font.pixelSize: 11
                                font.family: bodyFontFamily
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignLeft
                                leftPadding: 8
                            }
                            background: Rectangle {
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                            }
                            onValueModified: if (selectedItem) selectedItem.radius = value
                        }

                        Label { text: "\u4E0D\u900F\u660E\u5EA6"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            SpinBox {
                                id: opacitySpin
                                Layout.fillWidth: true
                                implicitHeight: 30
                                from: 0; to: 100
                                stepSize: 5
                                editable: true
                                enabled: selectedItem !== null
                                value: selectedItem ? Math.round((selectedItem.opacity !== undefined ? selectedItem.opacity : 1.0) * 100) : 100

                                contentItem: Text {
                                    text: opacitySpin.textFromValue(opacitySpin.value, opacitySpin.locale) + "%"
                                    color: inkColor
                                    font.pixelSize: 11
                                    font.family: bodyFontFamily
                                    verticalAlignment: Text.AlignVCenter
                                    horizontalAlignment: Text.AlignLeft
                                    leftPadding: 8
                                }
                                background: Rectangle {
                                    radius: 8
                                    color: panelColor
                                    border.width: 1
                                    border.color: borderColor
                                }
                                onValueModified: if (selectedItem) selectedItem.opacity = value / 100.0
                            }

                            Slider {
                                id: opacitySlider
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                from: 0; to: 100
                                stepSize: 1
                                value: opacitySpin.value

                                background: Rectangle {
                                    x: opacitySlider.leftPadding
                                    y: opacitySlider.topPadding + (opacitySlider.availableHeight - height) / 2
                                    implicitWidth: 200
                                    implicitHeight: 6
                                    radius: 3
                                    color: "#2a3a4a"
                                }
                                handle: Rectangle {
                                    x: opacitySlider.leftPadding + opacitySlider.visualPosition * (opacitySlider.availableWidth - width)
                                    y: opacitySlider.topPadding + (opacitySlider.availableHeight - height) / 2
                                    implicitWidth: 14
                                    implicitHeight: 14
                                    radius: 7
                                    color: accentColor
                                    border.width: 2
                                    border.color: Qt.lighter(accentColor, 1.3)
                                }

                                onValueChanged: {
                                    opacitySpin.value = Math.round(value)
                                    if (selectedItem) selectedItem.opacity = value / 100.0
                                }
                            }
                        }

                        Label { text: "\u80CC\u666F\u8272"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                id: colorPreview
                                implicitWidth: 28
                                implicitHeight: 28
                                radius: 6
                                color: selectedItem ? selectedItem.nodeFill : "#000000"
                                border.width: 1
                                border.color: borderColor

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: colorHexField.forceActiveFocus()
                                }
                            }

                            TextField {
                                id: colorHexField
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem ? String(selectedItem.nodeFill) : "#000000"
                                color: inkColor
                                selectedTextColor: "#08111b"
                                selectionColor: highlightColor
                                font.family: bodyFontFamily
                                font.pixelSize: 11

                                background: Rectangle {
                                    radius: 8
                                    color: panelColor
                                    border.width: 1
                                    border.color: borderColor
                                }

                                onEditingFinished: {
                                    if (selectedItem && text.length > 0) {
                                        var colorStr = text.trim()
                                        if (colorStr.charAt(0) !== '#') colorStr = '#' + colorStr
                                        if (/^#[0-9a-fA-F]{6}$/.test(colorStr) || /^#[0-9a-fA-F]{3}$/.test(colorStr)) {
                                            selectedItem.nodeFill = colorStr
                                        }
                                    }
                                }
                            }
                        }

                        Label { text: "\u8FB9\u6846\u989C\u8272"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                id: borderColorPreview
                                implicitWidth: 28
                                implicitHeight: 28
                                radius: 6
                                color: selectedItem && selectedItem.border ? selectedItem.border.color : "#000000"
                                border.width: 1
                                border.color: borderColor

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: borderColorField.forceActiveFocus()
                                }
                            }

                            TextField {
                                id: borderColorField
                                Layout.fillWidth: true
                                enabled: selectedItem !== null
                                text: selectedItem && selectedItem.border ? String(selectedItem.border.color) : "#000000"
                                color: inkColor
                                selectedTextColor: "#08111b"
                                selectionColor: highlightColor
                                font.family: bodyFontFamily
                                font.pixelSize: 11

                                background: Rectangle {
                                    radius: 8
                                    color: panelColor
                                    border.width: 1
                                    border.color: borderColor
                                }

                                onEditingFinished: {
                                    if (selectedItem && text.length > 0) {
                                        var colorStr = text.trim()
                                        if (colorStr.charAt(0) !== '#') colorStr = '#' + colorStr
                                        if (/^#[0-9a-fA-F]{6}$/.test(colorStr) || /^#[0-9a-fA-F]{3}$/.test(colorStr)) {
                                            selectedItem.border.color = colorStr
                                        }
                                    }
                                }
                            }
                        }

                        Label { text: "\u8FB9\u6846\u5BBD\u5EA6"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        SpinBox {
                            id: borderWidthSpin
                            Layout.fillWidth: true
                            implicitHeight: 30
                            from: 0; to: 99
                            editable: true
                            enabled: selectedItem !== null
                            value: selectedItem ? Math.round(selectedItem.border.width) : 0

                            contentItem: Text {
                                text: borderWidthSpin.textFromValue(borderWidthSpin.value, borderWidthSpin.locale)
                                color: inkColor
                                font.pixelSize: 11
                                font.family: bodyFontFamily
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: Text.AlignLeft
                                leftPadding: 8
                            }
                            background: Rectangle {
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                            }
                            onValueModified: if (selectedItem) selectedItem.border.width = value
                        }

                        Label { text: "\u8FB9\u6846\u6837\u5F0F"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        DesignerComponents.StyledComboBox {
                            Layout.fillWidth: true
                            enabled: selectedItem !== null
                            model: ["\u5B9E\u7EBF", "\u865A\u7EBF", "\u70B9\u7EBF"]
                            currentIndex: {
                                if (!selectedItem || !selectedItem.nodeData || !selectedItem.nodeData.properties) return 0
                                var s = selectedItem.nodeData.properties.borderStyle
                                if (s === "\u865A\u7EBF") return 1
                                if (s === "\u70B9\u7EBF") return 2
                                return 0
                            }
                            inkColor: propertiesPanel.inkColor
                            panelColor: propertiesPanel.panelColor
                            highlightColor: propertiesPanel.highlightColor
                            borderColor: propertiesPanel.borderColor
                            panelAltColor: propertiesPanel.panelAltColor
                            bodyFontFamily: propertiesPanel.bodyFontFamily
                            onActivated: {
                                if (selectedItem) {
                                    if (!selectedItem.nodeData.properties) selectedItem.nodeData.properties = {}
                                    selectedItem.nodeData.properties.borderStyle = currentText
                                }
                            }
                        }
                    }

                    // ================================================
                    // Card 3: Layout（折叠占位）
                    // ================================================
                    Rectangle {
                        id: layoutCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Layout"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: layoutCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: layoutCardHeader.expanded = !layoutCardHeader.expanded
                        }
                    }

                    // ================================================
                    // Card 4: Text（折叠占位）
                    // ================================================
                    Rectangle {
                        id: textCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Text"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: textCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: textCardHeader.expanded = !textCardHeader.expanded
                        }
                    }

                    // ================================================
                    // Card 5: Interaction（折叠占位）
                    // ================================================
                    Rectangle {
                        id: interactionCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Interaction"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: interactionCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: interactionCardHeader.expanded = !interactionCardHeader.expanded
                        }
                    }

                    // ================================================
                    // Card 6: Binding（折叠，含原有数据绑定内容）
                    // ================================================
                    Rectangle {
                        id: bindingCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Binding"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: bindingCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: bindingCardHeader.expanded = !bindingCardHeader.expanded
                        }
                    }

                    ColumnLayout {
                        visible: bindingCardHeader.expanded
                        Layout.fillWidth: true
                        spacing: 6

                        Label {
                            visible: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.tagBinding !== undefined
                            text: "\u6807\u7B7E\u7ED1\u5B9A"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                        }
                        TextField {
                            visible: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.tagBinding !== undefined
                            Layout.fillWidth: true
                            enabled: selectedItem !== null
                            text: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties ? String(selectedItem.nodeData.properties.tagBinding) : ""
                            color: inkColor
                            selectedTextColor: "#08111b"
                            selectionColor: highlightColor
                            font.family: bodyFontFamily
                            font.pixelSize: 11
                            background: Rectangle {
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                            }
                            onEditingFinished: {
                                if (selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties) {
                                    selectedItem.nodeData.properties.tagBinding = text
                                }
                            }
                        }

                        Label {
                            visible: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.dataSource !== undefined
                            text: "\u6570\u636E\u6E90"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                        }
                        TextField {
                            visible: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.dataSource !== undefined
                            Layout.fillWidth: true
                            enabled: selectedItem !== null
                            text: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties ? String(selectedItem.nodeData.properties.dataSource) : ""
                            color: inkColor
                            selectedTextColor: "#08111b"
                            selectionColor: highlightColor
                            font.family: bodyFontFamily
                            font.pixelSize: 11
                            background: Rectangle {
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                            }
                            onEditingFinished: {
                                if (selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties) {
                                    selectedItem.nodeData.properties.dataSource = text
                                }
                            }
                        }

                        Label {
                            visible: !(selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && (selectedItem.nodeData.properties.tagBinding !== undefined || selectedItem.nodeData.properties.dataSource !== undefined))
                            text: "\u5F53\u524D\u7EC4\u4EF6\u65E0\u53EF\u7ED1\u5B9A\u5C5E\u6027"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                            font.italic: true
                            Layout.topMargin: 4
                        }
                    }

                    // ================================================
                    // Card 7: 数据/脚本（折叠占位）
                    // ================================================
                    Rectangle {
                        id: dataScriptCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "数据/脚本"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: dataScriptCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: dataScriptCardHeader.expanded = !dataScriptCardHeader.expanded
                        }
                    }

                    // ================================================
                    // Card 8: StyleSheet（折叠占位）
                    // ================================================
                    Rectangle {
                        id: styleSheetCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "StyleSheet"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: styleSheetCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: styleSheetCardHeader.expanded = !styleSheetCardHeader.expanded
                        }
                    }

                    // ================================================
                    // Card 9: Class（折叠占位）
                    // ================================================
                    Rectangle {
                        id: classCardHeader
                        Layout.fillWidth: true
                        implicitHeight: 32
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        property bool expanded: false

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Label {
                                text: "Class"
                                color: accentColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: headingFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: classCardHeader.expanded ? "\u25BC" : "\u25B6"
                                color: accentColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                                Layout.alignment: Qt.AlignVCenter
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: classCardHeader.expanded = !classCardHeader.expanded
                        }
                    }

                }
            }
        }
    }
}
