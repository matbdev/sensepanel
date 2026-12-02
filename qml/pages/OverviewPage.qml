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
    signal requestPowerOffDialog()

    clip: true
    contentWidth: availableWidth

    property var dev: controller.selectedDevice

    ColumnLayout {
        width: Math.min(page.availableWidth - (page.compact ? 32 : 48), 1180)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: page.compact ? 16 : 24
        spacing: Theme.s24

        // Page Header
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.s12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: qsTr("Visão geral")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: controller.demoMode
                          ? qsTr("Modo Demonstração ativo — dados sintéticos isolados, sem comandos ao hardware.")
                          : qsTr("Estado observado do controle selecionado, bateria estimada e ações rápidas.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }

        // Demo scenario simulator strip (visible ONLY in demo mode)
        Rectangle {
            visible: controller.demoMode
            Layout.fillWidth: true
            implicitHeight: demoRow.implicitHeight + 24
            radius: Theme.radiusSurface
            color: Theme.warningSoft
            border.width: 1
            border.color: Theme.warning

            Flow {
                id: demoRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                StatusChip {
                    text: qsTr("SIMULADOR DEMO")
                    kind: "demo"
                    iconName: "info"
                }

                SenseComboBox {
                    id: scenarioBox
                    implicitWidth: 280
                    implicitHeight: 36
                    currentIndex: controller.demoScenario
                    model: [
                        qsTr("2 controles conectados (BT + USB)"),
                        qsTr("Desconectado (nenhum controle)"),
                        qsTr("Permissão HID negada"),
                        qsTr("Serial duplicado (ambíguo USB+BT)"),
                        qsTr("Erro de escrita (exit 0 + stderr)"),
                        qsTr("Versão CLI desconhecida (somente leitura)")
                    ]
                    onActivated: function(idx) { controller.demoScenario = idx }
                    Accessible.name: qsTr("Cenário de demonstração")
                }

                SenseButton {
                    text: qsTr("Sair do Demo")
                    variant: "secondary"
                    onClicked: controller.demoMode = false
                }
            }
        }

        // Loading skeleton (brief)
        Rectangle {
            visible: controller.initialLoading
            Layout.fillWidth: true
            implicitHeight: 140
            radius: Theme.radiusHero
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            RowLayout {
                anchors.centerIn: parent
                spacing: 12
                BusyIndicator { running: controller.initialLoading }
                Label {
                    text: qsTr("Detectando dualsensectl e controles conectados...")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                }
            }
        }

        // Empty / CLI missing / permission denied states
        EmptyDeviceState {
            visible: !controller.initialLoading && (!controller.cliAvailable || !controller.hasSelectedDevice)
            cliMissing: !controller.cliAvailable
            onRefreshClicked: controller.rescanDevices()
            onOpenDiagnosticsClicked: page.navigateTo("diagnostics")
            onEnableDemoClicked: controller.demoMode = true
        }

        // Read-only fallback or ambiguous / permission inline alerts
        InlineNotice {
            visible: controller.hasSelectedDevice && controller.cliReadOnlyFallback
            Layout.fillWidth: true
            kind: "warning"
            title: qsTr("Modo somente leitura ativo")
            message: qsTr("A versão instalada do dualsensectl (%1) não corresponde ao schema verificado. Leituras continuam disponíveis; escritas ficam bloqueadas.").arg(controller.cliVersion || qsTr("desconhecida"))
            actionText: qsTr("Diagnóstico")
            onActionTriggered: page.navigateTo("diagnostics")
        }

        InlineNotice {
            visible: controller.hasSelectedDevice && (dev.ambiguous || dev.accessState === "permission-denied" || dev.accessState === "unaddressable")
            Layout.fillWidth: true
            kind: "error"
            title: dev.ambiguous
                   ? qsTr("Serial duplicado em múltiplos transportes")
                   : (dev.accessState === "permission-denied"
                      ? qsTr("Permissão HID insuficiente")
                      : qsTr("Serial do dispositivo indisponível"))
            message: dev.ambiguous ? qsTr("Desconecte o cabo ou o Bluetooth para deixar apenas uma conexão ativa e atualize a lista.")
                     : dev.accessState === "permission-denied"
                       ? qsTr("Abra as instruções de permissões HID em Diagnóstico. Depois de corrigir o acesso, reconecte o controle e clique em Atualizar.")
                       : qsTr("Reconecte o controle e atualize a lista para tentar ler o serial.")
            actionText: qsTr("Diagnóstico")
            onActionTriggered: page.navigateTo("diagnostics")
        }

        // HERO: Broad surface — primary battery telemetry left, original controller silhouette right
        Rectangle {
            visible: !controller.initialLoading && controller.hasSelectedDevice
            Layout.fillWidth: true
            implicitHeight: heroGrid.implicitHeight + 48
            radius: Theme.radiusHero
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            GridLayout {
                id: heroGrid
                anchors.fill: parent
                anchors.margins: 24
                columns: width >= 610 ? 2 : 1
                columnSpacing: Theme.s32
                rowSpacing: Theme.s24

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.s16

                    ColumnLayout {
                        spacing: 2
                        Label {
                            text: dev.displayName || qsTr("Controle compatível")
                            font.pixelSize: 22
                            font.weight: Font.DemiBold
                            color: Theme.text
                        }
                        Label {
                            text: qsTr("Final do serial: %1").arg(dev.shortSerial || "???")
                                  + (dev.modelVerified ? qsTr(" · Modelo verificado via HID") : qsTr(" · Modelo não verificado"))
                            font.pixelSize: Theme.fontSmall
                            color: Theme.textMuted
                        }
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        StatusChip {
                            text: dev.transport || qsTr("Desconhecido")
                            kind: "accent"
                            iconName: dev.isBluetooth ? "bluetooth" : "usb"
                        }
                        StatusChip {
                            text: dev.canWrite ? qsTr("Acessível") : qsTr("Somente leitura")
                            kind: dev.canWrite ? "success" : "warning"
                            iconName: dev.canWrite ? "check" : "warning"
                        }
                    }

                    BatteryIndicator {
                        Layout.fillWidth: true
                        percent: dev.batteryPercent !== undefined ? dev.batteryPercent : -1
                        known: !!dev.batteryKnown
                        status: dev.batteryStatus || "unknown"
                        stale: !!dev.batteryStale
                        timestamp: dev.batteryTimestamp || ""
                    }
                }

                ControllerPreview {
                    skin: controller.settings.controllerSkin
                    previewHeight: page.compact ? 170 : 210
                    Layout.fillWidth: true
                    lightbarEnabled: !!controller.desiredLighting.enabled
                    red: controller.desiredLighting.red !== undefined ? controller.desiredLighting.red : 0
                    green: controller.desiredLighting.green !== undefined ? controller.desiredLighting.green : 112
                    blue: controller.desiredLighting.blue !== undefined ? controller.desiredLighting.blue : 255
                    brightness: controller.desiredLighting.brightness !== undefined ? controller.desiredLighting.brightness : 220
                    playerLedBits: controller.playerLedBitmask(controller.desiredLighting.playerLeds || 0)
                    playerLedBrightness: controller.desiredLighting.ledBrightness || 0

                }
            }
        }

        // Two aligned editorial groups under hero: Device details + Quick actions
        GridLayout {
            visible: !controller.initialLoading && controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Quick actions & Bluetooth
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitHeight: actionsCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: actionsCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    Label {
                        text: qsTr("Ações rápidas")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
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
                            text: qsTr("Escolher cor da luz")
                            variant: "primary"
                            iconName: "lighting"
                            enabled: !!dev.canWrite && !controller.cliReadOnlyFallback
                            onClicked: page.navigateTo("lighting")
                        }
                        SenseButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: qsTr("Atualizar dispositivos")
                            variant: "secondary"
                            iconName: "refresh"
                            onClicked: controller.rescanDevices()
                        }
                        SenseButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: qsTr("Desligar gatilhos")
                            variant: "secondary"
                            iconName: "triggers"
                            enabled: !!dev.canWrite
                            onClicked: controller.disableTrigger("both")
                        }
                        SenseButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: qsTr("Desligar controle (BT)")
                            variant: "danger"
                            iconName: "power"
                            enabled: !!dev.canWrite && !!dev.isBluetooth
                            onClicked: page.requestPowerOffDialog()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.borderSubtle
                    }

                    Label {
                        text: qsTr("Perfil associado: %1")
                              .arg(controller.selectedAssociation.profileId
                                   ? (controller.selectedAssociation.profileId + (controller.selectedAssociation.autoApplyOnConnect ? qsTr(" (ao conectar)") : qsTr(" (manual)")))
                                   : qsTr("Nenhum (padrão seguro)"))
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        SenseButton {
                            text: qsTr("Gerenciar perfis")
                            variant: "ghost"
                            iconName: "profiles"
                            onClicked: page.navigateTo("profiles")
                        }
                        SenseButton {
                            text: qsTr("Testador de entrada")
                            variant: "ghost"
                            iconName: "input"
                            onClicked: page.navigateTo("input")
                        }
                    }
                }
            }

            // Observed device details
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitHeight: detailsCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: detailsCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Detalhes observados")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        SenseButton {
                            text: qsTr("Atualizar detalhes")
                            variant: "ghost"
                            iconName: "refresh"
                            onClicked: controller.refreshSelectedDeviceInfo()
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 16
                        rowSpacing: 8

                        Label { text: qsTr("Transporte"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.transport || "—"; color: Theme.text; font.pixelSize: Theme.fontBody; font.weight: Font.Medium }

                        Label { text: qsTr("Hardware"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.hasFirmware && dev.fwHardware ? dev.fwHardware : "—"; color: Theme.text; font.pixelSize: Theme.fontBody }

                        Label { text: qsTr("Firmware"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.hasFirmware && dev.fwVersion ? dev.fwVersion : "—"; color: Theme.text; font.pixelSize: Theme.fontBody }

                        Label { text: qsTr("Versão da atualização"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.hasFirmware && dev.fwUpdateVersion ? dev.fwUpdateVersion : "—"; color: Theme.text; font.pixelSize: Theme.fontBody }

                        Label { text: qsTr("Data da compilação"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.hasFirmware && dev.fwBuildDate ? dev.fwBuildDate : "—"; color: Theme.text; font.pixelSize: Theme.fontBody; wrapMode: Text.WordWrap; Layout.fillWidth: true }

                        Label { text: qsTr("Última bateria"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: dev.batteryTimestamp || "—"; color: Theme.text; font.pixelSize: Theme.fontBody }
                    }
                }
            }
        }

        // Compact desired & capability summary strip
        Rectangle {
            visible: !controller.initialLoading && controller.hasSelectedDevice
            Layout.fillWidth: true
            implicitHeight: capRow.implicitHeight + 24
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            Flow {
                id: capRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                Label {
                    text: qsTr("Resumo:")
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                    color: Theme.text
                    height: 28
                    verticalAlignment: Text.AlignVCenter
                }
                StatusChip {
                    text: qsTr("CLI %1").arg(controller.cliVersion || "—")
                    kind: controller.cliReadOnlyFallback ? "warning" : "neutral"
                }
                StatusChip {
                    text: qsTr("BlueZ: %1").arg(controller.bluezAvailable ? qsTr("ativo") : qsTr("indisponível"))
                    kind: controller.bluezAvailable ? "success" : "neutral"
                    iconName: "bluetooth"
                }
                StatusChip {
                    text: qsTr("SDL Input: %1").arg(controller.inputBackendAvailable ? qsTr("pronto") : qsTr("indisponível"))
                    kind: controller.inputBackendAvailable ? "success" : "neutral"
                    iconName: "input"
                }
                StatusChip {
                    text: qsTr("Luz: %1").arg(controller.desiredLighting.syncState || "unset")
                    kind: controller.desiredLighting.syncState === "failed" ? "danger" : "neutral"
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
