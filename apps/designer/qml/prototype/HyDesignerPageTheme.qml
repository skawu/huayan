pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

pragma Singleton
// prototype 目录兼容令牌桥：值与正式 components 版同源于 HyTokens。
// 保留此文件仅为满足 prototype 子目录 `import "../.."` 的目录解析；不注册到 qrc 资源系统，
// 运行时唯一令牌桥是 components/HyDesignerPageTheme.qml，避免同名单例冲突。
QtObject {
    readonly property color panel: HyTokens.surfacePanel
    readonly property color panelAlt: HyTokens.fillReadOnly
    readonly property color panelSoft: HyTokens.surfacePanelAlt
    readonly property color border: HyTokens.borderSubtle
    readonly property color ink: HyTokens.textPrimary
    readonly property color muted: HyTokens.textSecondary
    readonly property color accent: HyTokens.brandPrimary
    readonly property color highlight: HyTokens.brandPrimaryHover
    readonly property color success: HyTokens.stateGood
    readonly property color danger: HyTokens.stateCritical
    readonly property color warning: HyTokens.stateWarning
    readonly property color info: HyTokens.stateSimulated
    readonly property color bgDark: HyTokens.surfaceCanvas
    readonly property color bgDarker: HyTokens.surfacePanelAlt
    readonly property color bgNav: HyTokens.surfacePanel
    readonly property color bgTopbar: HyTokens.surfacePanel
    readonly property color rowActive: HyTokens.selectionBackground
    readonly property color rowInactive: HyTokens.surfacePanel
    readonly property color tableHeader: HyTokens.fillReadOnly
    readonly property string headingFont: HyTokens.fontFamily
    readonly property string bodyFont: HyTokens.fontFamily
    readonly property string monoFont: HyTokens.fontCodeFamily
    readonly property int spacingXs: HyTokens.spaceXs
    readonly property int spacingSm: HyTokens.spaceSm
    readonly property int spacingMd: HyTokens.spaceMd
    readonly property int spacingLg: HyTokens.spaceLg
    readonly property int marginPage: HyTokens.spaceMd
    readonly property int radiusSm: HyTokens.radiusSm
    readonly property int radiusMd: HyTokens.radiusMd
    readonly property int radiusLg: HyTokens.radiusLg
    readonly property int radiusXl: HyTokens.radiusXl
    readonly property color bgLight: HyTokens.surfacePanel
    readonly property color onAccentText: HyTokens.textOnAccent
    readonly property color panelLight: HyTokens.fillReadOnly
    readonly property color textPrimary: HyTokens.textPrimary
    readonly property color textSecondary: HyTokens.textSecondary
    readonly property color borderLight: HyTokens.borderSubtle
    readonly property color tableHeaderBg: HyTokens.fillReadOnly
    readonly property color tableRowHover: HyTokens.selectionBackground
    readonly property color primaryBlue: HyTokens.brandPrimary
    readonly property color primaryBlueDark: HyTokens.brandPrimaryHover
    readonly property color dangerRed: HyTokens.stateCritical
    readonly property color sidebarDark: HyTokens.surfacePanelAlt
}
