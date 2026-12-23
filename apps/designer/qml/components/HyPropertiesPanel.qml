pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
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

    // 元数据字段分组的折叠态是纯 UI 状态，默认全展开；不改变属性事实。
    property var collapsedMetadataGroups: []

    function toggleMetadataGroup(group) {
        const key = String(group || "")
        const list = propertiesPanel.collapsedMetadataGroups
        propertiesPanel.collapsedMetadataGroups = list.indexOf(key) >= 0
            ? list.filter(function (g) { return g !== key })
            : list.concat([key])
    }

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
                            required property int index
                            required property var modelData
                            readonly property bool isGroupStart: index === 0
                                                                 || selectedEditableMetadataFields[index - 1].group !== modelData.group
                            readonly property bool groupCollapsed: propertiesPanel.collapsedMetadataGroups.indexOf(String(modelData.group || "")) >= 0
                            Layout.fillWidth: true
                            spacing: 6
                            // 折叠时只保留组标题行，字段控件隐藏；属性事实不变。
                            visible: propertiesPanel.collapsedMetadataGroups.length === 0
                                     || isGroupStart || !groupCollapsed

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 26
                                radius: 8
                                color: panelColor
                                border.width: 1
                                border.color: borderColor
                                visible: isGroupStart

                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 10
                                    text: (groupCollapsed ? "▸ " : "▾ ") + modelData.groupTitle
                                    color: accentColor
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.family: headingFontFamily
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: propertiesPanel.toggleMetadataGroup(modelData.group)
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 1
                                color: accentColor
                                opacity: 0.4
                                visible: isGroupStart
                            }

                            Label {
                                text: metadataDisplayLabel(modelData.name)
                                color: mutedInkColor
                                font.pixelSize: 10
                                font.family: bodyFontFamily
                            }

                            DesignerComponents.HyStyledComboBox {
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
                                selectedTextColor: tokens.pageSurfaceDeep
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

                    // ── 位置/大小（Position & Size）──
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
                            text: "位置/大小"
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

                    // Name row
                    Label { text: "名称"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    TextField {
                        Layout.fillWidth: true
                        enabled: selectedItem !== null
                        text: selectedItem ? selectedItem.nodeLabel : ""
                        color: inkColor
                        selectedTextColor: tokens.pageSurfaceDeep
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

                    // X / Y in 2-column grid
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

                    // Width / Height in 2-column grid
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label { text: "宽度"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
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
                            Label { text: "高度"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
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

                    // ── 外观（Appearance）──
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            text: "外观"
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

                    // Fill Color
                    Label { text: "填充色"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }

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
                            selectedTextColor: tokens.pageSurfaceDeep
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
                                    // Validate hex color format
                                    var colorStr = text.trim()
                                    if (colorStr.charAt(0) !== '#') colorStr = '#' + colorStr
                                    if (/^#[0-9a-fA-F]{6}$/.test(colorStr) || /^#[0-9a-fA-F]{3}$/.test(colorStr)) {
                                        selectedItem.nodeFill = colorStr
                                    }
                                }
                            }
                        }
                    }

                    // Opacity
                    Label { text: "不透明度"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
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

                    // ── 数据绑定（Data Binding）──
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            text: "数据绑定"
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

                    // Dynamic binding fields — shown only if nodeData.properties has relevant keys
                    Label {
                        visible: selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && selectedItem.nodeData.properties.tagBinding !== undefined
                        text: "标签绑定"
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
                        selectedTextColor: tokens.pageSurfaceDeep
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
                        text: "数据源"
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
                        selectedTextColor: tokens.pageSurfaceDeep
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

                    // Fallback when no binding props exist
                    Label {
                        visible: !(selectedItem && selectedItem.nodeData && selectedItem.nodeData.properties && (selectedItem.nodeData.properties.tagBinding !== undefined || selectedItem.nodeData.properties.dataSource !== undefined))
                        text: "当前组件无可绑定属性"
                        color: mutedInkColor
                        font.pixelSize: 10
                        font.family: bodyFontFamily
                        font.italic: true
                        Layout.topMargin: 4
                    }

                    // ── 行为（Behavior）──
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 26
                        radius: 8
                        color: panelColor
                        border.width: 1
                        border.color: borderColor
                        Layout.topMargin: 4

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            text: "行为"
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

                    // Visible toggle
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: "可见"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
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
                                color: visibleSwitch.checked ? accentColor : tokens.colorBorder
                                border.width: 1
                                border.color: visibleSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                Rectangle {
                                    x: visibleSwitch.checked ? parent.width - width - 2 : 2
                                    y: 2
                                    width: 18
                                    height: 18
                                    radius: 9
                                    color: visibleSwitch.enabled ? tokens.pageTextPrimary : tokens.pageTextDim
                                    Behavior on x { NumberAnimation { duration: 120 } }
                                }
                            }

                            onToggled: {
                                if (selectedItem) selectedItem.visible = checked
                            }
                        }
                    }

                    // Enabled toggle
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: "启用"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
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
                                color: enabledSwitch.checked ? accentColor : tokens.colorBorder
                                border.width: 1
                                border.color: enabledSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                Rectangle {
                                    x: enabledSwitch.checked ? parent.width - width - 2 : 2
                                    y: 2
                                    width: 18
                                    height: 18
                                    radius: 9
                                    color: enabledSwitch.enabled ? tokens.pageTextPrimary : tokens.pageTextDim
                                    Behavior on x { NumberAnimation { duration: 120 } }
                                }
                            }

                            onToggled: {
                                if (selectedItem) selectedItem.enabled = checked
                            }
                        }
                    }

                    // Locked toggle
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: "锁定"
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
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
                                color: lockedSwitch.checked ? accentColor : tokens.colorBorder
                                border.width: 1
                                border.color: lockedSwitch.checked ? Qt.lighter(accentColor, 1.2) : borderColor

                                Rectangle {
                                    x: lockedSwitch.checked ? parent.width - width - 2 : 2
                                    y: 2
                                    width: 18
                                    height: 18
                                    radius: 9
                                    color: lockedSwitch.enabled ? tokens.pageTextPrimary : tokens.pageTextDim
                                    Behavior on x { NumberAnimation { duration: 120 } }
                                }
                            }

                            onToggled: {
                                if (selectedItem) selectedItem.nodeLocked = checked
                            }
                        }
                    }
                }
            }
        }
    }
}