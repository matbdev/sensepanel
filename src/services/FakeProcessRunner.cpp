#include "services/FakeProcessRunner.h"

#include <QTimer>

namespace sensepanel {

namespace {
const QString kDemoHelpText = QStringLiteral(
    "Usage: dualsensectl [options] command [ARGS]\n"
    "Options:\n"
    "  -l  List available devices\n"
    "  -d DEVICE_SERIAL_NUMBER\n"
    "  -h --help\n"
    "  -v --version\n"
    "Commands:\n"
    "  power-off\n"
    "  battery\n"
    "  info\n"
    "  lightbar STATE\n"
    "  lightbar RED GREEN BLUE [BRIGHTNESS]\n"
    "  led-brightness NUMBER\n"
    "  player-leds NUMBER [instant]\n"
    "  microphone STATE\n"
    "  microphone-led STATE\n"
    "  microphone-mode STATE\n"
    "  microphone-volume VOLUME\n"
    "  speaker STATE\n"
    "  volume VOLUME\n"
    "  attenuation RUMBLE TRIGGER\n"
    "  trigger TRIGGER off\n");
} // namespace

FakeProcessRunner::FakeProcessRunner(QObject* parent)
    : IProcessRunner(parent) {
    m_batteries.insert(QStringLiteral("00:11:22:33:44:55"), {85, QStringLiteral("discharging")});
    m_batteries.insert(QStringLiteral("66:77:88:99:AA:BB"), {95, QStringLiteral("charging")});
}

void FakeProcessRunner::setScenario(DemoScenario scenario) {
    m_scenario = scenario;
}

void FakeProcessRunner::setSimulatedBattery(const QString& serial, int percent, const QString& status) {
    m_batteries.insert(serial.trimmed().toUpper(), {percent, status});
}

void FakeProcessRunner::setCustomHandler(std::function<ProcessOutput(const QString&, const QStringList&)> handler) {
    m_customHandler = std::move(handler);
}

quint64 FakeProcessRunner::startProcess(const QString& program,
                                        const QStringList& args,
                                        int timeoutMs,
                                        ProcessCallback callback) {
    const quint64 id = m_nextId++;
    m_recordedCalls.push_back(args);

    const int delay = m_latencyMs;
    if (delay > timeoutMs) {
        QTimer::singleShot(timeoutMs, this, [this, id, timeoutMs, cb = std::move(callback)]() {
            if (m_cancelled.remove(id)) {
                ProcessOutput c;
                c.started = true;
                c.cancelled = true;
                c.errorString = QStringLiteral("Cancelled");
                if (cb) cb(c);
                return;
            }
            ProcessOutput out;
            out.started = true;
            out.timedOut = true;
            out.elapsedMs = timeoutMs;
            out.errorString = QStringLiteral("Simulated timeout.");
            if (cb) cb(out);
        });
        return id;
    }

    QTimer::singleShot(delay, this, [this, id, program, args, delay, cb = std::move(callback)]() {
        if (m_cancelled.remove(id)) {
            ProcessOutput c;
            c.started = true;
            c.cancelled = true;
            c.elapsedMs = delay;
            c.errorString = QStringLiteral("Cancelled");
            if (cb) cb(c);
            return;
        }
        ProcessOutput out = m_customHandler ? m_customHandler(program, args) : buildResponse(program, args);
        out.elapsedMs = delay;
        if (cb) cb(out);
    });
    return id;
}

void FakeProcessRunner::cancel(quint64 runId) {
    m_cancelled.insert(runId);
}

void FakeProcessRunner::cancelAll() {
    // Mark all pending IDs up to current
    for (quint64 i = 1; i < m_nextId; ++i) {
        m_cancelled.insert(i);
    }
}

ProcessOutput FakeProcessRunner::buildResponse(const QString&, const QStringList& args) {
    ProcessOutput out;
    out.started = true;
    out.exitCode = 0;

    if (args == QStringList{QStringLiteral("--version")} || args == QStringList{QStringLiteral("-v")}) {
        out.stdoutText = (m_scenario == DemoScenario::UnknownCliVersion)
            ? QStringLiteral("9.9.9-unknown\n")
            : QStringLiteral("0.7.0\n");
        return out;
    }

    if (args == QStringList{QStringLiteral("--help")} || args == QStringList{QStringLiteral("-h")}) {
        out.stdoutText = kDemoHelpText;
        return out;
    }

    if (args == QStringList{QStringLiteral("-l")}) {
        if (m_scenario == DemoScenario::Disconnected) {
            out.exitCode = 1;
            out.stderrText = QStringLiteral("No devices found\n");
            return out;
        }
        if (m_scenario == DemoScenario::AmbiguousDuplicate) {
            out.stdoutText = QStringLiteral(
                "Devices:\n"
                " 00:11:22:33:44:55 (Bluetooth)\n"
                " 00:11:22:33:44:55 (USB)\n");
            return out;
        }
        out.stdoutText = QStringLiteral(
            "Devices:\n"
            " 00:11:22:33:44:55 (Bluetooth)\n"
            " 66:77:88:99:AA:BB (USB)\n");
        return out;
    }

    if (args.size() >= 3 && args[0] == QStringLiteral("-d")) {
        const QString serial = args[1].toUpper();
        const QString cmd = args[2];

        if (m_scenario == DemoScenario::Disconnected) {
            out.exitCode = 1;
            out.stderrText = QStringLiteral("No devices found\n");
            return out;
        }
        if (m_scenario == DemoScenario::PermissionDenied) {
            out.exitCode = 1;
            out.stderrText = QStringLiteral("Failed to open device: Permission denied\n");
            return out;
        }

        if (cmd == QStringLiteral("battery")) {
            const auto entry = m_batteries.value(serial, {85, QStringLiteral("discharging")});
            out.stdoutText = QStringLiteral("%1 %2\n").arg(entry.first).arg(entry.second);
            return out;
        }

        if (cmd == QStringLiteral("info")) {
            if (serial == QStringLiteral("66:77:88:99:AA:BB")) {
                out.stdoutText = QStringLiteral(
                    "Hardware: 0x054c0ce6\n"
                    "Build date: May 14 2025 09:30:00\n"
                    "Firmware: 0x00010204 (type 1)\n"
                    "Fw version: 1 2 4\n"
                    "Sw series: 1\n"
                    "Update version: 0402\n");
            } else {
                out.stdoutText = QStringLiteral(
                    "Hardware: 0x054c0ce6\n"
                    "Build date: Jan 01 2026 12:00:00\n"
                    "Firmware: 0x00010203 (type 1)\n"
                    "Fw version: 1 2 3\n"
                    "Sw series: 1\n"
                    "Update version: 0307\n");
            }
            return out;
        }

        // Write commands
        if (m_scenario == DemoScenario::WriteZeroStderrError) {
            out.exitCode = 0;
            out.stderrText = QStringLiteral("Error: write failed\n");
            return out;
        }

        if (cmd == QStringLiteral("power-off")) {
            // Simulate device turning off
            return out;
        }

        // Default successful write (no readback)
        return out;
    }

    out.exitCode = 1;
    out.stderrText = QStringLiteral("Unknown command\n");
    return out;
}

} // namespace sensepanel
