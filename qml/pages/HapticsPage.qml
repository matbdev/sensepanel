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

    property var haptics: controller.desiredHaptics
    property bool canWrite: !!controller.selectedDevice.canWrite
    property int edRumble: haptics.rumbleAttenuation !== undefined ? haptics.rumbleAttenuation : 0
    property int edTrigger: haptics.triggerAttenuation !== undefined ? haptics.triggerAttenuation : 0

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
                    text: qsTr("Hápticos e atenuação")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Ajuste a atenuação de motores hápticos/rumble e da vibração de gatilhos (enviados juntos em attenuation RUMBLE TRIGGER).")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: haptics.syncState === "sent-unverified" ? qsTr("Enviado (não verificado)")
                      : (haptics.syncState === "failed" ? qsTr("Falhou") : qsTr("Desejado"))
                kind: haptics.syncState === "failed" ? "danger" : (haptics.syncState === "sent-unverified" ? "success" : "accent")
            }
        }

        EmptyDeviceState {
            visible: !controller.hasSelectedDevice
            cliMissing: !controller.cliAvailable
            onRefreshClicked: controller.refreshDevices()
            onOpenDiagnosticsClicked: page.navigateTo("diagnostics")
            onEnableDemoClicked: controller.demoMode = true
        }

        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Attenuation pair
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: attCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: attCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    Label {
                        text: qsTr("Atenuação de intensidade (0–7)")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    Label {
                        text: qsTr("0 = Menos atenuação (potência nominal máxima) · 7 = Mais atenuação (intensidade mínima).")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    SliderSpinRow {
                        label: qsTr("Atenuação de rumble/hápticos (%1% nominal)").arg(Math.round((7 - edRumble) * 100 / 7))
                        from: 0; to: 7; value: edRumble
                        onValueEdited: function(v) { edRumble = v; controller.updateDesiredHaptics(edRumble, edTrigger) }
                    }

                    SliderSpinRow {
                        label: qsTr("Atenuação de vibração dos gatilhos (%1% nominal)").arg(Math.round((7 - edTrigger) * 100 / 7))
                        from: 0; to: 7; value: edTrigger
                        onValueEdited: function(v) { edTrigger = v; controller.updateDesiredHaptics(edRumble, edTrigger) }
                    }

                    SenseButton {
                        text: qsTr("Aplicar par de atenuação")
                        variant: "primary"
                        iconName: "check"
                        enabled: canWrite
                        onClicked: controller.applyAttenuation(edRumble, edTrigger)
                    }
                }
            }

            // Optional SDL bounded rumble test
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: rumbleCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: rumbleCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Teste curto de motores (SDL2)")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        StatusChip {
                            text: controller.inputBackendAvailable ? qsTr("SDL disponível") : qsTr("Indisponível")
                            kind: controller.inputBackendAvailable ? "success" : "neutral"
                        }
                    }

                    Label {
                        text: qsTr("A CLI dualsensectl não reproduz formas de onda hápticas arbitrárias. Este botão aciona apenas um pulso curto de baixa amplitude (<= 600 ms) via SDL2 GameController quando suportado. O Steam ou jogos em execução podem interferir.")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s12
                        SenseButton {
                            text: qsTr("Testar motores (600 ms)")
                            variant: "secondary"
                            iconName: "haptics"
                            enabled: controller.inputBackendAvailable
                            onClicked: controller.runSafeRumbleTest()
                        }
                        SenseButton {
                            text: qsTr("Interromper agora")
                            variant: "danger"
                            enabled: controller.rumbleTestActive
                            onClicked: controller.stopRumbleTest()
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
