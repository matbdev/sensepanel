import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"
import "../components"

ScrollView {
    id: page
    objectName: "liveTriggersPage"
    required property var controller
    required property bool compact
    signal navigateTo(string route)

    clip: true
    contentWidth: availableWidth

    property bool canWrite: !!controller.selectedDevice.canWrite && !controller.cliReadOnlyFallback && !controller.profileApplyRunning
    property string selectedTarget: "right" // left | right | both
    property string effectType: "off"
    readonly property var effectOptions: [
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

    LiveEdit { id: triggerEdit; controller: page.controller; interval: 220 }

    function revalidate() {
        validation = controller.validateTriggerSpec(currentSpec(), false)
        triggerEdit.cancel()
        if (!canWrite || !validation.ok) return
        const target = selectedTarget
        const spec = currentSpec()
        spec.zones = pZones.slice()
        triggerEdit.schedule(function() { controller.applyTriggerEffect(target, spec) })
    }
    function loadTarget(target) {
        // Finish an intentional edit on the previous trigger, never send just by selecting a target.
        triggerEdit.flush()
        selectedTarget = target
        const s = target === "left" ? controller.desiredTriggers.left : controller.desiredTriggers.right
        if (!s) return
        effectType = s.effect || "off"
        pPosition = s.position; pStart = s.start; pStop = s.stop; pStrength = s.strength
        pSnap = s.snap; pFirst = s.first; pSecond = s.second
        pA = s.a; pB = s.b; pAmplitude = s.amplitude; pFrequency = s.frequency; pPeriod = s.period
        pZones = s.zones && s.zones.length === 10 ? Array.from(s.zones) : [0,0,0,0,0,0,0,0,0,0]
        validation = controller.validateTriggerSpec(currentSpec(), false)
    }
    Component.onCompleted: loadTarget(selectedTarget)
    onVisibleChanged: { if (visible && triggerEdit && !triggerEdit.pending) loadTarget(selectedTarget) }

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
        spacing: Theme.s20

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: qsTr("Gatilhos adaptativos")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Escolha um efeito e ajuste a resistência em tempo real.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            StatusChip {
                text: triggerEdit.pending ? qsTr("Enviando…") : qsTr("Ao vivo")
                kind: "neutral"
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
            visible: !!controller.desiredTriggers.leftError || !!controller.desiredTriggers.rightError
            Layout.fillWidth: true
            kind: "error"
            title: qsTr("Não foi possível alterar os gatilhos")
            message: [controller.desiredTriggers.leftError, controller.desiredTriggers.rightError].filter(function(value) { return !!value }).join("\n")
        }

        GridLayout {
            visible: controller.hasSelectedDevice
            Layout.fillWidth: true
            columns: width >= 860 ? 2 : 1
            columnSpacing: Theme.s16
            rowSpacing: Theme.s16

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
                    spacing: Theme.s12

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
                                onClicked: loadTarget("left")
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                text: qsTr("Direito (R2)")
                                variant: selectedTarget === "right" ? "primary" : "secondary"
                                onClicked: loadTarget("right")
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                text: qsTr("Ambos")
                                variant: selectedTarget === "both" ? "primary" : "secondary"
                                onClicked: loadTarget("both")
                            }
                        }
                    }

                    // Effect selector
                    SettingsRow {
                        label: qsTr("Efeito")
                        helpText: ""
                        SenseComboBox {
                            id: effectCombo
                            objectName: "liveTriggerEffect"
                            implicitWidth: 250
                            implicitHeight: 38
                            popupMinimumWidth: 335
                            model: page.effectOptions
                            textRole: "label"
                            valueRole: "id"
                            currentIndex: Math.max(0, page.effectOptions.findIndex(function(item) { return item.id === page.effectType }))
                            enabled: canWrite
                            Accessible.name: qsTr("Tipo de efeito de gatilho")
                            onActivated: function(idx) {
                                if (idx < 0 || idx >= page.effectOptions.length || !page.canWrite) return
                                effectType = page.effectOptions[idx].id
                                // Keep sensible default valid ranges on mode switch
                                if (effectType === "weapon") { pStart = Math.max(2, Math.min(7, pStart)); pStop = Math.max(pStart + 1, Math.min(8, pStop)) }
                                if (effectType === "bow") { pStart = Math.max(1, Math.min(7, pStart)); pStop = Math.max(pStart + 1, Math.min(8, pStop)) }
                                if (effectType === "galloping") {
                                    pStart = Math.max(0, Math.min(8, pStart)); pStop = Math.max(pStart + 1, Math.min(9, pStop))
                                    pFirst = Math.max(0, Math.min(6, pFirst)); pSecond = Math.max(pFirst + 1, Math.min(7, pSecond))
                                }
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
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pPosition = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "weapon" || effectType === "bow" || effectType === "galloping" || effectType === "machine"
                        label: qsTr("Início (start)")
                        from: effectType === "weapon" ? 2 : (effectType === "galloping" ? 0 : 1)
                        to: (effectType === "galloping" || effectType === "machine") ? 8 : 7
                        value: pStart
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pStart = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "weapon" || effectType === "bow" || effectType === "galloping" || effectType === "machine"
                        label: qsTr("Fim (stop > start)")
                        from: effectType === "weapon" ? 3 : (effectType === "galloping" ? 1 : 2)
                        to: (effectType === "galloping" || effectType === "machine") ? 9 : 8
                        value: pStop
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pStop = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "feedback" || effectType === "weapon" || effectType === "bow"
                        label: qsTr("Força (strength)")
                        from: 1; to: 8; value: pStrength
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pStrength = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "bow"
                        label: qsTr("Força de retorno (snap)")
                        from: 1; to: 8; value: pSnap
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pSnap = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping"
                        label: qsTr("Primeiro passo (first)")
                        from: 0; to: 6; value: pFirst
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pFirst = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping"
                        label: qsTr("Segundo passo (second > first)")
                        from: 1; to: 7; value: pSecond
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pSecond = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Força A (0–7)")
                        from: 0; to: 7; value: pA
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pA = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Força B (0–7)")
                        from: 0; to: 7; value: pB
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pB = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "vibration"
                        label: qsTr("Amplitude (1–8)")
                        from: 1; to: 8; value: pAmplitude
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pAmplitude = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "galloping" || effectType === "machine" || effectType === "vibration" || effectType === "vibration-raw"
                        label: qsTr("Frequência (1–255)")
                        helpText: effectType === "galloping" ? qsTr("Recomendado <= 8 para galope estável.") : ""
                        from: 1; to: 255; value: pFrequency
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pFrequency = v; revalidate() }
                    }
                    SliderSpinRow {
                        visible: effectType === "machine"
                        label: qsTr("Período (0–255)")
                        from: 0; to: 255; value: pPeriod
                        controlEnabled: canWrite
                        onValueEdited: function(v) { pPeriod = v; revalidate() }
                    }

                    // 10-zone numeric editor for raw zone effects
                    ColumnLayout {
                        visible: effectType === "feedback-raw" || effectType === "vibration-raw"
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                                text: qsTr("Editor numérico por 10 zonas (0–8)")
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                color: Theme.text
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 3
                            columnSpacing: Theme.s8
                            rowSpacing: Theme.s8
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Zerar")
                                enabled: canWrite
                                variant: "ghost"
                                onClicked: { pZones = [0,0,0,0,0,0,0,0,0,0]; revalidate() }
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Rampa")
                                enabled: canWrite
                                variant: "ghost"
                                onClicked: { pZones = [0,1,2,3,4,5,6,7,8,8]; revalidate() }
                            }
                            SenseButton {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: qsTr("Tudo 4")
                                enabled: canWrite
                                variant: "ghost"
                                onClicked: { pZones = [4,4,4,4,4,4,4,4,4,4]; revalidate() }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: width >= 400 ? 5 : 2
                            columnSpacing: 6
                            rowSpacing: 6

                            Repeater {
                                model: 10
                                delegate: ColumnLayout {
                                    required property int index
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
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
                                        enabled: canWrite
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 60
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
                            text: qsTr("Desativar todos os efeitos")
                            variant: "secondary"
                            enabled: canWrite
                            onClicked: { triggerEdit.cancel(); controller.disableTrigger("both"); loadTarget(selectedTarget) }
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
                                  ? qsTr("Zonas de intensidade")
                                  : qsTr("Curva de intensidade")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        TriggerChart {
                            zones: page.schematicZones()
                            editable: canWrite && (effectType === "feedback-raw" || effectType === "vibration-raw")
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
                            previewHeight: 210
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
