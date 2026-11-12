pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Dialogs

// T6-1 提取：标准文件/消息对话框集合（原 HyDesignerWindow.qml 内联的 5 个对话框）
// 通过属性别名向窗口暴露，保持 DesignerLogic.js 中以 openProjectDialog.open() 等 id 调用不变。
Item {
    property alias openProjectDialog: openProjectDialog
    property alias saveProjectDialog: saveProjectDialog
    property alias exportPackageDialog: exportPackageDialog
    property alias messageDialog: messageDialog
    property alias confirmRemoveDialog: confirmRemoveDialog
    property alias migrationDialog: migrationDialog

    FileDialog {
        id: openProjectDialog
        title: "Open Project"
        nameFilters: ["Huayan Project (*.hy)", "Legacy Huayan JSON (*.huayan.json)", "JSON files (*.json)"]
        onAccepted: designerWindow.openProjectFromPath(selectedFile)
    }

    FileDialog {
        id: saveProjectDialog
        title: "Save Project"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "hy"
        nameFilters: ["Huayan Project (*.hy)", "Legacy Huayan JSON (*.huayan.json)", "JSON files (*.json)"]
        onAccepted: designerWindow.saveProjectToPath(selectedFile)
    }

    FileDialog {
        id: exportPackageDialog
        title: "导出项目"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "hyr"
        nameFilters: ["Huayan Runtime Package (*.hyr)"]
        onAccepted: designerWindow.exportProjectToPath(selectedFile)
    }

    MessageDialog {
        id: messageDialog
        title: "Huayan Designer"
        text: ""
    }

    MessageDialog {
        id: confirmRemoveDialog
        title: "Remove Page"
        text: "Are you sure you want to remove the current page?"
        buttons: MessageDialog.Yes | MessageDialog.No
        onAccepted: {
            designerWindow.doRemoveCurrentPage()
        }
    }

    // #1222 Round-3 finding 1/5：HR-06 冻结迁移 UX ——
    // 先呈现 legacy-migration-required 与「转换并打开 / 取消」，绝不自动迁移。
    MessageDialog {
        id: migrationDialog
        title: "Legacy Project Conversion"
        text: "This project uses a legacy format. Convert it to the canonical format and open?"
        buttons: MessageDialog.Yes | MessageDialog.No
        onAccepted: designerWindow.confirmMigrationFromPath()
        onRejected: designerWindow.cancelMigration()
    }
}
