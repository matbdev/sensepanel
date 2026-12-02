import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Button {
    id: control
    property string variant: "secondary" // primary | secondary | ghost | danger
    property string iconName: ""

    implicitHeight: 38
    implicitWidth: Math.max(88, contentRow.implicitWidth + 28)
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.Button
    Accessible.name: text

    background: Rectangle {
        radius: Theme.radiusControl
        color: {
            if (!control.enabled) return variant === "ghost" ? "transparent" : Theme.surface
            if (variant === "primary") {
                if (control.down) return Theme.accentFillPressed
                if (control.hovered) return Theme.accentFillHover
                return Theme.accentFill
            }
            if (variant === "danger") {
                if (control.down) return Qt.darker(Theme.dangerFill, 1.15)
                if (control.hovered) return Qt.lighter(Theme.dangerFill, 1.08)
                return Theme.dangerFill
            }
            if (variant === "ghost") {
                if (control.down || control.hovered) return Theme.surfaceHover
                return "transparent"
            }
            if (control.down) return Theme.surfaceHover
            if (control.hovered) return Theme.surfaceRaised
            return Theme.surface
        }
        border.width: control.visualFocus ? Theme.focusWidth : (variant === "secondary" ? 1 : 0)
        border.color: control.visualFocus ? Theme.focusRing : Theme.border

        Behavior on color {
            enabled: Theme.animFast > 0
            ColorAnimation { duration: Theme.animFast }
        }
    }

    contentItem: RowLayout {
        id: contentRow
        spacing: 8
        Item { Layout.fillWidth: true }
        SenseIcon {
            visible: control.iconName !== ""
            name: control.iconName
            size: 16
            color: {
                if (!control.enabled) return Theme.disabledText
                if (variant === "primary" || variant === "danger") return Theme.accentText
                return Theme.text
            }
        }
        Label {
            text: control.text
            font.pixelSize: Theme.fontBody
            font.weight: variant === "primary" ? Font.DemiBold : Font.Medium
            color: {
                if (!control.enabled) return Theme.disabledText
                if (variant === "primary" || variant === "danger") return Theme.accentText
                return Theme.text
            }
            verticalAlignment: Text.AlignVCenter
        }
        Item { Layout.fillWidth: true }
    }
}
