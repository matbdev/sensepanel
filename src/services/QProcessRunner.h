#pragma once

#include "services/IProcessRunner.h"

#include <QElapsedTimer>
#include <QHash>
#include <QProcess>
#include <QTimer>

namespace sensepanel {

class QProcessRunner final : public IProcessRunner {
    Q_OBJECT
public:
    static constexpr qint64 kMaxOutputBytes = 256 * 1024;

    explicit QProcessRunner(QObject* parent = nullptr);
    ~QProcessRunner() override;

    quint64 startProcess(const QString& program,
                         const QStringList& args,
                         int timeoutMs,
                         ProcessCallback callback) override;
    void cancel(quint64 runId) override;
    void cancelAll() override;
    bool isRealProcessRunner() const override { return true; }

    static QProcessEnvironment sanitizedEnvironment();
    int activeProcessCount() const { return m_runs.size(); }

private:
    struct ActiveRun {
        quint64 id = 0;
        QProcess* process = nullptr;
        QTimer* watchdog = nullptr;
        QElapsedTimer elapsed;
        QByteArray stdoutBuf;
        QByteArray stderrBuf;
        bool started = false;
        bool cancelled = false;
        bool timedOut = false;
        bool overflowed = false;
        bool finished = false;
        ProcessCallback callback;
    };

    void finalizeRun(quint64 runId, bool fromError, QProcess::ProcessError procErr = QProcess::UnknownError);

    quint64 m_nextId = 1;
    QHash<quint64, ActiveRun*> m_runs;
};

} // namespace sensepanel
