#pragma once

#include "domain/Types.h"

#include <QString>
#include <QStringList>

namespace sensepanel {

struct BuiltCommand {
    bool ok = false;
    QStringList args;
    QString error;
    QString warning;
    CliStatus errorStatus = CliStatus::InvalidInput;
};

class CommandBuilder {
public:
    struct BuildContext {
        bool allowAmbiguousTarget = false;
        bool monoHeadphoneSupported = false;
        bool readOnlyFallback = false;
    };

    static BuiltCommand build(const CliRequest& request);
    static BuiltCommand build(const CliRequest& request, const BuildContext& ctx);

    // Convenience typed request builders
    static CliRequest makeHelpRequest();
    static CliRequest makeVersionRequest();
    static CliRequest makeListRequest();
    static CliRequest makeBatteryRequest(const DeviceKey& key, quint64 epoch);
    static CliRequest makeInfoRequest(const DeviceKey& key, quint64 epoch);
    static CliRequest makePowerOffRequest(const DeviceKey& key, quint64 epoch, bool confirmed);
    static CliRequest makeLightbarStateRequest(const DeviceKey& key, quint64 epoch, bool on);
    static CliRequest makeLightbarRgbRequest(const DeviceKey& key, quint64 epoch, int r, int g, int b, std::optional<int> brightness = std::nullopt);
    static CliRequest makeLedBrightnessRequest(const DeviceKey& key, quint64 epoch, int level);
    static CliRequest makePlayerLedsRequest(const DeviceKey& key, quint64 epoch, int pattern, bool instant);
    static CliRequest makeMicrophoneRequest(const DeviceKey& key, quint64 epoch, bool on);
    static CliRequest makeMicrophoneLedRequest(const DeviceKey& key, quint64 epoch, MicLedState state);
    static CliRequest makeMicrophoneModeRequest(const DeviceKey& key, quint64 epoch, MicMode mode);
    static CliRequest makeMicrophoneVolumeRequest(const DeviceKey& key, quint64 epoch, int volume);
    static CliRequest makeSpeakerRequest(const DeviceKey& key, quint64 epoch, SpeakerRoute route);
    static CliRequest makeVolumeRequest(const DeviceKey& key, quint64 epoch, int volume);
    static CliRequest makeAttenuationRequest(const DeviceKey& key, quint64 epoch, int rumble, int trigger);
    static CliRequest makeTriggerRequest(const DeviceKey& key, quint64 epoch, TriggerTarget target, const TriggerEffectSpec& spec, bool expertConfirmed = false);
};

} // namespace sensepanel
