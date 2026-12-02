import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Dialog {
    id: dlg
    property string dialogTitle: ""
    property string bodyText: ""
    property string targetText: ""
    property string confirmText: qsTr("Confirmar")
    property string cancelText: qsTr("Cancelar")
    property bool destructive: false
    signal confirmed()

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(460, Overlay.overlay ? Overlay.overlay.width - 32 : 460)
    closePolicy: Popup.CloseOnEscape

    onOpened: cancelBtn.forceActiveFocus()

    background: Rectangle {
        radius: Theme.radiusHero
        color: Theme.surfaceRaised
        border.width: 1
        border.color: Theme.border
    }

    contentItem: ColumnLayout {
        spacing: Theme.s16

        RowLayout {
            spacing: 10
            SenseIcon {
                name: dlg.destructive ? "warning" : "info"
                size: 20
                color: dlg.destructive ? Theme.danger : Theme.accent
            }
            Label {
                text: dlg.dialogTitle
                font.pixelSize: Theme.fontSection
                font.weight: Font.DemiBold
                color: Theme.text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        Label {
            text: dlg.bodyText
            font.pixelSize: Theme.fontBody
            color: Theme.textMuted
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Rectangle {
            visible: dlg.targetText !== ""
            Layout.fillWidth: true
            implicitHeight: targetLabel.implicitHeight + 16
            radius: Theme.radiusControl
            color: Theme.surface
            border.width: 1
            border.color: Theme.borderSubtle

            Label {
                id: targetLabel
                anchors.fill: parent
                anchors.margins: 8
                text: dlg.targetText
                font.pixelSize: Theme.fontSmall
                color: Theme.text
                wrapMode: Text.WordWrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.s12
            Item { Layout.fillWidth: true }
            SenseButton {
                id: cancelBtn
                text: dlg.cancelText
                variant: "secondary"
                onClicked: dlg.close()
            }
            SenseButton {
                text: dlg.confirmText
                variant: dlg.destructive ? "danger" : "primary"
                onClicked: {
                    dlg.close()
                    dlg.confirmed()
                }
            }
        }
    }
}
