pragma Singleton
import QtQuick

QtObject {
    id: theme

    property bool dark: true
    property bool reducedMotion: false
    property bool highContrast: false

    // Palette tokens — Graphite / Porcelain / Electric Blue (DESIGN_SYSTEM.md)
    readonly property color canvas: dark ? "#171A20" : "#F3F3F0"
    readonly property color sidebar: dark ? "#1C2027" : "#E9EBED"
    readonly property color surface: dark ? "#242932" : "#FCFCF9"
    readonly property color surfaceRaised: dark ? "#2C323C" : "#FFFFFF"
    readonly property color surfaceHover: dark ? "#323946" : "#EEF0F3"
    readonly property color text: dark ? (highContrast ? "#FFFFFF" : "#F4F4F1") : (highContrast ? "#0F1217" : "#20252C")
    readonly property color textMuted: dark ? (highContrast ? "#D4DCE8" : "#B0BAC8") : (highContrast ? "#343E4B" : "#535E6D")
    readonly property color border: dark ? (highContrast ? "#6B788C" : "#3A4350") : (highContrast ? "#667282" : "#CED4DC")
    readonly property color borderSubtle: dark ? (highContrast ? "#546072" : "#2D3440") : (highContrast ? "#8F9AA8" : "#DFE3E8")
    readonly property color accent: dark ? "#72ABFF" : "#1455BD"
    readonly property color accentFill: dark ? "#2464D0" : "#1758C4"
    readonly property color accentFillHover: dark ? "#2E70DF" : "#134CAE"
    readonly property color accentFillPressed: dark ? "#1D55B5" : "#0F3F92"
    readonly property color accentSoft: dark ? "#1E2E4A" : "#E4EEFC"
    readonly property color accentText: "#FFFFFF"
    readonly property color focusRing: dark ? "#9AC2FF" : "#1455BD"
    readonly property color success: dark ? "#79C7A5" : "#216948"
    readonly property color successSoft: dark ? "#1C322A" : "#E3F4EC"
    readonly property color warning: dark ? "#E5B567" : "#825514"
    readonly property color warningSoft: dark ? "#352C1E" : "#FCF3E3"
    readonly property color danger: dark ? "#F18D92" : "#AA2637"
    readonly property color dangerFill: dark ? "#B8303E" : "#AA2637"
    readonly property color dangerSoft: dark ? "#382126" : "#FBE8EB"
    readonly property color disabledText: dark ? "#8893A2" : "#687382"

    // Spacing scale
    readonly property int s4: 4
    readonly property int s8: 8
    readonly property int s12: 12
    readonly property int s16: 16
    readonly property int s20: 20
    readonly property int s24: 24
    readonly property int s32: 32
    readonly property int s40: 40

    // Radii
    readonly property int radiusControl: 8
    readonly property int radiusSurface: 12
    readonly property int radiusHero: 16
    readonly property int radiusPill: 999

    // Typography
    readonly property int fontHero: 36
    readonly property int fontPageTitle: 24
    readonly property int fontSection: 18
    readonly property int fontBody: 14
    readonly property int fontSmall: 12

    // Motion
    readonly property int animFast: reducedMotion ? 0 : 140
    readonly property int animNormal: reducedMotion ? 0 : 200
    readonly property int focusWidth: highContrast ? 3 : 2
}
