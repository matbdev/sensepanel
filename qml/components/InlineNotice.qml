import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Rectangle {
    id: root
    property string title: ""
    property string message: ""
    property string kind: "info" // info | success | warning | error
    property string actionText: ""
    signal actionTriggered()

    implicitHeight: contentLayout.implicitHeight + 24
    radius: Theme.radiusSurface
    color: {
        switch (kind) {
        case "success": return Theme.successSoft
        case "warning": return Theme.warningSoft
        case "error": return Theme.dangerSoft
        default: return Theme.accentSoft
        }
    }
    border.width: 1
    border.color: {
        switch (kind) {
        case "success": return Theme.success
        case "warning": return Theme.warning
        case "error": return Theme.danger
        default: return Theme.accent
        }
    }

    RowLayout {
        id: contentLayout
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        SenseIcon {
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: 2
            name: kind === "error" || kind === "warning" ? "warning" : (kind === "success" ? "check" : "info")
            size: 18
            color: root.border.color
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                visible: root.title !== ""
                text: root.title
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
                color: Theme.text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                visible: root.message !== ""
                text: root.message
                font.pixelSize: Theme.fontSmall + 1
                color: Theme.textMuted
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        SenseButton {
            visible: root.actionText !== ""
            text: root.actionText
            variant: "secondary"
            onClicked: root.actionTriggered()
        }
    }
}
