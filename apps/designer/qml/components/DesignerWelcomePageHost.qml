pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：欢迎页宿主（原 HyDesignerWindow.qml 的 welcomePage Component）
DesignerWelcomePage {
    anchors.fill: parent
    panelColor: designerWindow.panel
    panelAltColor: designerWindow.panelAlt
    accentColor: designerWindow.accent
    borderColor: designerWindow.border
    inkColor: designerWindow.ink
    mutedInkColor: designerWindow.mutedInk
    headingFontFamily: designerWindow.headingFont
    bodyFontFamily: designerWindow.bodyFont

    onNewProjectRequested: designerWindow.resetProject()
    onOpenProjectRequested: designerWindow.openProject()
    onOpenSampleRequested: {
        openProjectFromPath("file:///examples/projects/v1/huayan-v1-baseline.hy")
    }
    onOpenRecentRequested: function(filePath) {
        openProjectFromPath("file:///" + filePath)
    }
    onRunProjectRequested: {
        if (currentProjectFile.length > 0) {
            statusMessage = "Running project..."
        }
    }
}
