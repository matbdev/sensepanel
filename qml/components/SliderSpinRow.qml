import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property string label: ""
    property string helpText: ""
    property string unit: ""
    property int from: 0
    property int to: 255
    property int value: 0
    property bool controlEnabled: true
    property color accentColor: Theme.accent
    signal valueEdited(int newValue)

    spacing: 6
    Layout.fillWidth: true

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            Label {
                text: root.label
                font.pixelSize: Theme.fontBody
                font.weight: Font.Medium
                color: root.controlEnabled ? Theme.text : Theme.disabledText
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

        SpinBox {
            id: spin
            enabled: root.controlEnabled
            from: root.from
            to: root.to
            value: root.value
            editable: true
            implicitWidth: 92
            implicitHeight: 32
            focusPolicy: Qt.StrongFocus
            Accessible.name: root.label

            onValueModified: {
                if (value !== root.value) {
                    root.valueEdited(value)
                }
            }

            contentItem: TextInput {
                text: spin.textFromValue(spin.value, spin.locale)
                font.pixelSize: Theme.fontBody
                color: spin.enabled ? Theme.text : Theme.disabledText
                selectionColor: Theme.accentFill
                selectedTextColor: Theme.accentText
                horizontalAlignment: Qt.AlignHCenter
                verticalAlignment: Qt.AlignVCenter
                readOnly: !spin.editable
                validator: spin.validator
                inputMethodHints: Qt.ImhFormattedNumbersOnly
            }

            background: Rectangle {
                radius: Theme.radiusControl
                color: Theme.surfaceRaised
                border.width: spin.visualFocus ? Theme.focusWidth : 1
                border.color: spin.visualFocus ? Theme.focusRing : Theme.border
            }

            up.indicator: Rectangle {
                x: parent.width - width
                height: parent.height
                width: 28
                radius: Theme.radiusControl
                color: spin.up.pressed ? Theme.surfaceHover : "transparent"
                Label {
                    anchors.centerIn: parent
                    text: "+"
                    color: spin.enabled ? Theme.text : Theme.disabledText
                    font.pixelSize: 14
                }
            }
            down.indicator: Rectangle {
                x: 0
                height: parent.height
                width: 28
                radius: Theme.radiusControl
                color: spin.down.pressed ? Theme.surfaceHover : "transparent"
                Label {
                    anchors.centerIn: parent
                    text: "−"
                    color: spin.enabled ? Theme.text : Theme.disabledText
                    font.pixelSize: 14
                }
            }
        }

        Label {
            visible: root.unit !== ""
            text: root.unit
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
            Layout.minimumWidth: 28
        }
    }

    Slider {
        id: slider
        Layout.fillWidth: true
        enabled: root.controlEnabled
        from: root.from
        to: root.to
        stepSize: 1
        implicitHeight: 30
        snapMode: Slider.SnapAlways
        value: root.value
        focusPolicy: Qt.StrongFocus
        Accessible.name: root.label

        onMoved: {
            const iv = Math.round(value)
            if (iv !== root.value) {
                root.valueEdited(iv)
            }
        }

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: slider.availableWidth
            height: 5
            radius: 3
            color: Theme.surfaceRaised
            border.width: 1
            border.color: Theme.borderSubtle

            Rectangle {
                width: slider.visualPosition * parent.width
                height: parent.height
                radius: 3
                color: slider.enabled ? root.accentColor : Theme.border
            }
        }

        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: 16
            height: 16
            radius: 8
            color: slider.pressed ? root.accentColor : Theme.surfaceRaised
            border.width: slider.visualFocus ? Theme.focusWidth : 2
            border.color: slider.visualFocus ? Theme.focusRing : (slider.enabled ? root.accentColor : Theme.border)
        }
    }
}
