pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: "transparent"
    
    // Signal when an event is selected
    signal eventSelected(string eventName)
    
    property string currentEvent: "单击时"
    
    ColumnLayout {
        anchors.fill: parent
        spacing: 2
        
        // Section header
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.bottomMargin: 4
            text: "事件类型"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
        }
        
        Repeater {
            model: ["加载时", "单击时", "双击时", "值变化时", "鼠标移入时", "鼠标移出时", "报警触发时", "定时触发时"]
            delegate: Rectangle {
                required property string modelData
                Layout.fillWidth: true
                implicitHeight: 36
                radius: 4
                color: modelData === root.currentEvent ? HyPrototypeTheme.primaryBlue : "transparent"
                
                Text {
                    anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 12 }
                    text: modelData
                    color: modelData === root.currentEvent ? HyPrototypeTheme.bgLight : HyPrototypeTheme.ink
                    font.pixelSize: 13
                }
                
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.currentEvent = modelData
                        root.eventSelected(modelData)
                    }
                }
            }
        }
    }
}
