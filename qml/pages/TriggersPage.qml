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

    property bool canWrite: !!controller.selectedDevice.canWrite
    property string selectedTarget: "right" // left | right | both
    property string effectType: "feedback"

    // Parameter state
    property int pPosition: 2
    property int pStart: 2
    property int pStop: 6
    property int pStrength: 4
    property int pSnap: 4
    property int pFirst: 1
    property int pSecond: 5
    property int pA: 3
    property int pB: 5
    property int pAmplitude: 4
    property int pFrequency: 5
    property int pPeriod: 12
    property var pZones: [0, 0, 2, 3, 4, 5, 6, 7, 8, 8]

    // Expert numeric raw (locked behind opt-in panel + confirmation dialog)
    property bool expertExpanded: false
    property int expertMode: 0
    property string expertParamsText: "0, 0, 0"

    function currentSpec() {
        return {
            effect: effectType,
            position: pPosition,
            start: pStart,
            stop: pStop,
            strength: pStrength,
            snap: pSnap,
            first: pFirst,
            second: pSecond,
            a: pA,
            b: pB,
            amplitude: pAmplitude,
            frequency: pFrequency,
            period: pPeriod,
            zones: pZones
        }
    }

    property var validation: controller.validateTriggerSpec(currentSpec(), false)

    function revalidate() {
        validation = controller.validateTriggerSpec(currentSpec(), false)
    }

    function schematicZones() {
        if (effectType === "feedback-raw" || effectType === "vibration-raw") {
            return pZones
        }
        const arr = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
        if (effectType === "off") return arr
        if (effectType === "feedback") {
            for (let i = pPosition; i < 10; ++i) arr[i] = pStrength
        } else if (effectType === "weapon") {
            for (let i = pStart; i <= pStop && i < 10; ++i) arr[i] = pStrength
        } else if (effectType === "bow") {
            for (let i = pStart; i <= pStop && i < 10; ++i) arr[i] = Math.min(8, Math.round((pStrength + pSnap) / 2))
        } else if (effectType === "galloping") {
            for (let i = pStart; i <= pStop && i < 10; ++i) arr[i] = (i % 2 === 0) ? 6 : 3
        } else if (effectType === "machine") {
            for (let i = pStart; i <= pStop && i < 10; ++i) arr[i] = (i % 2 === 0) ? Math.min(8, pA + 1) : Math.min(8, pB + 1)
        } else if (effectType === "vibration") {
            for (let i = pPosition; i < 10; ++i) arr[i] = pAmplitude
        }
        return arr
    }

    function parseExpertParamList() {
        const trimmed = expertParamsText.trim()
        if (trimmed === "") return []
        const parts = trimmed.split(/[\s,]+/)
        const out = []
        for (let i = 0; i < parts.length; ++i) {
            if (parts[i] === "") continue
            const n = Number(parts[i])
            if (!Number.isInteger(n) || n < 0 || n > 255) return null
            out.push(n)
        }
        if (out.length > 9) return null
        return out
    }

    ConfirmationDialog {
        id: expertConfirmDialog
        dialogTitle: qsTr("Confirmar modo numérico expert")
        bodyText: qsTr("O modo numérico bruto envia bytes diretamente ao firmware de gatilho sem predefinições de segurança. Valores desconhecidos podem gerar ruído ou resistência mecânica intensa. Este comando nunca é salvo em perfis.")
        targetText: qsTr("Alvo: %1 · Modo: %2 · Parâmetros: [%3]")
                    .arg(selectedTarget.toUpperCase()).arg(expertMode).arg(expertParamsText)
        confirmText: qsTr("Enviar bytes expert")
        destructive: true
        onConfirmed: {
            const parsed = parseExpertParamList()
            if (parsed !== null) {
                controller.applyExpertRawTrigger(selectedTarget, expertMode, parsed, true)
            }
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
                    text: qsTr("Gatilhos adaptativos (L2 / R2)")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Todos os efeitos tipados com validação imediata. Nunca há escrita automática ao mover controles deslizantes.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: qsTr("L2: %1 · R2: %2")
                      .arg(controller.desiredTriggers.leftSyncState || "unset")
                      .arg(controller.desiredTriggers.rightSyncState || "unset")
                kind: "neutral"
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

            // Left: Target + Effect + Parameter controls
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: editorCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: editorCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    // Segmented target selector
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            text: qsTr("Gatilho alvo")
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                            color: Theme.textMuted
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            SenseButton {
                                Layout.fillWidth: true
                                text: qsTr("Esquerdo (L2)")
                                variant: selectedTarget === "left" ? "primary" : "secondary"
                                onClicked: selectedTarget = "left"
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                text: qsTr("Direito (R2)")
                                variant: selectedTarget === "right" ? "primary" : "secondary"
                                onClicked: selectedTarget = "right"
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                text: qsTr("Ambos")
                                variant: selectedTarget === "both" ? "primary" : "secondary"
                                onClicked: selectedTarget = "both"
                            }
                        }
                    }

                    // Effect selector
                    SettingsRow {
                        label: qsTr("Efeito tipado")
                        helpText: qsTr("Selecione o modo documentado da CLI")
                        SenseComboBox {
                            id: effectCombo
                            implicitWidth: 230
                            implicitHeight: 36
                            model: [
                                { id: "off", label: qsTr("Desligado (off)") },
                                { id: "feedback", label: qsTr("Resistência contínua (feedback)") },
                                { id: "weapon", label: qsTr("Gatilho de arma (weapon)") },
                                { id: "bow", label: qsTr("Arco com retorno (bow)") },
                                { id: "galloping", label: qsTr("Galope rítmico (galloping)") },
                                { id: "machine", label: qsTr("Vibração alternada (machine)") },
                                { id: "vibration", label: qsTr("Vibração simples (vibration)") },
                                { id: "feedback-raw", label: qsTr("10 zonas de resistência (feedback-raw)") },
                                { id: "vibration-raw", label: qsTr("10 zonas de vibração (vibration-raw)") }
                            ]
                            textRole: "label"
                            currentIndex: 1
                            Accessible.name: qsTr("Tipo de efeito de gatilho")
                            onActivated: function(idx) {
                                effectType = model[idx].id
                                // Keep sensible default valid ranges on mode switch
                                if (effectType === "weapon") { pStart = Math.max(2, Math.min(7, pStart)); pStop = Math.max(pStart + 1, Math.min(8, pStop)) }
                                if (effectType === "bow") { pStart = Math.max(1, Math.min(7, pStart)); pStop = Math.max(pStart + 1, Math.min(8, pStop)) }
                                if (effectType === "galloping") { pStart = Math.max(0, Math.min(8, pStart)); pStop = Math.max(pStart + 1, Math.min(9, pStop)) }
                                if (effectType === "machine") { pStart = Math.max(1, Math.min(8, pStart)); pStop = Math.max(pStart + 1, Math.min(9, pStop)) }
                                revalidate()
                            }
                        }
                    }

                    // Contextual parameter forms
                    SliderSpinRow {
                        visible: effectType === "feedback" || effectType === "vibration"
                        label: qsTr("Posição inicial")
                        from: 0; to: 9; value: pPosition
                        onValueEdited: function(v) { pPosition = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "weapon" || effectType === "bow" || effectType === "galloping" || effectType === "machine"
                        label: qsTr("Início (start)")
                        from: effectType === "weapon" ? 2 : (effectType === "galloping" ? 0 : 1)
                        to: (effectType === "galloping" || effectType === "machine") ? 8 : 7
                        value: pStart
                        onValueEdited: function(v) { pStart = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "weapon" || effectType === "bow" || effectType === "galloping" || effectType === "machine"
                        label: qsTr("Fim (stop > start)")
                        from: effectType === "weapon" ? 3 : (effectType === "galloping" ? 1 : 2)
                        to: (effectType === "galloping" || effectType === "machine") ? 9 : 8
                        value: pStop
                        onValueEdited: function(v) { pStop = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "feedback" || effectType === "weapon" || effectType === "bow"
                        label: qsTr("Força (strength)")
                        from: 1; to: 8; value: pStrength
                        onValueEdited: function(v) { pStrength = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "bow"
                        label: qsTr("Força de retorno (snap)")
                        from: 1; to: 8; value: pSnap
                        onValueEdited: function(v) { pSnap = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping"
                        label: qsTr("Primeiro passo (first)")
                        from: 0; to: 6; value: pFirst
                        onValueEdited: function(v) { pFirst = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping"
                        label: qsTr("Segundo passo (second > first)")
                        from: 1; to: 7; value: pSecond
                        onValueEdited: function(v) { pSecond = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Força A (0–7)")
                        from: 0; to: 7; value: pA
                        onValueEdited: function(v) { pA = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Força B (0–7)")
                        from: 0; to: 7; value: pB
                        onValueEdited: function(v) { pB = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "vibration"
                        label: qsTr("Amplitude (1–8)")
                        from: 1; to: 8; value: pAmplitude
                        onValueEdited: function(v) { pAmplitude = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping" || effectType === "machine" || effectType === "vibration" || effectType === "vibration-raw"
                        label: qsTr("Frequência (1–255)")
                        helpText: effectType === "galloping" ? qsTr("Recomendado <= 8 para galope estável.") : ""
                        from: 1; to: 255; value: pFrequency
                        onValueEdited: function(v) { pFrequency = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Período (0–255)")
                        from: 0; to: 255; value: pPeriod
                        onValueEdited: function(v) { pPeriod = v; revalidate() }
                    }

                    // 10-zone numeric editor for raw zone effects
                    ColumnLayout {
                        visible: effectType === "feedback-raw" || effectType === "vibration-raw"
                        Layout.fillWidth: true
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("Editor numérico por 10 zonas (0–8)")
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                color: Theme.text
                                Layout.fillWidth: true
                            }
                            SenseButton {
                                text: qsTr("Zerar")
                                variant: "ghost"
                                onClicked: { pZones = [0,0,0,0,0,0,0,0,0,0]; revalidate() }
                            }
                            SenseButton {
                                text: qsTr("Rampa")
                                variant: "ghost"
                                onClicked: { pZones = [0,1,2,3,4,5,6,7,8,8]; revalidate() }
                            }
                            SenseButton {
                                text: qsTr("Tudo 4")
                                variant: "ghost"
                                onClicked: { pZones = [4,4,4,4,4,4,4,4,4,4]; revalidate() }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 5
                            columnSpacing: 6
                            rowSpacing: 6

                            Repeater {
                                model: 10
                                delegate: ColumnLayout {
                                    required property int index
                                    spacing: 2
                                    Label {
                                        text: "Z" + index
                                        font.pixelSize: 11
                                        color: Theme.textMuted
                                        Layout.alignment: Qt.AlignHCenter
                                    }
                                    SpinBox {
                                        from: 0; to: 8
                                        value: pZones[index]
                                        implicitWidth: 74
                                        implicitHeight: 32
                                        Accessible.name: qsTr("Zona %1").arg(index)
                                        onValueModified: {
                                            const copy = pZones.slice()
                                            copy[index] = value
                                            pZones = copy
                                            revalidate()
                                        }
                                    }
                                }
                            }
                        }
                    }

                    InlineNotice {
                        visible: !validation.ok
                        Layout.fillWidth: true
                        kind: "error"
                        title: qsTr("Parâmetros inválidos")
                        message: validation.error || ""
                    }
                    InlineNotice {
                        visible: validation.ok && validation.warning !== ""
                        Layout.fillWidth: true
                        kind: "warning"
                        title: qsTr("Aviso de segurança")
                        message: validation.warning || ""
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s8
                        SenseButton {
                            text: selectedTarget === "left" ? qsTr("Aplicar em L2")
                                  : (selectedTarget === "right" ? qsTr("Aplicar em R2") : qsTr("Aplicar em L2 + R2"))
                            variant: "primary"
                            iconName: "check"
                            enabled: canWrite && validation.ok
                            onClicked: controller.applyTriggerEffect(selectedTarget, currentSpec())
                        }
                        SenseButton {
                            text: qsTr("Desativar L2")
                            variant: "secondary"
                            enabled: canWrite
                            onClicked: controller.disableTrigger("left")
                        }
                        SenseButton {
                            text: qsTr("Desativar R2")
                            variant: "secondary"
                            enabled: canWrite
                            onClicked: controller.disableTrigger("right")
                        }
                        SenseButton {
                            text: qsTr("Desativar ambos")
                            variant: "secondary"
                            enabled: canWrite
                            onClicked: controller.disableTrigger("both")
                        }
                    }
                }
            }

            // Right: Schematic chart + controller target highlight
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: Theme.s16

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: chartBox.implicitHeight + 40
                    radius: Theme.radiusSurface
                    color: Theme.surface
                    border.width: 1
                    border.color: Theme.border

                    ColumnLayout {
                        id: chartBox
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: Theme.s12

                        Label {
                            text: effectType === "feedback-raw" || effectType === "vibration-raw"
                                  ? qsTr("Zonas editáveis (clique nas barras ou use os campos numéricos)")
                                  : qsTr("Esquema ilustrativo do efeito")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        TriggerChart {
                            zones: page.schematicZones()
                            editable: effectType === "feedback-raw" || effectType === "vibration-raw"
                            onZoneEdited: function(idx, val) {
                                const copy = pZones.slice()
                                copy[idx] = val
                                pZones = copy
                                revalidate()
                            }
                        }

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
                            highlightTrigger: selectedTarget
                            caption: qsTr("Alvo selecionado destacado: %1").arg(selectedTarget.toUpperCase())
                        }
                    }
                }
            }
        }

        // Expandable locked Expert Numeric Raw panel (P17)
        Rectangle {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            implicitHeight: expertCol.implicitHeight + 32
            radius: Theme.radiusSurface
            color: Theme.surface
            border.width: 1
            border.color: expertExpanded ? Theme.warning : Theme.border

            ColumnLayout {
                id: expertCol
                anchors.fill: parent
                anchors.margins: 16
                spacing: Theme.s12

                RowLayout {
                    Layout.fillWidth: true
                    SenseIcon { name: "warning"; size: 18; color: Theme.warning }
                    Label {
                        text: qsTr("Modo avançado — bytes numéricos brutos (Expert Raw)")
                        font.pixelSize: Theme.fontBody
                        font.weight: Font.DemiBold
                        color: Theme.text
                        Layout.fillWidth: true
                    }
                    SenseButton {
                        text: expertExpanded ? qsTr("Recolher") : qsTr("Desbloquear painel expert")
                        variant: "secondary"
                        onClicked: expertExpanded = !expertExpanded
                    }
                }

                ColumnLayout {
                    visible: expertExpanded
                    Layout.fillWidth: true
                    spacing: Theme.s12

                    InlineNotice {
                        Layout.fillWidth: true
                        kind: "warning"
                        title: qsTr("Uso restrito com confirmação por operação")
                        message: qsTr("Envia 'trigger <alvo> <MODE> [P1..P9]' com inteiros 0–255 validados. Nunca é salvo em perfis nem autoaplicado na conexão.")
                    }

                    SettingsRow {
                        label: qsTr("Byte de modo (0–255)")
                        SpinBox {
                            from: 0; to: 255
                            value: expertMode
                            editable: true
                            Accessible.name: qsTr("Modo numérico expert")
                            onValueModified: expertMode = value
                        }
                    }

                    SettingsRow {
                        label: qsTr("Parâmetros opcionais (até 9 bytes 0–255 separados por vírgula)")
                        TextField {
                            implicitWidth: 260
                            implicitHeight: 36
                            text: expertParamsText
                            color: Theme.text
                            Accessible.name: qsTr("Parâmetros expert em bytes")
                            background: Rectangle {
                                radius: Theme.radiusControl
                                color: Theme.surfaceRaised
                                border.width: 1
                                border.color: Theme.border
                            }
                            onTextEdited: expertParamsText = text
                        }
                    }

                    RowLayout {
                        SenseButton {
                            text: qsTr("Enviar comando expert...")
                            variant: "danger"
                            enabled: canWrite && parseExpertParamList() !== null
                            onClicked: expertConfirmDialog.open()
                        }
                        Label {
                            visible: parseExpertParamList() === null
                            text: qsTr("Use no máximo 9 inteiros entre 0 e 255.")
                            font.pixelSize: Theme.fontSmall
                            color: Theme.danger
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
