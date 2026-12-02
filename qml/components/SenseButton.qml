import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Button {
    id: control
    property string variant: "secondary" // primary | secondary | ghost | danger
    property string iconName: ""

    implicitHeight: 38
    implicitWidth: text.length === 0 && iconName !== "" ? 38 : Math.max(88, contentRow.implicitWidth + 24)
    padding: 10
    leftPadding: 10
    rightPadding: 10
    topPadding: 5
    bottomPadding: 5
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

    contentItem: Item {
        implicitWidth: contentRow.implicitWidth
        implicitHeight: contentRow.implicitHeight

        RowLayout {
            id: contentRow
            objectName: "senseButtonContent"
            anchors.centerIn: parent
            width: Math.max(0, Math.min(parent.width, implicitWidth))
            spacing: 8

            SenseIcon {
                visible: control.iconName !== ""
                name: control.iconName
                size: 16
                Layout.alignment: Qt.AlignVCenter
                color: {
                    if (!control.enabled) return Theme.disabledText
                    if (control.variant === "primary" || control.variant === "danger") return Theme.accentText
                    return Theme.text
                }
            }
            Label {
                visible: control.text.length > 0
                text: control.text
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.alignment: Qt.AlignVCenter
                font.pixelSize: Theme.fontBody
                font.weight: control.variant === "primary" ? Font.DemiBold : Font.Medium
                elide: Text.ElideRight
                color: {
                    if (!control.enabled) return Theme.disabledText
                    if (control.variant === "primary" || control.variant === "danger") return Theme.accentText
                    return Theme.text
                }
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
