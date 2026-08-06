// HyAssetLoader — 按 assetId + assetVersion 经 DesignerAssets 查询只读投影，
// 校验入口后加载登记 QML 组件。
//
// 状态机：idle → loading → ready | missing | corrupt | version-mismatch
//                  | incompatible | unsupported-entry | error
//
// reloadRequested 触发真实重新查询与加载（非仅 signal）。
// 只消费 DesignerAssets 只读投影，不读磁盘、不解析 JSON。
import QtQuick

Item {
    id: root
    implicitWidth: 160
    implicitHeight: 100

    property string assetId: ""
    property string assetVersion: ""
    property int loadDelayMs: 0
    property int reloadToken: 0

    readonly property string loadState: root._state
    readonly property string errorCode: root._state === "ready" || root._state === "loading" || root._state === "idle"
                                        ? "none" : root._state
    property string errorMessage: ""
    property alias contentItem: loader

    // 加载结果（loaded item 的真实锚点与尺寸，供 HyIndustrialGlyph 消费）
    readonly property var loadedItem: loader.item !== null ? loader.item : null
    readonly property var assetAnchors: {
        if (loadedItem !== null && loadedItem.anchors !== undefined) return loadedItem.anchors
        return []
    }
    readonly property int intrinsicWidth: loadedItem !== null && loadedItem.intrinsicWidth !== undefined
                                          ? loadedItem.intrinsicWidth : root.width
    readonly property int intrinsicHeight: loadedItem !== null && loadedItem.intrinsicHeight !== undefined
                                           ? loadedItem.intrinsicHeight : root.height
    readonly property var supportedStateDimensions: loadedItem !== null && loadedItem.supportedStateDimensions !== undefined
                                                    ? loadedItem.supportedStateDimensions : []

    property string _state: "idle"

    function reload() {
        // 真实重新查询：token 自增触发查询重跑
        root.reloadToken = root.reloadToken + 1
        root._startLoad()
    }

    function _startLoad() {
        if (root.assetId === "") {
            root._state = "idle"
            loader.sourceComponent = undefined
            return
        }
        root._state = "loading"
        loader.sourceComponent = undefined

        var proj = DesignerAssets.asset(root.assetId, root.assetVersion)
        if (proj === undefined || proj === null || Object.keys(proj).length === 0) {
            root._state = "missing"
            root.errorMessage = "asset not found: " + root.assetId
            return
        }
        // 入口校验：仅接受受控 qrc:/ URI
        var uri = DesignerAssets.entryUri(root.assetId, root.assetVersion)
        if (uri === "" || uri.indexOf("qrc:/") !== 0) {
            root._state = "unsupported-entry"
            root.errorMessage = "unsupported designer entry for " + root.assetId
            return
        }
        if (proj["compatible"] === false) {
            root._state = "incompatible"
            root.errorMessage = proj["compatibilityReason"] !== undefined
                                ? proj["compatibilityReason"] : "incompatible asset"
            return
        }
        if (proj["loadState"] === "corrupt" || proj["loadState"] === "missing") {
            root._state = proj["loadState"]
            root.errorMessage = proj["errorMessage"] !== undefined ? proj["errorMessage"] : ""
            return
        }
        // 版本一致性（DesignerAssets 已按 id+version 查询，天然一致；此处防御）
        if (root.assetVersion !== "" && proj["version"] !== root.assetVersion) {
            root._state = "version-mismatch"
            root.errorMessage = "version mismatch: want " + root.assetVersion + ", got " + proj["version"]
            return
        }
        root._entryUri = uri
        if (root.loadDelayMs > 0) {
            root._state = "loading"
            timer.restart()
        } else {
            root._commit()
        }
    }

    function _commit() {
        var comp = Qt.createComponent(root._entryUri, root)
        if (comp.status === Component.Error || comp.status === Component.Null) {
            root._state = "corrupt"
            root.errorMessage = "failed to load entry: " + root._entryUri
            return
        }
        loader.sourceComponent = comp
        root._state = "ready"
    }

    // 通过加载成功的 QML 组件暴露真实锚点位置换算（供场景连线）
    function anchorPoint(anchorName, fallbackX, fallbackY) {
        var a = null
        var arr = root.assetAnchors
        for (var i = 0; i < arr.length; ++i) {
            if (arr[i].name === anchorName) { a = arr[i]; break }
        }
        if (a === null) return Qt.point(fallbackX !== undefined ? fallbackX : loader.width / 2,
                                        fallbackY !== undefined ? fallbackY : loader.height / 2)
        return Qt.point(a.x * loader.width, a.y * loader.height)
    }

    Timer {
        id: timer
        interval: root.loadDelayMs
        repeat: false
        running: false
        onTriggered: root._commit()
    }

    Loader {
        id: loader
        anchors.fill: parent
        visible: root.loadState === "ready"
        asynchronous: true
    }

    // 失败占位层：失败关闭时给出明确、可恢复的诊断入口
    Rectangle {
        id: placeholder
        anchors.fill: parent
        radius: 4
        visible: root.loadState !== "ready" && root.loadState !== "loading" && root.loadState !== "idle"
        color: {
            if (root.loadState === "missing" || root.loadState === "corrupt"
                    || root.loadState === "unsupported-entry" || root.loadState === "error") return "#2a1414"
            if (root.loadState === "incompatible") return "#2a2410"
            if (root.loadState === "version-mismatch") return "#2a2410"
            return "#0e1722"
        }
        border.color: {
            if (root.loadState === "missing" || root.loadState === "corrupt"
                    || root.loadState === "unsupported-entry" || root.loadState === "error") return "#ff6b6b"
            if (root.loadState === "incompatible" || root.loadState === "version-mismatch") return "#ffb454"
            return "#3a4a5a"
        }
        border.width: 1

        Column {
            anchors.centerIn: parent
            spacing: 4
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: {
                    if (root.loadState === "missing") return "缺失"
                    if (root.loadState === "corrupt") return "损坏"
                    if (root.loadState === "version-mismatch") return "版本不符"
                    if (root.loadState === "incompatible") return "不兼容"
                    if (root.loadState === "unsupported-entry") return "入口不支持"
                    return "错误"
                }
                color: placeholder.border.color
                font.bold: true
                font.pixelSize: 11
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: root.errorMessage !== ""
                text: root.errorMessage
                color: placeholder.border.color
                font.pixelSize: 9
                wrapMode: Text.Wrap
                width: root.width - 16
                horizontalAlignment: Text.AlignHCenter
            }
        }

        // 恢复入口：点击触发真实 reload
        MouseArea {
            anchors.fill: parent
            onClicked: root.reload()
        }
    }

    onReloadTokenChanged: root._startLoad()
    onAssetIdChanged: root.reload()
    onAssetVersionChanged: root.reload()
    signal reloadRequested()
}
