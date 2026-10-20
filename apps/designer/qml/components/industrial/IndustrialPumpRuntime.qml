pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// 运行态水泵（② 模型驱动看板）：设计态渲染 + 经 tagManager 绑定标签实时值。
Item {
    id: root
    property string assetId: ""
    property string title: "水泵"
    property bool running: true
    property bool fault: false
    property var pressure: 0
    property var flow: 0
    property var bindingModels: []

    function applyBinding(model) {
        if (!model)
            return
        var ref = model.sourceRef || model.tag || ""
        if (ref === "" || typeof tagManager === "undefined")
            return
        try {
            var v = tagManager.getTagValue(ref)
            if (v !== undefined && v !== null)
                root[model.targetProperty] = v
        } catch (e) {
        }
    }

    Component.onCompleted: {
        for (var i = 0; i < root.bindingModels.length; ++i)
            root.applyBinding(root.bindingModels[i])
    }

    Timer {
        id: poll
        interval: 500
        repeat: true
        running: root.bindingModels && root.bindingModels.length > 0
                && typeof tagManager !== "undefined"
        onTriggered: {
            for (var i = 0; i < root.bindingModels.length; ++i)
                root.applyBinding(root.bindingModels[i])
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "#161c26"
        border.width: 1
        border.color: root.fault ? "#e0533d" : (root.running ? "#2c3a4f" : "#3a3f4a")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { text: root.title; color: "#cdd6e4"; font.pixelSize: 13; font.bold: true }
            Text { text: root.running ? "运行中" : "停止"; color: root.running ? "#5fd39b" : "#9aa3b2"; font.pixelSize: 12 }
            Text { text: "压力 " + (root.pressure !== undefined && root.pressure !== null ? root.pressure : "--") + " MPa"; color: "#ffffff"; font.pixelSize: 13 }
            Text { text: "流量 " + (root.flow !== undefined && root.flow !== null ? root.flow : "--") + " m³/h"; color: "#ffffff"; font.pixelSize: 13 }
            Text { text: root.fault ? "故障" : "正常"; color: root.fault ? "#e0533d" : "#5fd39b"; font.pixelSize: 11 }
        }
    }
}
