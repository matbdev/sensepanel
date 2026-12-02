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
    readonly property alias appearanceGallery: appearanceDialog
    readonly property var controllerSkins: [
        { key: "black", name: qsTr("Midnight Black"), collection: "standard" },
        { key: "white", name: qsTr("White"), collection: "standard" },
        { key: "starlight", name: qsTr("Starlight Blue"), collection: "standard" },
        { key: "purple", name: qsTr("Galactic Purple"), collection: "standard" },
        { key: "camo", name: qsTr("Grey Camouflage"), collection: "standard" },
        { key: "cosmic-red", name: qsTr("Cosmic Red"), collection: "standard" },
        { key: "nova-pink", name: qsTr("Nova Pink"), collection: "standard" },
        { key: "ice-blue", name: qsTr("Ice Blue"), collection: "standard" },
        { key: "volcanic-red", name: qsTr("Volcanic Red"), collection: "deep-earth" },
        { key: "cobalt-blue", name: qsTr("Cobalt Blue"), collection: "deep-earth" },
        { key: "sterling-silver", name: qsTr("Sterling Silver"), collection: "deep-earth" },
        { key: "chroma-green", name: qsTr("Chroma Teal"), collection: "chroma" },
        { key: "chroma-blue", name: qsTr("Chroma Indigo"), collection: "chroma" },
        { key: "chroma-pearl", name: qsTr("Chroma Pearl"), collection: "chroma" },
        { key: "techno-red", name: qsTr("Techno Red"), collection: "hyperpop" },
        { key: "remix-green", name: qsTr("Remix Green"), collection: "hyperpop" },
        { key: "rhythm-blue", name: qsTr("Rhythm Blue"), collection: "hyperpop" },
        { key: "edge", name: qsTr("DualSense Edge · White"), collection: "edge" },
        { key: "edge-black", name: qsTr("DualSense Edge · Midnight Black"), collection: "edge" },
        { key: "edge-retro", name: qsTr("DualSense Edge · 30th Anniversary"), collection: "edge" },
        { key: "galactic", name: qsTr("Grand Theft Auto VI · Black"), collection: "limited" },
        { key: "retro", name: qsTr("30th Anniversary"), collection: "limited" },
        { key: "gow-ragnarok", name: qsTr("God of War Ragnarök"), collection: "limited" },
        { key: "hogwarts", name: qsTr("Hogwarts Legacy"), collection: "limited" },
        { key: "lebron", name: qsTr("LeBron James"), collection: "limited" },
        { key: "ffxvi", name: qsTr("Final Fantasy XVI"), collection: "limited" },
        { key: "spider-man-2", name: qsTr("Marvel's Spider-Man 2"), collection: "limited" },
        { key: "concord", name: qsTr("Concord"), collection: "limited" },
        { key: "astro-bot", name: qsTr("Astro Bot"), collection: "limited" },
        { key: "astro-bot-joyful", name: qsTr("Astro Bot Joyful"), collection: "limited" },
        { key: "fortnite", name: qsTr("Fortnite"), collection: "limited" },
        { key: "helldivers-2", name: qsTr("Helldivers 2"), collection: "limited" },
        { key: "monster-hunter-wilds", name: qsTr("Monster Hunter Wilds"), collection: "limited" },
        { key: "last-of-us", name: qsTr("The Last of Us"), collection: "limited" },
        { key: "death-stranding-2", name: qsTr("Death Stranding 2: On the Beach"), collection: "limited" },
        { key: "ghost-yotei-gold", name: qsTr("Ghost of Yōtei · Gold"), collection: "limited" },
        { key: "ghost-yotei-black", name: qsTr("Ghost of Yōtei · Black"), collection: "limited" },
        { key: "gow-20", name: qsTr("God of War · 20th Anniversary"), collection: "limited" },
        { key: "icon-blue", name: qsTr("Icon Blue"), collection: "limited" },
        { key: "genshin", name: qsTr("Genshin Impact"), collection: "limited" },
        { key: "marathon", name: qsTr("Marathon"), collection: "limited" },
        { key: "007-first-light", name: qsTr("007 First Light"), collection: "limited" },
        { key: "wolverine-yellow", name: qsTr("Marvel's Wolverine · Battle Yellow"), collection: "limited" },
        { key: "wolverine-adamantium", name: qsTr("Marvel's Wolverine · Adamantium"), collection: "limited" },
        { key: "gta-vi-white", name: qsTr("Grand Theft Auto VI · White"), collection: "limited" },
        { key: "lisa", name: qsTr("LISA"), collection: "limited" },
        { key: "gran-turismo", name: qsTr("Gran Turismo · 30th Anniversary"), collection: "upcoming" },
        { key: "prism-orange", name: qsTr("Prism · Flare Orange"), collection: "upcoming" },
        { key: "prism-green", name: qsTr("Prism · Emerald Green"), collection: "upcoming" },
        { key: "prism-gray", name: qsTr("Prism · Graphite Gray"), collection: "upcoming" }
    ]
    readonly property var skinCollections: [
        { key: "all", name: qsTr("Todos") },
        { key: "standard", name: qsTr("Clássicos") },
        { key: "deep-earth", name: "Deep Earth" },
        { key: "chroma", name: "Chroma" },
        { key: "hyperpop", name: "Hyperpop" },
        { key: "edge", name: "DualSense Edge" },
        { key: "limited", name: qsTr("Edições limitadas") },
        { key: "upcoming", name: qsTr("Anunciados") }
    ]
    readonly property string selectedSkinName: {
        for (let i = 0; i < controllerSkins.length; ++i) {
            if (controllerSkins[i].key === appController.settings.controllerSkin)
                return controllerSkins[i].name
        }
        return controllerSkins[0].name
    }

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

    Dialog {
        id: appearanceDialog
        objectName: "controllerAppearanceDialog"
        property string collectionFilter: "all"
        property string query: ""
        readonly property var filteredSkins: root.controllerSkins.filter(function(skin) {
            return (collectionFilter === "all" || skin.collection === collectionFilter)
                && (query.trim() === "" || skin.name.toLowerCase().indexOf(query.trim().toLowerCase()) >= 0)
        })
        onOpened: { query = ""; skinSearch.clear(); collectionFilter = "all"; collectionPicker.currentIndex = 0; skinGrid.positionViewAtBeginning() }
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        width: Math.min(root.width - 48, 920)
        height: Math.min(root.height - 44, 650)
        x: Math.round((root.width - width) / 2)
        y: Math.round((root.height - height) / 2)
        padding: 20
        background: Rectangle {
            color: Theme.surface
            radius: Theme.radiusHero
            border.color: Theme.border
        }
        header: RowLayout {
            spacing: 12
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.topMargin: 16
                spacing: 3
                Label {
                    text: qsTr("Aparência do controle")
                    color: Theme.text
                    font.pixelSize: Theme.fontPageTitle
                    font.weight: Font.DemiBold
                }
                Label {
                    text: qsTr("Escolha seu estilo")
                    font.pixelSize: Theme.fontSmall
                    color: Theme.textMuted
                }
            }
            SenseButton {
                text: "×"
                variant: "ghost"
                Layout.rightMargin: 16
                Layout.topMargin: 16
                Layout.preferredWidth: 38
                Accessible.name: qsTr("Fechar")
                onClicked: appearanceDialog.close()
            }
        }
        contentItem: ColumnLayout {
            spacing: Theme.s12
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.s8
                TextField {
                    id: skinSearch
                    objectName: "skinSearch"
                    Layout.fillWidth: true
                    implicitHeight: 38
                    placeholderText: qsTr("Buscar controle…")
                    text: appearanceDialog.query
                    onTextEdited: { appearanceDialog.query = text; skinGrid.positionViewAtBeginning() }
                    Accessible.name: qsTr("Buscar controle")
                    color: Theme.text
                    placeholderTextColor: Theme.textMuted
                    background: Rectangle {
                        radius: Theme.radiusControl
                        color: Theme.surfaceRaised
                        border.color: skinSearch.activeFocus ? Theme.accent : Theme.border
                    }
                }
                SenseComboBox {
                    id: collectionPicker
                    objectName: "skinCollectionPicker"
                    implicitWidth: 178
                    implicitHeight: 38
                    model: root.skinCollections
                    textRole: "name"
                    valueRole: "key"
                    Accessible.name: qsTr("Filtrar coleção")
                    onActivated: function(idx) { appearanceDialog.collectionFilter = valueAt(idx); skinGrid.positionViewAtBeginning() }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("%1 modelos").arg(appearanceDialog.filteredSkins.length)
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    visible: appearanceDialog.collectionFilter === "upcoming"
                    text: qsTr("Edições anunciadas, ainda não lançadas")
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontSmall
                }
            }
            GridView {
                id: skinGrid
                objectName: "skinGrid"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: appearanceDialog.filteredSkins
                readonly property int columns: Math.max(3, Math.min(5, Math.floor(width / 150)))
                cellWidth: Math.floor((width - 8) / columns)
                cellHeight: 158
                cacheBuffer: 160
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: Button {
                    id: skinTile
                    required property var modelData
                    readonly property bool selected: root.appController.settings.controllerSkin === modelData.key
                    objectName: "skinTile-" + modelData.key
                    width: Math.max(0, skinGrid.cellWidth - 8)
                    height: skinGrid.cellHeight - 8
                    padding: 8
                    focusPolicy: Qt.StrongFocus
                    Accessible.name: modelData.name
                    Accessible.description: selected ? qsTr("Selecionado") : ""
                    ToolTip.visible: hovered
                    ToolTip.text: modelData.name
                    onClicked: root.appController.settings.controllerSkin = modelData.key
                    background: Rectangle {
                        radius: Theme.radiusSurface
                        color: skinTile.selected ? Theme.accentSoft : (skinTile.hovered ? Theme.surfaceHover : Theme.surfaceRaised)
                        border.color: skinTile.selected || skinTile.visualFocus ? Theme.accent : Theme.borderSubtle
                        border.width: skinTile.selected || skinTile.visualFocus ? 2 : 1
                    }
                    contentItem: ColumnLayout {
                        spacing: 2
                        ControllerPreview {
                            Layout.fillWidth: true
                            skin: skinTile.modelData.key
                            previewHeight: 86
                            maxPreviewWidth: 150
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 32
                            text: skinTile.modelData.name
                            font.pixelSize: Theme.fontSmall
                            color: skinTile.selected ? Theme.accent : Theme.text
                            font.weight: skinTile.selected ? Font.DemiBold : Font.Normal
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: skinTile.selected ? qsTr("Selecionado") : (skinTile.modelData.collection === "upcoming" ? qsTr("Anunciado") : " ")
                            font.pixelSize: 10
                            color: skinTile.selected ? Theme.accent : Theme.textMuted
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }
            }
            Label {
                visible: appearanceDialog.filteredSkins.length === 0
                Layout.fillWidth: true
                text: qsTr("Nenhum modelo encontrado.")
                horizontalAlignment: Text.AlignHCenter
                color: Theme.textMuted
            }
        }
    }

    // Navigation helper delegate
    component NavItem: Button {
        id: navButton
        objectName: "nav-" + route
        property string route: ""
        property string iconName: ""
        property bool isActive: root.activeRoute === route

        Layout.fillWidth: true
        implicitHeight: 40
        leftPadding: 6
        rightPadding: 6
        topPadding: 4
        bottomPadding: 4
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
            spacing: root.compactLayout ? 0 : 12
            Item { visible: !root.compactLayout; Layout.preferredWidth: 4 }
            Item { visible: root.compactLayout; Layout.fillWidth: true }
            SenseIcon {
                objectName: "navIcon"
                Layout.alignment: Qt.AlignVCenter | (root.compactLayout ? Qt.AlignHCenter : Qt.AlignLeft)
                name: iconName
                size: 18
                color: isActive ? Theme.accent : Theme.textMuted
            }
            Label {
                visible: !root.compactLayout
                text: navButton.text
                font.pixelSize: Theme.fontBody
                font.weight: isActive ? Font.DemiBold : Font.Normal
                color: isActive ? Theme.text : Theme.textMuted
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 0
            }
            Item { visible: root.compactLayout; Layout.fillWidth: true }
        }
    }

    component NavGroup: Label {
        visible: !root.compactLayout && root.height >= 680
        Layout.leftMargin: Theme.s12
        Layout.topMargin: Theme.s8
        font.pixelSize: Theme.fontSmall
        font.weight: Font.DemiBold
        color: Theme.textMuted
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
                NavGroup { text: qsTr("Ajustes do controle") }
                NavItem { route: "lighting"; iconName: "lighting"; text: qsTr("Iluminação") }
                NavItem { route: "triggers"; iconName: "triggers"; text: qsTr("Gatilhos") }
                NavItem { route: "audio"; iconName: "audio"; text: qsTr("Áudio") }
                NavItem { route: "haptics"; iconName: "haptics"; text: qsTr("Hápticos") }
                NavGroup { text: qsTr("Ferramentas") }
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
                readonly property bool dense: width < 1120
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                color: Theme.surface

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: topBar.dense ? 16 : 24
                    anchors.rightMargin: topBar.dense ? 16 : 24
                    spacing: 12

                    // Persistent DEMO stamp whenever demoMode is active (P14)
                    StatusChip {
                        visible: appController.demoMode
                        text: "DEMO"
                        kind: "demo"
                        iconName: "warning"
                    }

                    // Active target device selector
                    SenseComboBox {
                        id: deviceSelector
                        objectName: "deviceSelector"
                        readonly property int stableWidth: topBar.dense ? 210 : 270
                        implicitWidth: stableWidth
                        Layout.minimumWidth: stableWidth
                        Layout.preferredWidth: stableWidth
                        Layout.maximumWidth: stableWidth
                        Layout.fillWidth: false
                        implicitHeight: 38
                        model: appController.deviceModel
                        textRole: "displayName"
                        valueRole: "stableId"
                        onActivated: index => appController.selectDevice(valueAt(index))
                        function syncSelection() {
                            const idx = indexOfValue(appController.selectedDeviceId)
                            if (currentIndex !== idx) currentIndex = idx
                        }
                        onCountChanged: Qt.callLater(syncSelection)
                        Component.onCompleted: Qt.callLater(syncSelection)
                        Connections {
                            target: appController
                            function onSelectedDeviceChanged() { deviceSelector.syncSelection() }
                        }
                        Connections {
                            target: appController.deviceModel
                            function onModelReset() { Qt.callLater(deviceSelector.syncSelection) }
                        }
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
                            width: deviceSelector.popup.availableWidth
                            height: deviceSelector.optionHeight
                            highlighted: deviceSelector.highlightedIndex === index
                            contentItem: Label {
                                text: "%1 · %2 · %3".arg(displayName).arg(transport).arg(shortSerial)
                                font.pixelSize: Theme.fontSmall + 1
                                color: Theme.text
                                elide: Text.ElideRight
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: parent.highlighted || parent.hovered ? Theme.accentSoft : "transparent"
                            }
                        }
                    }

                    // Reserve the same geometry even when the reported battery state changes.
                    Item {
                        readonly property int slotWidth: topBar.dense ? 80 : 170
                        Layout.minimumWidth: slotWidth
                        Layout.preferredWidth: slotWidth
                        Layout.maximumWidth: slotWidth
                        Layout.preferredHeight: 28
                        StatusChip {
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            visible: appController.hasSelectedDevice
                            readonly property var device: appController.selectedDevice
                            readonly property string estimate: device.batteryKnown ? "~" + device.batteryPercent + "%" : "—"
                            readonly property string detail: device.batteryStale ? qsTr("%1 · desatualizada").arg(estimate)
                                : device.batteryStatus === "charging" ? qsTr("%1 · carregando").arg(estimate)
                                : device.batteryStatus === "full" ? qsTr("Carga completa") : estimate
                            text: topBar.dense ? estimate : detail
                            kind: device.batteryStale ? "warning" : (device.batteryKnown ? "neutral" : "warning")
                            iconName: device.batteryStatus === "charging" ? "bolt" : "battery"
                            Accessible.name: detail
                            ToolTip.visible: batteryHover.hovered
                            ToolTip.text: detail
                            HoverHandler { id: batteryHover }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Button {
                        id: appearanceButton
                        objectName: "globalAppearanceButton"
                        readonly property int stableWidth: topBar.dense ? 96 : 184
                        Layout.minimumWidth: stableWidth
                        Layout.preferredWidth: stableWidth
                        Layout.maximumWidth: stableWidth
                        Layout.preferredHeight: 48
                        padding: 4
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: qsTr("Alterar aparência do controle")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Alterar aparência do controle")
                        onClicked: appearanceDialog.open()
                        background: Rectangle {
                            radius: Theme.radiusSurface
                            color: appearanceButton.hovered ? Theme.surfaceHover : Theme.surface
                            border.color: appearanceButton.visualFocus ? Theme.focusRing : Theme.borderSubtle
                            border.width: appearanceButton.visualFocus ? 2 : 1
                        }
                        contentItem: RowLayout {
                            spacing: 4
                            ControllerPreview {
                                objectName: "globalControllerPreview"
                                Layout.preferredWidth: 62
                                Layout.maximumWidth: 62
                                Layout.fillHeight: true
                                previewHeight: 39
                                maxPreviewWidth: 60
                                skin: root.appController.settings.controllerSkin
                                lightbarEnabled: !!root.appController.desiredLighting.enabled
                                red: (root.appController.desiredLighting.red !== undefined ? root.appController.desiredLighting.red : 0)
                                green: (root.appController.desiredLighting.green !== undefined ? root.appController.desiredLighting.green : 112)
                                blue: (root.appController.desiredLighting.blue !== undefined ? root.appController.desiredLighting.blue : 255)
                                brightness: (root.appController.desiredLighting.brightness !== undefined ? root.appController.desiredLighting.brightness : 220)
                                playerLedBits: root.appController.playerLedBitmask((root.appController.desiredLighting.playerLeds !== undefined ? root.appController.desiredLighting.playerLeds : 0))
                                playerLedBrightness: (root.appController.desiredLighting.ledBrightness !== undefined ? root.appController.desiredLighting.ledBrightness : 0)
                            }
                            Label {
                                visible: !topBar.dense
                                Layout.fillWidth: true
                                text: root.selectedSkinName
                                color: Theme.text
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }
                            Label {
                                text: "⌄"
                                color: Theme.textMuted
                                font.pixelSize: 15
                            }
                        }
                    }

                    Item {
                        objectName: "toolbarActivitySlot"
                        Layout.minimumWidth: 22
                        Layout.preferredWidth: 22
                        Layout.maximumWidth: 22
                        Layout.preferredHeight: 22
                        BusyIndicator {
                            anchors.fill: parent
                            visible: appController.busy
                            running: appController.busy
                        }
                    }

                    SenseButton {
                        text: topBar.dense ? "" : qsTr("Atualizar")
                        iconName: "refresh"
                        variant: "secondary"
                        objectName: "toolbarRefreshButton"
                        implicitWidth: topBar.dense ? 38 : 112
                        Layout.minimumWidth: implicitWidth
                        Layout.preferredWidth: implicitWidth
                        Layout.maximumWidth: implicitWidth
                        ToolTip.visible: topBar.dense && hovered
                        ToolTip.text: qsTr("Atualizar lista de controles")
                        Accessible.name: qsTr("Atualizar lista de controles")
                        onClicked: appController.rescanDevices()
                    }

                    SenseButton {
                        text: ""
                        objectName: "toolbarThemeButton"
                        iconName: "theme"
                        variant: "ghost"
                        implicitWidth: 38
                        Layout.minimumWidth: 38
                        Layout.preferredWidth: 38
                        Layout.maximumWidth: 38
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
                    onOpenAppearance: appearanceDialog.open()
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
