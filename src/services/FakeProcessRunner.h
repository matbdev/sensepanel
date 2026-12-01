#pragma once

#include "services/IProcessRunner.h"

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QVector>

namespace sensepanel {

class FakeProcessRunner final : public IProcessRunner {
    Q_OBJECT
public:
    enum class DemoScenario {
        ConnectedDual = 0,     // 2 synthetic devices: BT (85% discharging) + USB (95% charging)
        Disconnected,          // No devices found
        PermissionDenied,      // HID permission denied on reads/writes
        AmbiguousDuplicate,    // Same serial on both USB and BT
        WriteZeroStderrError,  // Exit 0 with stderr error on writes
        UnknownCliVersion      // Unknown version -> read-only fallback
    };

    explicit FakeProcessRunner(QObject* parent = nullptr);

    quint64 startProcess(const QString& program,
                         const QStringList& args,
                         int timeoutMs,
                         ProcessCallback callback) override;
    void cancel(quint64 runId) override;
    void cancelAll() override;
    bool isRealProcessRunner() const override { return false; }

    void setScenario(DemoScenario scenario);
    DemoScenario scenario() const { return m_scenario; }

    void setLatencyMs(int ms) { m_latencyMs = qMax(0, ms); }
    int latencyMs() const { return m_latencyMs; }

    void setSimulatedBattery(const QString& serial, int percent, const QString& status);
    void setCustomHandler(std::function<ProcessOutput(const QString&, const QStringList&)> handler);

    const QVector<QStringList>& recordedCalls() const { return m_recordedCalls; }
    void clearRecordedCalls() { m_recordedCalls.clear(); }

private:
    ProcessOutput buildResponse(const QString& program, const QStringList& args);

    DemoScenario m_scenario = DemoScenario::ConnectedDual;
    int m_latencyMs = 25;
    quint64 m_nextId = 1;
    QSet<quint64> m_cancelled;
    QHash<QString, QPair<int, QString>> m_batteries;
    QVector<QStringList> m_recordedCalls;
    std::function<ProcessOutput(const QString&, const QStringList&)> m_customHandler;
};

} // namespace sensepanel
