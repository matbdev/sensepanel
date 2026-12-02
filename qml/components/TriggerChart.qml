import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property var zones: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0] // 10 entries in 0..8
    property bool editable: false
    property string subtitle: qsTr("Curva esquemática (não representa força calibrada em Newtons)")
    signal zoneEdited(int zoneIndex, int newValue)

    spacing: 8
    Layout.fillWidth: true

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 170
        radius: Theme.radiusSurface
        color: Theme.surfaceRaised
        border.width: 1
        border.color: Theme.border

        RowLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6

            // Intensity axis labels (8 down to 0)
            ColumnLayout {
                Layout.fillHeight: true
                Layout.preferredWidth: 20
                Label { text: "8"; font.pixelSize: 10; color: Theme.textMuted }
                Item { Layout.fillHeight: true }
                Label { text: "4"; font.pixelSize: 10; color: Theme.textMuted }
                Item { Layout.fillHeight: true }
                Label { text: "0"; font.pixelSize: 10; color: Theme.textMuted }
            }

            Repeater {
                model: 10
                delegate: ColumnLayout {
                    required property int index
                    property int val: (root.zones && root.zones.length === 10) ? root.zones[index] : 0

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 4

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        Rectangle {
                            anchors.fill: parent
                            radius: 5
                            color: Theme.surface
                            border.width: 1
                            border.color: Theme.borderSubtle
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 2
                            height: Math.max(val > 0 ? 8 : 0, (parent.height - 4) * (val / 8.0))
                            radius: 4
                            color: val > 0 ? (root.editable ? Theme.accentFill : Theme.accent) : "transparent"

                            Behavior on height {
                                enabled: Theme.animFast > 0
                                NumberAnimation { duration: Theme.animFast }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: root.editable
                            cursorShape: root.editable ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: function(mouse) {
                                const ratio = 1.0 - Math.max(0, Math.min(1, mouse.y / height))
                                const next = Math.round(ratio * 8)
                                root.zoneEdited(index, next)
                            }
                        }
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "Z" + index
                        font.pixelSize: 11
                        color: Theme.textMuted
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: String(val)
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: val > 0 ? Theme.text : Theme.textMuted
                    }
                }
            }
        }
    }

    Label {
        text: root.subtitle
        font.pixelSize: Theme.fontSmall
        color: Theme.textMuted
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
