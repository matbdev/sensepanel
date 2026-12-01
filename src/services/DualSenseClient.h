#pragma once

#include "domain/Types.h"
#include "services/IProcessRunner.h"

#include <QHash>
#include <QObject>
#include <QVector>
#include <functional>

namespace sensepanel {

using CliCallback = std::function<void(const CliResult&)>;

class DualSenseClient : public QObject {
    Q_OBJECT
public:
    static constexpr int kMaxPendingQueue = 64;

    explicit DualSenseClient(IProcessRunner* runner, QObject* parent = nullptr);

    void setExecutablePath(const QString& canonicalPath, bool trustedLocation);
    QString executablePath() const { return m_executablePath; }
    bool isTrustedLocation() const { return m_trustedLocation; }

    void setCapabilities(const DeviceCapabilities& caps);
    const DeviceCapabilities& capabilities() const { return m_capabilities; }

    void probeCapabilities(std::function<void(const DeviceCapabilities&)> callback = nullptr);

    quint64 enqueue(CliRequest request, CliCallback callback, bool highPriority = false);
    void cancelForDevice(const DeviceKey& key, bool markInFlightUncertain = true);
    void cancelAll();

    quint64 currentEpoch(const DeviceKey& key) const;
    quint64 bumpEpoch(const DeviceKey& key);

    int pendingCount() const { return m_queue.size(); }
    bool isBusy() const { return m_inFlight.has_value(); }
    int consecutiveFailures() const { return m_consecutiveFailures; }
    int recommendedBackoffMs(int baseIntervalMs) const;

signals:
    void busyChanged();
    void capabilitiesUpdated(const DeviceCapabilities& caps);
    void diagnosticEntry(const QString& summary);

private:
    struct QueuedItem {
        CliRequest request;
        CliCallback callback;
        bool highPriority = false;
        quint64 runId = 0;
        bool inFlightMarkedUncertain = false;
    };

    void pumpQueue();
    void completeItem(QueuedItem item, const CliResult& result);

    IProcessRunner* m_runner = nullptr;
    QString m_executablePath;
    bool m_trustedLocation = false;
    DeviceCapabilities m_capabilities;

    quint64 m_nextSequence = 1;
    QHash<QString, quint64> m_epochs;
    QVector<QueuedItem> m_queue;
    std::optional<QueuedItem> m_inFlight;
    int m_consecutiveFailures = 0;
};

} // namespace sensepanel
