#include "services/CommandBuilder.h"
#include "domain/Validators.h"

namespace sensepanel {

namespace {

BuiltCommand fail(QString err, CliStatus status = CliStatus::InvalidInput) {
    BuiltCommand out;
    out.ok = false;
    out.error = std::move(err);
    out.errorStatus = status;
    return out;
}

BuiltCommand succeed(QStringList args, QString warning = {}) {
    BuiltCommand out;
    out.ok = true;
    out.args = std::move(args);
    out.warning = std::move(warning);
    return out;
}

std::optional<QVector<int>> parseStrictIntArray(const QVariant& v, int minLen, int maxLen, int minVal, int maxVal, QString* errOut) {
    if (!v.isValid() || v.typeId() != QMetaType::QVariantList) {
        if (errOut) *errOut = QStringLiteral("Expected integer array parameter.");
        return std::nullopt;
    }
    const QVariantList list = v.toList();
    if (list.size() < minLen || list.size() > maxLen) {
        if (errOut) {
            *errOut = QStringLiteral("Array length %1 out of allowed range [%2..%3].")
                          .arg(list.size()).arg(minLen).arg(maxLen);
        }
        return std::nullopt;
    }
    QVector<int> result;
    result.reserve(list.size());
    for (int i = 0; i < list.size(); ++i) {
        const auto parsed = Validators::parseStrictVariantInt(list[i], minVal, maxVal);
        if (!parsed.has_value()) {
            if (errOut) {
                *errOut = QStringLiteral("Array element %1 must be an integer between %2 and %3.")
                              .arg(i).arg(minVal).arg(maxVal);
            }
            return std::nullopt;
        }
        result.push_back(*parsed);
    }
    return result;
}

} // namespace

BuiltCommand CommandBuilder::build(const CliRequest& request) {
    return build(request, BuildContext{});
}

BuiltCommand CommandBuilder::build(const CliRequest& request, const BuildContext& ctx) {
    // Global read-only commands
    switch (request.operation) {
    case CliOperation::Help:
        return succeed({QStringLiteral("--help")});
    case CliOperation::Version:
        return succeed({QStringLiteral("--version")});
    case CliOperation::List:
        return succeed({QStringLiteral("-l")});
    default:
        break;
    }

    // Read-only fallback mode blocks all writes
    if (ctx.readOnlyFallback && !isReadOnlyOperation(request.operation)) {
        return fail(QStringLiteral("CLI version not verified; write commands are disabled in read-only fallback mode."),
                    CliStatus::Unsupported);
    }

    // All device-targeted commands MUST carry a validated MAC-style serial
    if (!request.target.has_value()) {
        return fail(QStringLiteral("Target device serial is required; untargeted commands are forbidden."));
    }
    QString normalizedSerial;
    const auto serialCheck = Validators::validateSerial(request.target->serial, &normalizedSerial);
    if (!serialCheck.ok) {
        return fail(serialCheck.error);
    }
    if (!ctx.allowAmbiguousTarget && request.payload.value(QStringLiteral("_ambiguous")).toBool()) {
        return fail(QStringLiteral("Duplicate serial detected across multiple transports; writes are blocked until ambiguity is resolved."),
                    CliStatus::AmbiguousDevice);
    }

    QStringList args{QStringLiteral("-d"), normalizedSerial};
    const QVariantMap& p = request.payload;

    switch (request.operation) {
    case CliOperation::Battery:
        args << QStringLiteral("battery");
        return succeed(args);

    case CliOperation::Info:
        args << QStringLiteral("info");
        return succeed(args);

    case CliOperation::PowerOff:
        if (request.target->transport != Transport::Bluetooth) {
            return fail(QStringLiteral("power-off is only supported for Bluetooth controllers."), CliStatus::Unsupported);
        }
        if (!request.powerOffConfirmed) {
            return fail(QStringLiteral("power-off requires explicit user confirmation."));
        }
        args << QStringLiteral("power-off");
        return succeed(args);

    case CliOperation::LightbarState: {
        const QString state = p.value(QStringLiteral("state")).toString();
        if (state != QStringLiteral("on") && state != QStringLiteral("off")) {
            return fail(QStringLiteral("Lightbar state must be 'on' or 'off'."));
        }
        args << QStringLiteral("lightbar") << state;
        return succeed(args);
    }

    case CliOperation::LightbarRgb: {
        const auto r = Validators::parseStrictVariantInt(p.value(QStringLiteral("red")), 0, 255);
        const auto g = Validators::parseStrictVariantInt(p.value(QStringLiteral("green")), 0, 255);
        const auto b = Validators::parseStrictVariantInt(p.value(QStringLiteral("blue")), 0, 255);
        if (!r || !g || !b) {
            return fail(QStringLiteral("RGB values must be integers between 0 and 255."));
        }
        args << QStringLiteral("lightbar")
             << QString::number(*r)
             << QString::number(*g)
             << QString::number(*b);
        if (p.contains(QStringLiteral("brightness")) && !p.value(QStringLiteral("brightness")).isNull()) {
            const auto br = Validators::parseStrictVariantInt(p.value(QStringLiteral("brightness")), 0, 255);
            if (!br) {
                return fail(QStringLiteral("Brightness must be an integer between 0 and 255."));
            }
            args << QString::number(*br);
        }
        return succeed(args);
    }

    case CliOperation::LedBrightness: {
        const auto level = Validators::parseStrictVariantInt(p.value(QStringLiteral("level")), 0, 2);
        if (!level) {
            return fail(QStringLiteral("LED brightness level must be an integer between 0 and 2."));
        }
        args << QStringLiteral("led-brightness") << QString::number(*level);
        return succeed(args);
    }

    case CliOperation::PlayerLeds: {
        const auto pattern = Validators::parseStrictVariantInt(p.value(QStringLiteral("pattern")), 0, 7);
        if (!pattern) {
            return fail(QStringLiteral("Player LEDs pattern must be an integer between 0 and 7."));
        }
        args << QStringLiteral("player-leds") << QString::number(*pattern);
        if (p.value(QStringLiteral("instant")).toBool()) {
            args << QStringLiteral("instant");
        }
        return succeed(args);
    }

    case CliOperation::Microphone: {
        const QString state = p.value(QStringLiteral("state")).toString();
        if (state != QStringLiteral("on") && state != QStringLiteral("off")) {
            return fail(QStringLiteral("Microphone state must be 'on' or 'off'."));
        }
        args << QStringLiteral("microphone") << state;
        return succeed(args);
    }

    case CliOperation::MicrophoneLed: {
        const auto led = micLedStateFromString(p.value(QStringLiteral("state")).toString());
        if (!led) {
            return fail(QStringLiteral("Microphone LED state must be 'on', 'off', or 'pulse'."));
        }
        args << QStringLiteral("microphone-led") << micLedStateToString(*led);
        return succeed(args);
    }

    case CliOperation::MicrophoneMode: {
        const auto mode = micModeFromString(p.value(QStringLiteral("mode")).toString());
        if (!mode) {
            return fail(QStringLiteral("Microphone mode must be 'chat', 'asr', or 'both'."));
        }
        args << QStringLiteral("microphone-mode") << micModeToString(*mode);
        return succeed(args);
    }

    case CliOperation::MicrophoneVolume: {
        const auto vol = Validators::parseStrictVariantInt(p.value(QStringLiteral("volume")), 0, 255);
        if (!vol) {
            return fail(QStringLiteral("Microphone volume must be an integer between 0 and 255."));
        }
        args << QStringLiteral("microphone-volume") << QString::number(*vol);
        return succeed(args);
    }

    case CliOperation::Speaker: {
        const auto route = speakerRouteFromString(p.value(QStringLiteral("route")).toString());
        if (!route) {
            return fail(QStringLiteral("Speaker route must be 'internal', 'headphone', 'monoheadphone', or 'both'."));
        }
        if (*route == SpeakerRoute::MonoHeadphone && !ctx.monoHeadphoneSupported) {
            return fail(QStringLiteral("monoheadphone route is not verified on this CLI version."), CliStatus::Unsupported);
        }
        args << QStringLiteral("speaker") << speakerRouteToString(*route);
        return succeed(args);
    }

    case CliOperation::Volume: {
        const auto vol = Validators::parseStrictVariantInt(p.value(QStringLiteral("volume")), 0, 255);
        if (!vol) {
            return fail(QStringLiteral("Volume must be an integer between 0 and 255."));
        }
        args << QStringLiteral("volume") << QString::number(*vol);
        return succeed(args);
    }

    case CliOperation::Attenuation: {
        const auto rumble = Validators::parseStrictVariantInt(p.value(QStringLiteral("rumble")), 0, 7);
        const auto trigger = Validators::parseStrictVariantInt(p.value(QStringLiteral("trigger")), 0, 7);
        if (!rumble || !trigger) {
            return fail(QStringLiteral("Attenuation values must be integers between 0 and 7."));
        }
        args << QStringLiteral("attenuation") << QString::number(*rumble) << QString::number(*trigger);
        return succeed(args);
    }

    case CliOperation::TriggerOff:
    case CliOperation::TriggerFeedback:
    case CliOperation::TriggerWeapon:
    case CliOperation::TriggerBow:
    case CliOperation::TriggerGalloping:
    case CliOperation::TriggerMachine:
    case CliOperation::TriggerVibration:
    case CliOperation::TriggerFeedbackRaw:
    case CliOperation::TriggerVibrationRaw:
    case CliOperation::TriggerExpertRaw: {
        const auto target = triggerTargetFromString(p.value(QStringLiteral("target")).toString());
        if (!target) {
            return fail(QStringLiteral("Trigger target must be 'left', 'right', or 'both'."));
        }
        args << QStringLiteral("trigger") << triggerTargetToString(*target);

        if (request.operation == CliOperation::TriggerOff) {
            args << QStringLiteral("off");
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerFeedback) {
            const auto pos = Validators::parseStrictVariantInt(p.value(QStringLiteral("position")), 0, 9);
            const auto str = Validators::parseStrictVariantInt(p.value(QStringLiteral("strength")), 1, 8);
            if (!pos || !str) {
                return fail(QStringLiteral("Feedback requires position [0..9] and strength [1..8]."));
            }
            args << QStringLiteral("feedback") << QString::number(*pos) << QString::number(*str);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerWeapon) {
            const auto start = Validators::parseStrictVariantInt(p.value(QStringLiteral("start")), 2, 7);
            const auto stop = Validators::parseStrictVariantInt(p.value(QStringLiteral("stop")), 3, 8);
            const auto str = Validators::parseStrictVariantInt(p.value(QStringLiteral("strength")), 1, 8);
            if (!start || !stop || !str || *stop <= *start) {
                return fail(QStringLiteral("Weapon requires start [2..7], stop [start+1..8], strength [1..8]."));
            }
            args << QStringLiteral("weapon") << QString::number(*start) << QString::number(*stop) << QString::number(*str);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerBow) {
            const auto start = Validators::parseStrictVariantInt(p.value(QStringLiteral("start")), 1, 7);
            const auto stop = Validators::parseStrictVariantInt(p.value(QStringLiteral("stop")), 2, 8);
            const auto str = Validators::parseStrictVariantInt(p.value(QStringLiteral("strength")), 1, 8);
            const auto snap = Validators::parseStrictVariantInt(p.value(QStringLiteral("snap")), 1, 8);
            if (!start || !stop || !str || !snap || *stop <= *start) {
                return fail(QStringLiteral("Bow requires start [1..7], stop [start+1..8], strength [1..8], snap [1..8]."));
            }
            args << QStringLiteral("bow") << QString::number(*start) << QString::number(*stop)
                 << QString::number(*str) << QString::number(*snap);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerGalloping) {
            const auto start = Validators::parseStrictVariantInt(p.value(QStringLiteral("start")), 0, 8);
            const auto stop = Validators::parseStrictVariantInt(p.value(QStringLiteral("stop")), 1, 9);
            const auto first = Validators::parseStrictVariantInt(p.value(QStringLiteral("first")), 0, 6);
            const auto second = Validators::parseStrictVariantInt(p.value(QStringLiteral("second")), 1, 7);
            const auto freq = Validators::parseStrictVariantInt(p.value(QStringLiteral("frequency")), 1, 255);
            if (!start || !stop || !first || !second || !freq || *stop <= *start || *second <= *first) {
                return fail(QStringLiteral("Galloping requires start [0..8], stop [start+1..9], first [0..6], second [first+1..7], frequency [1..255]."));
            }
            args << QStringLiteral("galloping") << QString::number(*start) << QString::number(*stop)
                 << QString::number(*first) << QString::number(*second) << QString::number(*freq);
            QString warn;
            if (*freq > 8) {
                warn = QStringLiteral("Galloping frequency > 8 is above recommended range (<=8).");
            }
            return succeed(args, warn);
        }

        if (request.operation == CliOperation::TriggerMachine) {
            const auto start = Validators::parseStrictVariantInt(p.value(QStringLiteral("start")), 1, 8);
            const auto stop = Validators::parseStrictVariantInt(p.value(QStringLiteral("stop")), 2, 9);
            const auto a = Validators::parseStrictVariantInt(p.value(QStringLiteral("a")), 0, 7);
            const auto b = Validators::parseStrictVariantInt(p.value(QStringLiteral("b")), 0, 7);
            const auto freq = Validators::parseStrictVariantInt(p.value(QStringLiteral("frequency")), 1, 255);
            const auto period = Validators::parseStrictVariantInt(p.value(QStringLiteral("period")), 0, 255);
            if (!start || !stop || !a || !b || !freq || !period || *stop <= *start) {
                return fail(QStringLiteral("Machine requires start [1..8], stop [start+1..9], a/b [0..7], frequency [1..255], period [0..255]."));
            }
            args << QStringLiteral("machine") << QString::number(*start) << QString::number(*stop)
                 << QString::number(*a) << QString::number(*b)
                 << QString::number(*freq) << QString::number(*period);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerVibration) {
            const auto pos = Validators::parseStrictVariantInt(p.value(QStringLiteral("position")), 0, 9);
            const auto amp = Validators::parseStrictVariantInt(p.value(QStringLiteral("amplitude")), 1, 8);
            const auto freq = Validators::parseStrictVariantInt(p.value(QStringLiteral("frequency")), 1, 255);
            if (!pos || !amp || !freq) {
                return fail(QStringLiteral("Vibration requires position [0..9], amplitude [1..8], frequency [1..255]."));
            }
            args << QStringLiteral("vibration") << QString::number(*pos) << QString::number(*amp) << QString::number(*freq);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerFeedbackRaw) {
            QString arrErr;
            const auto zones = parseStrictIntArray(p.value(QStringLiteral("zones")), 10, 10, 0, 8, &arrErr);
            if (!zones) {
                return fail(QStringLiteral("Feedback-raw requires exactly 10 zone integers [0..8]: ") + arrErr);
            }
            args << QStringLiteral("feedback-raw");
            for (int z : *zones) {
                args << QString::number(z);
            }
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerVibrationRaw) {
            QString arrErr;
            const auto zones = parseStrictIntArray(p.value(QStringLiteral("zones")), 10, 10, 0, 8, &arrErr);
            const auto freq = Validators::parseStrictVariantInt(p.value(QStringLiteral("frequency")), 1, 255);
            if (!zones || !freq) {
                return fail(QStringLiteral("Vibration-raw requires exactly 10 zone integers [0..8] and frequency [1..255]."));
            }
            args << QStringLiteral("vibration-raw");
            for (int z : *zones) {
                args << QString::number(z);
            }
            args << QString::number(*freq);
            return succeed(args);
        }

        if (request.operation == CliOperation::TriggerExpertRaw) {
            if (!request.expertConfirmed) {
                return fail(QStringLiteral("Expert raw trigger mode requires explicit confirmation."));
            }
            const auto mode = Validators::parseStrictVariantInt(p.value(QStringLiteral("mode")), 0, 255);
            if (!mode) {
                return fail(QStringLiteral("Expert trigger mode must be an integer between 0 and 255."));
            }
            args << QString::number(*mode);
            if (p.contains(QStringLiteral("params"))) {
                QString arrErr;
                const auto params = parseStrictIntArray(p.value(QStringLiteral("params")), 0, 9, 0, 255, &arrErr);
                if (!params) {
                    return fail(QStringLiteral("Expert trigger params must be 0..9 integers [0..255]: ") + arrErr);
                }
                for (int v : *params) {
                    args << QString::number(v);
                }
            }
            return succeed(args, QStringLiteral("Expert raw trigger command sent without safety presets."));
        }
        break;
    }

    default:
        break;
    }

    return fail(QStringLiteral("Unsupported CLI operation."), CliStatus::Unsupported);
}

CliRequest CommandBuilder::makeHelpRequest() {
    CliRequest req;
    req.operation = CliOperation::Help;
    return req;
}

CliRequest CommandBuilder::makeVersionRequest() {
    CliRequest req;
    req.operation = CliOperation::Version;
    return req;
}

CliRequest CommandBuilder::makeListRequest() {
    CliRequest req;
    req.operation = CliOperation::List;
    req.coalesceKey = QStringLiteral("list");
    return req;
}

CliRequest CommandBuilder::makeBatteryRequest(const DeviceKey& key, quint64 epoch) {
    CliRequest req;
    req.operation = CliOperation::Battery;
    req.target = key;
    req.epoch = epoch;
    req.timeoutMs = 3000;
    req.coalesceKey = QStringLiteral("battery:") + key.stableId();
    return req;
}

CliRequest CommandBuilder::makeInfoRequest(const DeviceKey& key, quint64 epoch) {
    CliRequest req;
    req.operation = CliOperation::Info;
    req.target = key;
    req.epoch = epoch;
    req.coalesceKey = QStringLiteral("info:") + key.stableId();
    return req;
}

CliRequest CommandBuilder::makePowerOffRequest(const DeviceKey& key, quint64 epoch, bool confirmed) {
    CliRequest req;
    req.operation = CliOperation::PowerOff;
    req.target = key;
    req.epoch = epoch;
    req.powerOffConfirmed = confirmed;
    return req;
}

CliRequest CommandBuilder::makeLightbarStateRequest(const DeviceKey& key, quint64 epoch, bool on) {
    CliRequest req;
    req.operation = CliOperation::LightbarState;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("state"), on ? QStringLiteral("on") : QStringLiteral("off"));
    return req;
}

CliRequest CommandBuilder::makeLightbarRgbRequest(const DeviceKey& key, quint64 epoch, int r, int g, int b, std::optional<int> brightness) {
    CliRequest req;
    req.operation = CliOperation::LightbarRgb;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("red"), r);
    req.payload.insert(QStringLiteral("green"), g);
    req.payload.insert(QStringLiteral("blue"), b);
    if (brightness.has_value()) {
        req.payload.insert(QStringLiteral("brightness"), *brightness);
    }
    return req;
}

CliRequest CommandBuilder::makeLedBrightnessRequest(const DeviceKey& key, quint64 epoch, int level) {
    CliRequest req;
    req.operation = CliOperation::LedBrightness;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("level"), level);
    return req;
}

CliRequest CommandBuilder::makePlayerLedsRequest(const DeviceKey& key, quint64 epoch, int pattern, bool instant) {
    CliRequest req;
    req.operation = CliOperation::PlayerLeds;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("pattern"), pattern);
    req.payload.insert(QStringLiteral("instant"), instant);
    return req;
}

CliRequest CommandBuilder::makeMicrophoneRequest(const DeviceKey& key, quint64 epoch, bool on) {
    CliRequest req;
    req.operation = CliOperation::Microphone;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("state"), on ? QStringLiteral("on") : QStringLiteral("off"));
    return req;
}

CliRequest CommandBuilder::makeMicrophoneLedRequest(const DeviceKey& key, quint64 epoch, MicLedState state) {
    CliRequest req;
    req.operation = CliOperation::MicrophoneLed;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("state"), micLedStateToString(state));
    return req;
}

CliRequest CommandBuilder::makeMicrophoneModeRequest(const DeviceKey& key, quint64 epoch, MicMode mode) {
    CliRequest req;
    req.operation = CliOperation::MicrophoneMode;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("mode"), micModeToString(mode));
    return req;
}

CliRequest CommandBuilder::makeMicrophoneVolumeRequest(const DeviceKey& key, quint64 epoch, int volume) {
    CliRequest req;
    req.operation = CliOperation::MicrophoneVolume;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("volume"), volume);
    return req;
}

CliRequest CommandBuilder::makeSpeakerRequest(const DeviceKey& key, quint64 epoch, SpeakerRoute route) {
    CliRequest req;
    req.operation = CliOperation::Speaker;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("route"), speakerRouteToString(route));
    return req;
}

CliRequest CommandBuilder::makeVolumeRequest(const DeviceKey& key, quint64 epoch, int volume) {
    CliRequest req;
    req.operation = CliOperation::Volume;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("volume"), volume);
    return req;
}

CliRequest CommandBuilder::makeAttenuationRequest(const DeviceKey& key, quint64 epoch, int rumble, int trigger) {
    CliRequest req;
    req.operation = CliOperation::Attenuation;
    req.target = key;
    req.epoch = epoch;
    req.payload.insert(QStringLiteral("rumble"), rumble);
    req.payload.insert(QStringLiteral("trigger"), trigger);
    return req;
}

CliRequest CommandBuilder::makeTriggerRequest(const DeviceKey& key, quint64 epoch, TriggerTarget target, const TriggerEffectSpec& spec, bool expertConfirmed) {
    CliRequest req;
    req.target = key;
    req.epoch = epoch;
    req.expertConfirmed = expertConfirmed;
    req.payload.insert(QStringLiteral("target"), triggerTargetToString(target));

    switch (spec.type) {
    case TriggerEffectType::Off:
        req.operation = CliOperation::TriggerOff;
        break;
    case TriggerEffectType::Feedback:
        req.operation = CliOperation::TriggerFeedback;
        req.payload.insert(QStringLiteral("position"), spec.position);
        req.payload.insert(QStringLiteral("strength"), spec.strength);
        break;
    case TriggerEffectType::Weapon:
        req.operation = CliOperation::TriggerWeapon;
        req.payload.insert(QStringLiteral("start"), spec.start);
        req.payload.insert(QStringLiteral("stop"), spec.stop);
        req.payload.insert(QStringLiteral("strength"), spec.strength);
        break;
    case TriggerEffectType::Bow:
        req.operation = CliOperation::TriggerBow;
        req.payload.insert(QStringLiteral("start"), spec.start);
        req.payload.insert(QStringLiteral("stop"), spec.stop);
        req.payload.insert(QStringLiteral("strength"), spec.strength);
        req.payload.insert(QStringLiteral("snap"), spec.snap);
        break;
    case TriggerEffectType::Galloping:
        req.operation = CliOperation::TriggerGalloping;
        req.payload.insert(QStringLiteral("start"), spec.start);
        req.payload.insert(QStringLiteral("stop"), spec.stop);
        req.payload.insert(QStringLiteral("first"), spec.first);
        req.payload.insert(QStringLiteral("second"), spec.second);
        req.payload.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    case TriggerEffectType::Machine:
        req.operation = CliOperation::TriggerMachine;
        req.payload.insert(QStringLiteral("start"), spec.start);
        req.payload.insert(QStringLiteral("stop"), spec.stop);
        req.payload.insert(QStringLiteral("a"), spec.strengthA);
        req.payload.insert(QStringLiteral("b"), spec.strengthB);
        req.payload.insert(QStringLiteral("frequency"), spec.frequency);
        req.payload.insert(QStringLiteral("period"), spec.period);
        break;
    case TriggerEffectType::Vibration:
        req.operation = CliOperation::TriggerVibration;
        req.payload.insert(QStringLiteral("position"), spec.position);
        req.payload.insert(QStringLiteral("amplitude"), spec.amplitude);
        req.payload.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    case TriggerEffectType::FeedbackRaw: {
        req.operation = CliOperation::TriggerFeedbackRaw;
        QVariantList zones;
        zones.reserve(10);
        for (int z : spec.zones) zones.append(z);
        req.payload.insert(QStringLiteral("zones"), zones);
        break;
    }
    case TriggerEffectType::VibrationRaw: {
        req.operation = CliOperation::TriggerVibrationRaw;
        QVariantList zones;
        zones.reserve(10);
        for (int z : spec.zones) zones.append(z);
        req.payload.insert(QStringLiteral("zones"), zones);
        req.payload.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    }
    case TriggerEffectType::ExpertRaw: {
        req.operation = CliOperation::TriggerExpertRaw;
        req.payload.insert(QStringLiteral("mode"), spec.expertMode);
        QVariantList params;
        params.reserve(spec.expertParams.size());
        for (int v : spec.expertParams) params.append(v);
        req.payload.insert(QStringLiteral("params"), params);
        break;
    }
    }
    return req;
}

} // namespace sensepanel
