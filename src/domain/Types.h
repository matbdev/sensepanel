#pragma once

#include <QDateTime>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

#include <array>
#include <cstdint>
#include <optional>

namespace sensepanel {

enum class Transport {
    Unknown = 0,
    Usb,
    Bluetooth
};

QString transportToString(Transport t);
QString transportDisplayLabel(Transport t);
Transport transportFromString(const QString& s);

struct DeviceKey {
    QString serial;
    Transport transport = Transport::Unknown;

    QString normalizedSerial() const;
    bool hasTargetableSerial() const;
    QString stableId() const;
    QString shortSerialSuffix() const;

    bool operator==(const DeviceKey& other) const = default;
};

enum class BatteryStatus {
    Unknown = 0,
    Discharging,
    Charging,
    Full,
    NotCharging
};

QString batteryStatusToString(BatteryStatus s);
BatteryStatus batteryStatusFromString(const QString& s);

struct BatteryReading {
    std::optional<int> percent;
    BatteryStatus status = BatteryStatus::Unknown;
    QDateTime timestamp;
    bool stale = false;

    bool isKnownEstimate() const {
        return percent.has_value()
            && status != BatteryStatus::Unknown
            && status != BatteryStatus::NotCharging;
    }
};

struct FirmwareInfo {
    QString hardware;
    QString buildDate;
    QString firmware;
    QString fwVersion;
    QString swSeries;
    QString updateVersion;
    QVariantMap extraFields;
    QDateTime timestamp;
};

enum class AccessState {
    Unknown = 0,
    Accessible,
    PermissionDenied,
    Ambiguous,
    Unaddressable,
    Disconnected
};

QString accessStateToString(AccessState state);

enum class CapabilityState {
    Unknown = 0,
    Available,
    Unsupported,
    TemporarilyUnavailable
};

QString capabilityStateToString(CapabilityState state);

struct DeviceCapabilities {
    QString cliPath;
    QString cliVersion;
    bool cliTrustedLocation = false;
    bool cliVersionVerified = false;
    bool readOnlyFallback = false;

    CapabilityState listAndRead = CapabilityState::Unknown;
    CapabilityState lighting = CapabilityState::Unknown;
    CapabilityState triggers = CapabilityState::Unknown;
    CapabilityState audio = CapabilityState::Unknown;
    CapabilityState monoHeadphone = CapabilityState::Unsupported;
    CapabilityState haptics = CapabilityState::Unknown;
    CapabilityState powerOff = CapabilityState::Unknown;
    CapabilityState expertRaw = CapabilityState::Unknown;

    CapabilityState bluez = CapabilityState::Unknown;
    CapabilityState sdlInput = CapabilityState::Unknown;
    CapabilityState sdlRumble = CapabilityState::Unknown;
    CapabilityState sdlTouchpad = CapabilityState::Unknown;
    CapabilityState sdlGyro = CapabilityState::Unknown;
};

struct DeviceSnapshot {
    DeviceKey key;
    std::optional<QString> verifiedModel;
    BatteryReading battery;
    std::optional<FirmwareInfo> firmware;
    bool connected = false;
    bool ambiguousSerial = false;
    bool isDemo = false;
    AccessState accessState = AccessState::Unknown;
    QString lastError;
    quint64 epoch = 1;

    bool canAcceptWrites() const {
        return connected
            && !ambiguousSerial
            && key.hasTargetableSerial()
            && accessState == AccessState::Accessible;
    }

    QString displayName() const;
};

enum class WriteDeliveryState {
    Unset = 0,
    Desired,
    SentUnverified,
    Failed,
    Uncertain,
    Stale
};

QString writeDeliveryStateToString(WriteDeliveryState state);

struct SectionSyncState {
    WriteDeliveryState state = WriteDeliveryState::Unset;
    QDateTime lastRequestedAt;
    QDateTime lastSentAt;
    QString lastError;
};

struct DesiredLighting {
    std::optional<bool> enabled;
    std::optional<std::array<int, 3>> rgb;
    std::optional<int> brightness; // 0..255
    std::optional<int> playerLeds; // 0..7
    bool playerLedsInstant = false;
    std::optional<int> ledBrightness; // 0..2
    SectionSyncState sync;
};

enum class TriggerTarget {
    Left = 0,
    Right,
    Both
};

QString triggerTargetToString(TriggerTarget t);
std::optional<TriggerTarget> triggerTargetFromString(const QString& s);

enum class TriggerEffectType {
    Off = 0,
    Feedback,
    Weapon,
    Bow,
    Galloping,
    Machine,
    Vibration,
    FeedbackRaw,
    VibrationRaw,
    ExpertRaw
};

QString triggerEffectTypeToString(TriggerEffectType t);
std::optional<TriggerEffectType> triggerEffectTypeFromString(const QString& s);

struct TriggerEffectSpec {
    TriggerEffectType type = TriggerEffectType::Off;

    // Shared / named params
    int position = 0;   // feedback, vibration (0..9)
    int start = 2;      // weapon/bow/galloping/machine
    int stop = 5;       // weapon/bow/galloping/machine
    int strength = 4;   // feedback/weapon/bow (1..8)
    int snap = 4;       // bow (1..8)
    int first = 1;      // galloping (0..6)
    int second = 4;     // galloping (1..7)
    int strengthA = 3;  // machine (0..7)
    int strengthB = 5;  // machine (0..7)
    int amplitude = 4;  // vibration (1..8)
    int frequency = 4;  // galloping/machine/vibration/vibration-raw (1..255)
    int period = 10;    // machine (0..255)

    // Raw 10-zone arrays
    std::array<int, 10> zones = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

    // Expert numeric raw (never saved in profiles or auto-applied)
    int expertMode = 0;
    QVector<int> expertParams;
};

struct DesiredTriggers {
    std::optional<TriggerEffectSpec> left;
    std::optional<TriggerEffectSpec> right;
    SectionSyncState leftSync;
    SectionSyncState rightSync;
};

enum class MicLedState {
    Off = 0,
    On,
    Pulse
};

QString micLedStateToString(MicLedState s);
std::optional<MicLedState> micLedStateFromString(const QString& s);

enum class MicMode {
    Chat = 0,
    Asr,
    Both
};

QString micModeToString(MicMode m);
std::optional<MicMode> micModeFromString(const QString& s);

enum class SpeakerRoute {
    Internal = 0,
    Headphone,
    MonoHeadphone,
    Both
};

QString speakerRouteToString(SpeakerRoute r);
std::optional<SpeakerRoute> speakerRouteFromString(const QString& s);

struct DesiredAudio {
    std::optional<bool> micEnabled;
    std::optional<MicLedState> micLed;
    std::optional<MicMode> micMode;
    std::optional<int> micVolume; // 0..255
    std::optional<SpeakerRoute> speakerRoute;
    std::optional<int> outputVolume; // 0..255
    SectionSyncState sync;
};

struct DesiredHaptics {
    std::optional<int> rumbleAttenuation;  // 0..7
    std::optional<int> triggerAttenuation; // 0..7
    SectionSyncState sync;
};

struct DesiredSettings {
    DesiredLighting lighting;
    DesiredTriggers triggers;
    DesiredAudio audio;
    DesiredHaptics haptics;
};

enum class CliStatus {
    Success = 0,
    SentUnverified,
    NoDevice,
    PermissionDenied,
    Unsupported,
    InvalidInput,
    Timeout,
    ProcessError,
    ParseError,
    HardwareError,
    Cancelled,
    AmbiguousDevice
};

QString cliStatusToString(CliStatus s);

// Explicitly excludes `monitor` and `update` (firmware flash) per SECURITY.md
enum class CliOperation {
    Help = 0,
    Version,
    List,
    Battery,
    Info,
    PowerOff,
    LightbarState,
    LightbarRgb,
    LedBrightness,
    PlayerLeds,
    Microphone,
    MicrophoneLed,
    MicrophoneMode,
    MicrophoneVolume,
    Speaker,
    Volume,
    Attenuation,
    TriggerOff,
    TriggerFeedback,
    TriggerWeapon,
    TriggerBow,
    TriggerGalloping,
    TriggerMachine,
    TriggerVibration,
    TriggerFeedbackRaw,
    TriggerVibrationRaw,
    TriggerExpertRaw
};

bool isReadOnlyOperation(CliOperation op);
bool isDeviceTargetedOperation(CliOperation op);

struct CliRequest {
    CliOperation operation = CliOperation::List;
    std::optional<DeviceKey> target;
    QVariantMap payload;
    int timeoutMs = 4000;
    quint64 epoch = 0;
    quint64 sequence = 0;
    bool expertConfirmed = false;
    bool powerOffConfirmed = false;
    QString coalesceKey;
};

struct CliResult {
    CliStatus status = CliStatus::ProcessError;
    CliOperation operation = CliOperation::List;
    std::optional<DeviceKey> target;
    QString stdoutText;
    QString stderrText;
    std::optional<int> exitCode;
    qint64 elapsedMs = 0;
    quint64 epoch = 0;
    quint64 sequence = 0;
    QString message;
    QString warning;
    QStringList executedArgs;
};

struct ProfileRecord {
    int schemaVersion = 1;
    QString id; // UUID v4
    QString name;
    QDateTime createdAt;
    QDateTime updatedAt;
    bool isBuiltInPreset = false;
    DesiredSettings settings;
};

struct DeviceAssociation {
    QString serial;
    QString profileId;
    bool autoApplyOnConnect = false;
    bool allowMicAutoApply = false;
};

} // namespace sensepanel

Q_DECLARE_METATYPE(sensepanel::Transport)
Q_DECLARE_METATYPE(sensepanel::DeviceKey)
Q_DECLARE_METATYPE(sensepanel::CliStatus)
Q_DECLARE_METATYPE(sensepanel::CliResult)
