import QtQuick
import QtQuick.Controls
import "../theme"

Switch {
    id: control
    implicitWidth: 46
    implicitHeight: 26
    focusPolicy: Qt.StrongFocus
    opacity: enabled ? 1 : 0.5

    indicator: Rectangle {
        implicitWidth: 46
        implicitHeight: 26
        x: control.leftPadding
        y: parent.height / 2 - height / 2
        radius: 13
        color: control.checked ? Theme.accentFill : Theme.surfaceRaised
        border.width: control.visualFocus ? Theme.focusWidth : 1
        border.color: control.visualFocus ? Theme.focusRing : (control.checked ? Theme.accent : Theme.border)

        Behavior on color {
            enabled: Theme.animFast > 0
            ColorAnimation { duration: Theme.animFast }
        }

        Rectangle {
            x: control.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 20
            height: 20
            radius: 10
            color: control.checked ? Theme.accentText : Theme.textMuted

            Behavior on x {
                enabled: Theme.animFast > 0
                NumberAnimation { duration: Theme.animFast; easing.type: Easing.OutCubic }
            }
        }
    }
}
