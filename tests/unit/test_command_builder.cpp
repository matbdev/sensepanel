#include "domain/Types.h"
#include "domain/Validators.h"
#include "services/CommandBuilder.h"

#include <QtTest>

using namespace sensepanel;

class TestCommandBuilder : public QObject {
    Q_OBJECT

private:
    DeviceKey btKey{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};
    DeviceKey usbKey{QStringLiteral("66:77:88:99:aa:bb"), Transport::Usb};

private slots:
    // T01: Every safe catalog command has exact argument order, target, boundaries and optional args
    void testGlobalCommands() {
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeHelpRequest()).args,
                 QStringList{QStringLiteral("--help")});
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeVersionRequest()).args,
                 QStringList{QStringLiteral("--version")});
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeListRequest()).args,
                 QStringList{QStringLiteral("-l")});
    }

    void testDeviceReadAndPowerOff() {
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeBatteryRequest(btKey, 1)).args,
                 (QStringList{QStringLiteral("-d"), QStringLiteral("00:11:22:33:44:55"), QStringLiteral("battery")}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeInfoRequest(usbKey, 1)).args,
                 (QStringList{QStringLiteral("-d"), QStringLiteral("66:77:88:99:AA:BB"), QStringLiteral("info")}));

        // Power-off requires BT and explicit confirmation
        QVERIFY(!CommandBuilder::build(CommandBuilder::makePowerOffRequest(btKey, 1, false)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makePowerOffRequest(usbKey, 1, true)).ok);
        auto po = CommandBuilder::build(CommandBuilder::makePowerOffRequest(btKey, 1, true));
        QVERIFY(po.ok);
        QCOMPARE(po.args, (QStringList{QStringLiteral("-d"), QStringLiteral("00:11:22:33:44:55"), QStringLiteral("power-off")}));
    }

    void testLightingAndLeds() {
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLightbarStateRequest(btKey, 1, true)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "lightbar", "on"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLightbarStateRequest(btKey, 1, false)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "lightbar", "off"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLightbarRgbRequest(btKey, 1, 0, 112, 255)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "lightbar", "0", "112", "255"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLightbarRgbRequest(btKey, 1, 0, 112, 255, 160)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "lightbar", "0", "112", "255", "160"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLedBrightnessRequest(btKey, 1, 0)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "led-brightness", "0"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeLedBrightnessRequest(btKey, 1, 2)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "led-brightness", "2"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makePlayerLedsRequest(btKey, 1, 3, false)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "player-leds", "3"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makePlayerLedsRequest(btKey, 1, 7, true)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "player-leds", "7", "instant"}));
    }

    void testAudioAndHaptics() {
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeMicrophoneRequest(btKey, 1, true)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "microphone", "on"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeMicrophoneLedRequest(btKey, 1, MicLedState::Pulse)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "microphone-led", "pulse"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeMicrophoneModeRequest(btKey, 1, MicMode::Asr)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "microphone-mode", "asr"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeMicrophoneVolumeRequest(btKey, 1, 180)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "microphone-volume", "180"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeSpeakerRequest(btKey, 1, SpeakerRoute::Both)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "speaker", "both"}));

        // monoheadphone blocked unless capability verified
        CommandBuilder::BuildContext defaultCtx;
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeSpeakerRequest(btKey, 1, SpeakerRoute::MonoHeadphone), defaultCtx).ok);
        CommandBuilder::BuildContext monoCtx;
        monoCtx.monoHeadphoneSupported = true;
        auto mono = CommandBuilder::build(CommandBuilder::makeSpeakerRequest(btKey, 1, SpeakerRoute::MonoHeadphone), monoCtx);
        QVERIFY(mono.ok);
        QCOMPARE(mono.args, (QStringList{"-d", "00:11:22:33:44:55", "speaker", "monoheadphone"}));

        QCOMPARE(CommandBuilder::build(CommandBuilder::makeVolumeRequest(btKey, 1, 200)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "volume", "200"}));
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeAttenuationRequest(btKey, 1, 0, 7)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "attenuation", "0", "7"}));
    }

    void testAllTypedTriggers() {
        TriggerEffectSpec spec;

        spec.type = TriggerEffectType::Off;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Both, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "both", "off"}));

        spec.type = TriggerEffectType::Feedback;
        spec.position = 3;
        spec.strength = 6;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "left", "feedback", "3", "6"}));

        spec.type = TriggerEffectType::Weapon;
        spec.start = 2;
        spec.stop = 8;
        spec.strength = 8;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Right, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "right", "weapon", "2", "8", "8"}));

        spec.type = TriggerEffectType::Bow;
        spec.start = 1;
        spec.stop = 7;
        spec.strength = 5;
        spec.snap = 8;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "left", "bow", "1", "7", "5", "8"}));

        spec.type = TriggerEffectType::Galloping;
        spec.start = 0;
        spec.stop = 9;
        spec.first = 0;
        spec.second = 7;
        spec.frequency = 6;
        auto gal = CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Right, spec));
        QVERIFY(gal.ok);
        QVERIFY(gal.warning.isEmpty());
        QCOMPARE(gal.args, (QStringList{"-d", "00:11:22:33:44:55", "trigger", "right", "galloping", "0", "9", "0", "7", "6"}));

        spec.frequency = 20;
        auto galWarn = CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Right, spec));
        QVERIFY(galWarn.ok);
        QVERIFY(!galWarn.warning.isEmpty());

        spec.type = TriggerEffectType::Machine;
        spec.start = 1;
        spec.stop = 9;
        spec.strengthA = 0;
        spec.strengthB = 7;
        spec.frequency = 12;
        spec.period = 255;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Both, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "both", "machine", "1", "9", "0", "7", "12", "255"}));

        spec.type = TriggerEffectType::Vibration;
        spec.position = 9;
        spec.amplitude = 8;
        spec.frequency = 40;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "left", "vibration", "9", "8", "40"}));

        spec.type = TriggerEffectType::FeedbackRaw;
        spec.zones = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0};
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Right, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "right", "feedback-raw",
                              "0", "1", "2", "3", "4", "5", "6", "7", "8", "0"}));

        spec.type = TriggerEffectType::VibrationRaw;
        spec.zones = {1, 2, 3, 4, 5, 6, 7, 8, 0, 1};
        spec.frequency = 15;
        QCOMPARE(CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec)).args,
                 (QStringList{"-d", "00:11:22:33:44:55", "trigger", "left", "vibration-raw",
                              "1", "2", "3", "4", "5", "6", "7", "8", "0", "1", "15"}));

        // Expert raw blocked without confirmation
        spec.type = TriggerEffectType::ExpertRaw;
        spec.expertMode = 38;
        spec.expertParams = {1, 2, 255};
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec, false)).ok);
        auto expOk = CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, spec, true));
        QVERIFY(expOk.ok);
        QCOMPARE(expOk.args, (QStringList{"-d", "00:11:22:33:44:55", "trigger", "left", "38", "1", "2", "255"}));
    }

    // T02: Reject negative, overflow, fraction, unknown effect, invalid cross-range, wrong 10-zone count, invalid/injection serial
    void testInvalidInputsRejected() {
        // Invalid serials & shell injection attempts
        const QStringList badSerials = {
            QStringLiteral("???"),
            QStringLiteral(""),
            QStringLiteral("00:11:22:33:44:55; rm -rf /"),
            QStringLiteral("00:11:22:33:44:55\n--help"),
            QStringLiteral(" 00:11:22:33:44:55 "),
            QStringLiteral("/dev/hidraw0"),
            QStringLiteral("GG:11:22:33:44:55")
        };
        for (const QString& s : badSerials) {
            DeviceKey bad{s, Transport::Usb};
            QVERIFY2(!CommandBuilder::build(CommandBuilder::makeBatteryRequest(bad, 1)).ok,
                     qPrintable(QStringLiteral("Accepted invalid serial: ") + s));
        }

        // Untargeted write forbidden
        CliRequest untargeted;
        untargeted.operation = CliOperation::LightbarState;
        untargeted.payload.insert(QStringLiteral("state"), QStringLiteral("on"));
        QVERIFY(!CommandBuilder::build(untargeted).ok);

        // Negative, overflow, float, string non-int
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeLightbarRgbRequest(btKey, 1, -1, 0, 0)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeLightbarRgbRequest(btKey, 1, 256, 0, 0)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeLightbarRgbRequest(btKey, 1, 0, 0, 0, 300)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeLedBrightnessRequest(btKey, 1, 3)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makePlayerLedsRequest(btKey, 1, 8, false)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeAttenuationRequest(btKey, 1, 8, 0)).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeAttenuationRequest(btKey, 1, -1, 0)).ok);

        // Fractional value in payload
        CliRequest fracReq;
        fracReq.operation = CliOperation::Volume;
        fracReq.target = btKey;
        fracReq.payload.insert(QStringLiteral("volume"), 12.5);
        QVERIFY(!CommandBuilder::build(fracReq).ok);

        // Cross-field trigger inequalities
        TriggerEffectSpec badWeapon;
        badWeapon.type = TriggerEffectType::Weapon;
        badWeapon.start = 5;
        badWeapon.stop = 5; // must be > start
        badWeapon.strength = 4;
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, badWeapon)).ok);

        TriggerEffectSpec badGal;
        badGal.type = TriggerEffectType::Galloping;
        badGal.start = 2;
        badGal.stop = 5;
        badGal.first = 4;
        badGal.second = 4; // must be > first
        badGal.frequency = 3;
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, badGal)).ok);

        TriggerEffectSpec badVibRaw;
        badVibRaw.type = TriggerEffectType::VibrationRaw;
        badVibRaw.zones = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        badVibRaw.frequency = 0; // app requires >= 1
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, badVibRaw)).ok);

        // Wrong 10-zone count
        CliRequest shortZones;
        shortZones.operation = CliOperation::TriggerFeedbackRaw;
        shortZones.target = btKey;
        shortZones.payload.insert(QStringLiteral("target"), QStringLiteral("left"));
        shortZones.payload.insert(QStringLiteral("zones"), QVariantList{1, 2, 3});
        QVERIFY(!CommandBuilder::build(shortZones).ok);

        // Expert raw > 9 params
        TriggerEffectSpec tooManyExp;
        tooManyExp.type = TriggerEffectType::ExpertRaw;
        tooManyExp.expertMode = 1;
        tooManyExp.expertParams = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeTriggerRequest(btKey, 1, TriggerTarget::Left, tooManyExp, true)).ok);

        // Read-only fallback blocks writes, permits reads
        CommandBuilder::BuildContext roCtx;
        roCtx.readOnlyFallback = true;
        QVERIFY(CommandBuilder::build(CommandBuilder::makeBatteryRequest(btKey, 1), roCtx).ok);
        QVERIFY(!CommandBuilder::build(CommandBuilder::makeLightbarStateRequest(btKey, 1, true), roCtx).ok);
    }

    void testPlayerLedBitmasksAndRedaction() {
        QCOMPARE(Validators::playerLedBits(0), (std::array<bool, 5>{false, false, false, false, false}));
        QCOMPARE(Validators::playerLedBits(1), (std::array<bool, 5>{false, false, true, false, false}));
        QCOMPARE(Validators::playerLedBits(5), (std::array<bool, 5>{true, true, true, true, true}));
        QCOMPARE(Validators::playerLedBits(6), (std::array<bool, 5>{true, false, false, false, true}));
        QCOMPARE(Validators::playerLedBits(7), (std::array<bool, 5>{false, true, true, true, false}));

        const QString redacted = Validators::redactSensitiveText(
            QStringLiteral("Device 00:11:22:33:44:55 at /org/bluez/hci0/dev_AA_BB_CC_DD_EE_FF"));
        QVERIFY(!redacted.contains(QStringLiteral("00:11:22:33:44:55")));
        QVERIFY(!redacted.contains(QStringLiteral("AA_BB_CC_DD_EE_FF")));
        QVERIFY(redacted.contains(QStringLiteral("[REDACTED-SERIAL]")));
    }
};

QTEST_MAIN(TestCommandBuilder)
#include "test_command_builder.moc"
