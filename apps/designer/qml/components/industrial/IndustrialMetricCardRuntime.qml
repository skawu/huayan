pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// 运行态指标卡（② 模型驱动看板）：设计态渲染 + 经 tagManager 绑定标签实时值。
// bindingModels 由宿主从组件元数据透传（sourceRef -> targetProperty）；
// 采用防御式轮询（不依赖具体信号签名），tagManager 不可用时静默退化为设计态值。
Item {
    id: root
    property string assetId: ""
    property string title: "指标卡"
    property string unit: ""
    property var value: 0
    property string status: "normal"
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
        border.color: root.status === "alarm" ? "#e0533d"
                     : (root.status === "warning" ? "#e0a93d" : "#2c3a4f")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text {
                text: root.title
                color: "#cdd6e4"
                font.pixelSize: 13
                font.bold: true
                width: parent.width
                elide: Text.ElideRight
            }
            Text {
                text: (root.value !== undefined && root.value !== null ? root.value : "--")
                      + (root.unit ? " " + root.unit : "")
                color: "#ffffff"
                font.pixelSize: 26
                font.bold: true
            }
            Text {
                text: root.status === "alarm" ? "告警"
                     : (root.status === "warning" ? "预警" : "正常")
                color: root.status === "alarm" ? "#e0533d"
                     : (root.status === "warning" ? "#e0a93d" : "#5fd39b")
                font.pixelSize: 11
            }
        }
    }
}
