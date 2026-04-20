pragma ComponentBehavior: Bound

import QtQuick
import "../../../src" as LegacyDesigner

LegacyDesigner.DesignerShell {
    // 正式活跃 root 开始承载窗口级入口配置，旧壳逐步下沉为兼容实现。
    title: "Huayan SCADA Designer"
}
