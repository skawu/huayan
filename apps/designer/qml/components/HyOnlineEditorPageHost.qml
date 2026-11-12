pragma ComponentBehavior: Bound
import QtQuick
import "../online" as OnlineComponents

// T6-1 提取：在线编辑器页宿主（原 HyDesignerWindow.qml 的 onlineEditorPage Component）
OnlineComponents.HyOnlineWorkspacePane {
    id: onlinePane
    anchors.fill: parent
    panelColor: designerWindow.panel
    panelAltColor: designerWindow.panelAlt
    borderColor: designerWindow.border
    inkColor: designerWindow.ink
    mutedInkColor: designerWindow.mutedInk
    accentColor: designerWindow.accent
    headingFontFamily: designerWindow.headingFont
    monoFontFamily: designerWindow.monoFont
}
