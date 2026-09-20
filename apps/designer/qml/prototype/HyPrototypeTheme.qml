pragma ComponentBehavior: Bound
import QtQuick

pragma Singleton
QtObject {
    // Panel & Surface Colors
    readonly property color panel: "#101a26"
    readonly property color panelAlt: "#162332"
    readonly property color panelSoft: "#1b2c3d"
    readonly property color border: "#23425f"
    readonly property color ink: "#e6f0fb"
    readonly property color muted: "#8da5bf"
    readonly property color accent: "#2563eb"
    readonly property color highlight: "#4eb2ff"

    // Semantic Colors
    readonly property color success: "#24d18b"
    readonly property color danger: "#ef5350"
    readonly property color warning: "#ff9f43"
    readonly property color info: "#4eb2ff"

    // Background Variants
    readonly property color bgDark: "#0b1320"
    readonly property color bgDarker: "#07111b"
    readonly property color bgNav: "#0d1722"
    readonly property color bgTopbar: "#0b1219"
    readonly property color rowActive: "#153a54"
    readonly property color rowInactive: "#0f1b27"
    readonly property color tableHeader: "#0d1a25"

    // Typography
    readonly property string headingFont: "Segoe UI"
    readonly property string bodyFont: "Segoe UI"
    readonly property string monoFont: "Cascadia Mono"

    // Spacing
    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 12
    readonly property int spacingLg: 16
    readonly property int marginPage: 10

    // Border Radii
    readonly property int radiusSm: 5
    readonly property int radiusMd: 8
    readonly property int radiusLg: 10
    readonly property int radiusXl: 13

    // --- Light Theme Properties (for Designer white/light pages) ---
    readonly property color bgLight: "#FFFFFF"
    // 强调底上的文字色（与 common/runtime 两模块同名同值；裁定 D125b=A：原型侧也补，使
    // 仅导入本模块的 designer 原型文件在令牌迁移时"宿主可达"，而不必改 import）。
    readonly property color onAccentText: "#ffffff"
    readonly property color panelLight: "#FAFAFA"
    readonly property color textPrimary: "#262626"
    readonly property color textSecondary: "#595959"
    readonly property color borderLight: "#E8E8E8"
    readonly property color tableHeaderBg: "#FAFAFA"
    readonly property color tableRowHover: "#E6F7FF"
    readonly property color primaryBlue: "#1890FF"
    readonly property color primaryBlueDark: "#0078D4"
    readonly property color dangerRed: "#D32F2F"
    readonly property color sidebarDark: "#001529"
}
