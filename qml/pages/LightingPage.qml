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
    property bool canWrite: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback && !controller.profileApplyRunning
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
        if (!canWrite) return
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
        spacing: Theme.s20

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
                    text: qsTr("Personalize a luz do seu controle.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: {
                    const s = lighting.syncState
                    if (s === "sent-unverified") return qsTr("Ao vivo · enviado")
                    if (s === "failed") return qsTr("Falhou")
                    if (s === "uncertain") return qsTr("Incerto")
                    return qsTr("Ao vivo")
                }
                kind: lighting.syncState === "failed" ? "danger"
                      : (lighting.syncState === "sent-unverified" ? "success" : "accent")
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
            title: qsTr("Não foi possível alterar a iluminação")
            message: lighting.lastError || ""
        }

        // Main two-column composition
        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: width >= 720 ? 2 : 1
            columnSpacing: Theme.s16
            rowSpacing: Theme.s16

            // Left: Large controller preview + color swatches
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: leftCol.implicitHeight + 40
                radius: Theme.radiusHero
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.surfaceRaised }
                    GradientStop { position: 1; color: Theme.surface }
                }
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: leftCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    Label {
                        text: qsTr("Barra de luz")
                        color: Theme.text
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                    }
                    ControllerPreview {
                        skin: controller.settings.controllerSkin
                        Layout.fillWidth: true
                        previewHeight: 265
                        maxPreviewWidth: 470
                        lightbarEnabled: edEnabled
                        red: edR
                        green: edG
                        blue: edB
                        brightness: edBrightness
                        playerLedBits: controller.playerLedBitmask(edPlayerLeds)
                        playerLedBrightness: edLedBrightness

                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Rectangle {
                            width: 34; height: 34; radius: 10
                            color: Qt.rgba(edR / 255, edG / 255, edB / 255, 1)
                            border.color: Theme.border
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Label {
                                text: controller.desiredLighting.hex || "#0070FF"
                                color: Theme.text
                                font.pixelSize: 18
                                font.weight: Font.DemiBold
                            }
                            Label {
                                text: qsTr("Brilho %1%").arg(Math.round(edBrightness * 100 / 255))
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderSubtle }
                    Label {
                        text: qsTr("Cores rápidas")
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
                                enabled: canWrite && edEnabled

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
                                        Layout.preferredWidth: 20
                                        Layout.preferredHeight: 20
                                        Layout.alignment: Qt.AlignVCenter
                                        radius: 10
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
                    spacing: Theme.s12

                    Label {
                        text: qsTr("Cor e brilho")
                        color: Theme.text
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                    }
                    SettingsRow {
                        label: qsTr("Barra de luz")
                        helpText: qsTr("Ativa ou desativa a barra de luz.")
                        SenseSwitch {
                            checked: edEnabled
                            enabled: canWrite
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
                            enabled: canWrite && edEnabled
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
                        accentColor: "#e76a75"
                        from: 0; to: 255; value: edR
                        controlEnabled: canWrite && edEnabled
                        onValueEdited: function(v) { edR = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Verde (G)")
                        accentColor: "#70c8a1"
                        from: 0; to: 255; value: edG
                        controlEnabled: canWrite && edEnabled
                        onValueEdited: function(v) { edG = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Azul (B)")
                        accentColor: "#72abff"
                        from: 0; to: 255; value: edB
                        controlEnabled: canWrite && edEnabled
                        onValueEdited: function(v) { edB = v; syncToController() }
                    }
                    SliderSpinRow {
                        label: qsTr("Brilho da barra")
                        helpText: qsTr("Intensidade da iluminação.")
                        from: 0; to: 255; value: edBrightness
                        controlEnabled: canWrite && edEnabled
                        onValueEdited: function(v) { edBrightness = v; syncToController() }
                    }


                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        SenseButton {
                            text: qsTr("Restaurar padrão")
                            variant: "ghost"
                            enabled: canWrite
                            onClicked: { controller.resetLightingDefaults(); controller.applyLighting() }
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
                    text: qsTr("LEDs de jogador")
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

                GridLayout {
                    Layout.fillWidth: true
                    columns: width >= 760 ? 8 : 4
                    columnSpacing: Theme.s8
                    rowSpacing: Theme.s8
                    Repeater {
                        model: 8
                        delegate: SenseButton {
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            text: index === 0 ? qsTr("Desligado") : String(index)
                            enabled: canWrite
                            variant: edPlayerLeds === index ? "primary" : "secondary"
                            onClicked: { edPlayerLeds = index; syncToController() }
                        }
                    }
                }

                SettingsRow {
                    label: qsTr("Transição instantânea")
                    helpText: qsTr("Altera o padrão sem transição.")
                    SenseSwitch {
                        checked: edInstant
                        enabled: canWrite
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: qsTr("Transição instantânea dos LEDs de jogador")
                        onToggled: { edInstant = checked; syncToController() }
                    }
                }

                SettingsRow {
                    label: qsTr("Brilho dos indicadores")
                    helpText: qsTr("Brilho dos indicadores de jogador.")
                    RowLayout {
                        spacing: 8
                        Repeater {
                            model: [0, 1, 2]
                            delegate: SenseButton {
                                required property int modelData
                                text: qsTr("Nível %1").arg(modelData)
                                variant: edLedBrightness === modelData ? "primary" : "secondary"
                                enabled: canWrite
                                onClicked: { edLedBrightness = modelData; syncToController() }
                            }
                        }
                    }
                }

            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
