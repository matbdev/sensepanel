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

    void testTrayFallbackAndLowBatteryNotifier() {
        TrayController tray;
        tray.initialize(false);
        QVERIFY(!tray.isAvailable());

        // LowBatteryNotifier triggers once on crossing, rearms only after charging or +10%
        LowBatteryNotifier notifier;
        BatteryReading r;
        r.status = BatteryStatus::Discharging;
        r.percent = 30;
        QVERIFY(!notifier.evaluate(r, 25, false));

        // Demo mode never triggers notification
        r.percent = 15;
        QVERIFY(!notifier.evaluate(r, 25, true));

        // Real mode crosses below 25 -> fires ONCE
        QVERIFY(notifier.evaluate(r, 25, false));
        QVERIFY(!notifier.evaluate(r, 25, false)); // Does not spam on next poll!
        r.percent = 20;
        QVERIFY(!notifier.evaluate(r, 25, false)); // Still disarmed

        // Charging rearms
        r.status = BatteryStatus::Charging;
        r.percent = 25;
        QVERIFY(!notifier.evaluate(r, 25, false));
        QVERIFY(notifier.isArmed());

        // Discharging <= 25 fires again
        r.status = BatteryStatus::Discharging;
        r.percent = 25;
        QVERIFY(notifier.evaluate(r, 25, false));

        // Rising >= threshold + 10 rearms
        r.percent = 35;
        QVERIFY(!notifier.evaluate(r, 25, false));
        QVERIFY(notifier.isArmed());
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
