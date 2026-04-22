pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

HyRuntimeWindow {
    // 正式 Runtime 顶层窗口，直接落在正式 app 路径。
    title: "Huayan SCADA Runtime"
    visibility: Window.FullScreen
    flags: Qt.Window
}
