pragma ComponentBehavior: Bound

import QtQuick

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: host

    property var componentMetadata: ({})
    property var componentProperties: ({})
    property var theme: null
    property bool selected: false
    property color fallbackFill: tokens.colorAccent
    property string componentKind: ""

    readonly property string runtimeEntry: componentMetadata && componentMetadata.runtimeEntry
                                         ? String(componentMetadata.runtimeEntry)
                                         : ""
    readonly property string designerEntry: (componentMetadata && componentMetadata.designerEntryUri)
                                          ? String(componentMetadata.designerEntryUri)
                                          : (componentMetadata && componentMetadata.runtimeEntry
                                             ? String(componentMetadata.runtimeEntry)
                                             : "")
    // 修复双重 qrc:/ 前缀：designerEntryUri 已含 qrc:/ 前缀，叠加会导致
    // `qrc:/qrc:/huayan/...` 加载失败。兼容两种写法（带/不带前缀）。
    readonly property string effectiveSource: designerEntry.length > 0
                                            ? (designerEntry.startsWith("qrc:/")
                                               ? designerEntry
                                               : ("qrc:/" + designerEntry))
                                            : ""
    readonly property bool ready: componentLoader.status === Loader.Ready && componentLoader.item !== null

    function applyPropertyMap(target, propertyMap) {
        if (!target || !propertyMap) {
            return
        }

        for (let key in propertyMap) {
            try {
                target[key] = propertyMap[key]
            } catch (error) {
                console.warn("DesignerComponentHost apply property failed", key, error)
            }
        }
    }

    function syncLoadedItem() {
        if (!componentLoader.item) {
            return
        }
        if ("x" in componentLoader.item) {
            componentLoader.item.x = 0
        }
        if ("y" in componentLoader.item) {
            componentLoader.item.y = 0
        }
        if ("width" in componentLoader.item) {
            componentLoader.item.width = host.width
        }
        if ("height" in componentLoader.item) {
            componentLoader.item.height = host.height
        }
        if ("theme" in componentLoader.item && host.theme) {
            componentLoader.item.theme = host.theme
        }
        applyPropertyMap(componentLoader.item, host.componentProperties)
        // 将构件级绑定（bindingModels：sourceRef -> targetProperty）透传给运行态构件，
        // 使其能经 tagManager 做模型驱动绑定（② 模型驱动看板）。
        if (componentLoader.item && ("bindingModels" in componentLoader.item)
            && host.componentMetadata && host.componentMetadata.bindingModels
            && host.componentMetadata.bindingModels.length > 0) {
            try {
                componentLoader.item.bindingModels = host.componentMetadata.bindingModels
            } catch (e) {
                console.warn("DesignerComponentHost bind pass failed", e)
            }
        }
    }

    onComponentPropertiesChanged: syncLoadedItem()
    onThemeChanged: syncLoadedItem()
    onWidthChanged: syncLoadedItem()
    onHeightChanged: syncLoadedItem()

    Loader {
        id: componentLoader
        anchors.fill: parent
        active: host.effectiveSource.length > 0
        source: host.effectiveSource
        asynchronous: false

        onLoaded: host.syncLoadedItem()
    }

    Rectangle {
        anchors.fill: parent
        visible: !host.ready
        radius: 12
        color: Qt.lighter(host.fallbackFill, 1.35)
        border.width: 1
        border.color: Qt.darker(host.fallbackFill, 1.15)

        Text {
            anchors.centerIn: parent
            text: host.componentKind.length > 0 ? host.componentKind : "Component"
            color: tokens.pageTextPrimary
            font.pixelSize: 12
            font.bold: true
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: host.selected
        color: "transparent"
        border.width: 2
        border.color: tokens.pageAccentPrimary
        radius: 14
    }
}
