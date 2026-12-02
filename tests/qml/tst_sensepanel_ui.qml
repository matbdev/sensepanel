import QtQuick
import QtTest
import SensePanel

Item {
    id: root
    width: 1180
    height: 780

    Loader {
        id: appLoader
        active: false
    }

    TestCase {
        name: "SensePanelUiTests"
        when: windowShown

        function test_shell_loads_and_switches_pages_and_themes() {
            // Instantiate real App.qml window component with testAppController
            const comp = Qt.createComponent("qrc:/SensePanel/qml/App.qml")
            compare(comp.status, Component.Ready, comp.errorString())

            const win = comp.createObject(root, { appController: testAppController })
            verify(win !== null)

            // Wait for demo devices to populate
            tryVerify(function() { return testAppController.hasSelectedDevice }, 3000)
            verify(testAppController.demoMode)
            compare(win.compactLayout, false)

            const globalPreview = findChild(win.contentItem, "globalControllerPreview")
            verify(globalPreview !== null)
            compare(testAppController.settings.controllerSkin, "black")
            tryVerify(function() { return globalPreview.artworkReady }, 3000)
            wait(80)
            // Qt Quick Test captures window coordinates. Sample the preview's actual
            // rectangle in that window instead of its offset inside the toolbar button.
            const blackArtwork = grabImage(win.contentItem)
            const previewOrigin = globalPreview.mapToItem(win.contentItem, 0, 0)
            verify(globalPreview.width > 0 && globalPreview.height > 0)
            const skins = win.controllerSkins.map(function(s) { return s.key })
            compare(skins.length, 50)
            compare(skins.filter(function(key, idx) { return skins.indexOf(key) === idx }).length, skins.length)
            compare(skins[0], "black")
            for (let i = 0; i < skins.length; ++i) {
                testAppController.settings.controllerSkin = skins[i]
                tryCompare(testAppController.settings, "controllerSkin", skins[i])
                tryCompare(globalPreview, "resolvedSkin", skins[i])
                tryVerify(function() { return globalPreview.artworkReady }, 3000)
                if (skins[i] === "white") {
                    wait(80)
                    const whiteArtwork = grabImage(win.contentItem)
                    let changedPixels = 0
                    for (let y = 0; y < globalPreview.height; ++y) {
                        for (let x = 0; x < globalPreview.width; ++x) {
                            const px = Math.floor(previewOrigin.x + x)
                            const py = Math.floor(previewOrigin.y + y)
                            if (!Qt.colorEqual(blackArtwork.pixel(px, py), whiteArtwork.pixel(px, py))) ++changedPixels
                        }
                    }
                    verify(changedPixels > 50, "Black and white controller artwork must differ inside the preview")
                }
            }
            testAppController.settings.controllerSkin = "black"
            const gallery = win.appearanceGallery
            verify(gallery !== null)
            gallery.open()
            tryVerify(function() { return gallery.visible }, 2000)
            compare(gallery.filteredSkins.length, 50)
            gallery.collectionFilter = "edge"
            tryVerify(function() { return gallery.filteredSkins.length === 3 }, 1500)
            gallery.collectionFilter = "all"
            gallery.query = "Cosmic Red"
            tryVerify(function() { return gallery.filteredSkins.length === 1 }, 1500)
            compare(gallery.filteredSkins[0].key, "cosmic-red")
            gallery.close()

            // Switch across all 9 pages cleanly without errors
            const routes = ["overview", "lighting", "triggers", "audio", "haptics", "input", "profiles", "diagnostics", "preferences"]
            for (let i = 0; i < routes.length; ++i) {
                win.activeRoute = routes[i]
                wait(40)
                compare(win.activeRoute, routes[i])
                verify(globalPreview.visible)
                verify(globalPreview.artworkReady)
            }

            win.activeRoute = "preferences"
            const low = findChild(win.contentItem, "lowBatteryAlert")
            const upper = findChild(win.contentItem, "upperBatteryAlert")
            const cutoff = findChild(win.contentItem, "chargeCutoff")
            verify(low && upper && cutoff)
            verify(!cutoff.enabled && !cutoff.checked)
            const upperSlider = findChild(upper, "thresholdSlider")
            verify(!upperSlider.enabled)
            upper.enabledEdited(true)
            tryCompare(upperSlider, "enabled", true)
            win.requestActivate()
            upperSlider.forceActiveFocus()
            keyClick(Qt.Key_Right)
            tryCompare(testAppController.settings, "chargeThreshold", 95)
            verify(!low.alertEnabled)
            upper.enabledEdited(false)

            // Explicit edits send automatically; consecutive slider edits coalesce.
            win.activeRoute = "audio"
            wait(40)
            const mic = findChild(win.contentItem, "liveMicVolume")
            const output = findChild(win.contentItem, "liveOutputVolume")
            verify(mic !== null && output !== null)
            const deviceCombo = findChild(win.contentItem, "deviceSelector")
            const activitySlot = findChild(win.contentItem, "toolbarActivitySlot")
            verify(deviceCombo && activitySlot)
            const stableWidth = deviceCombo.width
            const stableX = deviceCombo.mapToItem(win.contentItem, 0, 0).x
            mic.valueEdited(71)
            mic.valueEdited(72)
            output.valueEdited(111)
            for (let i = 0; i < 20; ++i) {
                wait(30)
                compare(deviceCombo.width, stableWidth)
                compare(deviceCombo.mapToItem(win.contentItem, 0, 0).x, stableX)
            }
            tryVerify(function() {
                const log = testAppController.diagnosticLogs.join("\n")
                return log.indexOf("microphone-volume 72") >= 0 && log.indexOf("volume 111") >= 0
            }, 5000)
            verify(testAppController.diagnosticLogs.join("\n").indexOf("microphone-volume 71") < 0)

            win.activeRoute = "haptics"
            wait(40)
            const rumble = findChild(win.contentItem, "liveRumbleIntensity")
            const triggerIntensity = findChild(win.contentItem, "liveTriggerIntensity")
            verify(rumble !== null && triggerIntensity !== null)
            rumble.valueEdited(5)
            triggerIntensity.valueEdited(4)
            tryVerify(function() { return testAppController.diagnosticLogs.join("\n").indexOf("attenuation 2 3") >= 0 }, 5000)

            win.activeRoute = "triggers"
            wait(40)
            const effects = findChild(win.contentItem, "liveTriggerEffect")
            verify(effects !== null)
            tryVerify(function() { return effects.enabled }, 3000)
            effects.popup.open()
            tryVerify(function() { return effects.popup.visible }, 2000)
            const list = effects.popup.contentItem
            tryVerify(function() { return list.count === 9 && list.itemAtIndex(1) !== null }, 2000)
            verify(effects.popup.height > 100)
            const option = list.itemAtIndex(1)
            compare(option.text, effects.textAt(1))
            mouseClick(option, option.width / 2, option.height / 2)
            tryVerify(function() { return !effects.popup.visible }, 2000)
            tryCompare(effects, "currentIndex", 1)
            tryVerify(function() { return testAppController.diagnosticLogs.join("\n").indexOf("trigger right feedback") >= 0 }, 5000)

            // Leaving input page closes active input capture
            win.activeRoute = "input"
            wait(40)
            verify(testAppController.openInputDevice(0, false))
            verify(testAppController.inputTesterOpen)
            win.activeRoute = "overview"
            wait(40)
            verify(!testAppController.inputTesterOpen)

            // Verify compact responsive layout at 850x580
            win.width = 850
            win.height = 580
            wait(40)
            compare(win.compactLayout, true)
            const nav = findChild(win.contentItem, "nav-overview")
            verify(nav !== null)
            const navIcon = findChild(nav, "navIcon")
            verify(navIcon !== null)
            tryVerify(function() {
                const center = navIcon.mapToItem(nav, navIcon.width / 2, navIcon.height / 2)
                return Math.abs(center.x - nav.width / 2) <= 2 && Math.abs(center.y - nav.height / 2) <= 2
            }, 1500)
            for (const name of ["toolbarRefreshButton", "toolbarThemeButton"]) {
                const button = findChild(win.contentItem, name)
                verify(button !== null)
                const content = findChild(button, "senseButtonContent")
                verify(content !== null)
                const center = content.mapToItem(button, content.width / 2, content.height / 2)
                verify(Math.abs(center.x - button.width / 2) <= 2)
                verify(Math.abs(center.y - button.height / 2) <= 2)
            }

            // Verify dark/light theme switching & localization switch
            testAppController.settings.themeMode = "light"
            wait(30)
            verify(!testAppController.isDarkTheme)
            testAppController.settings.themeMode = "dark"
            wait(30)
            verify(testAppController.isDarkTheme)

            testAppController.settings.language = "en-US"
            wait(30)
            compare(testAppController.activeLanguage, "en-US")
            testAppController.settings.language = "pt-BR"
            wait(30)
            compare(testAppController.activeLanguage, "pt-BR")

            // Verify trigger validation rejects invalid cross-field ranges
            const badWeapon = testAppController.validateTriggerSpec({
                effect: "weapon", start: 6, stop: 4, strength: 5
            }, false)
            verify(!badWeapon.ok)

            const goodWeapon = testAppController.validateTriggerSpec({
                effect: "weapon", start: 2, stop: 6, strength: 5
            }, false)
            verify(goodWeapon.ok)

            // Simulate disconnected demo scenario -> empty state cleanly handled
            testAppController.demoScenario = 1
            tryVerify(function() { return !testAppController.hasSelectedDevice }, 3000)

            // Restore dual connected scenario
            testAppController.demoScenario = 0
            tryVerify(function() { return testAppController.hasSelectedDevice }, 3000)

            win.destroy()
        }
    }
}
