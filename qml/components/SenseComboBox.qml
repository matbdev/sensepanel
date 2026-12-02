import QtQuick
import QtQuick.Controls
import "../theme"

ComboBox {
    id: control
    property int popupMinimumWidth: 0
    readonly property int optionHeight: 38
    implicitHeight: 36
    leftPadding: 12
    rightPadding: 28
    topPadding: 0
    bottomPadding: 0
    focusPolicy: Qt.StrongFocus

    contentItem: Label {
        text: control.displayText
        font.pixelSize: Theme.fontSmall + 1
        color: control.enabled ? Theme.text : Theme.disabledText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Canvas {
        id: arrow
        x: control.width - width - 10
        y: (control.height - height) / 2
        width: 10
        height: 6
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.moveTo(1, 1)
            ctx.lineTo(width / 2, height - 1)
            ctx.lineTo(width - 1, 1)
            ctx.lineWidth = 1.6
            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            ctx.strokeStyle = control.enabled ? Theme.textMuted.toString() : Theme.disabledText.toString()
            ctx.stroke()
        }
        Connections {
            target: Theme
            function onDarkChanged() { arrow.requestPaint() }
        }
    }

    background: Rectangle {
        radius: Theme.radiusControl
        color: control.hovered ? Theme.surfaceHover : Theme.surfaceRaised
        border.width: control.visualFocus ? Theme.focusWidth : 1
        border.color: control.visualFocus ? Theme.focusRing : Theme.border
    }

    delegate: ItemDelegate {
        id: option
        required property int index
        width: control.popup.availableWidth
        height: control.optionHeight
        text: control.textAt(index)
        highlighted: control.highlightedIndex === index
        padding: 10
        contentItem: Label {
            text: option.text
            font.pixelSize: Theme.fontSmall + 1
            color: option.highlighted ? Theme.accent : Theme.text
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: Theme.radiusControl
            color: option.highlighted || option.hovered ? Theme.accentSoft : "transparent"
        }
    }

    popup: Popup {
        y: control.height + 4
        width: Math.max(control.width, control.popupMinimumWidth)
        height: Math.min(control.count * control.optionHeight + 8, 280)
        padding: 4
        margins: 8
        clip: true
        contentItem: ListView {
            objectName: "senseComboList"
            clip: true
            model: control.delegateModel
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle {
            radius: Theme.radiusControl
            color: Theme.surfaceRaised
            border.width: 1
            border.color: Theme.border
        }
    }
}
