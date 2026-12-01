#include "domain/Types.h"

#include <QRegularExpression>

namespace sensepanel {

QString transportToString(Transport t) {
    switch (t) {
    case Transport::Usb:
        return QStringLiteral("USB");
    case Transport::Bluetooth:
        return QStringLiteral("Bluetooth");
    case Transport::Unknown:
    default:
        return QStringLiteral("Unknown");
    }
}

QString transportDisplayLabel(Transport t) {
    return transportToString(t);
}

Transport transportFromString(const QString& s) {
    const QString lowered = s.trimmed().toLower();
    if (lowered == QStringLiteral("usb")) {
        return Transport::Usb;
    }
    if (lowered == QStringLiteral("bluetooth") || lowered == QStringLiteral("bt")) {
        return Transport::Bluetooth;
    }
    return Transport::Unknown;
}

QString DeviceKey::normalizedSerial() const {
    return serial.trimmed().toUpper();
}

bool DeviceKey::hasTargetableSerial() const {
    static const QRegularExpression macRegex(
        QStringLiteral("^([0-9A-F]{2}:){5}[0-9A-F]{2}$"));
    const QString norm = normalizedSerial();
    return macRegex.match(norm).hasMatch();
}

QString DeviceKey::stableId() const {
    const QString ser = normalizedSerial().isEmpty() ? QStringLiteral("UNKNOWN") : normalizedSerial();
    return ser + QStringLiteral("|") + transportToString(transport);
}

QString DeviceKey::shortSerialSuffix() const {
    const QString norm = normalizedSerial();
    if (norm.size() >= 5 && hasTargetableSerial()) {
        return norm.right(5);
    }
    if (norm.isEmpty()) {
        return QStringLiteral("???");
    }
    return norm;
}

QString batteryStatusToString(BatteryStatus s) {
    switch (s) {
    case BatteryStatus::Discharging:
        return QStringLiteral("discharging");
    case BatteryStatus::Charging:
        return QStringLiteral("charging");
    case BatteryStatus::Full:
        return QStringLiteral("full");
    case BatteryStatus::NotCharging:
        return QStringLiteral("not-charging");
    case BatteryStatus::Unknown:
    default:
        return QStringLiteral("unknown");
    }
}

BatteryStatus batteryStatusFromString(const QString& s) {
    const QString lowered = s.trimmed().toLower();
    if (lowered == QStringLiteral("discharging")) {
        return BatteryStatus::Discharging;
    }
    if (lowered == QStringLiteral("charging")) {
        return BatteryStatus::Charging;
    }
    if (lowered == QStringLiteral("full")) {
        return BatteryStatus::Full;
    }
    if (lowered == QStringLiteral("not-charging")) {
        return BatteryStatus::NotCharging;
    }
    return BatteryStatus::Unknown;
}

QString accessStateToString(AccessState state) {
    switch (state) {
    case AccessState::Accessible:
        return QStringLiteral("accessible");
    case AccessState::PermissionDenied:
        return QStringLiteral("permission-denied");
    case AccessState::Ambiguous:
        return QStringLiteral("ambiguous");
    case AccessState::Unaddressable:
        return QStringLiteral("unaddressable");
    case AccessState::Disconnected:
        return QStringLiteral("disconnected");
    case AccessState::Unknown:
    default:
        return QStringLiteral("unknown");
    }
}

QString capabilityStateToString(CapabilityState state) {
    switch (state) {
    case CapabilityState::Available:
        return QStringLiteral("available");
    case CapabilityState::Unsupported:
        return QStringLiteral("unsupported");
    case CapabilityState::TemporarilyUnavailable:
        return QStringLiteral("temporarily-unavailable");
    case CapabilityState::Unknown:
    default:
        return QStringLiteral("unknown");
    }
}

QString DeviceSnapshot::displayName() const {
    if (verifiedModel.has_value() && !verifiedModel->trimmed().isEmpty()) {
        return verifiedModel->trimmed();
    }
    return QStringLiteral("Compatible Controller");
}

QString writeDeliveryStateToString(WriteDeliveryState state) {
    switch (state) {
    case WriteDeliveryState::Unset:
        return QStringLiteral("unset");
    case WriteDeliveryState::Desired:
        return QStringLiteral("desired");
    case WriteDeliveryState::SentUnverified:
        return QStringLiteral("sent-unverified");
    case WriteDeliveryState::Failed:
        return QStringLiteral("failed");
    case WriteDeliveryState::Uncertain:
        return QStringLiteral("uncertain");
    case WriteDeliveryState::Stale:
        return QStringLiteral("stale");
    default:
        return QStringLiteral("unset");
    }
}

QString triggerTargetToString(TriggerTarget t) {
    switch (t) {
    case TriggerTarget::Left:
        return QStringLiteral("left");
    case TriggerTarget::Right:
        return QStringLiteral("right");
    case TriggerTarget::Both:
        return QStringLiteral("both");
    }
    return QStringLiteral("both");
}

std::optional<TriggerTarget> triggerTargetFromString(const QString& s) {
    const QString v = s.trimmed().toLower();
    if (v == QStringLiteral("left")) {
        return TriggerTarget::Left;
    }
    if (v == QStringLiteral("right")) {
        return TriggerTarget::Right;
    }
    if (v == QStringLiteral("both")) {
        return TriggerTarget::Both;
    }
    return std::nullopt;
}

QString triggerEffectTypeToString(TriggerEffectType t) {
    switch (t) {
    case TriggerEffectType::Off:
        return QStringLiteral("off");
    case TriggerEffectType::Feedback:
        return QStringLiteral("feedback");
    case TriggerEffectType::Weapon:
        return QStringLiteral("weapon");
    case TriggerEffectType::Bow:
        return QStringLiteral("bow");
    case TriggerEffectType::Galloping:
        return QStringLiteral("galloping");
    case TriggerEffectType::Machine:
        return QStringLiteral("machine");
    case TriggerEffectType::Vibration:
        return QStringLiteral("vibration");
    case TriggerEffectType::FeedbackRaw:
        return QStringLiteral("feedback-raw");
    case TriggerEffectType::VibrationRaw:
        return QStringLiteral("vibration-raw");
    case TriggerEffectType::ExpertRaw:
        return QStringLiteral("expert-raw");
    }
    return QStringLiteral("off");
}

std::optional<TriggerEffectType> triggerEffectTypeFromString(const QString& s) {
    const QString v = s.trimmed().toLower();
    if (v == QStringLiteral("off")) return TriggerEffectType::Off;
    if (v == QStringLiteral("feedback")) return TriggerEffectType::Feedback;
    if (v == QStringLiteral("weapon")) return TriggerEffectType::Weapon;
    if (v == QStringLiteral("bow")) return TriggerEffectType::Bow;
    if (v == QStringLiteral("galloping")) return TriggerEffectType::Galloping;
    if (v == QStringLiteral("machine")) return TriggerEffectType::Machine;
    if (v == QStringLiteral("vibration")) return TriggerEffectType::Vibration;
    if (v == QStringLiteral("feedback-raw")) return TriggerEffectType::FeedbackRaw;
    if (v == QStringLiteral("vibration-raw")) return TriggerEffectType::VibrationRaw;
    if (v == QStringLiteral("expert-raw")) return TriggerEffectType::ExpertRaw;
    return std::nullopt;
}

QString micLedStateToString(MicLedState s) {
    switch (s) {
    case MicLedState::Off: return QStringLiteral("off");
    case MicLedState::On: return QStringLiteral("on");
    case MicLedState::Pulse: return QStringLiteral("pulse");
    }
    return QStringLiteral("off");
}

std::optional<MicLedState> micLedStateFromString(const QString& s) {
    const QString v = s.trimmed().toLower();
    if (v == QStringLiteral("off")) return MicLedState::Off;
    if (v == QStringLiteral("on")) return MicLedState::On;
    if (v == QStringLiteral("pulse")) return MicLedState::Pulse;
    return std::nullopt;
}

QString micModeToString(MicMode m) {
    switch (m) {
    case MicMode::Chat: return QStringLiteral("chat");
    case MicMode::Asr: return QStringLiteral("asr");
    case MicMode::Both: return QStringLiteral("both");
    }
    return QStringLiteral("chat");
}

std::optional<MicMode> micModeFromString(const QString& s) {
    const QString v = s.trimmed().toLower();
    if (v == QStringLiteral("chat")) return MicMode::Chat;
    if (v == QStringLiteral("asr")) return MicMode::Asr;
    if (v == QStringLiteral("both")) return MicMode::Both;
    return std::nullopt;
}

QString speakerRouteToString(SpeakerRoute r) {
    switch (r) {
    case SpeakerRoute::Internal: return QStringLiteral("internal");
    case SpeakerRoute::Headphone: return QStringLiteral("headphone");
    case SpeakerRoute::MonoHeadphone: return QStringLiteral("monoheadphone");
    case SpeakerRoute::Both: return QStringLiteral("both");
    }
    return QStringLiteral("internal");
}

std::optional<SpeakerRoute> speakerRouteFromString(const QString& s) {
    const QString v = s.trimmed().toLower();
    if (v == QStringLiteral("internal")) return SpeakerRoute::Internal;
    if (v == QStringLiteral("headphone")) return SpeakerRoute::Headphone;
    if (v == QStringLiteral("monoheadphone")) return SpeakerRoute::MonoHeadphone;
    if (v == QStringLiteral("both")) return SpeakerRoute::Both;
    return std::nullopt;
}

QString cliStatusToString(CliStatus s) {
    switch (s) {
    case CliStatus::Success: return QStringLiteral("Success");
    case CliStatus::SentUnverified: return QStringLiteral("SentUnverified");
    case CliStatus::NoDevice: return QStringLiteral("NoDevice");
    case CliStatus::PermissionDenied: return QStringLiteral("PermissionDenied");
    case CliStatus::Unsupported: return QStringLiteral("Unsupported");
    case CliStatus::InvalidInput: return QStringLiteral("InvalidInput");
    case CliStatus::Timeout: return QStringLiteral("Timeout");
    case CliStatus::ProcessError: return QStringLiteral("ProcessError");
    case CliStatus::ParseError: return QStringLiteral("ParseError");
    case CliStatus::HardwareError: return QStringLiteral("HardwareError");
    case CliStatus::Cancelled: return QStringLiteral("Cancelled");
    case CliStatus::AmbiguousDevice: return QStringLiteral("AmbiguousDevice");
    }
    return QStringLiteral("ProcessError");
}

bool isReadOnlyOperation(CliOperation op) {
    switch (op) {
    case CliOperation::Help:
    case CliOperation::Version:
    case CliOperation::List:
    case CliOperation::Battery:
    case CliOperation::Info:
        return true;
    default:
        return false;
    }
}

bool isDeviceTargetedOperation(CliOperation op) {
    switch (op) {
    case CliOperation::Help:
    case CliOperation::Version:
    case CliOperation::List:
        return false;
    default:
        return true;
    }
}

} // namespace sensepanel
