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
    property bool canWrite: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback && !controller.profileApplyRunning

    property bool edMicEnabled: audio.micEnabled !== undefined ? audio.micEnabled : true
    property string edMicLed: audio.micLed || "off"
    property string edMicMode: audio.micMode || "chat"
    property int edMicVolume: audio.micVolume !== undefined ? audio.micVolume : 128
    property string edSpeakerRoute: audio.speakerRoute || "internal"
    property int edOutputVolume: audio.outputVolume !== undefined ? audio.outputVolume : 160

    LiveEdit { id: micEdit; controller: page.controller }
    LiveEdit { id: outputEdit; controller: page.controller }

    Connections {
        target: controller
        function onDesiredStateChanged() {
            if (!micEdit.pending) edMicVolume = audio.micVolume !== undefined ? audio.micVolume : 128
            if (!outputEdit.pending) edOutputVolume = audio.outputVolume !== undefined ? audio.outputVolume : 160
            edMicEnabled = audio.micEnabled !== undefined ? audio.micEnabled : true
            edMicLed = audio.micLed || "off"
            edMicMode = audio.micMode || "chat"
            edSpeakerRoute = audio.speakerRoute || "internal"
        }
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - (page.compact ? 32 : 48), 1180)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: page.compact ? 16 : 24
        spacing: Theme.s20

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
                    text: qsTr("Ajuste o microfone e a saída de som.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: micEdit.pending || outputEdit.pending ? qsTr("Enviando…") : (audio.syncState === "failed" ? qsTr("Falhou") : qsTr("Ao vivo"))
                kind: audio.syncState === "failed" ? "danger" : (audio.syncState === "sent-unverified" ? "success" : "accent")
            }
        }

        EmptyDeviceState {
            visible: !controller.hasSelectedDevice
            cliMissing: !controller.cliAvailable
            onRefreshClicked: controller.rescanDevices()
            onOpenDiagnosticsClicked: page.navigateTo("diagnostics")
            onEnableDemoClicked: controller.demoMode = true
        }

        InlineNotice {
            visible: !!audio.lastError
            Layout.fillWidth: true
            kind: "error"
            title: qsTr("Não foi possível alterar o áudio")
            message: audio.lastError || ""
        }

        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: width >= 870 ? 2 : 1
            columnSpacing: Theme.s16
            rowSpacing: Theme.s16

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
                    spacing: Theme.s12

                    Label {
                        text: qsTr("Microfone integrado")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    SettingsRow {
                        label: qsTr("Microfone")
                        helpText: qsTr("Liga ou desliga a captação de voz.")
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

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        Label {
                            text: qsTr("Indicador do microfone")
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.Medium
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        Label {
                            text: qsTr("A luz do botão pode ser ajustada separadamente.")
                            font.pixelSize: Theme.fontSmall
                            color: Theme.textMuted
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: width >= 390 ? 3 : 2
                            columnSpacing: Theme.s8
                            rowSpacing: Theme.s8
                            Repeater {
                                model: [
                                    { id: "off", label: qsTr("Desligado") },
                                    { id: "on", label: qsTr("Aceso") },
                                    { id: "pulse", label: qsTr("Pulsando") }
                                ]
                                delegate: SenseButton {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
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

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        Label {
                            text: qsTr("Modo de captação")
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.Medium
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: width >= 390 ? 3 : 2
                            columnSpacing: Theme.s8
                            rowSpacing: Theme.s8
                            Repeater {
                                model: [
                                    { id: "chat", label: qsTr("Conversa") },
                                    { id: "asr", label: qsTr("Reconhecimento") },
                                    { id: "both", label: qsTr("Ambos") }
                                ]
                                delegate: SenseButton {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    required property var modelData
                                    text: modelData.label
                                    variant: edMicMode === modelData.id ? "primary" : "secondary"
                                    enabled: canWrite
                                    onClicked: {
                                        edMicMode = modelData.id
                                        controller.applyMicMode(modelData.id)
                                    }
                                }
                            }
                        }
                    }

                    SliderSpinRow {
                        objectName: "liveMicVolume"
                        label: qsTr("Volume do microfone")
                        from: 0; to: 255; value: edMicVolume
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edMicVolume = v; micEdit.schedule(function() { controller.applyMicVolume(v) }) }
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
                    spacing: Theme.s12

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
                            text: qsTr("Dispositivo de saída")
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.Medium
                            color: Theme.text
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: width >= 340 ? 2 : 1
                            columnSpacing: Theme.s8
                            rowSpacing: Theme.s8
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Alto-falante interno")
                                variant: edSpeakerRoute === "internal" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "internal"; controller.applySpeakerRoute("internal") }
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Fone")
                                variant: edSpeakerRoute === "headphone" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "headphone"; controller.applySpeakerRoute("headphone") }
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Fone mono")
                                variant: edSpeakerRoute === "monoheadphone" ? "primary" : "secondary"
                                enabled: canWrite && controller.monoHeadphoneSupported
                                ToolTip.visible: hovered && !controller.monoHeadphoneSupported
                                ToolTip.text: qsTr("Requer dualsensectl 0.7.0 verificado.")
                                onClicked: { edSpeakerRoute = "monoheadphone"; controller.applySpeakerRoute("monoheadphone") }
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Ambos")
                                variant: edSpeakerRoute === "both" ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edSpeakerRoute = "both"; controller.applySpeakerRoute("both") }
                            }
                        }
                    }

                    SliderSpinRow {
                        objectName: "liveOutputVolume"
                        label: qsTr("Volume de saída")
                        helpText: qsTr("Controla o ganho combinado do alto-falante interno e fone P2.")
                        from: 0; to: 255; value: edOutputVolume
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edOutputVolume = v; outputEdit.schedule(function() { controller.applyOutputVolume(v) }) }
                    }

                    InlineNotice {
                        visible: controller.hasSelectedDevice && controller.selectedDevice.isBluetooth
                        Layout.fillWidth: true
                        kind: "info"
                        title: qsTr("Áudio via USB")
                        message: qsTr("A saída de som geralmente requer USB. Alterar o modo do microfone pode afetar a rota de saída.")
                    }

                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
