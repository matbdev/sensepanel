#include "profiles/ProfileApplier.h"
#include "services/CommandBuilder.h"

namespace sensepanel {

ProfileApplier::ProfileApplier(DualSenseClient* client, QObject* parent)
    : QObject(parent), m_client(client) {}

QVector<ProfileApplyStep> ProfileApplier::planSteps(const ProfileRecord& profile,
                                                    const DeviceKey& target,
                                                    quint64 epoch,
                                                    bool isAutoApply,
                                                    bool allowMicAutoApply) {
    QVector<ProfileApplyStep> steps;
    const auto& s = profile.settings;

    // 1. Lighting -> Player LEDs -> Auxiliary LED brightness
    // Release firmware-default lightbar mode before applying a custom RGB.
    // An explicitly disabled profile must never reactivate its lightbar.
    if (s.lighting.enabled.has_value() || s.lighting.rgb.has_value()) {
        steps.push_back({
            QStringLiteral("Lightbar: release/off"),
            CommandBuilder::makeLightbarStateRequest(target, epoch, false)
        });
    }
    if (s.lighting.enabled.value_or(true) && (s.lighting.rgb.has_value() || s.lighting.enabled.value_or(false))) {
        const auto c = s.lighting.rgb.value_or(std::array<int, 3>{0, 112, 255});
        steps.push_back({
            QStringLiteral("Lightbar RGB (%1, %2, %3)").arg(c[0]).arg(c[1]).arg(c[2]),
            CommandBuilder::makeLightbarRgbRequest(target, epoch, c[0], c[1], c[2], s.lighting.brightness)
        });
    }
    if (s.lighting.playerLeds.has_value()) {
        steps.push_back({
            QStringLiteral("Player LEDs pattern %1").arg(*s.lighting.playerLeds),
            CommandBuilder::makePlayerLedsRequest(target, epoch, *s.lighting.playerLeds, s.lighting.playerLedsInstant)
        });
    }
    if (s.lighting.ledBrightness.has_value()) {
        steps.push_back({
            QStringLiteral("Auxiliary LED level %1").arg(*s.lighting.ledBrightness),
            CommandBuilder::makeLedBrightnessRequest(target, epoch, *s.lighting.ledBrightness)
        });
    }

    // 2. Attenuation (sent as pair)
    if (s.haptics.rumbleAttenuation.has_value() || s.haptics.triggerAttenuation.has_value()) {
        const int r = s.haptics.rumbleAttenuation.value_or(0);
        const int t = s.haptics.triggerAttenuation.value_or(0);
        steps.push_back({
            QStringLiteral("Attenuation (rumble %1, trigger %2)").arg(r).arg(t),
            CommandBuilder::makeAttenuationRequest(target, epoch, r, t)
        });
    }

    // 3. Audio (skip mic settings during auto-apply unless explicit consent)
    const bool allowMic = !isAutoApply || allowMicAutoApply;
    if (allowMic) {
        if (s.audio.micEnabled.has_value()) {
            steps.push_back({
                *s.audio.micEnabled ? QStringLiteral("Microphone: ON") : QStringLiteral("Microphone: OFF"),
                CommandBuilder::makeMicrophoneRequest(target, epoch, *s.audio.micEnabled)
            });
        }
        if (s.audio.micLed.has_value()) {
            steps.push_back({
                QStringLiteral("Microphone LED: %1").arg(micLedStateToString(*s.audio.micLed)),
                CommandBuilder::makeMicrophoneLedRequest(target, epoch, *s.audio.micLed)
            });
        }
        if (s.audio.micMode.has_value()) {
            steps.push_back({
                QStringLiteral("Microphone mode: %1").arg(micModeToString(*s.audio.micMode)),
                CommandBuilder::makeMicrophoneModeRequest(target, epoch, *s.audio.micMode)
            });
        }
        if (s.audio.micVolume.has_value()) {
            steps.push_back({
                QStringLiteral("Microphone volume: %1").arg(*s.audio.micVolume),
                CommandBuilder::makeMicrophoneVolumeRequest(target, epoch, *s.audio.micVolume)
            });
        }
    }
    if (s.audio.speakerRoute.has_value()) {
        steps.push_back({
            QStringLiteral("Speaker route: %1").arg(speakerRouteToString(*s.audio.speakerRoute)),
            CommandBuilder::makeSpeakerRequest(target, epoch, *s.audio.speakerRoute)
        });
    }
    if (s.audio.outputVolume.has_value()) {
        steps.push_back({
            QStringLiteral("Output volume: %1").arg(*s.audio.outputVolume),
            CommandBuilder::makeVolumeRequest(target, epoch, *s.audio.outputVolume)
        });
    }

    // 4. Triggers (last; never expert raw)
    if (s.triggers.left.has_value() && s.triggers.left->type != TriggerEffectType::ExpertRaw) {
        steps.push_back({
            QStringLiteral("L2 trigger: %1").arg(triggerEffectTypeToString(s.triggers.left->type)),
            CommandBuilder::makeTriggerRequest(target, epoch, TriggerTarget::Left, *s.triggers.left, false)
        });
    }
    if (s.triggers.right.has_value() && s.triggers.right->type != TriggerEffectType::ExpertRaw) {
        steps.push_back({
            QStringLiteral("R2 trigger: %1").arg(triggerEffectTypeToString(s.triggers.right->type)),
            CommandBuilder::makeTriggerRequest(target, epoch, TriggerTarget::Right, *s.triggers.right, false)
        });
    }

    return steps;
}

QStringList ProfileApplier::summarizeDiff(const ProfileRecord& profile, bool isAutoApply, bool allowMicAutoApply) {
    DeviceKey dummy{QStringLiteral("00:00:00:00:00:00"), Transport::Usb};
    const auto steps = planSteps(profile, dummy, 1, isAutoApply, allowMicAutoApply);
    QStringList out;
    out.reserve(steps.size());
    for (int i = 0; i < steps.size(); ++i) {
        out.append(QStringLiteral("%1. %2").arg(i + 1).arg(steps[i].label));
    }
    return out;
}

void ProfileApplier::apply(const ProfileRecord& profile,
                           const DeviceKey& target,
                           quint64 epoch,
                           bool isAutoApply,
                           bool allowMicAutoApply,
                           std::function<void(const ProfileApplyReport&)> callback) {
    if (m_running) {
        cancel();
    }

    m_steps = planSteps(profile, target, epoch, isAutoApply, allowMicAutoApply);
    m_index = 0;
    m_cancelRequested = false;
    m_report = ProfileApplyReport{};
    m_report.totalCount = m_steps.size();
    m_callback = std::move(callback);

    if (m_steps.isEmpty()) {
        m_report.completed = true;
        if (m_callback) {
            auto cb = std::move(m_callback);
            cb(m_report);
        }
        return;
    }

    m_running = true;
    runNextStep();
}

void ProfileApplier::cancel() {
    if (!m_running) return;
    m_cancelRequested = true;
}

void ProfileApplier::runNextStep() {
    if (!m_running) return;

    if (m_cancelRequested) {
        for (int i = m_index; i < m_steps.size(); ++i) {
            m_report.skippedLabels.append(m_steps[i].label);
        }
        m_report.cancelled = true;
        m_report.partial = (m_report.appliedCount > 0);
        m_running = false;
        if (m_callback) {
            auto cb = std::move(m_callback);
            cb(m_report);
        }
        return;
    }

    if (m_index >= m_steps.size()) {
        m_report.completed = true;
        m_running = false;
        if (m_callback) {
            auto cb = std::move(m_callback);
            cb(m_report);
        }
        return;
    }

    const ProfileApplyStep step = m_steps[m_index];
    emit progressChanged(m_report.appliedCount, m_report.totalCount, step.label);

    m_client->enqueue(step.request, [this, step](const CliResult& res) {
        if (!m_running) return;
        if (res.status == CliStatus::SentUnverified || res.status == CliStatus::Success) {
            ++m_report.appliedCount;
            m_report.appliedLabels.append(step.label);
            ++m_index;
            runNextStep();
        } else {
            m_report.failedLabel = step.label;
            m_report.errorMessage = res.message;
            for (int i = m_index + 1; i < m_steps.size(); ++i) {
                m_report.skippedLabels.append(m_steps[i].label);
            }
            m_report.partial = (m_report.appliedCount > 0);
            m_report.cancelled = (res.status == CliStatus::Cancelled);
            m_running = false;
            if (m_callback) {
                auto cb = std::move(m_callback);
                cb(m_report);
            }
        }
    }, true);
}

} // namespace sensepanel
