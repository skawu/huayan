pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: "transparent"
    
    property string actionType: "打开页面"
    
    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        
        // Section: 动作类型
        Text {
            text: "动作类型"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
        }
        
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border
            
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                
                Text {
                    text: root.actionType
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 13
                }
                
                Item { Layout.fillWidth: true }
                
                Text { text: "▼"; color: HyPrototypeTheme.muted; font.pixelSize: 10 }
            }
        }
        
        // Section: 参数配置 (placeholder area - changes based on action type)
        Text {
            text: "参数配置"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
        }
        
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border
            
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                
                // Target page (for "打开页面" action type)
                Text { text: "目标页面"; color: HyPrototypeTheme.muted; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyPrototypeTheme.tableHeader; border.width: 1; border.color: HyPrototypeTheme.border
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: "/home/dashboard"; color: HyPrototypeTheme.ink; font.pixelSize: 12 }
                }
                
                // Parameter name
                Text { text: "参数名称"; color: HyPrototypeTheme.muted; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyPrototypeTheme.tableHeader; border.width: 1; border.color: HyPrototypeTheme.border
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: "pageId"; color: HyPrototypeTheme.ink; font.pixelSize: 12 }
                }
                
                // Parameter value
                Text { text: "参数值"; color: HyPrototypeTheme.muted; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyPrototypeTheme.tableHeader; border.width: 1; border.color: HyPrototypeTheme.border
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: ""; color: HyPrototypeTheme.ink; font.pixelSize: 12 }
                }
            }
        }
    }
}
