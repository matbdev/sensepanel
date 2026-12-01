#include "services/CommandBuilder.h"
#include "services/DualSenseClient.h"
#include "services/ExecutableResolver.h"
#include "services/QProcessRunner.h"

#include <QEventLoop>
#include <QTemporaryDir>
#include <QtTest>

using namespace sensepanel;

class TestProcessRunner : public QObject {
    Q_OBJECT

private:
    QString fakeCli() const { return QStringLiteral(SENSEPANEL_FAKE_CLI_PATH); }

    ProcessOutput runSync(QProcessRunner& runner, const QString& prog, const QStringList& args, int timeoutMs = 2000) {
        ProcessOutput captured;
        QEventLoop loop;
        runner.startProcess(prog, args, timeoutMs, [&](const ProcessOutput& out) {
            captured = out;
            loop.quit();
        });
        loop.exec();
        return captured;
    }

private slots:
    // T04: Literal args (no shell metacharacter interpretation)
    void testLiteralArgsNoShell() {
        qputenv("FAKE_CLI_MODE", "echo-args");
        QProcessRunner runner;
        const QStringList args{QStringLiteral("$(whoami)"), QStringLiteral("; echo injected"), QStringLiteral("a|b&c")};
        const auto out = runSync(runner, fakeCli(), args);
        qunsetenv("FAKE_CLI_MODE");

        QVERIFY(out.started);
        QCOMPARE(out.exitCode.value_or(-1), 0);
        QVERIFY(out.stdoutText.contains(QStringLiteral("ARG[0]=$(whoami)")));
        QVERIFY(out.stdoutText.contains(QStringLiteral("ARG[1]=; echo injected")));
        QVERIFY(out.stdoutText.contains(QStringLiteral("ARG[2]=a|b&c")));
    }

    void testStartFailureAndRelativePathRejected() {
        QProcessRunner runner;
        const auto rel = runSync(runner, QStringLiteral("dualsensectl"), {QStringLiteral("--version")});
        QVERIFY(!rel.started);

        const auto missing = runSync(runner, QStringLiteral("/nonexistent/sensepanel-missing-cli"), {QStringLiteral("--version")});
        QVERIFY(!missing.started);
    }

    void testTimeoutAndCancellation() {
        qputenv("FAKE_CLI_SLEEP_MS", "1500");
        QProcessRunner runner;
        const auto timedOut = runSync(runner, fakeCli(), {QStringLiteral("--version")}, 200);
        QVERIFY(timedOut.timedOut);
        QCOMPARE(runner.activeProcessCount(), 0);

        // Explicit cancellation
        ProcessOutput cancelOut;
        QEventLoop loop;
        const quint64 id = runner.startProcess(fakeCli(), {QStringLiteral("--version")}, 3000, [&](const ProcessOutput& o) {
            cancelOut = o;
            loop.quit();
        });
        QTimer::singleShot(100, &runner, [&]() { runner.cancel(id); });
        loop.exec();
        qunsetenv("FAKE_CLI_SLEEP_MS");

        QVERIFY(cancelOut.cancelled);
        QCOMPARE(runner.activeProcessCount(), 0);
    }

    void testOutputOverflowCapped() {
        qputenv("FAKE_CLI_FLOOD_BYTES", "400000"); // > 256 KiB cap
        QProcessRunner runner;
        const auto out = runSync(runner, fakeCli(), {QStringLiteral("--version")}, 3000);
        qunsetenv("FAKE_CLI_FLOOD_BYTES");

        QVERIFY(out.outputOverflow);
        QVERIFY(out.stdoutText.toUtf8().size() <= QProcessRunner::kMaxOutputBytes);
        QCOMPARE(runner.activeProcessCount(), 0);
    }

    void testExitZeroStderrAndNonZeroViaClient() {
        QProcessRunner runner;
        DualSenseClient client(&runner);
        client.setExecutablePath(fakeCli(), false);

        // Probe 0.7.0 capabilities first
        {
            QEventLoop loop;
            DeviceCapabilities probed;
            client.probeCapabilities([&](const DeviceCapabilities& c) {
                probed = c;
                loop.quit();
            });
            loop.exec();
            QVERIFY(probed.cliVersionVerified);
            QVERIFY(!probed.readOnlyFallback);
        }

        DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};

        // Exit 0 with stderr error -> HardwareError
        qputenv("FAKE_CLI_MODE", "exit-zero-stderr");
        {
            QEventLoop loop;
            CliResult res;
            client.enqueue(CommandBuilder::makeLightbarStateRequest(key, 1, true), [&](const CliResult& r) {
                res = r;
                loop.quit();
            });
            loop.exec();
            QCOMPARE(res.status, CliStatus::HardwareError);
            QCOMPARE(res.exitCode.value_or(-1), 0);
        }

        // Permission denied
        qputenv("FAKE_CLI_MODE", "permission-denied");
        {
            QEventLoop loop;
            CliResult res;
            client.enqueue(CommandBuilder::makeBatteryRequest(key, 1), [&](const CliResult& r) {
                res = r;
                loop.quit();
            });
            loop.exec();
            QCOMPARE(res.status, CliStatus::PermissionDenied);
        }

        // T06: Unknown CLI version enters read-only fallback
        qputenv("FAKE_CLI_MODE", "unknown-version");
        {
            QEventLoop loop;
            DeviceCapabilities probed;
            client.probeCapabilities([&](const DeviceCapabilities& c) {
                probed = c;
                loop.quit();
            });
            loop.exec();
            QVERIFY(!probed.cliVersionVerified);
            QVERIFY(probed.readOnlyFallback);

            CliResult writeRes;
            QEventLoop loop2;
            client.enqueue(CommandBuilder::makeLightbarStateRequest(key, 1, true), [&](const CliResult& r) {
                writeRes = r;
                loop2.quit();
            });
            loop2.exec();
            QCOMPARE(writeRes.status, CliStatus::Unsupported);
        }
        qunsetenv("FAKE_CLI_MODE");
    }

    void testExecutableResolverSecurity() {
        // Reject relative / missing paths
        QVERIFY(!ExecutableResolver::validateCandidate(QStringLiteral("./dualsensectl")).found);
        QVERIFY(!ExecutableResolver::resolveDualSenseCtl({}, {QStringLiteral("/nonexistent-dir-sensepanel")}).found);

        // Reject world-writable binary
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString script = dir.filePath(QStringLiteral("evil_cli"));
        QFile f(script);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\necho 0.7.0\n");
        f.close();
        f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner | QFileDevice::WriteOther);
        QVERIFY(!ExecutableResolver::validateCandidate(script).found);
    }
};

QTEST_MAIN(TestProcessRunner)
#include "test_process_runner.moc"
