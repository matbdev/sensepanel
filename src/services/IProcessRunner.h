#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>
#include <optional>

namespace sensepanel {

struct ProcessOutput {
    bool started = false;
    bool cancelled = false;
    bool timedOut = false;
    bool outputOverflow = false;
    bool crashed = false;
    std::optional<int> exitCode;
    QString stdoutText;
    QString stderrText;
    QString errorString;
    qint64 elapsedMs = 0;
};

using ProcessCallback = std::function<void(const ProcessOutput&)>;

class IProcessRunner : public QObject {
    Q_OBJECT
public:
    explicit IProcessRunner(QObject* parent = nullptr) : QObject(parent) {}
    ~IProcessRunner() override = default;

    virtual quint64 startProcess(const QString& program,
                                 const QStringList& args,
                                 int timeoutMs,
                                 ProcessCallback callback) = 0;
    virtual void cancel(quint64 runId) = 0;
    virtual void cancelAll() = 0;
    virtual bool isRealProcessRunner() const = 0;
};

} // namespace sensepanel
