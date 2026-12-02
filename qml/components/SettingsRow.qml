import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property string label: ""
    property string helpText: ""
    property string errorText: ""
    default property alias controlSlot: slotContainer.data

    spacing: 4
    Layout.fillWidth: true

    GridLayout {
        id: settingsGrid
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        columns: root.width - slotContainer.implicitWidth >= 190 ? 2 : 1
        columnSpacing: Theme.s16
        rowSpacing: Theme.s8

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.s4

            Label {
                text: root.label
                font.pixelSize: Theme.fontBody
                font.weight: Font.Medium
                color: Theme.text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                visible: root.helpText !== ""
                text: root.helpText
                font.pixelSize: Theme.fontSmall
                color: Theme.textMuted
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        RowLayout {
            id: slotContainer
            Layout.alignment: settingsGrid.columns === 2 ? (Qt.AlignRight | Qt.AlignVCenter) : Qt.AlignLeft
            spacing: Theme.s8
        }
    }

    Label {
        visible: root.errorText !== ""
        text: root.errorText
        font.pixelSize: Theme.fontSmall
        color: Theme.danger
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
