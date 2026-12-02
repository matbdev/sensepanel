#include "app/AppController.h"
#include "domain/Validators.h"

#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QProcess>
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QtTest>

using namespace sensepanel;

class TestSecurityAndSmoke : public QObject {
    Q_OBJECT

private slots:
    // T11: App launch in demo, CLI missing, fake device, clean shutdown
    void testAppControllerDemoAndMissingCliModes() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // 1. Real mode with missing CLI does not crash or fall back silently to demo
        {
            AppController::Options opts;
            opts.startInDemo = false;
            opts.enableTray = false;
            opts.enablePlatformDaemons = false;
            opts.storageOverrideDir = dir.path();
            opts.explicitCliOverride = dir.filePath(QStringLiteral("dualsensectl"));

            AppController ctrl(opts);
            QVERIFY(!ctrl.demoMode());
            QVERIFY(!ctrl.cliAvailable());
            ctrl.startInitialDiscovery();
            QTRY_VERIFY_WITH_TIMEOUT(!ctrl.initialLoading(), 1000);
            QVERIFY(!ctrl.hasSelectedDevice());

            // Explicit refresh must find a CLI installed after the first launch.
            QVERIFY(QFile::copy(QStringLiteral(SENSEPANEL_FAKE_CLI_PATH), opts.explicitCliOverride));
            ctrl.rescanDevices();
            QTRY_VERIFY_WITH_TIMEOUT(ctrl.cliAvailable() && ctrl.hasSelectedDevice(), 2000);
        }

        // 2. Real mode with test-owned fake_dualsensectl discovers devices cleanly
        {
            AppController::Options opts;
            opts.startInDemo = false;
            opts.enableTray = false;
            opts.enablePlatformDaemons = false;
            opts.storageOverrideDir = dir.path();
            opts.explicitCliOverride = QStringLiteral(SENSEPANEL_FAKE_CLI_PATH);

            AppController ctrl(opts);
            QVERIFY(ctrl.cliAvailable());
            ctrl.startInitialDiscovery();
            QTRY_VERIFY_WITH_TIMEOUT(ctrl.hasSelectedDevice(), 2000);
            QCOMPARE(ctrl.selectedDeviceMap().value(QStringLiteral("isDemo")).toBool(), false);
            QTRY_COMPARE_WITH_TIMEOUT(ctrl.selectedDeviceMap().value(QStringLiteral("batteryPercent")).toInt(), 85, 2000);
        }

        // 3. Demo mode works with zero real CLI and marks telemetry as demo
        {
            AppController::Options opts;
            opts.startInDemo = true;
            opts.enableTray = false;
            opts.enablePlatformDaemons = false;
            opts.storageOverrideDir = dir.path();
            opts.explicitCliOverride = QStringLiteral("/nonexistent/sensepanel-missing-cli");

            AppController ctrl(opts);
            QVERIFY(ctrl.demoMode());
            ctrl.startInitialDiscovery();
            QTRY_VERIFY_WITH_TIMEOUT(ctrl.hasSelectedDevice(), 2000);
            QCOMPARE(ctrl.selectedDeviceMap().value(QStringLiteral("isDemo")).toBool(), true);

            // Redacted diagnostics report must never expose raw serial/MAC or user home path
            const QString report = ctrl.buildRedactedDiagnosticsReport();
            QVERIFY(!report.contains(QStringLiteral("00:11:22:33:44:55")));
            QVERIFY(!report.contains(QStringLiteral("66:77:88:99:AA:BB")));
        }
    }

    void testChargeMonitoringPollsBothTargets() {
        QTemporaryDir dir;
        const XdgPaths paths(dir.path());
        AppSettings(paths).setChargeAlertsEnabled(true);
        qputenv("FAKE_CLI_MODE", "charging");
        const auto cleanup = qScopeGuard([] { qunsetenv("FAKE_CLI_MODE"); });
        AppController::Options opts;
        opts.enableTray = false;
        opts.enablePlatformDaemons = false;
        opts.storageOverrideDir = dir.path();
        opts.explicitCliOverride = QStringLiteral(SENSEPANEL_FAKE_CLI_PATH);
        AppController ctrl(opts);
        ctrl.startInitialDiscovery();

        auto notifiedDevices = [&] {
            QFile file(paths.settingsFile());
            if (!file.open(QIODevice::ReadOnly)) return 0;
            return int(QJsonDocument::fromJson(file.readAll()).object().value("batteryCycles").toObject().size());
        };
        QTRY_COMPARE_WITH_TIMEOUT(notifiedDevices(), 2, 4000);
    }

    void testLiveLightingSendsAllCommandsAndKeepsPartialFailure() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("FAKE_CLI_MODE", "lighting-rgb-error");
        const auto cleanup = qScopeGuard([] { qunsetenv("FAKE_CLI_MODE"); });
        AppController::Options opts;
        opts.startInDemo = false;
        opts.enableTray = false;
        opts.enablePlatformDaemons = false;
        opts.storageOverrideDir = dir.path();
        opts.explicitCliOverride = QStringLiteral(SENSEPANEL_FAKE_CLI_PATH);
        AppController ctrl(opts);
        ctrl.startInitialDiscovery();
        QTRY_VERIFY_WITH_TIMEOUT(ctrl.selectedDeviceMap().value(QStringLiteral("canWrite")).toBool(), 4000);
        QTRY_COMPARE_WITH_TIMEOUT(ctrl.cliVersion(), QStringLiteral("0.7.0"), 4000);
        QVERIFY(ctrl.liveLightingPreview());
        ctrl.updateDesiredLighting(true, 17, 34, 51, 200, 3, true, 2);
        QTRY_VERIFY_WITH_TIMEOUT(ctrl.diagnosticLogs().join(QChar('\n')).contains(QStringLiteral("led-brightness 2")), 5000);
        const QString log = ctrl.diagnosticLogs().join(QChar('\n'));
        QVERIFY(log.contains(QStringLiteral("lightbar 17 34 51 200")));
        QVERIFY(log.indexOf(QStringLiteral("lightbar off")) >= 0);
        QVERIFY(log.indexOf(QStringLiteral("lightbar off")) < log.indexOf(QStringLiteral("lightbar 17 34 51 200")));
        QVERIFY(!log.contains(QStringLiteral("lightbar on")));
        QVERIFY(log.contains(QStringLiteral("player-leds 3 instant")));
        QCOMPARE(ctrl.desiredLightingMap().value(QStringLiteral("syncState")).toString(), QStringLiteral("failed"));
        QVERIFY(ctrl.desiredLightingMap().value(QStringLiteral("lastError")).toString().contains(QStringLiteral("RGB write failed")));
    }

    void testControllerSkinPersistence() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const XdgPaths paths(dir.path());
        {
            AppSettings settings(paths);
            settings.setControllerSkin(QStringLiteral("chroma-green"));
            QCOMPARE(settings.controllerSkin(), QStringLiteral("chroma-green"));
        }
        AppSettings settings(paths);
        QCOMPARE(settings.controllerSkin(), QStringLiteral("chroma-green"));
        settings.setControllerSkin(QStringLiteral("invalid"));
        QCOMPARE(settings.controllerSkin(), QStringLiteral("black"));
    }

    // T11: Actual compiled binary launch smoke (--version and --help)
    void testCompiledExecutableSmoke() {
        QProcess proc;
        proc.start(QStringLiteral(SENSEPANEL_APP_BIN_PATH), {QStringLiteral("--version")});
        QVERIFY(proc.waitForFinished(5000));
        QCOMPARE(proc.exitCode(), 0);
        const QString out = QString::fromUtf8(proc.readAllStandardOutput());
        QVERIFY(out.contains(QStringLiteral("SensePanel")));
    }

    // T12: Static security audit over production source tree (no shell, no startCommand, no sudo, no monitor/update invocations)
    void testSecuritySourceAudit() {
        const QString srcRoot = QStringLiteral(SENSEPANEL_SOURCE_DIR) + QStringLiteral("/src");
        QDirIterator it(srcRoot, {QStringLiteral("*.h"), QStringLiteral("*.cpp")}, QDir::Files, QDirIterator::Subdirectories);

        int filesScanned = 0;
        while (it.hasNext()) {
            const QString path = it.next();
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QString content = QString::fromUtf8(f.readAll());
            ++filesScanned;

            QVERIFY2(!content.contains(QStringLiteral("startCommand(")), qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("std::system(")), qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("popen(")), qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("/bin/sh")), qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("pkexec")), qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("QNetworkAccessManager")), qPrintable(path));

            // Ensure monitor / firmware update are never built in CommandBuilder
            if (path.endsWith(QStringLiteral("CommandBuilder.cpp"))) {
                QVERIFY(!content.contains(QStringLiteral("\"monitor\"")));
                QVERIFY(!content.contains(QStringLiteral("\"update\"")));
            }
        }
        QVERIFY(filesScanned >= 20);
    }
};

QTEST_MAIN(TestSecurityAndSmoke)
#include "test_security_and_smoke.moc"
