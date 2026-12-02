import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Rectangle {
    id: root
    property bool cliMissing: false
    property bool permissionDenied: false
    property string detailText: ""
    signal refreshClicked()
    signal openDiagnosticsClicked()
    signal enableDemoClicked()

    Layout.fillWidth: true
    implicitHeight: col.implicitHeight + 48
    radius: Theme.radiusHero
    color: Theme.surface
    border.width: 1
    border.color: Theme.border

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 24
        spacing: Theme.s16

        SenseIcon {
            name: root.cliMissing || root.permissionDenied ? "warning" : "overview"
            size: 32
            color: root.cliMissing || root.permissionDenied ? Theme.warning : Theme.accent
        }

        Label {
            text: root.cliMissing
                  ? qsTr("Utilitário dualsensectl não encontrado")
                  : (root.permissionDenied
                     ? qsTr("Sem permissão de acesso HID ao controle")
                     : qsTr("Nenhum controle DualSense conectado"))
            font.pixelSize: Theme.fontSection
            font.weight: Font.DemiBold
            color: Theme.text
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        Label {
            text: root.detailText !== ""
                  ? root.detailText
                  : (root.cliMissing
                     ? qsTr("Instale o dualsensectl separadamente em /usr/bin ou /usr/local/bin (ou selecione o caminho absoluto em Diagnóstico). O SensePanel nunca baixa ou executa scripts automaticamente.")
                     : (root.permissionDenied
                        ? qsTr("O dispositivo foi listado, mas o acesso ao dispositivo hidraw foi recusado. Consulte Diagnóstico para instruções seguras de udev com uaccess.")
                        : qsTr("Conecte seu controle via cabo USB de dados ou Bluetooth já pareado, depois clique em Atualizar. Sem hardware no momento? Você pode explorar o Modo Demonstração isolado.")))
            font.pixelSize: Theme.fontBody
            color: Theme.textMuted
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            Layout.maximumWidth: 640
        }

        Flow {
            Layout.fillWidth: true
            spacing: Theme.s12

            SenseButton {
                text: qsTr("Atualizar")
                variant: "primary"
                iconName: "refresh"
                onClicked: root.refreshClicked()
            }
            SenseButton {
                text: qsTr("Abrir Diagnóstico")
                variant: "secondary"
                iconName: "diagnostics"
                onClicked: root.openDiagnosticsClicked()
            }
            SenseButton {
                text: qsTr("Ativar Modo Demonstração")
                variant: "secondary"
                iconName: "info"
                onClicked: root.enableDemoClicked()
            }
        }
    }
}
