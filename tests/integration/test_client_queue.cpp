#include "services/CommandBuilder.h"
#include "services/DualSenseClient.h"
#include "services/FakeProcessRunner.h"

#include <QEventLoop>
#include <QtTest>

using namespace sensepanel;

class TestClientQueue : public QObject {
    Q_OBJECT

private slots:
    // T05: Serialization, priority, coalescing, backoff, stale epoch discard, 100 connect/disconnect cycles
    void testCoalescingAndPriority() {
        FakeProcessRunner fake;
        fake.setLatencyMs(20);
        DualSenseClient client(&fake);

        DeviceCapabilities caps;
        caps.cliVersionVerified = true;
        caps.readOnlyFallback = false;
        client.setCapabilities(caps);

        DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};

        QVector<CliStatus> statuses;
        QVector<CliOperation> completedOps;
        int remaining = 4;
        QEventLoop loop;
        auto onDone = [&](const CliResult& r) {
            statuses.push_back(r.status);
            completedOps.push_back(r.operation);
            if (--remaining == 0) loop.quit();
        };

        // First starts immediately
        client.enqueue(CommandBuilder::makeListRequest(), onDone, false);
        // Two coalesced battery polls -> first should be cancelled/superseded
        client.enqueue(CommandBuilder::makeBatteryRequest(key, 1), onDone, false);
        client.enqueue(CommandBuilder::makeBatteryRequest(key, 1), onDone, false);
        // High-priority write jumps ahead of pending battery poll
        client.enqueue(CommandBuilder::makeLightbarStateRequest(key, 1, true), onDone, true);

        loop.exec();

        QCOMPARE(statuses.count(CliStatus::Cancelled), 1);
        QVERIFY(statuses.contains(CliStatus::SentUnverified));
        // High-priority lightbar write runs before the coalesced battery poll
        const int writeIdx = completedOps.indexOf(CliOperation::LightbarState);
        const int lastBatIdx = completedOps.lastIndexOf(CliOperation::Battery);
        QVERIFY(writeIdx >= 0 && lastBatIdx >= 0 && writeIdx < lastBatIdx);
    }

    void testStaleEpochAndDisconnectCancelsPendingWrites() {
        FakeProcessRunner fake;
        fake.setLatencyMs(40);
        DualSenseClient client(&fake);

        DeviceCapabilities caps;
        caps.cliVersionVerified = true;
        client.setCapabilities(caps);

        DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};
        const quint64 epoch1 = client.currentEpoch(key);

        QVector<CliResult> results;
        int expected = 2;
        QEventLoop loop;
        auto cb = [&](const CliResult& r) {
            results.push_back(r);
            if (--expected == 0) loop.quit();
        };

        client.enqueue(CommandBuilder::makeLightbarStateRequest(key, epoch1, true), cb, true);
        client.enqueue(CommandBuilder::makeLightbarRgbRequest(key, epoch1, 0, 112, 255), cb, true);

        // Simulate disconnect immediately
        client.cancelForDevice(key, true);
        loop.exec();

        QCOMPARE(results.size(), 2);
        for (const auto& r : results) {
            QCOMPARE(r.status, CliStatus::Cancelled);
        }
        QVERIFY(client.currentEpoch(key) > epoch1);
    }

    void testBackoffAnd100ConnectDisconnectCycles() {
        FakeProcessRunner fake;
        fake.setLatencyMs(0);
        DualSenseClient client(&fake);

        DeviceCapabilities caps;
        caps.cliVersionVerified = true;
        client.setCapabilities(caps);

        DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};

        // Trigger repeated failures -> backoff grows and caps at 30s
        fake.setScenario(FakeProcessRunner::DemoScenario::PermissionDenied);
        for (int i = 0; i < 5; ++i) {
            QEventLoop loop;
            client.enqueue(CommandBuilder::makeBatteryRequest(key, client.currentEpoch(key)), [&](const CliResult&) {
                loop.quit();
            });
            loop.exec();
        }
        QVERIFY(client.consecutiveFailures() >= 5);
        QCOMPARE(client.recommendedBackoffMs(5000), 30000);

        // 100 simulated connect/disconnect cycles with no crashes or leaks
        fake.setScenario(FakeProcessRunner::DemoScenario::ConnectedDual);
        for (int cycle = 0; cycle < 100; ++cycle) {
            const quint64 ep = client.bumpEpoch(key);
            QEventLoop loop;
            CliResult res;
            client.enqueue(CommandBuilder::makeBatteryRequest(key, ep), [&](const CliResult& r) {
                res = r;
                loop.quit();
            });
            if (cycle % 2 == 1) {
                client.cancelForDevice(key, true);
            }
            loop.exec();
            if (cycle % 2 == 0) {
                QCOMPARE(res.status, CliStatus::Success);
            } else {
                QCOMPARE(res.status, CliStatus::Cancelled);
            }
        }
        QCOMPARE(client.pendingCount(), 0);
        QVERIFY(!client.isBusy());
    }
};

QTEST_MAIN(TestClientQueue)
#include "test_client_queue.moc"
