pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 批 2 值对齐 + 缺陷修复（HR-06 D105/D106/D107 裁定，2026-09-19）：
    //   * 值对齐：本文件与 canonical（`HyTokens`+`HyTheme`）冲突项按裁定改值；
    //   * PCS7 语义面保留：原 PCS7 工业色改为 `pcs7*` 专用 token（供告警面使用），
    //     `colorSuccess/colorWarning/colorDanger` 回归 canonical 值；
    //   * 缺陷修复：`fontBody` 原被重复声明（int 与 string 同名）⇒ 字族项改名 `fontFamilyBody`。
    //   ⚠ 已知未决（F7，待裁）：本文件被外部引用的 43 个名字中约 11 个从未定义
    //     （colorAccent/colorAccentHover/colorAccentSoft/colorBgOverlay/colorBorderHover/
    //      colorWarningSoft/colorSuccessSoft/fontXs/fontSm/pipeFlow/statusText）
    //     ⇒ 属**既有绑定缺陷**，本批**不臆造**，待裁定后补齐。

    // ── Background hierarchy ──
    // 值对齐：PCS7 dark blue #0A1F3A → canonical（#1A1A2E / #16213E）
    readonly property color colorBgBase: "#1A1A2E"
    readonly property color colorBgSurface: "#16213E"
    readonly property color colorBgPanel: "#16213E"

    // 值对齐：语义色回归 canonical；PCS7 原色移入 `pcs7*` 专用面
    readonly property color colorSuccess: "#4CAF50"
    readonly property color colorWarning: "#FFA500"
    readonly property color colorDanger: "#FF4444"
    readonly property color colorDangerSoft: "#7A0000"   // danger dark bg

    // ── F7 补齐（D109-a=A：修复"被引用但从未定义"的运行时绑定缺陷） ──
    readonly property color colorAccent: "#2196F3"
    // 强调底（accent/主色块）上的**文字色**。新增（裁定 D124a=① / D124b=onAccentText）：
    // 为 19 处 `#ffffff` 散值提供**本模块内可达**的同值令牌 ⇒ 迁移后视觉零变化、且不新增 import。
    readonly property color onAccentText: "#ffffff"        // 主强调色（与 HDT/HSDT `colorAccent` 同值 ⇒ 零冲突）
    readonly property color colorAccentHover: "#1976D2"   // 同族加深（Material Blue 700）
    readonly property color colorAccentSoft: "#1E3A5F"    // 选中态低饱和强调底（暗主题适配）
    readonly property color colorBgOverlay: "#1B2633"     // 等同 canonical `surfaceOverlay`
    readonly property color colorBorderHover: "#3A4A6B"   // 相对 `colorBorder #2A3A55` 提亮
    // F7 同类第 10/11 项（首轮清单漏列，本次精确重算发现）：10 处引用为 undefined ⇒ 同规则补零冲突值
    readonly property color colorBorder: "#2A3A55"        // 与 HDT/HSDT `colorBorder` 同值
    readonly property color colorBorderSoft: "#1E2D45"    // 与 HDT/HSDT `colorBorderSoft` 同值

    // ── PCS7 专用面（工业图元/告警面使用；不参与 canonical 对齐） ──
    readonly property color pcs7NormalGreen: "#00FF00"       // Siemens PCS7 normal-green
    readonly property color pcs7WarningYellow: "#FFFF00"     // Siemens PCS7 warning-yellow
    readonly property color pcs7CriticalRed: "#FF0000"       // Siemens PCS7 critical-red
    readonly property color pcs7CriticalRedSoft: "#7A0000"
    readonly property color pcs7WarningYellowSoft: "#5A4A00"
    readonly property color pcs7NormalGreenSoft: "#003A00"

    // ── 工业/过程语义（F7 补齐） ──
    readonly property color pipeFlow: "#4FC3F7"    // 管道流动介质色（`components/process/` 图元域）
    readonly property color statusText: "#9E9E9E"  // 状态文本色（等同 colorTextSecondary）

    readonly property color colorDisabled: "#9E9E9E"     // disabled-gray (skill)

    // ── Text hierarchy (skill dark mode) ──
    readonly property color colorTextPrimary: "#E0E0E0"  // highest emphasis
    readonly property color colorTextSecondary: "#9E9E9E" // body text
    readonly property color colorTextMuted: "#757575"    // secondary info
    readonly property color colorTextDisabled: "#616161" // disabled text

    // ── Spacing (skill: container 16, card 12, gap 8) ──
    // 值对齐：spaceXs 6 → 4（canonical）
    readonly property int spaceXxs: 4
    readonly property int spaceXs: 4
    readonly property int spaceSm: 8     // skill: component gap
    readonly property int spaceMd: 12    // skill: card internal padding
    readonly property int spaceLg: 16    // skill: container padding
    readonly property int spaceXl: 24
    readonly property int spaceXxl: 32

    // ── Border radius ──
    // 值对齐：radiusSm 4 → 6（canonical）
    readonly property int radiusSm: 6
    readonly property int radiusMd: 8
    readonly property int radiusLg: 12
    readonly property int radiusXl: 16

    // ── Border widths ──
    readonly property int borderThin: 1
    readonly property int borderNormal: 2
    readonly property int borderThick: 3

    // ── Font sizes (skill: 8/10/12/18/24 pt) ──
    // F7 补齐：与 HDT/HSDT 及 canonical `fontSizeCaption` 一致
    readonly property int fontXs: 10
    readonly property int fontSm: 11
    readonly property int fontAux: 10     // 8pt → ~10px auxiliary
    readonly property int fontLabel: 12   // 10pt → ~12px label
    readonly property int fontBodyPx: 14  // 12pt → ~14px body（原 `fontBody` 数值位；见下）
    readonly property int fontMd: 13      // 值对齐：14 → 13（canonical）
    readonly property int fontLg: 16
    readonly property int fontXl: 20     // 值对齐：21 → 20（canonical）
    readonly property int fontXxl: 28    // 24pt → ~28px card value
    readonly property int fontDisplay: 32
    readonly property int fontHero: 42

    // ── Font families (skill: Noto Sans SC) ──
    // 缺陷修复：原 `fontBody` 同时被声明为 int 与 string（duplicated-name）
    // ⇒ 字族项改为 `fontFamily*`；数值项保留为 `fontBody`（兼容既有 6 处按字号消费）
    readonly property int fontBody: 14
    readonly property string fontFamilyHeading: "Noto Sans SC"
    readonly property string fontFamilyBody: "Noto Sans SC"
    readonly property string fontHeading: "Noto Sans SC"
    readonly property string fontMono: "Noto Sans Mono"

    // ── Shadow elevation ──
    // 值对齐：1.0/3.0/6.0 → 0.0/2.0/4.0；blur 8/16/24 → 4/8/16；shadowColor → #1B2633（canonical）
    readonly property real shadowElevationLow: 0.0
    readonly property real shadowElevationMid: 2.0
    readonly property real shadowElevationHigh: 4.0
    readonly property real shadowBlurLow: 4
    readonly property real shadowBlurMid: 8
    readonly property real shadowBlurHigh: 16
    readonly property color shadowColor: "#1B2633"
    readonly property real shadowOpacityLow: 0.2
    readonly property real shadowOpacityMid: 0.3
    readonly property real shadowOpacityHigh: 0.4

    // ── Opacity ──
    readonly property real opacityDisabled: 0.38
    readonly property real opacityHover: 0.85
    readonly property real opacityActive: 1.0

    // ── Animation (skill: only transition + Behavior, sparingly) ──
    readonly property int transitionFast: 150
    readonly property int transitionNormal: 250
    readonly property int transitionSlow: 400

    // ── Depth ──
    readonly property int elevationLevel1: 1
    readonly property int elevationLevel2: 2
    readonly property int elevationLevel3: 3
    readonly property int elevationLevel4: 4

    // ── 产品页面色板（`page*`，D111-a=A）：与 `HyDesignTokens`/`HySharedDesignTokens` **同值**（三宿主需保持一致）。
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

    // ── 设备/场景状态底（`stateBg*`，D112-a=A）：浅色状态底为**工业设备状态表达**，语义保留、只去硬编码。
    readonly property color stateBgAlarm: "#FFEBEE"
    readonly property color stateBgWarn: "#FFF8E1"
    readonly property color stateBgOk: "#E8F5E9"
    readonly property color stateBgIdle: "#F5F5F5"
    readonly property color stateBorderAlarm: "#FFCDD2"
    readonly property color stateBorderWarn: "#FFE0B2"

    // R1 对齐：canonical `HyTokens.stateWarning=#D88700`（`stateWarning` 属 `state*` 族，
    // 三宿主须同值；此前本宿主缺失 ⇒ P4 一致性门禁抓到的不一致，D122-a=A 修复）。
    readonly property color stateWarning: "#D88700"

    // 三宿主同值补齐（D122-a=A / P4 门禁 TOK001）：`stateNormal`/`stateSuccess`/`stateDanger`
    // 此前仅存在于 `HySharedDesignTokens` 与 `HyDesignTokens`（同为裸别名形式）⇒ 本宿主补齐同形定义。
    readonly property color stateNormal: colorAccent
    readonly property color stateSuccess: colorSuccess
    readonly property color stateDanger: colorDanger

    // ── 图表序列色（`chartSeries1..6`，D112-a=A）
    readonly property color chartSeries1: "#2196F3"
    readonly property color chartSeries2: "#00BCD4"
    readonly property color chartSeries3: "#9C27B0"
    readonly property color chartSeries4: "#E91E63"
    readonly property color chartSeries5: "#26C6DA"
    readonly property color chartSeries6: "#AB47BC"

    // ── C 类扩展族（D115-b=A，2026-09-20）：与 `HyDesignTokens`/`HySharedDesignTokens` **同值**
    readonly property color pageAccentLight: "#9FD3FF"
    readonly property color pageAccentCyan: "#2DC6FF"
    readonly property color pageTextNeutral: "#808080"
    readonly property color pageDangerSoft: "#FF6B6B"
    readonly property color pageSuccessSoft: "#7DD3A7"
    readonly property color pageWarningSoft: "#FBBF24"
    readonly property color chartSeries7: "#9775FA"
    readonly property color pageSurfaceViolet: "#444466"
}
