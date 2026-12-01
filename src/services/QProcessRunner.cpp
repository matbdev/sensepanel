#include "services/QProcessRunner.h"

#include <QDir>
#include <QProcessEnvironment>

namespace sensepanel {

QProcessRunner::QProcessRunner(QObject* parent)
    : IProcessRunner(parent) {}

QProcessRunner::~QProcessRunner() {
    // Ensure zero orphaned child processes on shutdown
    const auto ids = m_runs.keys();
    for (quint64 id : ids) {
        ActiveRun* run = m_runs.take(id);
        if (!run) continue;
        run->cancelled = true;
        run->finished = true;
        if (run->watchdog) {
            run->watchdog->stop();
            run->watchdog->deleteLater();
        }
        if (run->process) {
            run->process->disconnect(this);
            if (run->process->state() != QProcess::NotRunning) {
                run->process->terminate();
                if (!run->process->waitForFinished(300)) {
                    run->process->kill();
                    run->process->waitForFinished(300);
                }
            }
            delete run->process;
        }
        delete run;
    }
}

QProcessEnvironment QProcessRunner::sanitizedEnvironment() {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    // Remove potentially dangerous dynamic loader / shell environment variables
    const QStringList stripped = {
        QStringLiteral("LD_PRELOAD"),
        QStringLiteral("LD_LIBRARY_PATH"),
        QStringLiteral("LD_AUDIT"),
        QStringLiteral("BASH_ENV"),
        QStringLiteral("ENV"),
        QStringLiteral("IFS"),
        QStringLiteral("CDPATH"),
        QStringLiteral("GCONV_PATH")
    };
    for (const QString& key : stripped) {
        env.remove(key);
    }
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    env.insert(QStringLiteral("LANG"), QStringLiteral("C"));
    return env;
}

quint64 QProcessRunner::startProcess(const QString& program,
                                     const QStringList& args,
                                     int timeoutMs,
                                     ProcessCallback callback) {
    const quint64 runId = m_nextId++;

    if (program.isEmpty() || !QDir::isAbsolutePath(program)) {
        ProcessOutput out;
        out.started = false;
        out.errorString = QStringLiteral("Refusing non-absolute executable path.");
        if (callback) {
            QTimer::singleShot(0, this, [cb = std::move(callback), out]() { cb(out); });
        }
        return runId;
    }

    auto* run = new ActiveRun();
    run->id = runId;
    run->process = new QProcess(this);
    run->watchdog = new QTimer(this);
    run->watchdog->setSingleShot(true);
    run->callback = std::move(callback);
    run->elapsed.start();

    run->process->setProcessEnvironment(sanitizedEnvironment());
    run->process->setProgram(program);
    run->process->setArguments(args);
    run->process->setProcessChannelMode(QProcess::SeparateChannels);

    m_runs.insert(runId, run);

    connect(run->process, &QProcess::started, this, [this, runId]() {
        if (ActiveRun* r = m_runs.value(runId, nullptr)) {
            r->started = true;
        }
    });

    connect(run->process, &QProcess::readyReadStandardOutput, this, [this, runId]() {
        ActiveRun* r = m_runs.value(runId, nullptr);
        if (!r || r->finished) return;
        const QByteArray chunk = r->process->readAllStandardOutput();
        if (r->stdoutBuf.size() + chunk.size() > kMaxOutputBytes) {
            r->stdoutBuf.append(chunk.left(static_cast<int>(qMax<qint64>(0, kMaxOutputBytes - r->stdoutBuf.size()))));
            r->overflowed = true;
            r->process->kill();
        } else {
            r->stdoutBuf.append(chunk);
        }
    });

    connect(run->process, &QProcess::readyReadStandardError, this, [this, runId]() {
        ActiveRun* r = m_runs.value(runId, nullptr);
        if (!r || r->finished) return;
        const QByteArray chunk = r->process->readAllStandardError();
        if (r->stderrBuf.size() + chunk.size() > kMaxOutputBytes) {
            r->stderrBuf.append(chunk.left(static_cast<int>(qMax<qint64>(0, kMaxOutputBytes - r->stderrBuf.size()))));
            r->overflowed = true;
            r->process->kill();
        } else {
            r->stderrBuf.append(chunk);
        }
    });

    connect(run->process,
            QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this,
            [this, runId](int, QProcess::ExitStatus) {
                finalizeRun(runId, false);
            });

    connect(run->process, &QProcess::errorOccurred, this, [this, runId](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            finalizeRun(runId, true, err);
        }
    });

    connect(run->watchdog, &QTimer::timeout, this, [this, runId]() {
        ActiveRun* r = m_runs.value(runId, nullptr);
        if (!r || r->finished) return;
        r->timedOut = true;
        if (r->process->state() != QProcess::NotRunning) {
            r->process->kill();
        }
    });

    run->watchdog->start(qBound(100, timeoutMs, 30000));
    run->process->start(program, args, QIODevice::ReadOnly);
    return runId;
}

void QProcessRunner::cancel(quint64 runId) {
    ActiveRun* r = m_runs.value(runId, nullptr);
    if (!r || r->finished) return;
    r->cancelled = true;
    if (r->watchdog) {
        r->watchdog->stop();
    }
    if (r->process && r->process->state() != QProcess::NotRunning) {
        r->process->kill();
    } else {
        finalizeRun(runId, false);
    }
}

void QProcessRunner::cancelAll() {
    const auto ids = m_runs.keys();
    for (quint64 id : ids) {
        cancel(id);
    }
}

void QProcessRunner::finalizeRun(quint64 runId, bool fromError, QProcess::ProcessError procErr) {
    ActiveRun* r = m_runs.take(runId);
    if (!r || r->finished) {
        return;
    }
    r->finished = true;
    if (r->watchdog) {
        r->watchdog->stop();
        r->watchdog->deleteLater();
    }

    // Drain any remaining buffered bytes safely within cap
    if (r->process) {
        const QByteArray remOut = r->process->readAllStandardOutput();
        if (!remOut.isEmpty()) {
            if (r->stdoutBuf.size() + remOut.size() > kMaxOutputBytes) {
                r->stdoutBuf.append(remOut.left(static_cast<int>(qMax<qint64>(0, kMaxOutputBytes - r->stdoutBuf.size()))));
                r->overflowed = true;
            } else {
                r->stdoutBuf.append(remOut);
            }
        }
        const QByteArray remErr = r->process->readAllStandardError();
        if (!remErr.isEmpty()) {
            if (r->stderrBuf.size() + remErr.size() > kMaxOutputBytes) {
                r->stderrBuf.append(remErr.left(static_cast<int>(qMax<qint64>(0, kMaxOutputBytes - r->stderrBuf.size()))));
                r->overflowed = true;
            } else {
                r->stderrBuf.append(remErr);
            }
        }
    }

    ProcessOutput out;
    out.started = r->started && !fromError;
    out.cancelled = r->cancelled;
    out.timedOut = r->timedOut;
    out.outputOverflow = r->overflowed;
    out.elapsedMs = r->elapsed.elapsed();
    out.stdoutText = QString::fromUtf8(r->stdoutBuf);
    out.stderrText = QString::fromUtf8(r->stderrBuf);

    if (fromError) {
        out.errorString = r->process ? r->process->errorString() : QStringLiteral("Failed to start process");
        if (procErr == QProcess::FailedToStart && out.errorString.isEmpty()) {
            out.errorString = QStringLiteral("Executable failed to start.");
        }
    } else if (r->process) {
        out.crashed = (r->process->exitStatus() == QProcess::CrashExit) && !r->cancelled && !r->timedOut && !r->overflowed;
        out.exitCode = r->process->exitCode();
        if (out.timedOut) {
            out.errorString = QStringLiteral("CLI process timed out.");
        } else if (out.outputOverflow) {
            out.errorString = QStringLiteral("CLI output exceeded safety limit (256 KiB).");
        } else if (out.cancelled) {
            out.errorString = QStringLiteral("CLI operation cancelled.");
        } else if (out.crashed) {
            out.errorString = QStringLiteral("CLI process crashed.");
        }
    }

    ProcessCallback cb = std::move(r->callback);
    if (r->process) {
        r->process->disconnect(this);
        r->process->deleteLater();
    }
    delete r;

    if (cb) {
        cb(out);
    }
}

} // namespace sensepanel
