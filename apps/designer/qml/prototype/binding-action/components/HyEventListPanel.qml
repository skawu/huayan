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
    
    property string currentEvent: "单击"
    
    ColumnLayout {
        anchors.fill: parent
        spacing: 2
        
        Repeater {
            model: ["单击", "双击", "按下", "松开", "鼠标移入", "鼠标移出", "值变化"]
            delegate: Rectangle {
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
