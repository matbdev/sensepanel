import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "../theme"
import "../components"

ScrollView {
    id: page
    required property var controller
    required property bool compact

    clip: true
    contentWidth: availableWidth

    property string searchQuery: ""
    property string selectedProfileId: controller.profiles.length > 0 ? controller.profiles[0].id : ""
    property string newProfileName: ""
    property string renameDraft: ""

    function filteredProfiles() {
        const q = searchQuery.trim().toLowerCase()
        const all = controller.profiles || []
        if (q === "") return all
        const out = []
        for (let i = 0; i < all.length; ++i) {
            if (all[i].name.toLowerCase().indexOf(q) >= 0) out.push(all[i])
        }
        return out
    }

    function selectedProfileObj() {
        const all = controller.profiles || []
        for (let i = 0; i < all.length; ++i) {
            if (all[i].id === selectedProfileId) return all[i]
        }
        return all.length > 0 ? all[0] : null
    }

    property var currentProf: selectedProfileObj()

    FileDialog {
        id: importDialog
        title: qsTr("Importar perfil JSON (schema v1, <= 256 KiB)")
        nameFilters: [qsTr("Arquivos JSON (*.json)")]
        onAccepted: controller.importProfileFromPath(selectedFile)
    }

    FileDialog {
        id: exportDialog
        title: qsTr("Exportar perfil JSON")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Arquivos JSON (*.json)")]
        onAccepted: {
            if (currentProf) controller.exportProfileToPath(currentProf.id, selectedFile)
        }
    }

    ConfirmationDialog {
        id: deleteConfirm
        dialogTitle: qsTr("Excluir perfil?")
        bodyText: qsTr("O arquivo JSON local deste perfil será removido permanentemente.")
        targetText: currentProf ? currentProf.name : ""
        confirmText: qsTr("Excluir")
        destructive: true
        onConfirmed: {
            if (currentProf) {
                controller.deleteProfile(currentProf.id)
                selectedProfileId = controller.profiles.length > 0 ? controller.profiles[0].id : ""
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
                    text: qsTr("Perfis e automação local")
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                    color: Theme.text
                }
                Label {
                    text: qsTr("Perfis JSON esparsos criados a partir do estado desejado (nunca lidos do hardware). Autoaplicação na conexão é sempre opt-in por dispositivo.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            SenseButton {
                text: qsTr("Importar JSON")
                variant: "secondary"
                onClicked: importDialog.open()
            }
        }

        // Partial / last apply report banner
        InlineNotice {
            visible: controller.profileApplyReport.totalCount > 0
            Layout.fillWidth: true
            kind: controller.profileApplyReport.completed ? "success"
                  : (controller.profileApplyReport.partial || controller.profileApplyReport.cancelled ? "warning" : "error")
            title: controller.profileApplyReport.completed
                   ? qsTr("Perfil aplicado (%1/%2 comandos enviados — não verificado)")
                     .arg(controller.profileApplyReport.appliedCount).arg(controller.profileApplyReport.totalCount)
                   : qsTr("Aplicação parcial/interrompida (%1/%2 enviados — sem rollback automático)")
                     .arg(controller.profileApplyReport.appliedCount).arg(controller.profileApplyReport.totalCount)
            message: controller.profileApplyReport.errorMessage !== ""
                     ? qsTr("Falhou em '%1': %2").arg(controller.profileApplyReport.failedLabel).arg(controller.profileApplyReport.errorMessage)
                     : qsTr("Comandos enviados sequencialmente em ordem segura (iluminação → atenuação → áudio → gatilhos).")
        }

        GridLayout {
            Layout.fillWidth: true
            columns: page.compact ? 1 : 2
            columnSpacing: Theme.s24
            rowSpacing: Theme.s24

            // Left: Search, Create from desired, Profile list
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: listCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: listCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s12

                    TextField {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        placeholderText: qsTr("Buscar perfil...")
                        color: Theme.text
                        placeholderTextColor: Theme.textMuted
                        Accessible.name: qsTr("Buscar perfis")
                        background: Rectangle {
                            radius: Theme.radiusControl
                            color: Theme.surfaceRaised
                            border.width: parent.activeFocus ? Theme.focusWidth : 1
                            border.color: parent.activeFocus ? Theme.focusRing : Theme.border
                        }
                        onTextEdited: searchQuery = text
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        TextField {
                            id: createField
                            Layout.fillWidth: true
                            implicitHeight: 36
                            placeholderText: qsTr("Nome do novo perfil (dos ajustes desejados)...")
                            color: Theme.text
                            placeholderTextColor: Theme.textMuted
                            Accessible.name: qsTr("Nome para criar novo perfil")
                            background: Rectangle {
                                radius: Theme.radiusControl
                                color: Theme.surfaceRaised
                                border.width: parent.activeFocus ? Theme.focusWidth : 1
                                border.color: parent.activeFocus ? Theme.focusRing : Theme.border
                            }
                        }
                        SenseButton {
                            text: qsTr("Criar")
                            variant: "primary"
                            enabled: createField.text.trim().length > 0
                            onClicked: {
                                if (controller.createProfileFromDesired(createField.text)) {
                                    createField.text = ""
                                }
                            }
                        }
                    }

                    Repeater {
                        model: page.filteredProfiles()
                        delegate: Rectangle {
                            required property var modelData
                            property bool isSelected: currentProf && currentProf.id === modelData.id

                            Layout.fillWidth: true
                            implicitHeight: 54
                            radius: Theme.radiusControl
                            color: isSelected ? Theme.accentSoft : Theme.surfaceRaised
                            border.width: 1
                            border.color: isSelected ? Theme.accent : Theme.borderSubtle

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    selectedProfileId = modelData.id
                                    renameDraft = modelData.name
                                }
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 8
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        text: modelData.name
                                        font.pixelSize: Theme.fontBody
                                        font.weight: Font.Medium
                                        color: Theme.text
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: modelData.isBuiltIn
                                              ? qsTr("Preset local (opt-in)")
                                              : qsTr("Perfil local · %1").arg(modelData.updatedAt || "")
                                        font.pixelSize: 11
                                        color: Theme.textMuted
                                    }
                                }
                                StatusChip {
                                    visible: controller.selectedAssociation.profileId === modelData.id
                                    text: qsTr("Associado")
                                    kind: "accent"
                                }
                            }
                        }
                    }
                }
            }

            // Right: Selected profile diff preview, apply/cancel, CRUD, per-device auto-apply
            Rectangle {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                implicitHeight: detailCol.implicitHeight + 40
                radius: Theme.radiusSurface
                color: Theme.surface
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: detailCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: Theme.s16

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: currentProf ? currentProf.name : qsTr("Selecione um perfil")
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                            color: Theme.text
                            Layout.fillWidth: true
                        }
                        StatusChip {
                            visible: currentProf && currentProf.isBuiltIn
                            text: qsTr("Preset")
                            kind: "neutral"
                        }
                    }

                    // Ordered diff preview
                    Label {
                        text: qsTr("Ordem de aplicação (seções esparsas presentes):")
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        color: Theme.textMuted
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: Math.max(64, diffList.implicitHeight + 20)
                        radius: Theme.radiusControl
                        color: Theme.surfaceRaised
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: diffList
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4

                            Repeater {
                                model: currentProf ? currentProf.diffSteps : []
                                delegate: Label {
                                    required property string modelData
                                    text: modelData
                                    font.pixelSize: Theme.fontSmall
                                    color: Theme.text
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }
                            Label {
                                visible: !currentProf || currentProf.diffSteps.length === 0
                                text: qsTr("Nenhuma seção definida neste perfil.")
                                font.pixelSize: Theme.fontSmall
                                color: Theme.textMuted
                            }
                        }
                    }

                    // Apply / Cancel + Actions
                    Flow {
                        Layout.fillWidth: true
                        spacing: Theme.s8

                        SenseButton {
                            text: qsTr("Aplicar no controle")
                            variant: "primary"
                            iconName: "check"
                            enabled: !!currentProf && !!controller.selectedDevice.canWrite && !controller.profileApplyRunning
                            onClicked: controller.applyProfileById(currentProf.id)
                        }
                        SenseButton {
                            visible: controller.profileApplyRunning
                            text: qsTr("Cancelar restantes")
                            variant: "danger"
                            onClicked: controller.cancelProfileApply()
                        }
                        SenseButton {
                            text: qsTr("Duplicar")
                            variant: "secondary"
                            enabled: !!currentProf
                            onClicked: controller.duplicateProfile(currentProf.id)
                        }
                        SenseButton {
                            text: qsTr("Exportar JSON")
                            variant: "secondary"
                            enabled: !!currentProf
                            onClicked: exportDialog.open()
                        }
                        SenseButton {
                            text: qsTr("Excluir")
                            variant: "danger"
                            enabled: !!currentProf && !currentProf.isBuiltIn
                            onClicked: deleteConfirm.open()
                        }
                    }

                    // Rename row for user profiles
                    RowLayout {
                        visible: !!currentProf && !currentProf.isBuiltIn
                        Layout.fillWidth: true
                        spacing: 8
                        TextField {
                            id: renameField
                            Layout.fillWidth: true
                            implicitHeight: 36
                            text: currentProf ? currentProf.name : ""
                            color: Theme.text
                            Accessible.name: qsTr("Renomear perfil")
                            background: Rectangle {
                                radius: Theme.radiusControl
                                color: Theme.surfaceRaised
                                border.width: 1
                                border.color: Theme.border
                            }
                        }
                        SenseButton {
                            text: qsTr("Renomear")
                            variant: "secondary"
                            onClicked: controller.renameProfile(currentProf.id, renameField.text)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.borderSubtle
                    }

                    // Per-device local serial association & opt-in auto-apply (P08)
                    Label {
                        text: qsTr("Automação local para o controle selecionado")
                        font.pixelSize: Theme.fontBody
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }

                    Label {
                        visible: !controller.selectedAssociation.hasSerial
                        text: qsTr("Conecte um controle com serial válido para configurar a associação local.")
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    ColumnLayout {
                        visible: !!controller.selectedAssociation.hasSerial
                        Layout.fillWidth: true
                        spacing: Theme.s12

                        SettingsRow {
                            label: qsTr("Associar este perfil ao controle (%1)").arg(controller.selectedAssociation.shortSerial || "")
                            helpText: qsTr("Vínculo armazenado apenas localmente; nunca incluído em arquivos exportados.")
                            SenseButton {
                                text: controller.selectedAssociation.profileId === (currentProf ? currentProf.id : "")
                                      ? qsTr("Desassociar")
                                      : qsTr("Associar")
                                variant: "secondary"
                                enabled: !!currentProf
                                onClicked: {
                                    if (controller.selectedAssociation.profileId === currentProf.id) {
                                        controller.setSelectedDeviceAssociation("", false, false)
                                    } else {
                                        controller.setSelectedDeviceAssociation(currentProf.id, false, false)
                                    }
                                }
                            }
                        }

                        SettingsRow {
                            label: qsTr("Autoaplicar na conexão (opt-in)")
                            helpText: qsTr("Executa no máximo uma vez por época de conexão confirmada; nunca em cada polling nem com comandos expert.")
                            SenseSwitch {
                                checked: !!controller.selectedAssociation.autoApplyOnConnect
                                enabled: controller.selectedAssociation.profileId !== ""
                                Accessible.name: qsTr("Autoaplicar perfil ao conectar")
                                onToggled: controller.setSelectedDeviceAssociation(
                                               controller.selectedAssociation.profileId,
                                               checked,
                                               !!controller.selectedAssociation.allowMicAutoApply)
                            }
                        }

                        SettingsRow {
                            label: qsTr("Permitir alteração de microfone na autoaplicação")
                            helpText: qsTr("Desativado por padrão por privacidade.")
                            SenseSwitch {
                                checked: !!controller.selectedAssociation.allowMicAutoApply
                                enabled: !!controller.selectedAssociation.autoApplyOnConnect
                                Accessible.name: qsTr("Permitir microfone na autoaplicação")
                                onToggled: controller.setSelectedDeviceAssociation(
                                               controller.selectedAssociation.profileId,
                                               !!controller.selectedAssociation.autoApplyOnConnect,
                                               checked)
                            }
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: 16 }
    }
}
