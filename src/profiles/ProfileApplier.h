#pragma once

#include "domain/Types.h"
#include "services/DualSenseClient.h"

#include <QObject>
#include <QStringList>
#include <QVector>
#include <functional>

namespace sensepanel {

struct ProfileApplyStep {
    QString label;
    CliRequest request;
};

struct ProfileApplyReport {
    bool completed = false;
    bool partial = false;
    bool cancelled = false;
    int appliedCount = 0;
    int totalCount = 0;
    QStringList appliedLabels;
    QString failedLabel;
    QString errorMessage;
    QStringList skippedLabels;
};

class ProfileApplier : public QObject {
    Q_OBJECT
public:
    explicit ProfileApplier(DualSenseClient* client, QObject* parent = nullptr);

    static QVector<ProfileApplyStep> planSteps(const ProfileRecord& profile,
                                               const DeviceKey& target,
                                               quint64 epoch,
                                               bool isAutoApply,
                                               bool allowMicAutoApply);

    static QStringList summarizeDiff(const ProfileRecord& profile, bool isAutoApply, bool allowMicAutoApply);

    void apply(const ProfileRecord& profile,
               const DeviceKey& target,
               quint64 epoch,
               bool isAutoApply,
               bool allowMicAutoApply,
               std::function<void(const ProfileApplyReport&)> callback);

    void cancel();
    bool isRunning() const { return m_running; }

signals:
    void progressChanged(int applied, int total, const QString& currentStep);

private:
    void runNextStep();

    DualSenseClient* m_client = nullptr;
    bool m_running = false;
    bool m_cancelRequested = false;
    QVector<ProfileApplyStep> m_steps;
    int m_index = 0;
    ProfileApplyReport m_report;
    std::function<void(const ProfileApplyReport&)> m_callback;
};

} // namespace sensepanel
