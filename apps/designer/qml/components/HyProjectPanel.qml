pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: projectPanel
    property string currentProjectName
    property string currentProjectAuthor
    property string currentProjectVersion
    property string currentProjectDescription
    property string currentProjectCreated
    property string currentProjectModified
    property int themeIndex
    // 旧工程的 theme 若为字符串/数组则只读保留，主题控件禁用，避免普通保存暗中迁移数据。
    property bool themeEditable: true
    signal themeActivated(int index)
    // 部署目标（canonical presentation 项目级事实），由 shell 传入并在用户切换时回写；
    // 与 themeIndex 同类，但承载真实工程设置而非仅本地视觉状态。
    property string targetText: "Designer"
    readonly property var targetOptions: ["Designer", "Runtime Preview", "Touch HMI"]
    property var projectTags: [
        { name: "pressure", dataType: "double", value: "1.72", description: "泵前压力", isValid: true },
        { name: "motor_status", dataType: "string", value: "running", description: "电机状态", isValid: true },
        { name: "tank_level", dataType: "double", value: "0.45", description: "罐液位", isValid: true }
    ]
    property int selectedProjectTagIndex: -1

    function handleAddProjectTag() {
        const next = (projectTags || []).slice()
        next.push({ name: "tag_" + (next.length + 1), dataType: "double",
                    value: "0", description: "", isValid: true })
        projectTags = next
        selectedProjectTagIndex = next.length - 1
        addProjectTag()
    }
    function handleRemoveProjectTag() {
        if (selectedProjectTagIndex < 0) return
        const next = (projectTags || []).slice()
        next.splice(selectedProjectTagIndex, 1)
        projectTags = next
        selectedProjectTagIndex = Math.min(selectedProjectTagIndex, next.length - 1)
        removeSelectedProjectTag()
    }
    function handleUpdateProjectTag(fieldName, fieldValue) {
        if (selectedProjectTagIndex < 0) return
        const next = (projectTags || []).slice()
        const patch = {}
        patch[fieldName] = fieldValue
        next[selectedProjectTagIndex] = Object.assign({}, next[selectedProjectTagIndex], patch)
        projectTags = next
        updateSelectedProjectTag(fieldName, fieldValue)
    }
    property var projectTagDataTypes
    property string currentPageTemplateLabel
    property color panelColor
    property color panelAltColor
    property color panelSoftColor
    property color borderColor
    property color highlightColor
    property color inkColor
    property color mutedInkColor
    property color accentColor
    property string headingFontFamily
    property string bodyFontFamily

    signal addProjectTag()
    signal removeSelectedProjectTag()
    signal updateSelectedProjectTag(string fieldName, var fieldValue)

    function parseWholeNumber(text, fallbackValue) {
        var parsed = parseInt(text, 10)
        return isNaN(parsed) ? fallbackValue : parsed
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Rectangle {
            Layout.fillWidth: true
            radius: 14
            color: panelAltColor
            border.width: 1
            border.color: borderColor
            implicitHeight: 232

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    text: "Project"
                    color: inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: headingFontFamily
                }
                Label { text: "Name"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    text: currentProjectName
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
                        currentProjectName = text.length > 0 ? text : "Untitled Project"
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 58
                    radius: 10
                    color: panelColor
                    border.width: 1
                    border.color: borderColor

                    Column {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 2
                        Text { text: "Page Template"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                        Text { text: currentPageTemplateLabel; color: inkColor; font.pixelSize: 12; font.bold: true; font.family: headingFontFamily }
                        Text { text: "Library and asset browser now group entries around this page family."; color: accentColor; font.pixelSize: 10; font.family: bodyFontFamily }
                    }
                }

                Label { text: "Target"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                DesignerComponents.HyStyledComboBox {
                    Layout.fillWidth: true
                    objectName: "projectTargetComboBox"  // 稳定的真实控件锚点（供合成鼠标/无障碍定位）
                    model: projectPanel.targetOptions
                    currentIndex: {
                        const idx = projectPanel.targetOptions.indexOf(projectPanel.targetText)
                        return idx >= 0 ? idx : 0
                    }
                    inkColor: projectPanel.inkColor
                    panelColor: projectPanel.panelColor
                    panelSoftColor: projectPanel.panelSoftColor
                    highlightColor: projectPanel.highlightColor
                    borderColor: projectPanel.borderColor
                    panelAltColor: projectPanel.panelAltColor
                    bodyFontFamily: projectPanel.bodyFontFamily
                    onActivated: projectPanel.targetText = projectPanel.targetOptions[currentIndex]
                }

                Label { text: "Theme"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                DesignerComponents.HyStyledComboBox {
                    Layout.fillWidth: true
                    objectName: "projectThemeComboBox"
                    enabled: themeEditable
                    model: ["Ocean", "Control Room", "Slate"]
                    currentIndex: themeIndex
                    inkColor: projectPanel.inkColor
                    panelColor: projectPanel.panelColor
                    panelSoftColor: projectPanel.panelSoftColor
                    highlightColor: projectPanel.highlightColor
                    borderColor: projectPanel.borderColor
                    panelAltColor: projectPanel.panelAltColor
                    bodyFontFamily: projectPanel.bodyFontFamily
                    onActivated: {
                        themeIndex = currentIndex
                        themeActivated(currentIndex)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: themeEditable
                        ? "主题设置会随工程保存；主题名称当前不改变画布样式（预览能力未接入）。"
                        : "当前工程的主题是历史数据格式，已原样保留；为避免破坏旧工程，界面不提供改写。"
                    color: mutedInkColor
                    font.pixelSize: 9
                    wrapMode: Text.WordWrap
                    font.family: bodyFontFamily
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: 14
            color: panelAltColor
            border.width: 1
            border.color: borderColor
            implicitHeight: 264

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    text: "Version Metadata"
                    color: inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: headingFontFamily
                }

                Label { text: "Author"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    text: currentProjectAuthor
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
                        currentProjectAuthor = text
                    }
                }

                Label { text: "Version"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    text: currentProjectVersion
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
                        currentProjectVersion = text
                    }
                }

                Label { text: "Description"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    text: currentProjectDescription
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
                        currentProjectDescription = text
                    }
                }

                Label { text: "Created"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                Label {
                    Layout.fillWidth: true
                    text: currentProjectCreated
                    color: inkColor
                    font.pixelSize: 12
                    font.family: bodyFontFamily
                }

                Label { text: "Modified"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                Label {
                    Layout.fillWidth: true
                    text: currentProjectModified
                    color: inkColor
                    font.pixelSize: 12
                    font.family: bodyFontFamily
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: 14
            color: panelAltColor
            border.width: 1
            border.color: borderColor
            implicitHeight: 420

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    text: "Project Tags"
                    color: inkColor
                    font.pixelSize: 13
                    font.bold: true
                    font.family: headingFontFamily
                }

                Label {
                    text: "Frozen in PR-B. Kept for continuity, not expanded."
                    color: mutedInkColor
                    wrapMode: Text.WordWrap
                    font.pixelSize: 10
                    font.family: bodyFontFamily
                }

                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: "Add Tag"
                        Layout.fillWidth: true
                        onClicked: handleAddProjectTag()
                    }

                    Button {
                        text: "Remove Tag"
                        Layout.fillWidth: true
                        enabled: selectedProjectTagIndex >= 0
                        onClicked: handleRemoveProjectTag()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 142
                    radius: 10
                    color: panelColor
                    border.width: 1
                    border.color: borderColor

                    ListView {
                        id: projectTagListView
                        anchors.fill: parent
                        anchors.margins: 8
                        clip: true
                        spacing: 8
                        model: projectTags

                        delegate: Rectangle {
                            required property int index
                            required property var modelData

                            width: ListView.view.width
                            height: 54
                            radius: 10
                            color: selectedProjectTagIndex === index ? Qt.darker(accentColor * 0.3 + panelAltColor * 0.7, 1.03) : panelAltColor
                            border.width: 1
                            border.color: selectedProjectTagIndex === index ? accentColor : borderColor

                            MouseArea {
                                anchors.fill: parent
                                onClicked: selectedProjectTagIndex = index
                            }

                            Column {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 4

                                Text {
                                    text: modelData.name + "  [" + modelData.dataType + "]"
                                    color: inkColor
                                    font.pixelSize: 13
                                    font.bold: true
                                    font.family: headingFontFamily
                                }

                                Text {
                                    text: modelData.description && modelData.description.length > 0 ? modelData.description : "No description"
                                    color: mutedInkColor
                                    font.pixelSize: 12
                                    font.family: bodyFontFamily
                                    elide: Text.ElideRight
                                    width: parent.width
                                }
                            }
                        }
                    }
                }

                Label {
                    visible: projectTags.length === 0
                    text: "No project tags yet."
                    color: mutedInkColor
                    font.pixelSize: 10
                    font.family: bodyFontFamily
                }

                Label {
                    text: selectedProjectTagIndex >= 0 ? "Selected Tag" : "Select a tag to edit"
                    color: inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: headingFontFamily
                }

                Label { text: "Name"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    enabled: selectedProjectTagIndex >= 0
                    text: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].name : ""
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
                        if (selectedProjectTagIndex >= 0) {
                            handleUpdateProjectTag("name", text)
                        }
                    }
                }

                Label { text: "Data Type"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                DesignerComponents.HyStyledComboBox {
                    Layout.fillWidth: true
                    enabled: selectedProjectTagIndex >= 0
                    model: projectTagDataTypes
                    currentIndex: selectedProjectTagIndex >= 0 ? Math.max(0, projectTagDataTypes.indexOf(projectTags[selectedProjectTagIndex].dataType)) : 0
                    inkColor: projectPanel.inkColor
                    panelColor: projectPanel.panelColor
                    panelSoftColor: projectPanel.panelSoftColor
                    highlightColor: projectPanel.highlightColor
                    borderColor: projectPanel.borderColor
                    panelAltColor: projectPanel.panelAltColor
                    bodyFontFamily: projectPanel.bodyFontFamily
                    onActivated: {
                        if (selectedProjectTagIndex >= 0) {
                            handleUpdateProjectTag("dataType", currentText)
                        }
                    }
                }

                Label { text: "Value"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    enabled: selectedProjectTagIndex >= 0
                    text: selectedProjectTagIndex >= 0 && projectTags[selectedProjectTagIndex].value !== undefined ? String(projectTags[selectedProjectTagIndex].value) : ""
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
                        if (selectedProjectTagIndex >= 0) {
                            handleUpdateProjectTag("value", text)
                        }
                    }
                }

                Label { text: "Description"; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
                TextField {
                    Layout.fillWidth: true
                    enabled: selectedProjectTagIndex >= 0
                    text: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].description : ""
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
                        if (selectedProjectTagIndex >= 0) {
                            handleUpdateProjectTag("description", text)
                        }
                    }
                }

                CheckBox {
                    enabled: selectedProjectTagIndex >= 0
                    checked: selectedProjectTagIndex >= 0 ? projectTags[selectedProjectTagIndex].isValid : false
                    text: "Tag is valid"
                    onToggled: {
                        if (selectedProjectTagIndex >= 0) {
                            handleUpdateProjectTag("isValid", checked)
                        }
                    }
                }
            }
        }
    }
}