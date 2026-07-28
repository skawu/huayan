pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：应用头部工具栏（原 HyDesignerWindow.qml 的 header 赋值块）
DesignerHeaderToolBar {
    currentProjectName: designerWindow.currentProjectName
    currentProjectFile: designerWindow.currentProjectFile
    currentPageTitle: designerWindow.currentPageTitle
    projectDirty: designerWindow.projectDirty
    themeIndex: designerWindow.themeIndex
    leftPanelVisible: designerWindow.leftPanelVisible
    rightPanelVisible: designerWindow.rightPanelVisible
    canUndo: designerWindow.activeSidebarSection === "fbEditor"
             ? (typeof fbCanvasController !== "undefined" && fbCanvasController ? fbCanvasController.canUndo : false)
             : designerWindow.canUndo
    canRedo: designerWindow.activeSidebarSection === "fbEditor"
             ? (typeof fbCanvasController !== "undefined" && fbCanvasController ? fbCanvasController.canRedo : false)
             : designerWindow.canRedo
    modeOnline: designerWindow.modeOnline
    panelColor: designerWindow.panel
    panelAltColor: designerWindow.panelAlt
    panelSoftColor: designerWindow.panelSoft
    borderColor: designerWindow.border
    highlightColor: designerWindow.highlight
    inkColor: designerWindow.ink
    mutedInkColor: designerWindow.mutedInk
    headingFontFamily: designerWindow.headingFont
    bodyFontFamily: designerWindow.bodyFont
    onNewProjectRequested: designerWindow.resetProject()
    onOpenProjectRequested: designerWindow.openProject()
    onSaveProjectRequested: designerWindow.saveProject()
    onExportProjectRequested: designerWindow.exportProject()
    onThemeSelectionChanged: function(index) { designerWindow.themeIndex = index }
    onToggleLeftPanelRequested: designerWindow.leftPanelVisible = !designerWindow.leftPanelVisible
    onToggleRightPanelRequested: designerWindow.rightPanelVisible = !designerWindow.rightPanelVisible
    onUndoRequested: {
        if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
            fbCanvasController.undo()
        } else {
            designerWindow._undoPropertyEdit()
        }
    }
    onRedoRequested: {
        if (designerWindow.activeSidebarSection === "fbEditor" && typeof fbCanvasController !== "undefined" && fbCanvasController) {
            fbCanvasController.redo()
        } else {
            designerWindow._redoPropertyEdit()
        }
    }
    onToggleModeRequested: designerWindow.toggleDesignerMode()
}
