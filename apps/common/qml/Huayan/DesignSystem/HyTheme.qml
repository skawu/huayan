pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick
import Huayan.DesignSystem

// HyTheme —— Designer Alpha 浅色主题门面。
// Runtime 页面主题与 Designer 应用壳分离；Alpha 仅实现浅色 Designer 主题。
// 保留未来主题切换的接口（kind / isDark），但不实现或宣称支持完整暗色主题。
// 控件状态颜色在此集中解析，保证“统一状态处理”：所有基础控件消费本门面的调色板，
// 不在控件内部自行计算状态色。
QtObject {
    // 主题元数据（未来多主题切换的预留接口，Alpha 仅 light 生效）。
    readonly property string name: "designer-light"
    readonly property string kind: "light"
    readonly property bool isDark: false

    // ── 表面语义 ──
    readonly property color surfaceCanvas: HyTokens.surfaceCanvas
    readonly property color surfacePanel: HyTokens.surfacePanel
    readonly property color surfacePanelAlt: HyTokens.surfacePanelAlt
    readonly property color surfaceElevated: HyTokens.surfaceElevated
    readonly property color surfaceOverlay: HyTokens.surfaceOverlay

    // ── 文字语义 ──
    readonly property color textPrimary: HyTokens.textPrimary
    readonly property color textSecondary: HyTokens.textSecondary
    readonly property color textDisabled: HyTokens.textDisabled
    readonly property color textOnAccent: HyTokens.textOnAccent

    // ── 品牌 / 选择 ──
    readonly property color accent: HyTokens.brandPrimary
    readonly property color accentHover: HyTokens.brandPrimaryHover
    readonly property color accentPressed: HyTokens.brandPrimaryPressed
    readonly property color selectionBackground: HyTokens.selectionBackground
    readonly property color selectionText: HyTokens.selectionText

    // ── 边框 ──
    readonly property color borderSubtle: HyTokens.borderSubtle
    readonly property color borderStrong: HyTokens.borderStrong
    readonly property color focusRing: HyTokens.borderFocus

    // ── 语义状态色（工业语义完整集透传）──
    readonly property color stateGood: HyTokens.stateGood
    readonly property color stateUncertain: HyTokens.stateUncertain
    readonly property color stateBad: HyTokens.stateBad
    readonly property color stateWarning: HyTokens.stateWarning
    readonly property color stateCritical: HyTokens.stateCritical
    readonly property color stateStale: HyTokens.stateStale
    readonly property color stateSimulated: HyTokens.stateSimulated
    readonly property color stateOffline: HyTokens.stateOffline

    // ── 统一控件调色板（状态 -> 颜色集中映射）──
    // 通用控件（按钮、工具按钮、列表/表格项、标签）的填充与文字。
    readonly property color controlFill: HyTokens.surfacePanel
    readonly property color controlFillHover: HyTokens.surfacePanelAlt
    readonly property color controlFillPressed: HyTokens.borderSubtle
    readonly property color controlText: HyTokens.textPrimary
    readonly property color controlTextHint: HyTokens.textSecondary
    readonly property color controlTextDisabled: HyTokens.textDisabled
    readonly property color controlBorder: HyTokens.borderSubtle
    readonly property color controlBorderHover: HyTokens.borderStrong

    // 选中态：浅蓝背景 + 品牌文字，独立于按下态。
    readonly property color controlSelectedFill: HyTokens.selectionBackground
    readonly property color controlSelectedText: HyTokens.selectionText
    readonly property color controlSelectedBorder: HyTokens.brandPrimary

    // 禁用态：浅灰填充 + 降饱和文字，与只读态区分。
    readonly property color controlDisabledFill: HyTokens.fillDisabled
    readonly property color controlDisabledText: HyTokens.textDisabled
    readonly property color controlDisabledBorder: HyTokens.borderSubtle

    // 只读态：极浅填充 + 强边框与“只读”文案（非颜色线索），文字保持可读。
    readonly property color controlReadOnlyFill: HyTokens.fillReadOnly
    readonly property color controlReadOnlyText: HyTokens.textPrimary
    readonly property color controlReadOnlyBorder: HyTokens.borderStrong

    // 输入控件专属调色板。
    readonly property color inputFill: HyTokens.surfacePanel
    readonly property color inputText: HyTokens.textPrimary
    readonly property color inputBorder: HyTokens.borderSubtle
    readonly property color inputBorderHover: HyTokens.borderStrong
    readonly property color inputBorderFocus: HyTokens.brandPrimary
    readonly property color inputErrorBorder: HyTokens.stateCritical
    readonly property color inputDisabledFill: HyTokens.fillDisabled
    readonly property color inputDisabledText: HyTokens.textDisabled
    readonly property color inputReadOnlyFill: HyTokens.fillReadOnly
    readonly property color inputReadOnlyText: HyTokens.textPrimary
    readonly property color inputReadOnlyBorder: HyTokens.borderStrong

    // ── 焦点环（来自令牌）──
    readonly property color focusRingColor: HyTokens.focusRingColor
    readonly property int focusRingWidth: HyTokens.focusRingWidth
    readonly property int focusRingOffset: HyTokens.focusRingOffset

    // ── 圆角透传 ──
    readonly property int radiusSm: HyTokens.radiusSm
    readonly property int radiusMd: HyTokens.radiusMd
    readonly property int radiusLg: HyTokens.radiusLg
    readonly property int radiusXl: HyTokens.radiusXl

    // ── 字体角色（强类型透传）──
    readonly property string fontFamily: HyTokens.fontFamily
    readonly property string fontCodeFamily: HyTokens.fontCodeFamily
    readonly property int fontSizeWorkspaceTitle: HyTokens.fontSizeWorkspaceTitle
    readonly property int fontSizePanelTitle: HyTokens.fontSizePanelTitle
    readonly property int fontSizeBody: HyTokens.fontSizeBody
    readonly property int fontSizeControl: HyTokens.fontSizeControl
    readonly property int fontSizeCaption: HyTokens.fontSizeCaption
    readonly property int fontSizeCode: HyTokens.fontSizeCode
    readonly property int fontWeightTitle: HyTokens.fontWeightTitle
    readonly property int fontWeightControl: HyTokens.fontWeightControl
    readonly property int fontWeightNormal: HyTokens.fontWeightNormal

    // ── 间距透传 ──
    readonly property int spaceXs: HyTokens.spaceXs
    readonly property int spaceSm: HyTokens.spaceSm
    readonly property int spaceMd: HyTokens.spaceMd
    readonly property int spaceLg: HyTokens.spaceLg
    readonly property int spaceXl: HyTokens.spaceXl
}
