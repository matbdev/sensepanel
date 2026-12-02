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

    property var lighting: controller.desiredLighting
    property bool canWrite: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback
    property string hexError: ""

    property bool edEnabled: lighting.enabled !== undefined ? lighting.enabled : true
    property int edR: lighting.red !== undefined ? lighting.red : 0
    property int edG: lighting.green !== undefined ? lighting.green : 112
    property int edB: lighting.blue !== undefined ? lighting.blue : 255
    property int edBrightness: lighting.brightness !== undefined ? lighting.brightness : 220
    property int edPlayerLeds: lighting.playerLeds !== undefined ? lighting.playerLeds : 1
    property bool edInstant: !!lighting.playerLedsInstant
    property int edLedBrightness: lighting.ledBrightness !== undefined ? lighting.ledBrightness : 0

    function syncToController() {
        controller.updateDesiredLighting(edEnabled, edR, edG, edB, edBrightness, edPlayerLeds, edInstant, edLedBrightness)
    }

    Connections {
        target: controller
        function onDesiredStateChanged() {
            const l = controller.desiredLighting
            edEnabled = l.enabled !== undefined ? l.enabled : true
            edR = l.red !== undefined ? l.red : 0
            edG = l.green !== undefined ? l.green : 112
            edB = l.blue !== undefined ? l.blue : 255
            edBrightness = l.brightness !== undefined ? l.brightness : 220
            edPlayerLeds = l.playerLeds !== undefined ? l.playerLeds : 1
            edInstant = !!l.playerLedsInstant
            edLedBrightness = l.ledBrightness !== undefined ? l.ledBrightness : 0
            hexField.text = l.hex || "#0070FF"
        }
    }

    ColumnLayout {
        width: Math.min(page.availableWidth - (page.compact ? 32 : 48), 1180)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: page.compact ? 16 : 24
        spacing: Theme.s24

        // Header
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: qsTr("Iluminação")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Barra de luz RGB, brilho escalonado, 5 LEDs de jogador e brilho auxiliar. Alterações são enviadas sem leitura de confirmação do hardware.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: {
                    const s = lighting.syncState
                    if (s === "sent-unverified") return qsTr("Enviado (não verificado)")
                    if (s === "failed") return qsTr("Falhou")
                    if (s === "uncertain") return qsTr("Incerto")
                    return qsTr("Desejado (local)")
                }
                kind: lighting.syncState === "failed" ? "danger"
                      : (lighting.syncState === "sent-unverified" ? "success" : "accent")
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
            visible: controller.hasSelectedDevice && !canWrite
            Layout.fillWidth: true
            kind: "error"
            title: qsTr("Iluminação indisponível")
            message: controller.cliReadOnlyFallback
                     ? qsTr("A versão do dualsensectl não foi verificada. Confira o caminho e a versão em Diagnóstico.")
                     : (controller.selectedDevice.lastError || qsTr("Verifique a conexão e as permissões do controle."))
        }

        InlineNotice {
            visible: lighting.lastError && lighting.lastError !== ""
            Layout.fillWidth: true
            kind: "error"
            title: qsTr("Erro ao aplicar iluminação")
            message: lighting.lastError || ""
        }

        // Main two-column composition
        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Left: Large controller preview + color swatches
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: leftCol.implicitHeight + 40
                radius: Theme.radiusHero
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: leftCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    ControllerPreview {
                        Layout.fillWidth: true
                        lightbarEnabled: edEnabled
                        red: edR
                        green: edG
                        blue: edB
                        brightness: edBrightness
                        playerLedBits: controller.playerLedBitmask(edPlayerLeds)
                        playerLedBrightness: edLedBrightness
                        caption: qsTr("Prévia local (desejado — brilho escala os canais RGB na CLI)")
                    }

                    Label {
                        text: qsTr("Amostras locais")
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        color: Theme.textMuted
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 10

                        Repeater {
                            model: [
                                { name: qsTr("Azul"), r: 0, g: 112, b: 255 },
                                { name: qsTr("Branco"), r: 244, g: 244, b: 241 },
                                { name: qsTr("Ciano"), r: 0, g: 200, b: 230 },
                                { name: qsTr("Violeta"), r: 128, g: 76, b: 240 },
                                { name: qsTr("Âmbar"), r: 235, g: 155, b: 36 },
                                { name: qsTr("Vermelho"), r: 224, g: 52, b: 68 },
                                { name: qsTr("Neutro"), r: 140, g: 156, b: 178 }
                            ]
                            delegate: Button {
                                required property var modelData
                                implicitHeight: 34
                                implicitWidth: swRow.implicitWidth + 20
                                focusPolicy: Qt.StrongFocus
                                Accessible.name: modelData.name

                                onClicked: {
                                    edR = modelData.r
                                    edG = modelData.g
                                    edB = modelData.b
                                    hexError = ""
                                    syncToController()
                                }

                                background: Rectangle {
                                    radius: Theme.radiusPill
                                    color: parent.hovered ? Theme.surfaceHover : Theme.surfaceRaised
                                    border.width: parent.visualFocus ? Theme.focusWidth : 1
                                    border.color: parent.visualFocus ? Theme.focusRing : Theme.border
                                }
                                contentItem: RowLayout {
                                    id: swRow
                                    spacing: 6
                                    Rectangle {
                                        width: 14; height: 14; radius: 7
                                        color: Qt.rgba(modelData.r / 255, modelData.g / 255, modelData.b / 255, 1)
                                        border.width: 1; border.color: Theme.border
                                    }
                                    Label {
                                        text: modelData.name
                                        font.pixelSize: Theme.fontSmall
                                        color: Theme.text
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Right: Controls
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: rightCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: rightCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    SettingsRow {
                        label: qsTr("Barra de luz")
                        helpText: qsTr("Comando separado lightbar on/off")
                        SenseSwitch {
                            checked: edEnabled
                            focusPolicy: Qt.StrongFocus
                            Accessible.name: qsTr("Ativar barra de luz")
                            onToggled: {
                                edEnabled = checked
                                syncToController()
                            }
                        }
                    }

                    SettingsRow {
                        label: qsTr("Cor hexadecimal")
                        helpText: qsTr("Formato estrito #RRGGBB")
                        errorText: page.hexError
                        TextField {
                            id: hexField
                            implicitWidth: 132
                            implicitHeight: 36
                            text: lighting.hex || "#0070FF"
                            font.pixelSize: Theme.fontBody
                            color: Theme.text
                            Accessible.name: qsTr("Código hexadecimal RGB")
                            background: Rectangle {
                                radius: Theme.radiusControl
                                color: Theme.surfaceRaised
                                border.width: hexField.activeFocus ? Theme.focusWidth : 1
                                border.color: page.hexError !== "" ? Theme.danger : (hexField.activeFocus ? Theme.focusRing : Theme.border)
                            }
                            onEditingFinished: {
                                const parsed = controller.parseHexColor(text)
                                if (parsed.ok) {
                                    page.hexError = ""
                                    edR = parsed.red
                                    edG = parsed.green
                                    edB = parsed.blue
                                    syncToController()
                                } else {
                                    page.hexError = qsTr("Use o formato #RRGGBB (ex: #0070FF).")
                                }
                            }
                        }
                    }

                    SliderSpinRow {
                        label: qsTr("Vermelho (R)")
                        from: 0; to: 255; value: edR
                        controlEnabled: edEnabled
                        onValueEdited: function(v) { edR = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Verde (G)")
                        from: 0; to: 255; value: edG
                        controlEnabled: edEnabled
                        onValueEdited: function(v) { edG = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Azul (B)")
                        from: 0; to: 255; value: edB
                        controlEnabled: edEnabled
                        onValueEdited: function(v) { edB = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Brilho da barra")
                        helpText: qsTr("Escala R/G/B na CLI (0–255); não é um valor lido independentemente do controle.")
                        from: 0; to: 255; value: edBrightness
                        controlEnabled: edEnabled
                        onValueEdited: function(v) { edBrightness = v; syncToController() }
                    }

                    SettingsRow {
                        label: qsTr("Aplicar alterações ao vivo")
                        helpText: qsTr("Envia RGB, estado da barra e LEDs auxiliares após cada edição. Desative para editar sem enviar.")
                        SenseSwitch {
                            checked: controller.liveLightingPreview
                            enabled: canWrite
                            focusPolicy: Qt.StrongFocus
                            Accessible.name: qsTr("Ativar prévia ao vivo de iluminação")
                            onToggled: controller.liveLightingPreview = checked
                        }
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        SenseButton {
                            text: qsTr("Aplicar iluminação")
                            variant: "primary"
                            iconName: "check"
                            enabled: canWrite
                            onClicked: controller.applyLighting()
                        }
                        SenseButton {
                            text: qsTr("Reverter edições")
                            variant: "secondary"
                            onClicked: { controller.revertLightingEdits(); if (controller.liveLightingPreview && canWrite) controller.applyLighting() }
                        }
                        SenseButton {
                            text: qsTr("Padrão do app")
                            variant: "ghost"
                            onClicked: { controller.resetLightingDefaults(); if (controller.liveLightingPreview && canWrite) controller.applyLighting() }
                        }
                    }
                }
            }
        }

        // Lower section: Auxiliary 5 Player LEDs + Auxiliary LED brightness (0..2)
        Rectangle {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            implicitHeight: auxCol.implicitHeight + 40
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            ColumnLayout {
                id: auxCol
                anchors.fill: parent
                anchors.margins: 20
                spacing: Theme.s16

                Label {
                    text: qsTr("LEDs auxiliares (jogador 0–7 e nível de brilho 0–2)")
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                    color: Theme.text
                }

                // Exact 5 physical LED positions preview
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    Label {
                        text: qsTr("Posições dos 5 LEDs:")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    Repeater {
                        model: controller.playerLedBitmask(edPlayerLeds)
                        delegate: Rectangle {
                            required property bool modelData
                            width: 16; height: 6; radius: 3
                            color: modelData ? Theme.accent : Theme.surfaceRaised
                            border.width: 1
                            border.color: modelData ? Theme.accent : Theme.border
                        }
                    }
                    Item { Layout.fillWidth: true }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: 8
                        delegate: SenseButton {
                            required property int index
                            text: index === 0 ? qsTr("0 (Desligado)") : String(index)
                            variant: edPlayerLeds === index ? "primary" : "secondary"
                            onClicked: { edPlayerLeds = index; syncToController() }
                        }
                    }
                }

                SettingsRow {
                    label: qsTr("Transição instantânea (instant)")
                    helpText: qsTr("Envia o token literal 'instant' em player-leds.")
                    SenseSwitch {
                        checked: edInstant
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: qsTr("Transição instantânea dos LEDs de jogador")
                        onToggled: { edInstant = checked; syncToController() }
                    }
                }

                SettingsRow {
                    label: qsTr("Nível numérico de brilho auxiliar (led-brightness 0–2)")
                    helpText: qsTr("Exibido numericamente (0, 1, 2) até confirmação física da ordem no seu hardware.")
                    RowLayout {
                        spacing: 8
                        Repeater {
                            model: [0, 1, 2]
                            delegate: SenseButton {
                                required property int modelData
                                text: qsTr("Nível %1").arg(modelData)
                                variant: edLedBrightness === modelData ? "primary" : "secondary"
                                onClicked: { edLedBrightness = modelData; syncToController() }
                            }
                        }
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.s8
                    SenseButton {
                        text: qsTr("Aplicar LEDs de jogador")
                        variant: "secondary"
                        enabled: canWrite
                        onClicked: controller.applyPlayerLedsOnly()
                    }
                    SenseButton {
                        text: qsTr("Aplicar brilho auxiliar")
                        variant: "secondary"
                        enabled: canWrite
                        onClicked: controller.applyLedBrightnessOnly()
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
