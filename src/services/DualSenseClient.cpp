#include "services/DualSenseClient.h"
#include "domain/Validators.h"
#include "services/CliParser.h"
#include "services/CommandBuilder.h"

#include <QTimer>
#include <algorithm>

namespace sensepanel {

DualSenseClient::DualSenseClient(IProcessRunner* runner, QObject* parent)
    : QObject(parent), m_runner(runner) {}

void DualSenseClient::setExecutablePath(const QString& canonicalPath, bool trustedLocation) {
    m_executablePath = canonicalPath;
    m_trustedLocation = trustedLocation;
    m_capabilities.cliPath = canonicalPath;
    m_capabilities.cliTrustedLocation = trustedLocation;
}

void DualSenseClient::setCapabilities(const DeviceCapabilities& caps) {
    m_capabilities = caps;
    emit capabilitiesUpdated(m_capabilities);
}

void DualSenseClient::probeCapabilities(std::function<void(const DeviceCapabilities&)> callback) {
    if (m_executablePath.isEmpty()) {
        DeviceCapabilities empty;
        empty.listAndRead = CapabilityState::Unsupported;
        m_capabilities = empty;
        emit capabilitiesUpdated(m_capabilities);
        if (callback) callback(m_capabilities);
        return;
    }

    enqueue(CommandBuilder::makeVersionRequest(), [this, callback](const CliResult& verRes) {
        const QString ver = (verRes.status == CliStatus::Success)
            ? CliParser::parseVersion(verRes.stdoutText, verRes.stderrText, verRes.exitCode.value_or(-1))
            : QString();

        enqueue(CommandBuilder::makeHelpRequest(), [this, ver, callback](const CliResult& helpRes) {
            const QString helpText = (helpRes.status == CliStatus::Success) ? helpRes.stdoutText : QString();
            m_capabilities = CliParser::evaluateCapabilities(m_executablePath, m_trustedLocation, ver, helpText);
            emit capabilitiesUpdated(m_capabilities);
            if (callback) callback(m_capabilities);
        }, true);
    }, true);
}

quint64 DualSenseClient::currentEpoch(const DeviceKey& key) const {
    return m_epochs.value(key.stableId(), 1);
}

quint64 DualSenseClient::bumpEpoch(const DeviceKey& key) {
    const quint64 next = currentEpoch(key) + 1;
    m_epochs.insert(key.stableId(), next);
    return next;
}

int DualSenseClient::recommendedBackoffMs(int baseIntervalMs) const {
    if (m_consecutiveFailures <= 0) {
        return qMax(1000, baseIntervalMs);
    }
    const int factor = 1 << qMin(m_consecutiveFailures, 4);
    return qMin(30000, qMax(1000, baseIntervalMs) * factor);
}

quint64 DualSenseClient::enqueue(CliRequest request, CliCallback callback, bool highPriority) {
    request.sequence = m_nextSequence++;
    if (request.target.has_value() && request.epoch == 0) {
        request.epoch = currentEpoch(*request.target);
    }

    // Coalesce duplicate pending requests (e.g., periodic poll or live preview)
    if (!request.coalesceKey.isEmpty()) {
        for (int i = m_queue.size() - 1; i >= 0; --i) {
            if (m_queue[i].request.coalesceKey == request.coalesceKey) {
                QueuedItem dropped = std::move(m_queue[i]);
                m_queue.removeAt(i);
                if (dropped.callback) {
                    CliResult cancelled;
                    cancelled.status = CliStatus::Cancelled;
                    cancelled.operation = dropped.request.operation;
                    cancelled.target = dropped.request.target;
                    cancelled.epoch = dropped.request.epoch;
                    cancelled.sequence = dropped.request.sequence;
                    cancelled.message = QStringLiteral("Superseded by newer request.");
                    dropped.callback(cancelled);
                }
            }
        }
    }

    // Bound queue size (drop oldest low-priority item if full)
    while (m_queue.size() >= kMaxPendingQueue) {
        int dropIdx = -1;
        for (int i = 0; i < m_queue.size(); ++i) {
            if (!m_queue[i].highPriority) {
                dropIdx = i;
                break;
            }
        }
        if (dropIdx < 0) dropIdx = 0;
        QueuedItem dropped = std::move(m_queue[dropIdx]);
        m_queue.removeAt(dropIdx);
        if (dropped.callback) {
            CliResult cancelled;
            cancelled.status = CliStatus::Cancelled;
            cancelled.operation = dropped.request.operation;
            cancelled.target = dropped.request.target;
            cancelled.epoch = dropped.request.epoch;
            cancelled.sequence = dropped.request.sequence;
            cancelled.message = QStringLiteral("Queue capacity exceeded.");
            dropped.callback(cancelled);
        }
    }

    QueuedItem item;
    item.request = request;
    item.callback = std::move(callback);
    item.highPriority = highPriority || !isReadOnlyOperation(request.operation);

    if (item.highPriority) {
        // Insert after existing high-priority items, before background polls
        int insertPos = 0;
        while (insertPos < m_queue.size() && m_queue[insertPos].highPriority) {
            ++insertPos;
        }
        m_queue.insert(insertPos, std::move(item));
    } else {
        m_queue.push_back(std::move(item));
    }

    pumpQueue();
    return request.sequence;
}

void DualSenseClient::cancelForDevice(const DeviceKey& key, bool markInFlightUncertain) {
    bumpEpoch(key);

    for (int i = m_queue.size() - 1; i >= 0; --i) {
        if (m_queue[i].request.target.has_value() && *m_queue[i].request.target == key) {
            QueuedItem dropped = std::move(m_queue[i]);
            m_queue.removeAt(i);
            if (dropped.callback) {
                CliResult res;
                res.status = CliStatus::Cancelled;
                res.operation = dropped.request.operation;
                res.target = dropped.request.target;
                res.epoch = dropped.request.epoch;
                res.sequence = dropped.request.sequence;
                res.message = QStringLiteral("Cancelled due to device disconnect or target switch.");
                dropped.callback(res);
            }
        }
    }

    if (m_inFlight.has_value() && m_inFlight->request.target.has_value() && *m_inFlight->request.target == key) {
        if (markInFlightUncertain && !isReadOnlyOperation(m_inFlight->request.operation)) {
            m_inFlight->inFlightMarkedUncertain = true;
        }
        if (m_runner && m_inFlight->runId != 0) {
            m_runner->cancel(m_inFlight->runId);
        }
    }
}

void DualSenseClient::cancelAll() {
    auto pending = std::move(m_queue);
    m_queue.clear();
    for (auto& item : pending) {
        if (item.callback) {
            CliResult res;
            res.status = CliStatus::Cancelled;
            res.operation = item.request.operation;
            res.target = item.request.target;
            res.epoch = item.request.epoch;
            res.sequence = item.request.sequence;
            res.message = QStringLiteral("Cancelled.");
            item.callback(res);
        }
    }
    if (m_inFlight.has_value() && m_runner && m_inFlight->runId != 0) {
        m_runner->cancel(m_inFlight->runId);
    }
}

void DualSenseClient::pumpQueue() {
    if (m_inFlight.has_value() || m_queue.isEmpty()) {
        return;
    }

    QueuedItem item = std::move(m_queue.first());
    m_queue.removeFirst();

    // Check stale epoch before launching
    if (item.request.target.has_value()) {
        const quint64 latestEpoch = currentEpoch(*item.request.target);
        if (item.request.epoch != 0 && item.request.epoch < latestEpoch) {
            CliResult stale;
            stale.status = CliStatus::Cancelled;
            stale.operation = item.request.operation;
            stale.target = item.request.target;
            stale.epoch = item.request.epoch;
            stale.sequence = item.request.sequence;
            stale.message = QStringLiteral("Discarded stale request for outdated connection epoch.");
            completeItem(std::move(item), stale);
            QTimer::singleShot(0, this, &DualSenseClient::pumpQueue);
            return;
        }
    }

    // Validate & build exact typed argv
    CommandBuilder::BuildContext ctx;
    ctx.monoHeadphoneSupported = (m_capabilities.monoHeadphone == CapabilityState::Available);
    ctx.readOnlyFallback = m_capabilities.readOnlyFallback;

    const BuiltCommand built = CommandBuilder::build(item.request, ctx);
    if (!built.ok) {
        CliResult err;
        err.status = built.errorStatus;
        err.operation = item.request.operation;
        err.target = item.request.target;
        err.epoch = item.request.epoch;
        err.sequence = item.request.sequence;
        err.message = built.error;
        completeItem(std::move(item), err);
        QTimer::singleShot(0, this, &DualSenseClient::pumpQueue);
        return;
    }

    if (!m_runner || (m_runner->isRealProcessRunner() && m_executablePath.isEmpty())) {
        CliResult err;
        err.status = CliStatus::ProcessError;
        err.operation = item.request.operation;
        err.target = item.request.target;
        err.epoch = item.request.epoch;
        err.sequence = item.request.sequence;
        err.message = QStringLiteral("dualsensectl executable is not available.");
        completeItem(std::move(item), err);
        QTimer::singleShot(0, this, &DualSenseClient::pumpQueue);
        return;
    }

    m_inFlight = std::move(item);
    emit busyChanged();

    const QString program = m_runner->isRealProcessRunner()
        ? m_executablePath
        : QStringLiteral("/demo/dualsensectl");

    const QStringList args = built.args;
    const QString buildWarn = built.warning;
    const quint64 seq = m_inFlight->request.sequence;

    m_inFlight->runId = m_runner->startProcess(
        program,
        args,
        m_inFlight->request.timeoutMs,
        [this, seq, args, buildWarn](const ProcessOutput& proc) {
            if (!m_inFlight.has_value() || m_inFlight->request.sequence != seq) {
                return;
            }
            QueuedItem finished = std::move(*m_inFlight);
            m_inFlight.reset();
            emit busyChanged();

            CliResult res;
            res.operation = finished.request.operation;
            res.target = finished.request.target;
            res.stdoutText = proc.stdoutText;
            res.stderrText = proc.stderrText;
            res.exitCode = proc.exitCode;
            res.elapsedMs = proc.elapsedMs;
            res.epoch = finished.request.epoch;
            res.sequence = finished.request.sequence;
            res.executedArgs = args;
            res.warning = buildWarn;

            // Check if epoch became stale while in flight
            const bool staleEpoch = finished.request.target.has_value() &&
                                    finished.request.epoch != 0 &&
                                    finished.request.epoch < currentEpoch(*finished.request.target);

            if (proc.cancelled || staleEpoch) {
                res.status = CliStatus::Cancelled;
                res.message = finished.inFlightMarkedUncertain
                    ? QStringLiteral("Device disconnected during write; hardware state is uncertain.")
                    : QStringLiteral("Request cancelled or superseded by newer epoch.");
            } else if (proc.timedOut) {
                res.status = CliStatus::Timeout;
                res.message = proc.errorString.isEmpty() ? QStringLiteral("CLI request timed out.") : proc.errorString;
                ++m_consecutiveFailures;
            } else if (proc.outputOverflow) {
                res.status = CliStatus::ProcessError;
                res.message = QStringLiteral("CLI output exceeded safety cap.");
                ++m_consecutiveFailures;
            } else if (!proc.started || proc.crashed || !proc.exitCode.has_value()) {
                res.status = CliStatus::ProcessError;
                res.message = proc.errorString.isEmpty() ? QStringLiteral("CLI process error.") : proc.errorString;
                ++m_consecutiveFailures;
            } else if (isReadOnlyOperation(finished.request.operation)) {
                if (finished.request.operation == CliOperation::Help ||
                    finished.request.operation == CliOperation::Version) {
                    res.status = (*proc.exitCode == 0) ? CliStatus::Success : CliStatus::ProcessError;
                } else if (finished.request.operation == CliOperation::List) {
                    const auto parsed = CliParser::parseList(proc.stdoutText, proc.stderrText, *proc.exitCode);
                    res.status = parsed.status;
                    res.message = parsed.message;
                } else if (finished.request.operation == CliOperation::Battery) {
                    const auto parsed = CliParser::parseBattery(proc.stdoutText, proc.stderrText, *proc.exitCode);
                    res.status = parsed.status;
                    res.message = parsed.message;
                } else if (finished.request.operation == CliOperation::Info) {
                    const auto parsed = CliParser::parseInfo(proc.stdoutText, proc.stderrText, *proc.exitCode);
                    res.status = parsed.status;
                    res.message = parsed.message;
                }
                if (res.status == CliStatus::Success || res.status == CliStatus::NoDevice) {
                    m_consecutiveFailures = 0;
                } else {
                    ++m_consecutiveFailures;
                }
            } else {
                res = CliParser::classifyWrite(finished.request, proc.stdoutText, proc.stderrText, *proc.exitCode, proc.elapsedMs, args);
                if (res.warning.isEmpty() && !buildWarn.isEmpty()) {
                    res.warning = buildWarn;
                }
                if (res.status == CliStatus::SentUnverified) {
                    m_consecutiveFailures = 0;
                }
            }

            emit diagnosticEntry(Validators::redactSensitiveText(
                QStringLiteral("[%1] %2 (%3 ms) -> %4")
                    .arg(cliStatusToString(res.status), args.join(QChar(' ')), QString::number(res.elapsedMs), res.message)));

            completeItem(std::move(finished), res);
            pumpQueue();
        });
}

void DualSenseClient::completeItem(QueuedItem item, const CliResult& result) {
    if (item.callback) {
        auto cb = std::move(item.callback);
        QTimer::singleShot(0, this, [cb = std::move(cb), result]() {
            cb(result);
        });
    }
}

} // namespace sensepanel
