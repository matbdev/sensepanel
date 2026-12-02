import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    required property string title
    required property string limitLabel
    required property var levels
    required property int threshold
    required property bool alertEnabled
    signal enabledEdited(bool value)
    signal thresholdEdited(int value)

    spacing: Theme.s8
    RowLayout {
        Layout.fillWidth: true
        Label {
            Layout.fillWidth: true
            text: root.title
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontBody
            font.weight: Font.DemiBold
            color: Theme.text
        }
        SenseSwitch {
            checked: root.alertEnabled
            Accessible.name: root.title
            onToggled: root.enabledEdited(checked)
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Label {
            Layout.fillWidth: true
            text: root.limitLabel
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
        }
        Label {
            text: root.threshold + "%"
            color: root.alertEnabled ? Theme.accent : Theme.disabledText
            font.pixelSize: Theme.fontPageTitle
            font.weight: Font.DemiBold
        }
    }

    Slider {
        id: slider
        objectName: "thresholdSlider"
        Layout.fillWidth: true
        enabled: root.alertEnabled
        from: 0
        to: root.levels.length - 1
        stepSize: 1
        snapMode: Slider.SnapAlways
        value: Array.from(root.levels).indexOf(root.threshold)
        Accessible.name: root.title + " · " + root.limitLabel
        Accessible.description: root.threshold + "%"
        onMoved: root.thresholdEdited(root.levels[Math.round(value)])

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + (slider.availableHeight - height) / 2
            width: slider.availableWidth
            height: 4
            radius: 2
            color: Theme.border
            Rectangle {
                width: parent.width * slider.visualPosition
                height: parent.height
                radius: parent.radius
                color: slider.enabled ? Theme.accent : Theme.disabledText
            }
        }
        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + (slider.availableHeight - height) / 2
            implicitWidth: 16
            implicitHeight: 16
            radius: 8
            color: slider.enabled ? Theme.accent : Theme.disabledText
            border.width: slider.visualFocus ? Theme.focusWidth : 0
            border.color: Theme.text
        }
    }
}
