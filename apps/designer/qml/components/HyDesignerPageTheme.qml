pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

pragma Singleton
// Designer 正式页面令牌桥：所有取值直接引用唯一权威 HyTokens，不再保留第二套硬编码色板。
// 属性名维持兼容（生产页面已大量使用），但值只有一个事实源；历史原型资产仍用 HyPrototypeTheme。
QtObject {
    // Panel & Surface Colors
    readonly property color panel: HyTokens.surfacePanel
    readonly property color panelAlt: HyTokens.fillReadOnly
    readonly property color panelSoft: HyTokens.surfacePanelAlt
    readonly property color border: HyTokens.borderSubtle
    readonly property color ink: HyTokens.textPrimary
    readonly property color muted: HyTokens.textSecondary
    readonly property color accent: HyTokens.brandPrimary
    readonly property color highlight: HyTokens.brandPrimaryHover

    // Semantic Colors
    readonly property color success: HyTokens.stateGood
    readonly property color danger: HyTokens.stateCritical
    readonly property color warning: HyTokens.stateWarning
    readonly property color info: HyTokens.stateSimulated

    // Background Variants
    readonly property color bgDark: HyTokens.surfaceCanvas
    readonly property color bgDarker: HyTokens.surfacePanelAlt
    readonly property color bgNav: HyTokens.surfacePanel
    readonly property color bgTopbar: HyTokens.surfacePanel
    readonly property color rowActive: HyTokens.selectionBackground
    readonly property color rowInactive: HyTokens.surfacePanel
    readonly property color tableHeader: HyTokens.fillReadOnly

    // Typography（统一到 HyTokens 的真实字体族）
    readonly property string headingFont: HyTokens.fontFamily
    readonly property string bodyFont: HyTokens.fontFamily
    readonly property string monoFont: HyTokens.fontCodeFamily

    // Spacing
    readonly property int spacingXs: HyTokens.spaceXs
    readonly property int spacingSm: HyTokens.spaceSm
    readonly property int spacingMd: HyTokens.spaceMd
    readonly property int spacingLg: HyTokens.spaceLg
    readonly property int marginPage: HyTokens.spaceMd

    // Border Radii
    readonly property int radiusSm: HyTokens.radiusSm
    readonly property int radiusMd: HyTokens.radiusMd
    readonly property int radiusLg: HyTokens.radiusLg
    readonly property int radiusXl: HyTokens.radiusXl

    // 兼容别名（历史属性名 → 同一 HyTokens 值）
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
