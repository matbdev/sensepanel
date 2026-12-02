#include "app/AppSettings.h"
#include "platform/linux/AutostartManager.h"
#include "platform/linux/BlueZClient.h"
#include "platform/linux/FakeBlueZClient.h"
#include "platform/linux/FakeInputProvider.h"
#include "platform/linux/TrayController.h"
#include "platform/linux/XdgPaths.h"

#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace sensepanel;

class TestPlatformServices : public QObject {
    Q_OBJECT

private slots:
    // T09: BlueZ paired connect/disconnect mock, verified identity filter, tray fallback, autostart opt-in, low-battery state machine
    void testBluezMockAndIdentityFilter() {
        // Identity filter accepts only Sony DualSense / Edge
        QVariantMap dsProps;
        dsProps.insert(QStringLiteral("Modalias"), QStringLiteral("usb:v054Cp0CE6d0100"));
        QVERIFY(BlueZClient::isVerifiedDualSenseDevice(dsProps));

        QVariantMap edgeProps;
        edgeProps.insert(QStringLiteral("Modalias"), QStringLiteral("usb:v054Cp0DF2d0100"));
        QVERIFY(BlueZClient::isVerifiedDualSenseDevice(edgeProps));

        QVariantMap randomHeadset;
        randomHeadset.insert(QStringLiteral("Name"), QStringLiteral("Generic BT Headset"));
        QVERIFY(!BlueZClient::isVerifiedDualSenseDevice(randomHeadset));

        // FakeBlueZ connect/disconnect only operates on paired devices
        FakeBlueZClient bz;
        QCOMPARE(bz.pairedControllers().size(), 1);
        {
            QEventLoop loop;
            bool ok = false;
            bz.disconnectDevice(QStringLiteral("00:11:22:33:44:55"), [&](bool res, const QString&) {
                ok = res;
                loop.quit();
            });
            loop.exec();
            QVERIFY(ok);
            QCOMPARE(bz.disconnectCalls(), 1);
            QVERIFY(!bz.pairedControllers().first().connected);
        }
        {
            QEventLoop loop;
            bool ok = false;
            bz.connectDevice(QStringLiteral("00:11:22:33:44:55"), [&](bool res, const QString&) {
                ok = res;
                loop.quit();
            });
            loop.exec();
            QVERIFY(ok);
            QCOMPARE(bz.connectCalls(), 1);
            QVERIFY(bz.pairedControllers().first().connected);
        }
        // Unpaired address rejected
        {
            QEventLoop loop;
            bool ok = true;
            bz.connectDevice(QStringLiteral("AA:BB:CC:DD:EE:FF"), [&](bool res, const QString&) {
                ok = res;
                loop.quit();
            });
            loop.exec();
            QVERIFY(!ok);
        }
    }

    void testTrayFallback() {
        TrayController tray;
        tray.initialize(false);
        QVERIFY(!tray.isAvailable());
    }

    void testBatteryPreferences() {
        QTemporaryDir dir;
        XdgPaths paths(dir.path());
        QVERIFY(paths.ensureDirectories(false));
        QFile legacy(paths.settingsFile());
        QVERIFY(legacy.open(QIODevice::WriteOnly));
        legacy.write(R"({"schemaVersion":1,"notificationsEnabled":true,"lowBatteryThreshold":15})");
        legacy.close();

        AppSettings settings(paths);
        QCOMPARE(settings.lowBatteryThreshold(), 15);
        QVERIFY(settings.notificationsEnabled());
        QVERIFY(!settings.chargeAlertsEnabled());
        QCOMPARE(settings.chargeThreshold(), 85);
        for (int low : settings.lowBatteryLevels()) {
            settings.setLowBatteryThreshold(low);
            QCOMPARE(AppSettings(paths).lowBatteryThreshold(), low);
        }
        for (int high : settings.chargeLevels()) {
            settings.setChargeThreshold(high);
            QCOMPARE(AppSettings(paths).chargeThreshold(), high);
        }
        settings.setLowBatteryThreshold(55);
        settings.setChargeThreshold(-1);
        QCOMPARE(settings.lowBatteryThreshold(), 45);
        QCOMPARE(settings.chargeThreshold(), 100);
        QVERIFY(legacy.open(QIODevice::WriteOnly | QIODevice::Truncate));
        legacy.write(R"({"lowBatteryThreshold":-5,"chargeThreshold":45})");
        legacy.close();
        AppSettings invalid(paths);
        QCOMPARE(invalid.lowBatteryThreshold(), 25);
        QCOMPARE(invalid.chargeThreshold(), 85);
    }

    void testBatteryAlertCycles() {
        using Alert = AppSettings::BatteryAlert;
        QTemporaryDir dir;
        XdgPaths paths(dir.path());
        AppSettings settings(paths);
        DeviceSnapshot pad;
        pad.connected = true;
        pad.key = {QStringLiteral("00:11:22:33:44:55"), Transport::Usb};
        BatteryReading reading;
        reading.percent = 95;
        reading.status = BatteryStatus::Charging;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        settings.setChargeAlertsEnabled(true);
        pad.isDemo = true;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        pad.isDemo = false;
        pad.ambiguousSerial = true;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        pad.ambiguousSerial = false;
        reading.percent = 75;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        reading.percent = 95; // Skipped 85 on the next poll
        QCOMPARE(settings.observeBattery(pad, reading), Alert::Charged);
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        settings.setChargeThreshold(65);
        reading.status = BatteryStatus::Full;
        reading.percent = 100;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);

        AppSettings restarted(paths);
        QVERIFY(restarted.chargeAlertsEnabled());
        pad.key.transport = Transport::Bluetooth;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::None);
        DeviceSnapshot second = pad;
        second.key.serial = QStringLiteral("11:22:33:44:55:66");
        QCOMPARE(restarted.observeBattery(second, reading), Alert::Charged);
        reading.percent = 55;
        reading.status = BatteryStatus::Discharging;
        reading.stale = true;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::None);
        reading.stale = false;
        reading.status = BatteryStatus::Unknown;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::None);
        reading.status = BatteryStatus::Charging;
        reading.percent = 85;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::None);
        reading.status = BatteryStatus::Discharging;
        reading.percent = 55;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::None);
        reading.status = BatteryStatus::Full;
        reading.percent = 100;
        QCOMPARE(restarted.observeBattery(pad, reading), Alert::Charged);
    }

    void testLowBatteryRearm() {
        using Alert = AppSettings::BatteryAlert;
        QTemporaryDir dir;
        AppSettings settings{XdgPaths(dir.path())};
        settings.setNotificationsEnabled(true);
        DeviceSnapshot pad;
        pad.connected = true;
        pad.key = {QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};
        BatteryReading reading;
        reading.percent = 25;
        reading.status = BatteryStatus::Discharging;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::Low);
        settings.setLowBatteryThreshold(5);
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        settings.setLowBatteryThreshold(25);
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        reading.percent = 35;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        reading.percent = 15;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::Low);
        reading.status = BatteryStatus::Charging;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::None);
        reading.status = BatteryStatus::Discharging;
        QCOMPARE(settings.observeBattery(pad, reading), Alert::Low);
    }

    void testAutostartOptInAndSymlinkGuard() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        XdgPaths paths(dir.path());
        AutostartManager mgr(paths);

        QVERIFY(!mgr.isEnabled());
        QString err;
        QVERIFY(!mgr.setEnabled(true, QStringLiteral("relative/sensepanel"), &err));
        QVERIFY(mgr.setEnabled(true, QStringLiteral("/usr/bin/sensepanel"), &err));
        QVERIFY(mgr.isEnabled());
        QVERIFY(QFile::exists(mgr.desktopFilePath()));

        QVERIFY(mgr.setEnabled(false, QStringLiteral("/usr/bin/sensepanel"), &err));
        QVERIFY(!mgr.isEnabled());
        QVERIFY(!QFile::exists(mgr.desktopFilePath()));
    }

    // T10: Fake input provider axes/buttons/touch/gyro flags, no background capture, explicit rumble stop
    void testFakeInputProvider() {
        FakeInputProvider input;
        input.setFeatureFlags(true, true, true);
        QVERIFY(input.isBackendAvailable());
        QVERIFY(!input.isOpen());

        // Closed -> cannot trigger rumble or capture in background
        QVERIFY(!input.triggerRumbleTest(0.3, 0.3, 500));

        const auto devs = input.enumerateDevices();
        QCOMPARE(devs.size(), 1);
        QVERIFY(input.openDevice(0, false));
        QVERIFY(input.isOpen());
        QVERIFY(!input.snapshot().gyroEnabled);

        input.setGyroEnabled(true);
        QVERIFY(input.snapshot().gyroEnabled);

        input.injectInputState(0.5, -0.75, -0.25, 1.0, 0.4, 0.9, {{QStringLiteral("south"), true}});
        const auto s = input.snapshot();
        QCOMPARE(s.leftX, 0.5);
        QCOMPARE(s.leftY, -0.75);
        QCOMPARE(s.l2, 0.4);
        QCOMPARE(s.r2, 0.9);
        QCOMPARE(s.buttons.value(QStringLiteral("south")).toBool(), true);

        // Rumble explicit start & immediate stop
        QVERIFY(input.triggerRumbleTest(0.25, 0.25, 800));
        QVERIFY(input.snapshot().rumbleActive);
        input.stopRumble();
        QVERIFY(!input.snapshot().rumbleActive);
        QCOMPARE(input.rumbleStartCount(), 1);
        QCOMPARE(input.rumbleStopCount(), 1);

        // Closing stops session cleanly
        input.closeDevice();
        QVERIFY(!input.isOpen());
    }
};

QTEST_MAIN(TestPlatformServices)
#include "test_platform_services.moc"
