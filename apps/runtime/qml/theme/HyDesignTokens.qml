pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 华颜运行时样式令牌。
    // 所有产品化基础组件优先从这里取值，避免在页面模板和壳层里继续散落视觉常量。
    //
    // 批 1 值对齐（HR-06 D105/D106/D107 裁定，2026-09-19）：
    //   canonical = `HyTokens`(原子值域) + `HyTheme`(语义层)。
    //   本文件与 `HySharedDesignTokens` 属**零独有**重复源 ⇒ 值对齐到 canonical。
    //   R1（canonical 有定义）⇒ 取 canonical 值；⚠ 项（canonical 未定义）⇒
    //   取**消费面最大组现值**提升为 canonical（零变更优先）。
    //   受影响文件清单与回归口径：见 #930 / #1311 登记（D107 裁定）。

    // Colors aligned with shared HyThemeTokens (`.agents/skills/ui-ux-pro/` skill)
    readonly property color colorBgBase: "#1A1A2E"
    readonly property color colorBgPanel: "#16213E"
    readonly property color colorBgPanelAlt: "#0F3460"
    readonly property color colorBorder: "#2A3A55"
    readonly property color colorBorderSoft: "#1E2D45"
    readonly property color colorAccent: "#2196F3"
    // 强调底上的文字色（runtime 侧同名同值；裁定 D124a=①）。
    readonly property color onAccentText: "#ffffff"
    readonly property color colorSuccess: "#4CAF50"
    readonly property color colorWarning: "#FFA500"
    readonly property color colorDanger: "#FF4444"
    readonly property color colorTextPrimary: "#E0E0E0"
    readonly property color colorTextSecondary: "#9E9E9E"

    readonly property int spaceXs: 4
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24

    // R1 对齐：radiusMd 10→8 · radiusLg 16→12 · radiusXl 20→16（canonical=HyTokens）
    readonly property int radiusSm: 6
    readonly property int radiusMd: 8
    readonly property int radiusLg: 12
    readonly property int radiusXl: 16

    readonly property int borderThin: 1
    readonly property int dividerThin: 1

    readonly property int fontXs: 10
    readonly property int fontSm: 11
    readonly property int fontMd: 13
    readonly property int fontLg: 16
    readonly property int fontXl: 20

    // shadowElevationLow 为 ⚠ 项（canonical 未定义）⇒ 取本组现值 0.0（零变更）。
    readonly property real shadowElevationLow: 0.0
    readonly property real shadowElevationMid: 2.0
    readonly property real shadowElevationHigh: 4.0
    readonly property real shadowElevationHighest: 8.0
    // R1 对齐：shadowBlurLow 6→4 · Mid 12→8 · High 20→16（canonical=HyTokens）
    readonly property real shadowBlurLow: 4
    readonly property real shadowBlurMid: 8
    readonly property real shadowBlurHigh: 16
    readonly property color shadowColorBase: "#1B2633"
    // R1 对齐：shadowAlphaLow .15→.08 · Mid .25→.12 · High .35→.16（canonical=HyTokens）
    readonly property real shadowAlphaLow: 0.08
    readonly property real shadowAlphaMid: 0.12
    readonly property real shadowAlphaHigh: 0.16

    readonly property real opacityDisabled: 0.38
    readonly property real opacityIdle: 0.62
    readonly property real opacityNormal: 1.0
    readonly property real opacityHover: 0.85
    readonly property real opacityActive: 1.0
    readonly property real opacityEmphasisHigh: 1.0
    readonly property real opacityEmphasisMid: 0.78
    readonly property real opacityEmphasisLow: 0.56
    readonly property real opacityOverlay: 0.60

    readonly property color stateNormal: colorAccent
    readonly property color stateSuccess: colorSuccess
    // R1 对齐：canonical `HyTokens.stateWarning=#D88700`（原为 colorWarning 别名 ⇒ 值冲突）
    readonly property color stateWarning: "#D88700"
    readonly property color stateDanger: colorDanger
    readonly property real statePulseSpeed: 1.2
    readonly property int stateTransitionMs: 200

    readonly property int densityCompactPadding: 4
    readonly property int densityNormalPadding: 8
    readonly property int densityRelaxedPadding: 12
    readonly property int dividerHair: 1
    readonly property int dividerSoft: 2
    readonly property real dividerOpacity: 0.15
    readonly property color dividerColor: colorBorderSoft
    readonly property int lineHeightTight: 14
    readonly property int lineHeightNormal: 18
    readonly property int lineHeightRelaxed: 24

    // ── 产品页面色板（`page*`，D111-a=A）：由 Runtime/Designer 页面存量散值**反推**，
    //    取值 = 该族最高频值（零视觉变更优先）；与 canonical（`HyTokens`/`HyTheme`）
    //    是**并存的一套页面级色板**（canonical 管设计系统部件，`page*` 管页面壳/画布）。
    //    ⚠️ 三个宿主（本文件 / `HySharedDesignTokens` / `HyThemeTokens`）必须保持同值。
    readonly property color pageSurfaceDeep: "#08111A"
    readonly property color pageSurfaceRaised: "#1B2838"
    readonly property color pageAccentPrimary: "#4EB2FF"
    readonly property color pageAccentStrong: "#2563EB"
    readonly property color pageSuccess: "#24D18B"
    readonly property color pageDanger: "#F44336"
    readonly property color pageWarning: "#FF9F43"
    readonly property color pageWarningAmber: "#FFC107"
    readonly property color pageTextPrimary: "#E6F0FB"
    readonly property color pageTextSecondary: "#8DA5BF"
    readonly property color pageTextMuted: "#78909C"
    readonly property color pageTextDim: "#546E7A"
    readonly property color pageTextMutedAlt: "#90A4AE"
    readonly property color pageAccentSoft: "#9BB8DA"
    readonly property color pageSurfacePanel: "#2B5676"
    readonly property color pageSurfacePanelRaised: "#23425F"
    readonly property color pageSurfaceAlarmDeep: "#3D0000"
    readonly property color pageSurfaceWarnDeep: "#2A1500"

    // ── 设备/场景状态底（`stateBg*`，D112-a=A）：浅色状态底为**工业设备状态表达**（暗场景中的浅色状态块），
    //    语义保留、只去硬编码；**不得**改为暗色（会改变状态语义）。
    readonly property color stateBgAlarm: "#FFEBEE"
    readonly property color stateBgWarn: "#FFF8E1"
    readonly property color stateBgOk: "#E8F5E9"
    readonly property color stateBgIdle: "#F5F5F5"
    readonly property color stateBorderAlarm: "#FFCDD2"
    readonly property color stateBorderWarn: "#FFE0B2"

    // ── 图表序列色（`chartSeries1..6`，D112-a=A）
    readonly property color chartSeries1: "#2196F3"
    readonly property color chartSeries2: "#00BCD4"
    readonly property color chartSeries3: "#9C27B0"
    readonly property color chartSeries4: "#E91E63"
    readonly property color chartSeries5: "#26C6DA"
    readonly property color chartSeries6: "#AB47BC"

    // ── C 类扩展族（D115-b=A，2026-09-20）：值 = 该族最高频残余色（零变更优先）
    readonly property color pageAccentLight: "#9FD3FF"
    readonly property color pageAccentCyan: "#2DC6FF"
    readonly property color pageTextNeutral: "#808080"
    readonly property color pageDangerSoft: "#FF6B6B"
    readonly property color pageSuccessSoft: "#7DD3A7"
    readonly property color pageWarningSoft: "#FBBF24"
    readonly property color chartSeries7: "#9775FA"
    readonly property color pageSurfaceViolet: "#444466"
    // 注：`#FFFFFF`/`#000000` **不建 token**（纯白/纯黑=语义极值；门禁已保护）
}
