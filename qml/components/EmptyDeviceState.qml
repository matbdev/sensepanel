import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

Rectangle {
    id: root
    property bool cliMissing: false
    property bool permissionDenied: false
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
            text: root.cliMissing
                  ? qsTr("Instale o dualsensectl e clique em Atualizar. Se já estiver instalado em outro caminho, selecione o executável em Diagnóstico.")
                  : (root.permissionDenied
                     ? qsTr("Confira as permissões de acesso ao controle em Diagnóstico e reconecte o cabo.")
                     : qsTr("Conecte o controle com um cabo USB de dados ou pelo Bluetooth e clique em Atualizar."))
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
                visible: root.cliMissing
                text: qsTr("Como instalar o dualsensectl")
                variant: "primary"
                onClicked: Qt.openUrlExternally("https://github.com/nowrep/dualsensectl#installation")
            }
            SenseButton {
                text: qsTr("Atualizar")
                variant: root.cliMissing ? "secondary" : "primary"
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
