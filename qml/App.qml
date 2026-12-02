import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "theme"
import "components"
import "pages"

ApplicationWindow {
    id: root
    required property var appController

    width: 1180
    height: 780
    minimumWidth: 850
    minimumHeight: 580
    visible: true
    title: appController.demoMode ? qsTr("SensePanel [DEMO]") : qsTr("SensePanel")
    color: Theme.canvas

    property bool compactLayout: width < 1080
    property string activeRoute: "overview"
    property string toastText: ""
    property string toastKind: "info"
    property bool toastVisible: false

    // Synchronize Theme singleton reactively with backend preferences & portal
    Binding {
        target: Theme
        property: "dark"
        value: appController.isDarkTheme
    }
    Binding {
        target: Theme
        property: "reducedMotion"
        value: appController.reducedMotion
    }
    Binding {
        target: Theme
        property: "highContrast"
        value: appController.highContrast
    }

    onActiveRouteChanged: {
        appController.setInputTesterPageActive(activeRoute === "input")
    }

    onClosing: function(close) {
        if (appController.shouldMinimizeOnClose()) {
            close.accepted = false
            root.hide()
        }
    }

    Connections {
        target: appController
        function onToastRequested(msg, kind) {
            toastText = msg
            toastKind = kind
            toastVisible = true
            toastTimer.restart()
        }
        function onShowPowerOffConfirmRequested() {
            root.show()
            root.raise()
            root.requestActivate()
            powerOffDialog.open()
        }
        function onOpenMainWindowRequested() {
            root.show()
            root.raise()
            root.requestActivate()
        }
        function onQuitApplicationRequested() {
            Qt.quit()
        }
    }

    Timer {
        id: toastTimer
        interval: 4200
        onTriggered: toastVisible = false
    }

    ConfirmationDialog {
        id: powerOffDialog
        dialogTitle: qsTr("Desligar controle Bluetooth?")
        bodyText: qsTr("Envia o comando 'power-off' para encerrar a alimentação sem fio do controle selecionado. Para religá-lo, pressione o botão PS.")
        targetText: appController.hasSelectedDevice
                    ? ("%1 (%2 · %3)").arg(appController.selectedDevice.displayName).arg(appController.selectedDevice.transport).arg(appController.selectedDevice.shortSerial)
                    : ""
        confirmText: qsTr("Desligar controle")
        destructive: true
        onConfirmed: appController.powerOffSelectedBluetooth(true)
    }

    // Navigation helper delegate
    component NavItem: Button {
        property string route: ""
        property string iconName: ""
        property bool isActive: root.activeRoute === route

        Layout.fillWidth: true
        implicitHeight: 40
        focusPolicy: Qt.StrongFocus
        Accessible.role: Accessible.MenuItem
        Accessible.name: text
        ToolTip.visible: root.compactLayout && hovered
        ToolTip.text: text
        onClicked: root.activeRoute = route

        background: Rectangle {
            radius: Theme.radiusControl
            color: isActive ? Theme.accentSoft : (parent.hovered ? Theme.surfaceHover : "transparent")
            border.width: parent.visualFocus ? Theme.focusWidth : (isActive ? 1 : 0)
            border.color: parent.visualFocus ? Theme.focusRing : (isActive ? Theme.accent : "transparent")
        }

        contentItem: RowLayout {
            spacing: 12
            Item { Layout.preferredWidth: root.compactLayout ? 0 : 4 }
            SenseIcon {
                Layout.alignment: Qt.AlignVCenter | (root.compactLayout ? Qt.AlignHCenter : Qt.AlignLeft)
                name: iconName
                size: 18
                color: isActive ? Theme.accent : Theme.textMuted
            }
            Label {
                visible: !root.compactLayout
                text: parent.parent.text
                font.pixelSize: Theme.fontBody
                font.weight: isActive ? Font.DemiBold : Font.Normal
                color: isActive ? Theme.text : Theme.textMuted
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // LEFT NAVIGATION RAIL (220px wide, 68px compact)
        Rectangle {
            id: navRail
            Layout.fillHeight: true
            Layout.preferredWidth: root.compactLayout ? 68 : 220
            color: Theme.sidebar

            Behavior on Layout.preferredWidth {
                enabled: Theme.animNormal > 0
                NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic }
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: root.compactLayout ? 10 : 14
                spacing: 6

                // App identity header (original geometric two-arc emblem)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 12
                    spacing: 10

                    Image {
                        source: "qrc:/SensePanel/assets/icons/sensepanel.svg"
                        sourceSize.width: 32
                        sourceSize.height: 32
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        Layout.alignment: root.compactLayout ? Qt.AlignHCenter : Qt.AlignVCenter
                    }

                    ColumnLayout {
                        visible: !root.compactLayout
                        spacing: 0
                        Label {
                            text: "SensePanel"
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: Theme.text
                        }
                        Label {
                            text: appController.demoMode ? qsTr("Modo Demo") : qsTr("Linux DualSense")
                            font.pixelSize: 11
                            color: appController.demoMode ? Theme.warning : Theme.textMuted
                        }
                    }
                }

                NavItem { route: "overview"; iconName: "overview"; text: qsTr("Visão geral") }
                NavItem { route: "lighting"; iconName: "lighting"; text: qsTr("Iluminação") }
                NavItem { route: "triggers"; iconName: "triggers"; text: qsTr("Gatilhos") }
                NavItem { route: "audio"; iconName: "audio"; text: qsTr("Áudio") }
                NavItem { route: "haptics"; iconName: "haptics"; text: qsTr("Hápticos") }
                NavItem { route: "input"; iconName: "input"; text: qsTr("Teste de entrada") }
                NavItem { route: "profiles"; iconName: "profiles"; text: qsTr("Perfis") }

                Item { Layout.fillHeight: true }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: Theme.borderSubtle
                    Layout.bottomMargin: 4
                }

                NavItem { route: "diagnostics"; iconName: "diagnostics"; text: qsTr("Diagnóstico") }
                NavItem { route: "preferences"; iconName: "settings"; text: qsTr("Preferências") }
            }

            // Right 1px divider
            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: 1
                color: Theme.borderSubtle
            }
        }

        // MAIN CONTENT COLUMN (Top bar + scrollable active page)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // TOP CONTEXT BAR (always shows targeted device, connection, DEMO badge, theme, rescan)
            Rectangle {
                id: topBar
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                color: Theme.canvas

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: root.compactLayout ? 16 : 24
                    anchors.rightMargin: root.compactLayout ? 16 : 24
                    spacing: 12

                    // Persistent DEMO stamp whenever demoMode is active (P14)
                    StatusChip {
                        visible: appController.demoMode
                        text: "DEMO"
                        kind: "demo"
                        iconName: "warning"
                    }

                    // Active target device selector
                    ComboBox {
                        id: deviceSelector
                        Layout.preferredWidth: root.compactLayout ? 230 : 300
                        implicitHeight: 36
                        model: appController.deviceModel
                        enabled: appController.deviceModel.count > 0
                        Accessible.name: qsTr("Selecionar controle alvo")

                        displayText: {
                            if (!appController.hasSelectedDevice) return qsTr("Nenhum controle conectado")
                            const d = appController.selectedDevice
                            return "%1 · %2 · %3".arg(d.displayName).arg(d.transport).arg(d.shortSerial)
                        }

                        delegate: ItemDelegate {
                            required property int index
                            required property string stableId
                            required property string displayName
                            required property string transport
                            required property string shortSerial
                            width: deviceSelector.width
                            highlighted: appController.selectedDeviceId === stableId
                            contentItem: Label {
                                text: "%1 · %2 · %3".arg(displayName).arg(transport).arg(shortSerial)
                                font.pixelSize: Theme.fontSmall + 1
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            onClicked: {
                                appController.selectDevice(stableId)
                                deviceSelector.popup.close()
                            }
                        }

                        contentItem: Label {
                            leftPadding: 10
                            rightPadding: 28
                            text: deviceSelector.displayText
                            font.pixelSize: Theme.fontSmall + 1
                            font.weight: Font.Medium
                            color: deviceSelector.enabled ? Theme.text : Theme.textMuted
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                        background: Rectangle {
                            radius: Theme.radiusControl
                            color: Theme.surface
                            border.width: deviceSelector.visualFocus ? Theme.focusWidth : 1
                            border.color: deviceSelector.visualFocus ? Theme.focusRing : Theme.border
                        }
                    }

                    // Live battery & status pill in top bar
                    StatusChip {
                        visible: appController.hasSelectedDevice
                        text: appController.selectedDevice.batteryKnown
                              ? ("~" + appController.selectedDevice.batteryPercent + "% · " + appController.selectedDevice.transport)
                              : ("— · " + (appController.selectedDevice.transport || ""))
                        kind: appController.selectedDevice.batteryStale ? "warning"
                              : (appController.selectedDevice.canWrite ? "success" : "warning")
                        iconName: appController.selectedDevice.isBluetooth ? "bluetooth" : "usb"
                    }

                    Item { Layout.fillWidth: true }

                    BusyIndicator {
                        visible: appController.busy
                        running: appController.busy
                        implicitWidth: 22
                        implicitHeight: 22
                    }

                    SenseButton {
                        text: root.compactLayout ? "" : qsTr("Atualizar")
                        iconName: "refresh"
                        variant: "secondary"
                        implicitWidth: root.compactLayout ? 38 : 112
                        ToolTip.visible: root.compactLayout && hovered
                        ToolTip.text: qsTr("Atualizar lista de controles")
                        Accessible.name: qsTr("Atualizar lista de controles")
                        onClicked: appController.refreshDevices()
                    }

                    SenseButton {
                        text: ""
                        iconName: "theme"
                        variant: "ghost"
                        implicitWidth: 38
                        ToolTip.visible: hovered
                        ToolTip.text: Theme.dark ? qsTr("Alternar para tema claro") : qsTr("Alternar para tema escuro")
                        Accessible.name: qsTr("Alternar tema claro/escuro")
                        onClicked: appController.toggleThemeQuick()
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: Theme.borderSubtle
                }
            }

            // ACTIVE PAGE VIEWPORT
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: {
                    switch (root.activeRoute) {
                    case "overview": return 0
                    case "lighting": return 1
                    case "triggers": return 2
                    case "audio": return 3
                    case "haptics": return 4
                    case "input": return 5
                    case "profiles": return 6
                    case "diagnostics": return 7
                    case "preferences": return 8
                    default: return 0
                    }
                }

                OverviewPage {
                    controller: root.appController
                    compact: root.compactLayout
                    onNavigateTo: function(r) { root.activeRoute = r }
                    onRequestPowerOffDialog: powerOffDialog.open()
                }
                LightingPage {
                    controller: root.appController
                    compact: root.compactLayout
                    onNavigateTo: function(r) { root.activeRoute = r }
                }
                TriggersPage {
                    controller: root.appController
                    compact: root.compactLayout
                    onNavigateTo: function(r) { root.activeRoute = r }
                }
                AudioPage {
                    controller: root.appController
                    compact: root.compactLayout
                    onNavigateTo: function(r) { root.activeRoute = r }
                }
                HapticsPage {
                    controller: root.appController
                    compact: root.compactLayout
                    onNavigateTo: function(r) { root.activeRoute = r }
                }
                InputTesterPage {
                    controller: root.appController
                    compact: root.compactLayout
                }
                ProfilesPage {
                    controller: root.appController
                    compact: root.compactLayout
                }
                DiagnosticsPage {
                    controller: root.appController
                    compact: root.compactLayout
                }
                PreferencesPage {
                    controller: root.appController
                    compact: root.compactLayout
                }
            }
        }
    }

    // Transient feedback Toast (bottom-right)
    Rectangle {
        id: toastBanner
        visible: root.toastVisible
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 20
        width: Math.min(460, root.width - 40)
        implicitHeight: toastRow.implicitHeight + 20
        radius: Theme.radiusSurface
        color: Theme.surfaceRaised
        border.width: 1
        border.color: {
            if (root.toastKind === "error") return Theme.danger
            if (root.toastKind === "warning") return Theme.warning
            if (root.toastKind === "success") return Theme.success
            return Theme.accent
        }
        z: 100

        RowLayout {
            id: toastRow
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            SenseIcon {
                name: root.toastKind === "error" || root.toastKind === "warning" ? "warning"
                      : (root.toastKind === "success" ? "check" : "info")
                size: 16
                color: toastBanner.border.color
            }
            Label {
                text: root.toastText
                font.pixelSize: Theme.fontSmall + 1
                color: Theme.text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            SenseButton {
                text: "×"
                variant: "ghost"
                implicitWidth: 28
                implicitHeight: 28
                onClicked: root.toastVisible = false
            }
        }
    }
}
