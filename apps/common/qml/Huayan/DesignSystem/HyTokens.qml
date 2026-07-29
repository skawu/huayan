pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick

// HyTokens —— Designer Alpha 不可变设计令牌。
// 唯一令牌事实源：所有 Designer 界面必须通过本对象实现，不得在页面中散落颜色、
// 间距、圆角、字体或焦点常量。
// 颜色与字体层级值来自 G2 冻结基线（Issue #930 关联设计评审）；
// 未给出精确值的令牌采用与批准原型一致的工程尺度（实现映射，不构成新的产品设计决策）。
QtObject {
    // ── 品牌色 ──
    readonly property color brandPrimary: "#2563EB"
    readonly property color brandPrimaryHover: "#1E55C9"
    // 按下态：在品牌主色基础上加深，属实现映射（批准原型未单列精确值）。
    readonly property color brandPrimaryPressed: "#1A4DB0"
    readonly property color brandSoft: "#EAF2FF"

    // ── 表面色 ──
    readonly property color surfaceCanvas: "#F3F5F7"
    readonly property color surfacePanel: "#FFFFFF"
    // 次级面板：在画布与面板之间的浅灰，实现映射。
    readonly property color surfacePanelAlt: "#ECEFF3"
    readonly property color surfaceElevated: "#FFFFFF"
    // 模态遮罩：中性深色的半透明实现映射。
    readonly property color surfaceOverlay: "#1B2633"

    // ── 文字色 ──
    readonly property color textPrimary: "#1B2633"
    readonly property color textSecondary: "#647386"
    // 禁用文字：在次要文字基础上进一步降饱和，实现映射。
    readonly property color textDisabled: "#9AA6B2"
    readonly property color textOnAccent: "#FFFFFF"

    // ── 选择色 ──
    readonly property color selectionBackground: "#EAF2FF"
    // 选择态文字：沿用品牌主色，实现映射。
    readonly property color selectionText: "#2563EB"

    // ── 语义状态色 ──
    readonly property color stateGood: "#1E9E68"
    readonly property color stateWarning: "#D88700"
    readonly property color stateCritical: "#D94343"
    readonly property color stateOffline: "#7A8794"

    // ── 边框 ──
    // 细分隔线/边框，实现映射（批准原型用浅灰描边）。
    readonly property color borderSubtle: "#E2E8F0"
    readonly property color borderStrong: "#CBD5E1"
    // 焦点环颜色：沿用品牌主色。
    readonly property color borderFocus: "#2563EB"

    // ── 字体族 ──
    readonly property string fontFamily: "Segoe UI, Microsoft YaHei UI, PingFang SC, sans-serif"
    readonly property string fontCodeFamily: "Cascadia Code, Consolas, Menlo, monospace"

    // ── 字号（像素，与既有工程尺度一致的实现映射）──
    readonly property int fontSizeWorkspaceTitle: 20
    readonly property int fontSizePanelTitle: 16
    readonly property int fontSizeBody: 13
    readonly property int fontSizeControl: 13
    readonly property int fontSizeCaption: 11
    readonly property int fontSizeCode: 12

    // ── 字重 ──
    readonly property int fontWeightTitle: 600
    readonly property int fontWeightControl: 500
    readonly property int fontWeightNormal: 400

    // ── 间距 ──
    readonly property int spaceXs: 4
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24

    // ── 圆角 ──
    readonly property int radiusSm: 6
    readonly property int radiusMd: 8
    readonly property int radiusLg: 12
    readonly property int radiusXl: 16
    // 极小圆角（状态条/徽标内角等微几何），实现映射。
    readonly property int radiusXs: 4

    // ── 边框宽度 ──
    readonly property int borderWidthHair: 1
    readonly property int borderWidthDefault: 1
    readonly property real borderWidthMd: 1.5
    readonly property int borderWidthStrong: 2

    // ── 阴影层级（中性深色 + 不同模糊/偏移/透明度，实现映射）──
    readonly property color shadowColor: "#1B2633"
    readonly property int shadowBlurLow: 4
    readonly property int shadowOffsetYLow: 1
    readonly property real shadowAlphaLow: 0.08
    readonly property int shadowBlurMid: 8
    readonly property int shadowOffsetYMid: 2
    readonly property real shadowAlphaMid: 0.12
    readonly property int shadowBlurHigh: 16
    readonly property int shadowOffsetYHigh: 4
    readonly property real shadowAlphaHigh: 0.16
    readonly property int shadowBlurOverlay: 24
    readonly property int shadowOffsetYOverlay: 8
    readonly property real shadowAlphaOverlay: 0.20

    // ── 焦点环 ──
    readonly property color focusRingColor: "#2563EB"
    readonly property int focusRingWidth: 2
    // 焦点环与控件之间的间隙，保证可见且不粘连。
    readonly property int focusRingOffset: 2

    // ── 图标尺寸 ──
    readonly property int iconSizeSm: 16
    readonly property int iconSizeMd: 20
    readonly property int iconSizeLg: 24

    // ── 控件高度与信息密度 ──
    readonly property int controlHeightSm: 28
    readonly property int controlHeightMd: 32
    readonly property int controlHeightLg: 36
    // 紧凑高度（标签/徽标），实现映射。
    readonly property int controlHeightXs: 22
    readonly property int controlHeightXxs: 18
    readonly property int controlPaddingX: 12
    readonly property int controlPaddingY: 6
    readonly property int controlGap: 8

    // ── 动画时长（仅用于必要的状态过渡，毫秒）──
    readonly property int motionHover: 120
    readonly property int motionPress: 80
    readonly property int motionStandard: 160
}
