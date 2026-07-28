pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：编辑器页宿主（原 HyDesignerWindow.qml 的 editorPage Component）
DesignerWorkspacePane {
    id: workspacePane
    anchors.fill: parent
    designerContext: designerWindow
    hasProject: designerWindow.designerState !== "welcome"
    templateModel: templateModel
    pageModel: pageModel
    layerModel: layerModel
    libraryModel: libraryModel
    assetModel: assetModel
    deviceModelEditor: deviceModelEditor
    fbCanvasController: fbCanvasController
}
