pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // ── Background hierarchy (industrial dark: skill standard) ──
    readonly property color colorBgBase: "#0A1F3A"       // Siemens PCS7 dark blue
    readonly property color colorBgSurface: "#0A1F3A"    // Siemens PCS7 dark blue
    readonly property color colorBgPanel: "#0A1F3A"      // Siemens PCS7 dark blue
    readonly property color colorSuccess: "#00FF00"      // Siemens PCS7 normal-green
    readonly property color colorWarning: "#FFFF00"      // Siemens PCS7 warning-yellow
    readonly property color colorDanger: "#FF0000"       // Siemens PCS7 critical-red
    readonly property color colorDangerSoft: "#7A0000"   // danger dark bg

    readonly property color colorDisabled: "#9E9E9E"     // disabled-gray (skill)

    // ── Text hierarchy (skill dark mode) ──
    readonly property color colorTextPrimary: "#E0E0E0"  // highest emphasis
    readonly property color colorTextSecondary: "#9E9E9E" // body text
    readonly property color colorTextMuted: "#757575"    // secondary info
    readonly property color colorTextDisabled: "#616161" // disabled text

    // ── Spacing (skill: container 16, card 12, gap 8) ──
    readonly property int spaceXxs: 4
    readonly property int spaceXs: 6
    readonly property int spaceSm: 8     // skill: component gap
    readonly property int spaceMd: 12    // skill: card internal padding
    readonly property int spaceLg: 16    // skill: container padding
    readonly property int spaceXl: 24
    readonly property int spaceXxl: 32

    // ── Border radius ──
    readonly property int radiusSm: 4
    readonly property int radiusMd: 8
    readonly property int radiusLg: 12
    readonly property int radiusXl: 16

    // ── Border widths ──
    readonly property int borderThin: 1
    readonly property int borderNormal: 2
    readonly property int borderThick: 3

    // ── Font sizes (skill: 8/10/12/18/24 pt) ──
    readonly property int fontAux: 10     // 8pt → ~10px auxiliary
    readonly property int fontLabel: 12   // 10pt → ~12px label
    readonly property int fontBody: 14    // 12pt → ~14px body
    readonly property int fontMd: 14
    readonly property int fontLg: 16
    readonly property int fontXl: 21     // 18pt → ~21px title
    readonly property int fontXxl: 28    // 24pt → ~28px card value
    readonly property int fontDisplay: 32
    readonly property int fontHero: 42

    // ── Font families (skill: Noto Sans SC) ──
    readonly property string fontHeading: "Noto Sans SC"
    readonly property string fontBody: "Noto Sans SC"
    readonly property string fontMono: "Noto Sans Mono"

    // ── Shadow elevation ──
    readonly property real shadowElevationLow: 1.0
    readonly property real shadowElevationMid: 3.0
    readonly property real shadowElevationHigh: 6.0
    readonly property real shadowBlurLow: 8.0
    readonly property real shadowBlurMid: 16.0
    readonly property real shadowBlurHigh: 24.0
    readonly property color shadowColor: "#000000"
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
}
