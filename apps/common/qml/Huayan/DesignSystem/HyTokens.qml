pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick

// HyTokens —— 统一设计令牌与有效 Designer 角色表。
// 唯一令牌事实源：所有 Designer 界面必须通过本对象实现，不得在页面中散落颜色、
// 间距、圆角、字体或焦点常量。
// 颜色与字体层级值来自 G2 冻结基线（Issue #930 关联设计评审）；
// 未给出精确值的令牌采用与批准原型一致的工程尺度（实现映射，不构成新的产品设计决策）。
QtObject {
    // The legacy (non-Designer) projection remains the historical raw token
    // values. Designer activation supplies exactly one role map selected by
    // HyTheme; compatibility names and all existing pages use these same roles.
    // Original authored engineering/industrial fallback palette: immutable
    // meaning and rendering for project content. UI preference never changes
    // these roles. Existing application token names resolve the effective
    // desktop palette below, falling back to these same canonical raw values.
    readonly property var authoredPalette: Object.freeze({
        brandPrimary: "#2563EB",
        brandPrimaryHover: "#1E55C9",
        brandPrimaryPressed: "#1A4DB0",
        brandSoft: "#EAF2FF",
        surfaceCanvas: "#F3F5F7",
        surfacePanel: "#FFFFFF",
        surfacePanelAlt: "#ECEFF3",
        surfaceElevated: "#FFFFFF",
        surfaceOverlay: "#1B2633",
        textPrimary: "#1B2633",
        textSecondary: "#647386",
        textDisabled: "#9AA6B2",
        textOnAccent: "#FFFFFF",
        selectionBackground: "#EAF2FF",
        selectionText: "#2563EB",
        fillDisabled: "#F1F4F8",
        fillReadOnly: "#F8FAFC",
        stateGood: "#1E9E68",
        stateWarning: "#D88700",
        stateCritical: "#D94343",
        stateOffline: "#7A8794",
        stateUncertain: "#6E56CF",
        stateBad: "#B42318",
        stateStale: "#8A6A16",
        stateSimulated: "#0E7490",
        borderSubtle: "#E2E8F0",
        borderStrong: "#CBD5E1",
        borderFocus: "#2563EB",
        shadowColor: "#1B2633",
        focusRingColor: "#2563EB"
    })
    function authoredColor(role) { return authoredPalette[role] }
    property var _designerPalette: ({})
    property real _designerTextScale: 1.0
    property bool _reducedMotion: false
    property bool _designerHighContrast: false
    readonly property bool designerHighContrast: _designerHighContrast
    // Custom selected surfaces must not borrow WindowText against Highlight.
    function selectedForeground(active, fallback) {
        return active && _designerHighContrast ? selectionText : fallback
    }
    function roleColor(role) {
        return _designerPalette[role] === undefined ? authoredColor(role) : _designerPalette[role]
    }
    function scaledFontSize(raw) { return Math.round(raw * _designerTextScale) }
    function applyDesignerPalette(kind, system, scale, reduced) {
        const light = {
            textSecondary: "#536273", borderStrong: "#748395",
            stateGood: "#146B46", stateWarning: "#905400", stateCritical: "#B42318",
            stateOffline: "#526272", stateUncertain: "#5740A4", stateBad: "#A32620",
            stateStale: "#6D5610", stateSimulated: "#075C6B"
        }
        const dark = {
            brandPrimary: "#91B8FF", brandPrimaryHover: "#ACCAFF", brandPrimaryPressed: "#7CA7F4", brandSoft: "#213A60",
            surfaceCanvas: "#111923", surfacePanel: "#182330", surfacePanelAlt: "#223143", surfaceElevated: "#26384C", surfaceOverlay: "#080D14",
            textPrimary: "#EFF4FA", textSecondary: "#B3C3D4", textDisabled: "#8192A4", textOnAccent: "#111923",
            selectionBackground: "#28476F", selectionText: "#E2EDFF", fillDisabled: "#253242", fillReadOnly: "#202E3E",
            stateGood: "#7DDDA9", stateWarning: "#FFC66D", stateCritical: "#FF9C9C", stateOffline: "#B7C4D2",
            stateUncertain: "#D1C0FF", stateBad: "#FFACA0", stateStale: "#E6CB86", stateSimulated: "#85DCE9",
            borderSubtle: "#35465A", borderStrong: "#8497AF", borderFocus: "#91B8FF", shadowColor: "#080D14", focusRingColor: "#91B8FF"
        }
        if (kind === "HighContrast" && system && system.window && system.text) {
            // System roles take precedence; status names and glyphs stay unique
            // even when the system contrast policy intentionally uses one ink.
            const ink = system.windowText
            _designerPalette = {
                // Brand foreground/soft background is the coherent WindowText/Window pair.
                // Native selection retains its independent Highlight/HighlightedText pair.
                brandPrimary: ink, brandPrimaryHover: ink, brandPrimaryPressed: ink, brandSoft: system.window,
                surfaceCanvas: system.window, surfacePanel: system.window, surfacePanelAlt: system.window, surfaceElevated: system.window, surfaceOverlay: system.window,
                textPrimary: ink, textSecondary: ink, textDisabled: system.disabledText, textOnAccent: system.window,
                selectionBackground: system.highlight, selectionText: system.highlightedText, fillDisabled: system.disabledBase, fillReadOnly: system.window,
                stateGood: ink, stateWarning: ink, stateCritical: ink, stateOffline: ink, stateUncertain: ink, stateBad: ink, stateStale: ink, stateSimulated: ink,
                borderSubtle: ink, borderStrong: ink, borderFocus: system.highlight, shadowColor: system.window, focusRingColor: system.highlight
            }
        } else if (kind === "Dark") {
            _designerPalette = dark
        } else {
            _designerPalette = light
        }
        _designerHighContrast = kind === "HighContrast" && !!(system && system.window && system.text)
        _designerTextScale = Math.max(1, Number(scale) || 1)
        _reducedMotion = Boolean(reduced)
    }

    // ── 品牌色 ──
    readonly property color brandPrimary: roleColor("brandPrimary")
    readonly property color brandPrimaryHover: roleColor("brandPrimaryHover")
    // 按下态：在品牌主色基础上加深，属实现映射（批准原型未单列精确值）。
    readonly property color brandPrimaryPressed: roleColor("brandPrimaryPressed")
    readonly property color brandSoft: roleColor("brandSoft")

    // ── 表面色 ──
    readonly property color surfaceCanvas: roleColor("surfaceCanvas")
    readonly property color surfacePanel: roleColor("surfacePanel")
    // 次级面板：在画布与面板之间的浅灰，实现映射。
    readonly property color surfacePanelAlt: roleColor("surfacePanelAlt")
    readonly property color surfaceElevated: roleColor("surfaceElevated")
    // 模态遮罩：中性深色的半透明实现映射。
    readonly property color surfaceOverlay: roleColor("surfaceOverlay")

    // ── 文字色 ──
    readonly property color textPrimary: roleColor("textPrimary")
    readonly property color textSecondary: roleColor("textSecondary")
    // 禁用文字：在次要文字基础上进一步降饱和，实现映射。
    readonly property color textDisabled: roleColor("textDisabled")
    readonly property color textOnAccent: roleColor("textOnAccent")

    // ── 选择色 ──
    readonly property color selectionBackground: roleColor("selectionBackground")
    // 选择态文字：沿用品牌主色，实现映射。
    readonly property color selectionText: roleColor("selectionText")

    // ── 控件状态填充（禁用/只读，实现映射；HyTheme 只引用此处，不得散值）──
    readonly property color fillDisabled: roleColor("fillDisabled")
    readonly property color fillReadOnly: roleColor("fillReadOnly")

    // ── 语义状态色（工业语义完整集）──
    // 冻结基线四色：Good / Warning / Critical / Offline。
    readonly property color stateGood: roleColor("stateGood")
    readonly property color stateWarning: roleColor("stateWarning")
    readonly property color stateCritical: roleColor("stateCritical")
    readonly property color stateOffline: roleColor("stateOffline")
    // G4/AT-01 要求的其余工业语义（Uncertain / Bad / Stale / Simulated）：
    // 冻结基线未单列精确值，以下为与浅色基线协调的实现映射，非新的产品设计决策。
    // 重要状态不得只依赖颜色：Tag/Badge 同时携带独立标记字形（toneMark）。
    readonly property color stateUncertain: roleColor("stateUncertain")
    readonly property color stateBad: roleColor("stateBad")
    readonly property color stateStale: roleColor("stateStale")
    readonly property color stateSimulated: roleColor("stateSimulated")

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
    readonly property color borderSubtle: roleColor("borderSubtle")
    readonly property color borderStrong: roleColor("borderStrong")
    // 焦点环颜色：沿用品牌主色。
    readonly property color borderFocus: roleColor("borderFocus")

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
    readonly property int fontSizeWorkspaceTitle: scaledFontSize(20)
    readonly property int fontSizePanelTitle: scaledFontSize(14)
    readonly property int fontSizeBody: scaledFontSize(13)
    readonly property int fontSizeControl: scaledFontSize(12)
    readonly property int fontSizeCaption: scaledFontSize(11)
    readonly property int fontSizeCode: scaledFontSize(12)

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
    readonly property color shadowColor: roleColor("shadowColor")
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
    readonly property color focusRingColor: roleColor("focusRingColor")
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
    readonly property int motionHover: _reducedMotion ? 0 : 120
    readonly property int motionPress: _reducedMotion ? 0 : 80
    readonly property int motionStandard: _reducedMotion ? 0 : 160
    // 加载指示旋转一周时长。
    readonly property int motionSpinner: 900
}
