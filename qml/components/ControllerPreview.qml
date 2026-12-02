import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property bool lightbarEnabled: true
    property int red: 0
    property int green: 112
    property int blue: 255
    property int brightness: 220
    property var playerLedBits: [false, false, true, false, false]
    property string highlightTrigger: "" // "" | "left" | "right" | "both"
    property var activeButtons: ({})
    property double l2Progress: 0.0
    property double r2Progress: 0.0
    property string caption: qsTr("Prévia local (desejado — não confirmado pelo hardware)")

    spacing: 8

    onLightbarEnabledChanged: canvas.requestPaint()
    onRedChanged: canvas.requestPaint()
    onGreenChanged: canvas.requestPaint()
    onBlueChanged: canvas.requestPaint()
    onBrightnessChanged: canvas.requestPaint()
    onPlayerLedBitsChanged: canvas.requestPaint()
    onHighlightTriggerChanged: canvas.requestPaint()
    onActiveButtonsChanged: canvas.requestPaint()
    onL2ProgressChanged: canvas.requestPaint()
    onR2ProgressChanged: canvas.requestPaint()

    Connections {
        target: Theme
        function onDarkChanged() { canvas.requestPaint() }
        function onHighContrastChanged() { canvas.requestPaint() }
    }

    Item {
        Layout.fillWidth: true
        Layout.preferredHeight: 220

        Canvas {
            id: canvas
            anchors.centerIn: parent
            width: Math.min(parent.width, 380)
            height: Math.min(parent.height, 220)

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const sx = width / 420.0
                const sy = height / 260.0
                const sc = Math.min(sx, sy)
                ctx.translate((width - 420 * sc) / 2, (height - 260 * sc) / 2)
                ctx.scale(sc, sc)

                const bodyFill = Theme.dark ? "#262C36" : "#FFFFFF"
                const recessFill = Theme.dark ? "#171A20" : "#E8ECF1"
                const strokeCol = Theme.border.toString()
                const accentCol = Theme.accent.toString()

                const scaleB = root.brightness / 255.0
                const ledR = Math.round(root.red * scaleB)
                const ledG = Math.round(root.green * scaleB)
                const ledB = Math.round(root.blue * scaleB)
                const ledCol = root.lightbarEnabled
                    ? ("rgb(" + ledR + "," + ledG + "," + ledB + ")")
                    : (Theme.dark ? "#353C48" : "#C5CCD6")

                // L2 / R2 trigger caps
                const drawTrigger = function(x, active, prog) {
                    ctx.beginPath()
                    ctx.roundedRect(x, 34, 54, 16, 7, 7)
                    ctx.fillStyle = active ? Theme.accentFill.toString() : recessFill
                    ctx.fill()
                    ctx.lineWidth = active ? 2.5 : 1.5
                    ctx.strokeStyle = active ? accentCol : strokeCol
                    ctx.stroke()
                    if (prog > 0.02) {
                        ctx.beginPath()
                        ctx.roundedRect(x + 2, 36, Math.max(4, 50 * prog), 12, 5, 5)
                        ctx.fillStyle = accentCol
                        ctx.fill()
                    }
                }
                const lActive = root.highlightTrigger === "left" || root.highlightTrigger === "both" || (root.activeButtons && root.activeButtons.l1)
                const rActive = root.highlightTrigger === "right" || root.highlightTrigger === "both" || (root.activeButtons && root.activeButtons.r1)
                drawTrigger(94, lActive, root.l2Progress)
                drawTrigger(272, rActive, root.r2Progress)

                // Original geometric controller silhouette
                ctx.beginPath()
                ctx.moveTo(126, 56)
                ctx.lineTo(294, 56)
                ctx.bezierCurveTo(322, 56, 344, 74, 354, 102)
                ctx.lineTo(378, 184)
                ctx.bezierCurveTo(384, 206, 372, 226, 352, 228)
                ctx.bezierCurveTo(334, 230, 320, 218, 310, 200)
                ctx.lineTo(292, 168)
                ctx.bezierCurveTo(286, 158, 276, 154, 264, 154)
                ctx.lineTo(156, 154)
                ctx.bezierCurveTo(144, 154, 134, 158, 128, 168)
                ctx.lineTo(110, 200)
                ctx.bezierCurveTo(100, 218, 86, 230, 68, 228)
                ctx.bezierCurveTo(48, 226, 36, 206, 42, 184)
                ctx.lineTo(66, 102)
                ctx.bezierCurveTo(76, 74, 98, 56, 126, 56)
                ctx.closePath()
                ctx.fillStyle = bodyFill
                ctx.fill()
                ctx.lineWidth = 2.4
                ctx.strokeStyle = strokeCol
                ctx.stroke()

                // Touchpad recess + flanking lightbar strips
                ctx.beginPath()
                ctx.moveTo(150, 60)
                ctx.lineTo(270, 60)
                ctx.lineTo(263, 124)
                ctx.quadraticCurveTo(262, 131, 254, 131)
                ctx.lineTo(166, 131)
                ctx.quadraticCurveTo(158, 131, 157, 124)
                ctx.closePath()
                ctx.fillStyle = (root.activeButtons && root.activeButtons.touchpadClick) ? Theme.accentSoft.toString() : recessFill
                ctx.fill()
                ctx.lineWidth = 1.6
                ctx.strokeStyle = strokeCol
                ctx.stroke()

                // Left & right lightbar glowing rails along touchpad flanks
                ctx.lineWidth = 5
                ctx.lineCap = "round"
                ctx.strokeStyle = ledCol
                ctx.beginPath()
                ctx.moveTo(148, 66)
                ctx.lineTo(155, 124)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(272, 66)
                ctx.lineTo(265, 124)
                ctx.stroke()

                // 5 auxiliary player LEDs below touchpad
                const bits = root.playerLedBits || [false, false, false, false, false]
                for (let i = 0; i < 5; ++i) {
                    const lx = 186 + i * 12
                    ctx.beginPath()
                    ctx.arc(lx, 139, 2.7, 0, Math.PI * 2)
                    ctx.fillStyle = bits[i] ? (Theme.dark ? "#F4F4F1" : "#1758C4") : (Theme.dark ? "#3A4350" : "#C4CBD4")
                    ctx.fill()
                }

                // Thumbstick wells
                const drawStick = function(cx, cy, pressed) {
                    ctx.beginPath()
                    ctx.arc(cx, cy, 22, 0, Math.PI * 2)
                    ctx.fillStyle = recessFill
                    ctx.fill()
                    ctx.lineWidth = 2
                    ctx.strokeStyle = pressed ? accentCol : strokeCol
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(cx, cy, 13, 0, Math.PI * 2)
                    ctx.fillStyle = pressed ? accentCol : bodyFill
                    ctx.fill()
                    ctx.stroke()
                }
                drawStick(152, 152, root.activeButtons && root.activeButtons.l3)
                drawStick(268, 152, root.activeButtons && root.activeButtons.r3)

                // D-pad geometric cross
                const drawPadBtn = function(x, y, w, h, active) {
                    ctx.beginPath()
                    ctx.roundedRect(x, y, w, h, 3, 3)
                    ctx.fillStyle = active ? accentCol : recessFill
                    ctx.fill()
                    ctx.lineWidth = 1.4
                    ctx.strokeStyle = strokeCol
                    ctx.stroke()
                }
                const btns = root.activeButtons || {}
                drawPadBtn(94, 83, 14, 15, !!btns.dpadUp)
                drawPadBtn(94, 114, 14, 15, !!btns.dpadDown)
                drawPadBtn(77, 99, 15, 14, !!btns.dpadLeft)
                drawPadBtn(110, 99, 15, 14, !!btns.dpadRight)

                // Right cluster (generic geometric circles — no trademarked PlayStation symbols)
                const drawDot = function(cx, cy, active) {
                    ctx.beginPath()
                    ctx.arc(cx, cy, 8, 0, Math.PI * 2)
                    ctx.fillStyle = active ? accentCol : recessFill
                    ctx.fill()
                    ctx.lineWidth = 1.5
                    ctx.strokeStyle = active ? accentCol : strokeCol
                    ctx.stroke()
                }
                drawDot(320, 88, !!btns.north)
                drawDot(338, 106, !!btns.east)
                drawDot(320, 124, !!btns.south)
                drawDot(302, 106, !!btns.west)
            }
        }
    }

    Label {
        Layout.alignment: Qt.AlignHCenter
        text: root.caption
        font.pixelSize: Theme.fontSmall
        color: Theme.textMuted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
