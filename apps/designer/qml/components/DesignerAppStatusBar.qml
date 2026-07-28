pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：底部状态栏（原 HyDesignerWindow.qml 的 footer）
DesignerStatusBar {
    currentTool: designerWindow.currentTool
    canvasZoom: designerWindow.canvasZoom
    currentPageTitle: designerWindow.currentPageTitle
    currentPageTemplateLabel: designerWindow.currentPageTemplateLabel
    selectedLibraryLabel: designerWindow.selectedLibraryLabel
    selectedObjectSummary: designerWindow.selectedObjectSummary
    projectDirty: designerWindow.projectDirty
    hasProject: designerWindow.designerState !== "welcome"
    statusMessage: designerWindow.statusMessage
    monoFontFamily: designerWindow.monoFont
    modeOnline: designerWindow.modeOnline
}
