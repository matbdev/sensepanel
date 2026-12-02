import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import "../theme"

ColumnLayout {
    id: root
    property bool lightbarEnabled: true
    property int red: 0
    property int green: 112
    property int blue: 255
    property int brightness: 220
    property int playerLedBrightness: 0
    property var playerLedBits: [false, false, true, false, false]
    property string highlightTrigger: ""
    property var activeButtons: ({})
    property real leftX: 0
    property real leftY: 0
    property real rightX: 0
    property real rightY: 0
    property real l2Progress: 0
    property real r2Progress: 0
    property string skin: "black"
    property string caption: ""
    property real previewHeight: 240
    property real maxPreviewWidth: 460
    readonly property var validSkins: ["black","white","chroma-green","galactic","retro","chroma-blue","starlight","purple","edge","camo","cosmic-red","nova-pink","ice-blue","volcanic-red","cobalt-blue","sterling-silver","chroma-pearl","techno-red","remix-green","rhythm-blue","edge-black","edge-retro","gow-ragnarok","hogwarts","lebron","ffxvi","spider-man-2","concord","astro-bot","astro-bot-joyful","fortnite","helldivers-2","monster-hunter-wilds","last-of-us","death-stranding-2","ghost-yotei-gold","ghost-yotei-black","gow-20","icon-blue","genshin","marathon","007-first-light","wolverine-yellow","wolverine-adamantium","gta-vi-white","lisa","gran-turismo","prism-orange","prism-green","prism-gray"]
    readonly property var stickVariants: {"techno-red":"red","remix-green":"lime","rhythm-blue":"cyan","last-of-us":"silver","ghost-yotei-gold":"silver","ghost-yotei-black":"silver","icon-blue":"blue","genshin":"teal","wolverine-yellow":"yellow","gta-vi-white":"silver"}
    readonly property string stickSuffix: stickVariants[resolvedSkin] ? "-" + stickVariants[resolvedSkin] : ""
    readonly property string resolvedSkin: validSkins.indexOf(skin) >= 0 ? skin : "black"
    readonly property bool artworkReady: shell.status === Image.Ready && leftStick.status === Image.Ready && rightStick.status === Image.Ready
    readonly property real level: lightbarEnabled ? Math.max(0, Math.min(1, brightness / 255)) : 0
    readonly property color rgbColor: Qt.rgba(red / 255 * level, green / 255 * level, blue / 255 * level, 1)
    readonly property bool lit: level > 0 && red + green + blue > 0
    spacing: 4

    Item {
        id: viewport
        Layout.fillWidth: true
        Layout.preferredHeight: root.previewHeight
        Layout.minimumWidth: 0
        Layout.preferredWidth: root.maxPreviewWidth
        Item {
            id: art
            width: 420
            height: 282
            anchors.centerIn: parent
            scale: Math.max(0, Math.min(viewport.width / width, viewport.height / height, root.maxPreviewWidth / width))
            transformOrigin: Item.Center
            Image {
                id: shell
                objectName: "controllerShell"
                anchors.fill: parent
                source: "qrc:/SensePanel/assets/illustrations/controllers/" + root.resolvedSkin + ".svg"
                sourceSize.width: 840
                sourceSize.height: 564
                fillMode: Image.PreserveAspectFit
                asynchronous: false
                smooth: true
                mipmap: true
            }

            // Real Qt Quick vector paths; no Canvas JS execution dependency.
            Repeater {
                model: 2
                delegate: Shape {
                    required property int index
                    width: 420; height: 282
                    transform: Scale { origin.x: 210; xScale: index === 0 ? 1 : -1 }
                    visible: root.lit
                    ShapePath {
                        strokeColor: Qt.rgba(root.rgbColor.r, root.rgbColor.g, root.rgbColor.b, 0.26)
                        strokeWidth: 8
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        startX: 126; startY: 24
                        PathCubic { control1X: 121; control1Y: 29; control2X: 125; control2Y: 43; x: 128; y: 57 }
                        PathLine { x: 136; y: 99 }
                        PathCubic { control1X: 138; control1Y: 110; control2X: 145; control2Y: 116; x: 153; y: 118 }
                    }
                    ShapePath {
                        strokeColor: root.rgbColor
                        strokeWidth: 3.5
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        startX: 126; startY: 24
                        PathCubic { control1X: 121; control1Y: 29; control2X: 125; control2Y: 43; x: 128; y: 57 }
                        PathLine { x: 136; y: 99 }
                        PathCubic { control1X: 138; control1Y: 110; control2X: 145; control2Y: 116; x: 153; y: 118 }
                    }
                }
            }
            Repeater {
                model: 5
                delegate: Rectangle {
                    required property int index
                    x: 193 + index * 7; y: 123
                    width: 5; height: 2.6; radius: 1.3
                    color: "#f4f4ff"
                    visible: !!root.playerLedBits && !!root.playerLedBits[index]
                    opacity: [1, 0.62, 0.3][Math.max(0, Math.min(2, root.playerLedBrightness))]
                }
            }
            Image {
                id: leftStick
                x: 121 + Math.max(-1, Math.min(1, root.leftX)) * 4
                y: 130 + Math.max(-1, Math.min(1, root.leftY)) * 4
                width: 48; height: 48
                source: "qrc:/SensePanel/assets/illustrations/controllers/stick" + root.stickSuffix + ".svg"
                sourceSize.width: 144; sourceSize.height: 144
                smooth: true
            }
            Image {
                id: rightStick
                x: 251 + Math.max(-1, Math.min(1, root.rightX)) * 4
                y: 130 + Math.max(-1, Math.min(1, root.rightY)) * 4
                width: 48; height: 48
                source: leftStick.source
                sourceSize.width: 144; sourceSize.height: 144
                smooth: true
            }

            // Non-destructive input highlights sit on top of the fixed vector artwork.
            Repeater {
                model: [
                    {key:"north", x:335,y:62,w:26,h:26}, {key:"east",x:365,y:91,w:26,h:26},
                    {key:"south",x:335,y:120,w:26,h:26}, {key:"west",x:305,y:91,w:26,h:26},
                    {key:"dpadUp",x:85,y:70,w:22,h:24}, {key:"dpadRight",x:106,y:91,w:24,h:22},
                    {key:"dpadDown",x:85,y:112,w:22,h:24}, {key:"dpadLeft",x:64,y:91,w:24,h:22},
                    {key:"create",x:115,y:45,w:12,h:20}, {key:"options",x:305,y:45,w:12,h:20},
                    {key:"ps",x:210,y:151,w:25,h:20}, {key:"mute",x:210,y:172,w:22,h:8},
                    {key:"l3",x:145,y:154,w:48,h:48}, {key:"r3",x:275,y:154,w:48,h:48},
                    {key:"touchpadClick",x:210,y:68,w:152,h:93},
                    {key:"l1",x:83,y:27,w:55,h:12}, {key:"r1",x:337,y:27,w:55,h:12}
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: modelData.x - width / 2; y: modelData.y - height / 2
                    width: modelData.w; height: modelData.h
                    radius: Math.min(width, height) / 2
                    visible: !!root.activeButtons && !!root.activeButtons[modelData.key]
                    color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.23)
                    border.color: Theme.accent
                    border.width: 2
                }
            }
            Repeater {
                model: 2
                delegate: Rectangle {
                    required property int index
                    readonly property real progress: index === 0 ? root.l2Progress : root.r2Progress
                    readonly property bool selected: root.highlightTrigger === "both" || root.highlightTrigger === (index === 0 ? "left" : "right")
                    x: index === 0 ? 53 : 313; y: 13
                    width: 54; height: 15; radius: 5
                    visible: selected || progress > 0.02
                    color: "transparent"; border.color: Theme.accent; border.width: 2
                    Rectangle {
                        anchors.left: parent.left; anchors.leftMargin: 3
                        anchors.verticalCenter: parent.verticalCenter
                        height: 7; width: Math.max(0, parent.width - 6) * Math.min(1, Math.max(0, parent.progress))
                        radius: 3; color: Theme.accent
                    }
                }
            }
        }
        Label {
            anchors.centerIn: parent
            visible: shell.status === Image.Error
            text: qsTr("Não foi possível carregar o controle.")
            color: Theme.danger
        }
    }
    Label {
        visible: root.caption.length > 0
        text: root.caption
        color: Theme.textMuted
        font.pixelSize: Theme.fontSmall
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
