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
    property bool canWrite: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback && !controller.profileApplyRunning
    property int edRumble: haptics.rumbleAttenuation !== undefined ? haptics.rumbleAttenuation : 0
    property int edTrigger: haptics.triggerAttenuation !== undefined ? haptics.triggerAttenuation : 0

    LiveEdit { id: hapticEdit; controller: page.controller }
    function queueIntensity() {
        const rumble = edRumble, trigger = edTrigger
        hapticEdit.schedule(function() { controller.applyAttenuation(rumble, trigger) })
    }
    Connections {
        target: controller
        function onDesiredStateChanged() {
            if (!hapticEdit.pending) {
                edRumble = haptics.rumbleAttenuation !== undefined ? haptics.rumbleAttenuation : 0
                edTrigger = haptics.triggerAttenuation !== undefined ? haptics.triggerAttenuation : 0
            }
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
                    text: qsTr("Hápticos")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Controle a intensidade das vibrações.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: hapticEdit.pending ? qsTr("Enviando…") : (haptics.syncState === "failed" ? qsTr("Falhou") : qsTr("Ao vivo"))
                kind: haptics.syncState === "failed" ? "danger" : (haptics.syncState === "sent-unverified" ? "success" : "accent")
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
            visible: !!haptics.lastError
            Layout.fillWidth: true
            kind: "error"
            title: qsTr("Não foi possível alterar a vibração")
            message: haptics.lastError || ""
        }
        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s16
            rowSpacing: Theme.s16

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
                    spacing: Theme.s12

                    Label {
                        text: qsTr("Intensidade")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    Label {
                        text: qsTr("Ajuste cada tipo de vibração de mínima a máxima.")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    SliderSpinRow {
                        objectName: "liveRumbleIntensity"
                        label: qsTr("Vibração do controle · %1%").arg(Math.round((7 - edRumble) * 100 / 7))
                        from: 0; to: 7; value: 7 - edRumble
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edRumble = 7 - v; queueIntensity() }
                    }

                    SliderSpinRow {
                        objectName: "liveTriggerIntensity"
                        label: qsTr("Vibração dos gatilhos · %1%").arg(Math.round((7 - edTrigger) * 100 / 7))
                        from: 0; to: 7; value: 7 - edTrigger
                        controlEnabled: canWrite
                        onValueEdited: function(v) { edTrigger = 7 - v; queueIntensity() }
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
                    spacing: Theme.s12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Teste de vibração")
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
                        text: qsTr("Sinta um pulso curto para verificar os motores. Jogos e Steam podem interferir.")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: width >= 300 ? 2 : 1
                        columnSpacing: Theme.s12
                        rowSpacing: Theme.s8
                        SenseButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: qsTr("Testar vibração")
                            variant: "secondary"
                            iconName: "haptics"
                            enabled: controller.inputBackendAvailable
                            onClicked: controller.runSafeRumbleTest()
                        }
                        SenseButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: qsTr("Parar")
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
