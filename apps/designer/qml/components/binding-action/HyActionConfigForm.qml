pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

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
            color: HyTokens.textSecondary
            font.pixelSize: 12
            font.bold: true
        }
        
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 4
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.borderSubtle
            
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                
                Text {
                    text: root.actionType
                    color: HyTokens.textPrimary
                    font.pixelSize: 13
                }
                
                Item { Layout.fillWidth: true }
                
                Text { text: "▼"; color: HyTokens.textSecondary; font.pixelSize: 10 }
            }
        }
        
        // Section: 参数配置 (placeholder area - changes based on action type)
        Text {
            text: "参数配置"
            color: HyTokens.textSecondary
            font.pixelSize: 12
            font.bold: true
        }
        
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 4
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.borderSubtle
            
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                
                // Target page (for "打开页面" action type)
                Text { text: "目标页面"; color: HyTokens.textSecondary; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyTokens.fillReadOnly; border.width: 1; border.color: HyTokens.borderSubtle
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: "/home/dashboard"; color: HyTokens.textPrimary; font.pixelSize: 12 }
                }
                
                // Parameter name
                Text { text: "参数名称"; color: HyTokens.textSecondary; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyTokens.fillReadOnly; border.width: 1; border.color: HyTokens.borderSubtle
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: "pageId"; color: HyTokens.textPrimary; font.pixelSize: 12 }
                }
                
                // Parameter value
                Text { text: "参数值"; color: HyTokens.textSecondary; font.pixelSize: 12 }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4; color: HyTokens.fillReadOnly; border.width: 1; border.color: HyTokens.borderSubtle
                    Text { anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
                           text: ""; color: HyTokens.textPrimary; font.pixelSize: 12 }
                }
            }
        }
    }
}
