import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme"

ColumnLayout {
    id: root
    property int percent: -1
    property bool known: false
    property string status: "unknown"
    property bool stale: false
    property string timestamp: ""

    spacing: Theme.s12

    function statusLabel() {
        switch (status) {
        case "charging": return qsTr("Carregando")
        case "full": return qsTr("Carga completa")
        case "discharging": return qsTr("Em uso (descarregando)")
        case "not-charging": return qsTr("Não carregando (estimativa indisponível)")
        default: return qsTr("Estado desconhecido")
        }
    }

    function accentColor() {
        if (!known) return Theme.textMuted
        if (status === "charging" || status === "full") return Theme.success
        if (percent <= 15) return Theme.danger
        if (percent <= 25) return Theme.warning
        return Theme.accent
    }

    RowLayout {
        spacing: 12

        Label {
            text: root.known ? ("~" + root.percent + "%") : "—"
            font.pixelSize: Theme.fontHero
            font.weight: Font.DemiBold
            color: Theme.text
            Accessible.role: Accessible.StaticText
            Accessible.name: root.known ? qsTr("Bateria estimada %1 por cento").arg(root.percent) : qsTr("Bateria desconhecida")
        }

        SenseIcon {
            visible: root.status === "charging"
            name: "bolt"
            size: 22
            color: Theme.success
        }

        StatusChip {
            visible: root.stale
            text: qsTr("Leitura desatualizada")
            kind: "warning"
            iconName: "warning"
        }
    }

    // 10-segment battery estimate bar (never relies on color alone)
    RowLayout {
        Layout.fillWidth: true
        Layout.maximumWidth: 320
        spacing: 4

        Repeater {
            model: 10
            delegate: Rectangle {
                required property int index
                Layout.fillWidth: true
                height: 10
                radius: 3
                property bool filled: root.known && (root.percent >= (index + 1) * 10 - 5)
                color: filled ? root.accentColor() : Theme.surfaceRaised
                border.width: 1
                border.color: filled ? root.accentColor() : Theme.border

                Behavior on color {
                    enabled: Theme.animNormal > 0
                    ColorAnimation { duration: Theme.animNormal }
                }
            }
        }
    }

    RowLayout {
        spacing: 12
        Label {
            text: root.statusLabel()
            font.pixelSize: Theme.fontBody
            color: Theme.text
        }
        Label {
            visible: root.timestamp !== ""
            text: qsTr("· Estimativa às %1").arg(root.timestamp)
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
        }
    }
}
