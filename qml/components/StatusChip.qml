import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Rectangle {
    id: root
    property string text: ""
    property string kind: "neutral" // neutral | accent | success | warning | danger | demo
    property string iconName: ""

    implicitHeight: 28
    implicitWidth: row.implicitWidth + 20
    radius: Theme.radiusPill
    color: {
        switch (kind) {
        case "accent": return Theme.accentSoft
        case "success": return Theme.successSoft
        case "warning": return Theme.warningSoft
        case "danger": return Theme.dangerSoft
        case "demo": return Theme.warningSoft
        default: return Theme.surfaceRaised
        }
    }
    border.width: 1
    border.color: {
        switch (kind) {
        case "accent": return Theme.accent
        case "success": return Theme.success
        case "warning": return Theme.warning
        case "danger": return Theme.danger
        case "demo": return Theme.warning
        default: return Theme.border
        }
    }

    Accessible.role: Accessible.StaticText
    Accessible.name: root.text

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 6

        SenseIcon {
            visible: root.iconName !== ""
            name: root.iconName
            size: 14
            color: labelText.color
        }

        Label {
            id: labelText
            text: root.text
            font.pixelSize: Theme.fontSmall
            font.weight: kind === "demo" ? Font.Bold : Font.Medium
            color: {
                switch (kind) {
                case "accent": return Theme.accent
                case "success": return Theme.success
                case "warning": return Theme.warning
                case "danger": return Theme.danger
                case "demo": return Theme.warning
                default: return Theme.textMuted
                }
            }
        }
    }
}
