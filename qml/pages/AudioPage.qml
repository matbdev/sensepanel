import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../components"

ScrollView {
    id: page
    required property var controller
    required property bool compact
    signal navigateTo(string route)

    clip: true
    contentWidth: availableWidth

    property var audio: controller.desiredAudio
    property bool canWrite: !!controller.selectedDevice.canWrite

    property bool edMicEnabled: audio.micEnabled !== undefined ? audio.micEnabled : true
    property string edMicLed: audio.micLed || "off"
    property string edMicMode: audio.micMode || "chat"
    property int edMicVolume: audio.micVolume !== undefined ? audio.micVolume : 128
    property string edSpeakerRoute: audio.speakerRoute || "internal"
    property int edOutputVolume: audio.outputVolume !== undefined ? audio.outputVolume : 160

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
                    text: qsTr("Áudio")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Controles HID de microfone e roteamento de saída do controle. O SensePanel não grava áudio nem cria dispositivos de som no sistema.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: audio.syncState === "sent-unverified" ? qsTr("Enviado (não verificado)")
                      : (audio.syncState === "failed" ? qsTr("Falhou") : qsTr("Desejado"))
                kind: audio.syncState === "failed" ? "danger" : (audio.syncState === "sent-unverified" ? "success" : "accent")
            }
        }

        EmptyDeviceState {
            visible: !controller.hasSelectedDevice
            cliMissing: !controller.cliAvailable
            onRefreshClicked: controller.refreshDevices()
            onOpenDiagnosticsClicked: page.navigateTo("diagnostics")
            onEnableDemoClicked: controller.demoMode = true
        }

        InlineNotice {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            kind: "info"
            title: qsTr("Limitações de transporte USB/Bluetooth e flags compartilhadas")
            message: qsTr("O áudio do alto-falante/P2 pelo Linux normalmente exige conexão USB e suporte de áudio do host (PipeWire/ALSA). Além disso, microphone-mode e speaker compartilham flags internas no relatório HID e podem sobrescrever uma à outra; os estados não são lidos de volta do hardware.")
        }

        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Microphone group
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: micCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: micCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    Label {
                        text: qsTr("Microfone integrado")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    SettingsRow {
                        label: qsTr("Microfone habilitado (microphone on/off)")
                        helpText: qsTr("Controla o mute de hardware; o LED do botão é independente.")
                        SenseSwitch {
                            checked: edMicEnabled
                            enabled: canWrite
                            Accessible.name: qsTr("Ativar microfone do controle")
                            onToggled: {
                                edMicEnabled = checked
                                controller.applyMicEnabled(checked)
                            }
                        }
                    }

                    SettingsRow {
                        label: qsTr("LED do microfone (microphone-led)")
                        helpText: qsTr("Estado visual independente do mute real do microfone.")
                        RowLayout {
                            spacing: 6
                            Repeater {
                                model: [
                                    { id: "off", label: qsTr("Desligado") },
                                    { id: "on", label: qsTr("Aceso") },
                                    { id: "pulse", label: qsTr("Pulsando") }
                                ]
                                delegate: SenseButton {
                                    required property var modelData
                                    text: modelData.label
                                    variant: edMicLed === modelData.id ? "primary" : "secondary"
                                    enabled: canWrite
                                    onClicked: {
                                        edMicLed = modelData.id
                                        controller.applyMicLed(modelData.id)
                                    }
                                }
                            }
                        }
                    }

                    SettingsRow {
                        label: qsTr("Modo de captação (microphone-mode)")
                        helpText: qsTr("chat, asr ou both — pode interagir com a rota de saída.")
                        RowLayout {
                            spacing: 6
                            Repeater {
                                model: ["chat", "asr", "both"]
                                delegate: SenseButton {
                                    required property string modelData
                                    text: modelData
                                    variant: edMicMode === modelData ? "primary" : "secondary"
                                    enabled: canWrite
                                    onClicked: {
                                        edMicMode = modelData
                                        controller.applyMicMode(modelData)
                                    }
                                }
                            }
                        }
                    }

                    SliderSpinRow {
                        label: qsTr("Volume do microfone (0–255)")
                        from: 0; to: 255; value: edMicVolume
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edMicVolume = v }
                    }

                    SenseButton {
                        text: qsTr("Aplicar volume do microfone")
                        variant: "secondary"
                        enabled: canWrite
                        onClicked: controller.applyMicVolume(edMicVolume)
                    }
                }
            }

            // Output group
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: outCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: outCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    Label {
                        text: qsTr("Saída de áudio")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            text: qsTr("Roteamento de saída (speaker)")
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.Medium
                            color: Theme.text
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 8
                            SenseButton {
                                text: qsTr("Alto-falante interno")
                                variant: edSpeakerRoute === "internal" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "internal"; controller.applySpeakerRoute("internal") }
                            }
                            SenseButton {
                                text: qsTr("Fone (headphone)")
                                variant: edSpeakerRoute === "headphone" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "headphone"; controller.applySpeakerRoute("headphone") }
                            }
                            SenseButton {
                                text: qsTr("Fone mono (monoheadphone)")
                                variant: edSpeakerRoute === "monoheadphone" ? "primary" : "secondary"
                                enabled: canWrite && controller.monoHeadphoneSupported
                                ToolTip.visible: hovered && !controller.monoHeadphoneSupported
                                ToolTip.text: qsTr("Requer dualsensectl 0.7.0 verificado.")
                                onClicked: { edSpeakerRoute = "monoheadphone"; controller.applySpeakerRoute("monoheadphone") }
                            }
                            SenseButton {
                                text: qsTr("Ambos (both)")
                                variant: edSpeakerRoute === "both" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "both"; controller.applySpeakerRoute("both") }
                            }
                        }
                        Label {
                            visible: controller.monoHeadphoneSupported
                            text: qsTr("Nota: 'monoheadphone' existe no código-fonte da CLI 0.7.0 (embora omitido no --help).")
                            font.pixelSize: Theme.fontSmall
                            color: Theme.textMuted
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }

                    SliderSpinRow {
                        label: qsTr("Volume de saída (0–255)")
                        helpText: qsTr("Controla o ganho combinado do alto-falante interno e fone P2.")
                        from: 0; to: 255; value: edOutputVolume
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edOutputVolume = v }
                    }

                    SenseButton {
                        text: qsTr("Aplicar volume de saída")
                        variant: "primary"
                        enabled: canWrite
                        onClicked: controller.applyOutputVolume(edOutputVolume)
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
