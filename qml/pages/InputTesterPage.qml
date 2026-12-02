import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../components"

ScrollView {
    id: page
    required property var controller
    required property bool compact

    clip: true
    contentWidth: availableWidth

    property var snap: controller.inputSnapshot
    property double deadzone: 0.08
    property int selectedSdlIndex: 0

    // Inline helper component for circular stick visualization with display-only deadzone
    component StickPlot: ColumnLayout {
        property string title: ""
        property double axisX: 0.0
        property double axisY: 0.0
        property double dz: 0.08

        spacing: 6
        Layout.fillWidth: true

        onAxisXChanged: stickCanvas.requestPaint()
        onAxisYChanged: stickCanvas.requestPaint()
        onDzChanged: stickCanvas.requestPaint()

        Label {
            text: title
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
            color: Theme.text
            Layout.alignment: Qt.AlignHCenter
        }

        Canvas {
            id: stickCanvas
            Layout.alignment: Qt.AlignHCenter
            width: 148
            height: 148

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const cx = width / 2
                const cy = height / 2
                const r = width / 2 - 8

                // Outer circle
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.fillStyle = Theme.surfaceRaised.toString()
                ctx.fill()
                ctx.lineWidth = 1.5
                ctx.strokeStyle = Theme.border.toString()
                ctx.stroke()

                // Crosshair
                ctx.beginPath()
                ctx.moveTo(cx - r, cy); ctx.lineTo(cx + r, cy)
                ctx.moveTo(cx, cy - r); ctx.lineTo(cx, cy + r)
                ctx.lineWidth = 1
                ctx.strokeStyle = Theme.borderSubtle.toString()
                ctx.stroke()

                // Display-only deadzone ring
                if (dz > 0.005) {
                    ctx.beginPath()
                    ctx.arc(cx, cy, r * dz, 0, Math.PI * 2)
                    ctx.fillStyle = Theme.accentSoft.toString()
                    ctx.fill()
                    ctx.lineWidth = 1.2
                    ctx.strokeStyle = Theme.accent.toString()
                    ctx.stroke()
                }

                // Live vector dot
                const px = cx + axisX * (r - 6)
                const py = cy + axisY * (r - 6)
                const mag = Math.sqrt(axisX * axisX + axisY * axisY)
                const inDz = mag <= dz

                ctx.beginPath()
                ctx.moveTo(cx, cy)
                ctx.lineTo(px, py)
                ctx.lineWidth = 2
                ctx.strokeStyle = inDz ? Theme.textMuted.toString() : Theme.accent.toString()
                ctx.stroke()

                ctx.beginPath()
                ctx.arc(px, py, 7, 0, Math.PI * 2)
                ctx.fillStyle = inDz ? Theme.textMuted.toString() : Theme.accentFill.toString()
                ctx.fill()
                ctx.lineWidth = 2
                ctx.strokeStyle = Theme.accentText.toString()
                ctx.stroke()
            }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "X: " + axisX.toFixed(2) + "   Y: " + axisY.toFixed(2)
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
        }
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - (page.compact ? 32 : 48), 1180)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: page.compact ? 16 : 24
        spacing: Theme.s24

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: qsTr("Teste de entrada (SDL2)")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Leitura ao vivo somente enquanto esta página está aberta. Nenhum valor de entrada é gravado ou capturado em segundo plano.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: controller.inputTesterOpen ? qsTr("Sessão ativa") : qsTr("Pausado")
                kind: controller.inputTesterOpen ? "success" : "neutral"
            }
        }

        InlineNotice {
            visible: !controller.inputBackendAvailable
            Layout.fillWidth: true
            kind: "warning"
            title: qsTr("Backend de entrada SDL2 indisponível")
            message: controller.inputUnavailableReason || qsTr("SDL2 não pôde ser inicializado neste ambiente.")
        }

        // Device selection & session bar (explicitly decoupled from CLI serial targeting)
        Rectangle {
            visible: controller.inputBackendAvailable
            Layout.fillWidth: true
            implicitHeight: barFlow.implicitHeight + 28
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            Flow {
                id: barFlow
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                SenseComboBox {
                    id: sdlCombo
                    implicitWidth: 290
                    implicitHeight: 36
                    model: controller.inputDevices
                    textRole: "name"
                    Accessible.name: qsTr("Selecionar dispositivo de teste SDL")
                    onCurrentIndexChanged: {
                        if (currentIndex >= 0 && currentIndex < controller.inputDevices.length) {
                            selectedSdlIndex = controller.inputDevices[currentIndex].index
                        }
                    }
                }

                SenseButton {
                    text: controller.inputTesterOpen ? qsTr("Encerrar sessão") : qsTr("Iniciar teste")
                    variant: controller.inputTesterOpen ? "danger" : "primary"
                    enabled: controller.inputTesterOpen || controller.inputDevices.length > 0
                    onClicked: {
                        if (controller.inputTesterOpen) {
                            controller.closeInputDevice()
                        } else if (controller.inputDevices.length > 0) {
                            controller.openInputDevice(selectedSdlIndex, false)
                        }
                    }
                }

                SenseButton {
                    text: qsTr("Reescanear SDL")
                    variant: "secondary"
                    iconName: "refresh"
                    onClicked: controller.refreshInputDevices()
                }

                Label {
                    visible: controller.inputDevices.length === 0
                    text: qsTr("Nenhum DualSense exposto ao SDL2 no momento (índice SDL nunca direciona escritas da CLI).")
                    font.pixelSize: Theme.fontSmall
                    color: Theme.textMuted
                    height: 36
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Visual schematic + stick plots + triggers
        GridLayout {
            visible: controller.inputBackendAvailable
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: schemCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: schemCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    ControllerPreview {
                        skin: controller.settings.controllerSkin
                        Layout.fillWidth: true
                        lightbarEnabled: !!controller.desiredLighting.enabled
                        red: controller.desiredLighting.red !== undefined ? controller.desiredLighting.red : 0
                        green: controller.desiredLighting.green !== undefined ? controller.desiredLighting.green : 112
                        blue: controller.desiredLighting.blue !== undefined ? controller.desiredLighting.blue : 255
                        brightness: controller.desiredLighting.brightness !== undefined ? controller.desiredLighting.brightness : 220
                        playerLedBits: controller.playerLedBitmask(controller.desiredLighting.playerLeds || 0)
                        playerLedBrightness: controller.desiredLighting.ledBrightness || 0
                        activeButtons: snap.buttons || ({})
                        leftX: snap.leftX || 0
                        leftY: snap.leftY || 0
                        rightX: snap.rightX || 0
                        rightY: snap.rightY || 0
                        l2Progress: snap.l2 || 0
                        r2Progress: snap.r2 || 0
                        caption: snap.active
                                 ? qsTr("Fonte: %1 · Último evento: %2").arg(snap.sourceName || "SDL").arg(snap.lastEvent || "—")
                                 : qsTr("Inicie uma sessão acima para visualizar os controles ao vivo.")
                    }

                    // L2 / R2 bars
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 16

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                text: "L2: " + Math.round((snap.l2 || 0) * 100) + "%"
                                font.pixelSize: Theme.fontSmall
                                color: Theme.text
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 10
                                radius: 5
                                color: Theme.surfaceRaised
                                border.width: 1
                                border.color: Theme.borderSubtle
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, snap.l2 || 0))
                                    height: parent.height
                                    radius: 5
                                    color: Theme.accentFill
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                text: "R2: " + Math.round((snap.r2 || 0) * 100) + "%"
                                font.pixelSize: Theme.fontSmall
                                color: Theme.text
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 10
                                radius: 5
                                color: Theme.surfaceRaised
                                border.width: 1
                                border.color: Theme.borderSubtle
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, snap.r2 || 0))
                                    height: parent.height
                                    radius: 5
                                    color: Theme.accentFill
                                }
                            }
                        }
                    }
                }
            }

            // Sticks + deadzone calibrator preview (display-only)
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: sticksCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: sticksCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.s16
                        StickPlot {
                            title: qsTr("Analógico esquerdo")
                            axisX: snap.leftX || 0
                            axisY: snap.leftY || 0
                            dz: page.deadzone
                        }
                        StickPlot {
                            title: qsTr("Analógico direito")
                            axisX: snap.rightX || 0
                            axisY: snap.rightY || 0
                            dz: page.deadzone
                        }
                    }

                    SliderSpinRow {
                        label: qsTr("Prévia visual de deadzone")
                        helpText: qsTr("Apenas exibição local; não altera configurações do sistema.")
                        from: 0; to: 30; value: Math.round(page.deadzone * 100)
                        unit: "%"
                        onValueEdited: function(v) { page.deadzone = v / 100.0 }
                    }
                }
            }
        }

        // Feature-gated Touchpad & Gyro
        GridLayout {
            visible: controller.inputBackendAvailable
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Touchpad
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: tpCol.implicitHeight + 32
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: tpCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: Theme.s12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Touchpad")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        StatusChip {
                            text: snap.touchpadAvailable ? qsTr("Exposto") : qsTr("Não exposto")
                            kind: snap.touchpadAvailable ? "success" : "neutral"
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 96
                        radius: Theme.radiusControl
                        color: Theme.surfaceRaised
                        border.width: 1
                        border.color: Theme.border

                        Label {
                            visible: !snap.touchpadAvailable
                            anchors.centerIn: parent
                            text: qsTr("Touchpad indisponível ou sessão não iniciada.")
                            font.pixelSize: Theme.fontSmall
                            color: Theme.textMuted
                        }

                        Rectangle {
                            visible: !!snap.touch0Active
                            width: 14; height: 14; radius: 7
                            color: Theme.accentFill
                            border.width: 2; border.color: Theme.accentText
                            x: (snap.touch0X || 0) * (parent.width - width)
                            y: (snap.touch0Y || 0) * (parent.height - height)
                        }
                        Rectangle {
                            visible: !!snap.touch1Active
                            width: 14; height: 14; radius: 7
                            color: Theme.success
                            border.width: 2; border.color: Theme.accentText
                            x: (snap.touch1X || 0) * (parent.width - width)
                            y: (snap.touch1Y || 0) * (parent.height - height)
                        }
                    }
                }
            }

            // Gyroscope (strict opt-in sensor enable)
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: gyroCol.implicitHeight + 32
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: gyroCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: Theme.s12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Giroscópio (sensor opt-in)")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        SenseSwitch {
                            enabled: !!snap.gyroAvailable && controller.inputTesterOpen
                            checked: !!snap.gyroEnabled
                            Accessible.name: qsTr("Habilitar leitura do giroscópio durante o teste")
                            onToggled: controller.setInputGyroEnabled(checked)
                        }
                    }

                    Label {
                        text: snap.gyroEnabled
                              ? qsTr("X: %1  Y: %2  Z: %3 rad/s")
                                .arg((snap.gyroX || 0).toFixed(2))
                                .arg((snap.gyroY || 0).toFixed(2))
                                .arg((snap.gyroZ || 0).toFixed(2))
                              : (snap.gyroAvailable
                                 ? qsTr("Ative o interruptor acima para ler o giroscópio enquanto testa.")
                                 : qsTr("Giroscópio não exposto pelo backend ou sessão inativa."))
                        font.pixelSize: Theme.fontBody
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
