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
                    text: qsTr("Diagnóstico e integração Linux")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Verificação da CLI, permissões HID, BlueZ, SDL2, sessão Wayland/COSMIC e logs redigidos. O app nunca executa sudo nem altera /etc.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            SenseButton {
                text: qsTr("Copiar diagnóstico redigido")
                variant: "primary"
                onClicked: controller.copyDiagnosticsToClipboard()
            }
        }

        // System & CLI capabilities
        GridLayout {
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: cliCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: cliCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    Label {
                        text: qsTr("CLI dualsensectl")
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 16
                        rowSpacing: 8

                        Label { text: qsTr("Status"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.cliStatusMessage || "—"; color: Theme.text; font.pixelSize: Theme.fontSmall; wrapMode: Text.WordWrap; Layout.fillWidth: true }

                        Label { text: qsTr("Caminho"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.cliPath || qsTr("Não encontrado"); color: Theme.text; font.pixelSize: Theme.fontSmall; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }

                        Label { text: qsTr("Versão"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.cliVersion || "—"; color: Theme.text; font.pixelSize: Theme.fontSmall }

                        Label { text: qsTr("Origem confiável"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.cliTrustedLocation ? qsTr("Sim (/usr/bin ou /usr/local/bin)") : qsTr("Caminho alternativo"); color: Theme.text; font.pixelSize: Theme.fontSmall }

                        Label { text: qsTr("monoheadphone"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.monoHeadphoneSupported ? qsTr("Suportado (0.7.0)") : qsTr("Indisponível"); color: Theme.text; font.pixelSize: Theme.fontSmall }

                        Label { text: qsTr("Sessão / Tray / udev"); color: Theme.textMuted; font.pixelSize: Theme.fontSmall }
                        Label {
                            text: "%1 (%2) · Tray: %3 · udev: %4"
                                  .arg(controller.sessionType).arg(controller.desktopEnvironment)
                                  .arg(controller.trayAvailable ? qsTr("sim") : qsTr("não"))
                                  .arg(controller.udevMonitorActive ? qsTr("ativo") : qsTr("inativo"))
                            color: Theme.text
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }

                    InlineNotice {
                        visible: controller.cliWarning !== ""
                        Layout.fillWidth: true
                        kind: "warning"
                        message: controller.cliWarning
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        TextField {
                            id: customCliField
                            Layout.fillWidth: true
                            implicitHeight: 36
                            text: controller.settings.customCliPath
                            placeholderText: qsTr("Caminho absoluto opcional (vazio = padrão confiável)")
                            color: Theme.text
                            placeholderTextColor: Theme.textMuted
                            Accessible.name: qsTr("Caminho absoluto alternativo do dualsensectl")
                            background: Rectangle {
                                radius: Theme.radiusControl
                                color: Theme.surfaceRaised
                                border.width: 1
                                border.color: Theme.border
                            }
                        }
                        SenseButton {
                            text: qsTr("Validar")
                            variant: "secondary"
                            onClicked: controller.applyCustomCliPath(customCliField.text)
                        }
                    }
                }
            }

            // BlueZ paired controllers & COSMIC pairing help (P13)
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: bzCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: bzCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("Bluetooth (BlueZ)")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        SenseButton {
                            text: qsTr("Atualizar")
                            variant: "ghost"
                            iconName: "refresh"
                            onClicked: controller.refreshBluez()
                        }
                    }

                    Label {
                        text: controller.bluezStatus || qsTr("Verificando BlueZ...")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Repeater {
                        model: controller.pairedBluetoothDevices
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 52
                            radius: Theme.radiusControl
                            color: Theme.surfaceRaised
                            border.width: 1
                            border.color: Theme.borderSubtle

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 8
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        text: (modelData.name || "DualSense") + " · " + modelData.shortAddress
                                        font.pixelSize: Theme.fontSmall + 1
                                        font.weight: Font.Medium
                                        color: Theme.text
                                    }
                                    Label {
                                        text: modelData.connected ? qsTr("Conectado") : qsTr("Pareado (desconectado)")
                                        font.pixelSize: 11
                                        color: modelData.connected ? Theme.success : Theme.textMuted
                                    }
                                }
                                SenseButton {
                                    text: modelData.connected ? qsTr("Desconectar") : qsTr("Conectar")
                                    variant: "secondary"
                                    onClicked: {
                                        if (modelData.connected) controller.bluezDisconnect(modelData.address)
                                        else controller.bluezConnect(modelData.address)
                                    }
                                }
                            }
                        }
                    }

                    InlineNotice {
                        Layout.fillWidth: true
                        kind: "info"
                        title: qsTr("Como parear um novo DualSense no COSMIC")
                        message: qsTr("Desligue o controle e desconecte o cabo USB. Segure os botões Create + PS até a barra piscar rapidamente em azul e conclua o pareamento nas Configurações de Bluetooth do COSMIC. O SensePanel nunca remove ou re-pareia dispositivos automaticamente.")
                    }
                }
            }
        }

        // Manual udev guidance (copyable text only; never applied by app)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: udevCol.implicitHeight + 36
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: udevCol
                anchors.fill: parent
                anchors.margins: 18
                spacing: Theme.s12

                Label {
                    text: qsTr("Permissões HID (udev — referência manual segura)")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Use primeiro as regras padrão do Pop!_OS / hid_playstation / Steam. Se houver erro de permissão, aplique manualmente (com menor privilégio, TAG+=\"uaccess\", apenas VID 054c PIDs 0ce6/0df2) conforme o README:")
                    font.pixelSize: Theme.fontSmall
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                TextArea {
                    Layout.fillWidth: true
                    readOnly: true
                    selectByMouse: true
                    font.family: "monospace"
                    font.pixelSize: 12
                    color: Theme.text
                    text: "# /etc/udev/rules.d/72-sensepanel-dualsense.rules (opcional, se necessário)\n"
                          + "KERNEL==\"hidraw*\", ATTRS{idVendor}==\"054c\", ATTRS{idProduct}==\"0ce6\", MODE=\"0660\", TAG+=\"uaccess\"\n"
                          + "KERNEL==\"hidraw*\", ATTRS{idVendor}==\"054c\", ATTRS{idProduct}==\"0df2\", MODE=\"0660\", TAG+=\"uaccess\"\n"
                          + "KERNEL==\"hidraw*\", KERNELS==\"*054C:0CE6*\", MODE=\"0660\", TAG+=\"uaccess\"\n"
                          + "KERNEL==\"hidraw*\", KERNELS==\"*054C:0DF2*\", MODE=\"0660\", TAG+=\"uaccess\""
                    background: Rectangle {
                        radius: Theme.radiusControl
                        color: Theme.surfaceRaised
                        border.width: 1
                        border.color: Theme.borderSubtle
                    }
                }
            }
        }

        // Redacted runtime log viewer
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: logCol.implicitHeight + 36
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: logCol
                anchors.fill: parent
                anchors.margins: 18
                spacing: Theme.s12

                Label {
                    text: qsTr("Eventos locais (MACs, seriais e $HOME redigidos automaticamente)")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                TextArea {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 160
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    font.family: "monospace"
                    font.pixelSize: 12
                    color: Theme.textMuted
                    text: controller.diagnosticLogs.length > 0
                          ? controller.diagnosticLogs.join("\n")
                          : qsTr("Nenhum evento registrado ainda.")
                    background: Rectangle {
                        radius: Theme.radiusControl
                        color: Theme.surfaceRaised
                        border.width: 1
                        border.color: Theme.borderSubtle
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
