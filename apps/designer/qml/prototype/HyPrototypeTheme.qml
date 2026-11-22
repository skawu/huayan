pragma ComponentBehavior: Bound
import QtQuick

pragma Singleton
QtObject {
    // #1177 B｜消除深浅主题混搭：Designer 原型页令牌统一对齐冻结浅色设计系统
    // `Huayan.DesignSystem.HyTokens`（G2 基线）。历史深色令牌（#101a26 / #0b1320 …）
    // 使原型页与浅色应用壳拼接成两套视觉；此处只改令牌取值，不改任何页面结构或
    // 工程契约。属性名全部保留，41 个消费者无需改动即可获得一致的浅色层级。
    // 注意：本单例仅服务于 apps/designer/qml 下的原型页，不涉及 Runtime 共享令牌层。

    // Panel & Surface Colors（对齐 HyTokens.surfacePanel / fillReadOnly / surfacePanelAlt）
    readonly property color panel: "#FFFFFF"
    readonly property color panelAlt: "#F8FAFC"
    readonly property color panelSoft: "#ECEFF3"
    readonly property color border: "#E2E8F0"
    readonly property color ink: "#1B2633"
    readonly property color muted: "#647386"
    readonly property color accent: "#2563EB"
    readonly property color highlight: "#1E55C9"

    // Semantic Colors（对齐 HyTokens 的 state* 语义族）
    readonly property color success: "#1E9E68"
    readonly property color danger: "#D94343"
    readonly property color warning: "#D88700"
    readonly property color info: "#0E7490"

    // Background Variants（对齐 HyTokens.surfaceCanvas / surfacePanelAlt / selectionBackground）
    readonly property color bgDark: "#F3F5F7"
    readonly property color bgDarker: "#ECEFF3"
    readonly property color bgNav: "#FFFFFF"
    readonly property color bgTopbar: "#FFFFFF"
    readonly property color rowActive: "#EAF2FF"
    readonly property color rowInactive: "#FFFFFF"
    readonly property color tableHeader: "#F8FAFC"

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

    // Light theme aliases（保留历史属性名，值与上方浅色令牌完全一致，避免两套色板）
    readonly property color bgLight: "#FFFFFF"
    readonly property color onAccentText: "#FFFFFF"
    readonly property color panelLight: "#F8FAFC"
    readonly property color textPrimary: "#1B2633"
    readonly property color textSecondary: "#647386"
    readonly property color borderLight: "#E2E8F0"
    readonly property color tableHeaderBg: "#F8FAFC"
    readonly property color tableRowHover: "#EAF2FF"
    readonly property color primaryBlue: "#2563EB"
    readonly property color primaryBlueDark: "#1E55C9"
    readonly property color dangerRed: "#D94343"
    readonly property color sidebarDark: "#ECEFF3"
}
