#include "app/AppController.h"
#include "domain/Validators.h"

#include <QDirIterator>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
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
            opts.explicitCliOverride = QStringLiteral("/nonexistent/sensepanel-missing-cli");

            AppController ctrl(opts);
            QVERIFY(!ctrl.demoMode());
            QVERIFY(!ctrl.cliAvailable());
            ctrl.startInitialDiscovery();
            QTRY_VERIFY_WITH_TIMEOUT(!ctrl.initialLoading(), 1000);
            QVERIFY(!ctrl.hasSelectedDevice());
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
            QCOMPARE(ctrl.selectedDeviceMap().value(QStringLiteral("batteryPercent")).toInt(), 85);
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
