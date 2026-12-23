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

    // ── 控件状态填充（禁用/只读，实现映射；HyTheme 只引用此处，不得散值）──
    readonly property color fillDisabled: "#F1F4F8"
    readonly property color fillReadOnly: "#F8FAFC"

    // ── 语义状态色（工业语义完整集）──
    // 冻结基线四色：Good / Warning / Critical / Offline。
    readonly property color stateGood: "#1E9E68"
    readonly property color stateWarning: "#D88700"
    readonly property color stateCritical: "#D94343"
    readonly property color stateOffline: "#7A8794"
    // G4/AT-01 要求的其余工业语义（Uncertain / Bad / Stale / Simulated）：
    // 冻结基线未单列精确值，以下为与浅色基线协调的实现映射，非新的产品设计决策。
    // 重要状态不得只依赖颜色：Tag/Badge 同时携带独立标记字形（toneMark）。
    readonly property color stateUncertain: "#6E56CF"
    readonly property color stateBad: "#B42318"
    readonly property color stateStale: "#8A6A16"
    readonly property color stateSimulated: "#0E7490"

    // ── 兼容别名 ──
    // 历史页面引用了这些旧名称；统一映射到当前语义令牌，禁止页面自行定义第二套值。
    readonly property color surfacePanelSoft: surfacePanelAlt
    readonly property color surfaceCanvaser: surfaceCanvas
    readonly property color surfacePanelLight: surfacePanel
    readonly property color borderSubtleLight: borderSubtle
    readonly property color brandPrimaryDark: brandPrimaryPressed
    readonly property color fillReadOnlyBg: fillReadOnly
    readonly property color stateCriticalRed: stateCritical

    // ── 边框 ──
    // 细分隔线/边框，实现映射（批准原型用浅灰描边）。
    readonly property color borderSubtle: "#E2E8F0"
    readonly property color borderStrong: "#CBD5E1"
    // 焦点环颜色：沿用品牌主色。
    readonly property color borderFocus: "#2563EB"

    // ── 字体族 ──
    // 字体合同：令牌值必须是单一 Qt 可解析字体族，禁止 CSS 风格逗号列表。
    // 候选按平台优先级排列（Windows 基线优先 Microsoft YaHei UI / Cascadia Code），
    // 运行时经 QFontDatabase（QML 暴露为 Qt.fontFamilies()）解析首个可用族；
    // 候选全部缺失时受控回退到系统默认 UI 字体族。
    // 不引入字体文件、第三方依赖或在线下载。
    readonly property var fontFamilyCandidates: ["Microsoft YaHei UI", "Segoe UI", "PingFang SC", "Noto Sans CJK SC"]
    readonly property var fontCodeFamilyCandidates: ["Cascadia Code", "Consolas", "Menlo", "Noto Sans Mono"]
    readonly property string fontFamily: resolveFontFamily(fontFamilyCandidates)
    readonly property string fontCodeFamily: resolveFontFamily(fontCodeFamilyCandidates)

    // 受控字体回退：返回候选中首个 QFontDatabase 可解析的字体族；
    // 全部缺失时回退到系统默认 UI 字体族（跨平台受控 fallback，仍为单一族）。
    function resolveFontFamily(candidates) {
        const available = Qt.fontFamilies()
        for (let i = 0; i < candidates.length; ++i) {
            if (available.indexOf(candidates[i]) !== -1)
                return candidates[i]
        }
        return Qt.font({pixelSize: 12}).family
    }

    // ── 字号（像素，G2 冻结字体层级）──
    readonly property int fontSizeWorkspaceTitle: 20
    readonly property int fontSizePanelTitle: 14
    readonly property int fontSizeBody: 13
    readonly property int fontSizeControl: 12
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

    // ── 控件最小宽度与状态指示几何（实现映射）──
    readonly property int tabMinWidth: 96
    readonly property int tagMinWidth: 64
    readonly property int badgeMinWidth: 22
    readonly property int badgePaddingX: 6
    // 选中态指示条：列表项左侧竖条宽度 / 标签底部横条厚度。
    readonly property int selectionBarWidth: 3
    readonly property int selectionBarThickness: 2
    // 语义状态色点直径（Tag / Badge）。
    readonly property int statusDotSize: 6
    readonly property int statusDotSizeSm: 5

    // ── 动画时长（仅用于必要的状态过渡，毫秒）──
    readonly property int motionHover: 120
    readonly property int motionPress: 80
    readonly property int motionStandard: 160
    // 加载指示旋转一周时长。
    readonly property int motionSpinner: 900
}
