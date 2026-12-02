import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../components"

ScrollView {
    id: page
    required property var controller
    required property bool compact
    signal openAppearance()

    clip: true
    contentWidth: availableWidth

    ConfirmationDialog {
        id: clearDesiredConfirm
        dialogTitle: qsTr("Limpar ajustes desejados?")
        bodyText: qsTr("Restaura os valores desejados locais de iluminação, áudio, hápticos e gatilhos para o padrão do aplicativo. Seus perfis salvos serão preservados.")
        confirmText: qsTr("Limpar ajustes")
        destructive: true
        onConfirmed: controller.clearDesiredSettings()
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - (page.compact ? 32 : 48), 960)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: page.compact ? 16 : 24
        spacing: Theme.s24

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Label {
                text: qsTr("Preferências")
                font.pixelSize: Theme.fontPageTitle
                font.weight: Font.DemiBold
                color: Theme.text
            }
            Label {
                text: qsTr("Alertas de bateria, aparência e comportamento do aplicativo.")
                font.pixelSize: Theme.fontBody
                color: Theme.textMuted
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: batterySettings.implicitHeight + 40
            radius: Theme.radiusSurface
            color: Theme.surface
            border.color: Theme.border

            ColumnLayout {
                id: batterySettings
                anchors.fill: parent
                anchors.margins: Theme.s20
                spacing: Theme.s16

                Label {
                    text: qsTr("Bateria")
                    color: Theme.text
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Os alertas usam a carga estimada de cada controle conectado.")
                    wrapMode: Text.WordWrap
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontBody
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 550 ? 2 : 1
                    columnSpacing: Theme.s40
                    rowSpacing: Theme.s16
                    BatteryAlertControl {
                        objectName: "lowBatteryAlert"
                        Layout.fillWidth: true
                        Layout.preferredWidth: 260
                        title: qsTr("Bateria baixa")
                        limitLabel: qsTr("Avisar ao cair para")
                        levels: controller.settings.lowBatteryLevels
                        threshold: controller.settings.lowBatteryThreshold
                        alertEnabled: controller.settings.notificationsEnabled
                        onEnabledEdited: value => controller.settings.notificationsEnabled = value
                        onThresholdEdited: value => controller.settings.lowBatteryThreshold = value
                    }
                    BatteryAlertControl {
                        objectName: "upperBatteryAlert"
                        Layout.fillWidth: true
                        Layout.preferredWidth: 260
                        title: qsTr("Limite de carga")
                        limitLabel: qsTr("Avisar ao carregar até")
                        levels: controller.settings.chargeLevels
                        threshold: controller.settings.chargeThreshold
                        alertEnabled: controller.settings.chargeAlertsEnabled
                        onEnabledEdited: value => controller.settings.chargeAlertsEnabled = value
                        onThresholdEdited: value => controller.settings.chargeThreshold = value
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: Theme.borderSubtle
                }
                SettingsRow {
                    label: qsTr("Interromper carregamento")
                    helpText: qsTr("Indisponível com o dualsensectl. Ao receber o alerta, desconecte o cabo para parar a carga.")
                    SenseSwitch {
                        objectName: "chargeCutoff"
                        enabled: false
                        checked: false
                        Accessible.name: qsTr("Interromper carregamento")
                    }
                }
                SettingsRow {
                    label: qsTr("Intervalo de leitura de bateria")
                    helpText: qsTr("Em caso de falha, o intervalo pode chegar a 30 s.")
                    SenseComboBox {
                        implicitWidth: 120
                        implicitHeight: 36
                        model: [3, 5, 10, 15, 30]
                        currentIndex: Math.max(0, model.indexOf(controller.settings.pollingIntervalSec))
                        displayText: currentText + " s"
                        Accessible.name: qsTr("Intervalo de polling em segundos")
                        onActivated: function(idx) { controller.settings.pollingIntervalSec = model[idx] }
                    }
                }

            }
        }

        // Appearance & Accessibility
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: appCol.implicitHeight + 40
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: appCol
                anchors.fill: parent
                anchors.margins: 20
                spacing: Theme.s16

                Label {
                    text: qsTr("Aparência, idioma e acessibilidade")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }

                SettingsRow {
                    label: qsTr("Aparência do controle")
                    SenseButton {
                        text: qsTr("Escolher estilo")
                        variant: "secondary"
                        onClicked: page.openAppearance()
                    }
                }

                SettingsRow {
                    label: qsTr("Tema")
                    helpText: qsTr("Escuro grafite, claro porcelana ou seguir o portal do sistema.")
                    RowLayout {
                        spacing: 6
                        Repeater {
                            model: [
                                { id: "system", label: qsTr("Sistema") },
                                { id: "dark", label: qsTr("Escuro") },
                                { id: "light", label: qsTr("Claro") }
                            ]
                            delegate: SenseButton {
                                required property var modelData
                                text: modelData.label
                                variant: controller.settings.themeMode === modelData.id ? "primary" : "secondary"
                                onClicked: controller.settings.themeMode = modelData.id
                            }
                        }
                    }
                }

                SettingsRow {
                    label: qsTr("Idioma")
                    helpText: qsTr("Português (Brasil) ou English (US).")
                    RowLayout {
                        spacing: 6
                        SenseButton {
                            text: "pt-BR"
                            variant: controller.settings.language === "pt-BR" ? "primary" : "secondary"
                            onClicked: controller.settings.language = "pt-BR"
                        }
                        SenseButton {
                            text: "en-US"
                            variant: controller.settings.language === "en-US" ? "primary" : "secondary"
                            onClicked: controller.settings.language = "en-US"
                        }
                    }
                }

                SettingsRow {
                    label: qsTr("Movimento reduzido")
                    helpText: qsTr("Desativa transições visuais não essenciais.")
                    SenseSwitch {
                        checked: controller.settings.reducedMotion
                        Accessible.name: qsTr("Ativar movimento reduzido")
                        onToggled: controller.settings.reducedMotion = checked
                    }
                }

                SettingsRow {
                    label: qsTr("Alto contraste")
                    helpText: qsTr("Reforça bordas, texto e anéis de foco pelo teclado.")
                    SenseSwitch {
                        checked: controller.settings.highContrast
                        Accessible.name: qsTr("Ativar alto contraste")
                        onToggled: controller.settings.highContrast = checked
                    }
                }
            }
        }

        // Desktop integration
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: behCol.implicitHeight + 40
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: behCol
                anchors.fill: parent
                anchors.margins: 20
                spacing: Theme.s16

                Label {
                    text: qsTr("Integração com o sistema")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }

                SettingsRow {
                    label: qsTr("Minimizar para a bandeja ao fechar (opt-in)")
                    helpText: controller.trayAvailable
                              ? qsTr("Mantém o app acessível pela bandeja do sistema.")
                              : qsTr("Indisponível nesta sessão (StatusNotifierItem não detectado); fechar encerra normalmente.")
                    SenseSwitch {
                        checked: controller.settings.minimizeToTray && controller.trayAvailable
                        enabled: controller.trayAvailable
                        Accessible.name: qsTr("Minimizar para bandeja ao fechar")
                        onToggled: controller.settings.minimizeToTray = checked
                    }
                }

                SettingsRow {
                    label: qsTr("Inicialização automática com a sessão (XDG autostart)")
                    helpText: qsTr("Gerencia apenas ~/.config/autostart/io.github.sensepanel.SensePanel.desktop.")
                    SenseSwitch {
                        checked: controller.settings.autostartEnabled
                        Accessible.name: qsTr("Ativar inicialização automática XDG")
                        onToggled: controller.setAutostartEnabled(checked)
                    }
                }

                SettingsRow {
                    label: qsTr("Modo Demonstração (isolado)")
                    helpText: qsTr("Usa dispositivos e armazenamento sintéticos; nunca acessa hardware real.")
                    SenseSwitch {
                        checked: controller.demoMode
                        Accessible.name: qsTr("Alternar modo demonstração")
                        onToggled: controller.demoMode = checked
                    }
                }
            }
        }

        // Storage & About
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: aboutCol.implicitHeight + 40
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: aboutCol
                anchors.fill: parent
                anchors.margins: 20
                spacing: Theme.s12

                Label {
                    text: qsTr("Armazenamento local e Sobre")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }

                SettingsRow {
                    label: qsTr("Diretório de dados XDG")
                    helpText: controller.settings.storagePath
                    SenseButton {
                        text: qsTr("Limpar desejados...")
                        variant: "secondary"
                        onClicked: clearDesiredConfirm.open()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: Theme.borderSubtle
                }

                Label {
                    text: qsTr("SensePanel %1 · Utilitário desktop Linux local (Qt 6 / C++20 / QML)").arg(controller.appVersion)
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.Medium
                    color: Theme.text
                }
                Label {
                    text: qsTr("Projeto independente de código aberto, sem telemetria, sem conta e sem vínculo, endosso ou afiliação com a Sony Interactive Entertainment Inc. Utiliza dualsensectl (GPL-2.0) instalado separadamente.")
                    font.pixelSize: Theme.fontSmall
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
