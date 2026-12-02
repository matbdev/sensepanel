#include "app/AppController.h"
#include "profiles/ProfileApplier.h"
#include "profiles/ProfileRepository.h"
#include "services/DualSenseClient.h"
#include "services/FakeProcessRunner.h"

#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>

using namespace sensepanel;

class TestProfiles : public QObject {
    Q_OBJECT

private slots:
    // T07: Strict schema, atomic save, roundtrip, duplicate ID, missing sparse sections, oversize, invalid fields
    void testSchemaValidationAndRoundtrip() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        XdgPaths paths(dir.path());
        ProfileRepository repo(paths, false);

        // Built-in presets exist and have sparse safe settings (no unexpected mic change in "Sem efeitos")
        const auto presets = repo.builtInPresets();
        QCOMPARE(presets.size(), 4);
        const auto noFx = repo.findById(QStringLiteral("preset-sem-efeitos"));
        QVERIFY(noFx.has_value());
        QVERIFY(!noFx->settings.audio.micEnabled.has_value());
        QVERIFY(noFx->settings.triggers.left.has_value());
        QCOMPARE(noFx->settings.triggers.left->type, TriggerEffectType::Off);

        // Create & save sparse user profile
        ProfileRecord rec;
        rec.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        rec.name = QStringLiteral("Custom Arena");
        rec.settings.lighting.rgb = std::array<int, 3>{10, 120, 250};
        rec.settings.lighting.brightness = 180;
        TriggerEffectSpec w;
        w.type = TriggerEffectType::Weapon;
        w.start = 2;
        w.stop = 6;
        w.strength = 5;
        rec.settings.triggers.right = w;

        QString err;
        QVERIFY2(repo.saveProfile(rec, &err), qPrintable(err));

        const auto loaded = repo.findById(rec.id);
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->name, QStringLiteral("Custom Arena"));
        QVERIFY(loaded->settings.lighting.rgb.has_value());
        QCOMPARE((*loaded->settings.lighting.rgb)[2], 250);
        QVERIFY(!loaded->settings.audio.micEnabled.has_value()); // Sparse preserved!
        QVERIFY(!loaded->settings.triggers.left.has_value());
        QVERIFY(loaded->settings.triggers.right.has_value());
        QCOMPARE(loaded->settings.triggers.right->type, TriggerEffectType::Weapon);

        // Export & re-import duplicate ID -> receives brand-new UUID
        const QString exportPath = dir.filePath(QStringLiteral("exported.json"));
        QVERIFY(repo.exportToFile(*loaded, exportPath));
        const auto imported = repo.importFromFile(exportPath);
        QVERIFY(imported.ok);
        QVERIFY(imported.profile.id != rec.id);

        // Separate demo storage namespace never leaks into real storage
        ProfileRepository demoRepo(paths, true);
        QVERIFY(!demoRepo.findById(rec.id).has_value());
    }

    void testStrictRejections() {
        // Oversize > 256 KiB
        QByteArray huge(ProfileRepository::kMaxImportBytes + 64, ' ');
        QVERIFY(!ProfileRepository::fromJsonBytes(huge).ok);

        // Unknown top-level field
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 1,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "Evil",
            "exec": "/bin/sh",
            "settings": {}
        })").ok);

        // Unsupported schemaVersion
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 2,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "Future",
            "settings": {}
        })").ok);

        // Expert raw trigger rejected in profile JSON
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 1,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "RawHack",
            "settings": { "triggers": { "left": { "effect": "expert-raw" } } }
        })").ok);

        // Out-of-range RGB
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 1,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "BadColor",
            "settings": { "lighting": { "rgb": [0, 300, 10] } }
        })").ok);

        // Fractional number rejected
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 1,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "Float",
            "settings": { "lighting": { "brightness": 12.5 } }
        })").ok);

        // Cross-field trigger violation rejected
        QVERIFY(!ProfileRepository::fromJsonBytes(R"({
            "schemaVersion": 1,
            "id": "c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794",
            "name": "BadWeapon",
            "settings": { "triggers": { "right": { "effect": "weapon", "start": 6, "stop": 5, "strength": 4 } } }
        })").ok);
    }

    void testPartialApplyAbortAndAutoApplyOncePerEpoch() {
        FakeProcessRunner fake;
        fake.setLatencyMs(5);
        DualSenseClient client(&fake);
        DeviceCapabilities caps;
        caps.cliVersionVerified = true;
        client.setCapabilities(caps);

        ProfileRecord rec;
        rec.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        rec.name = QStringLiteral("MultiStep");
        rec.settings.lighting.enabled = true;
        rec.settings.lighting.rgb = std::array<int, 3>{0, 112, 255};
        rec.settings.audio.micEnabled = false;
        TriggerEffectSpec fb;
        fb.type = TriggerEffectType::Feedback;
        fb.position = 2;
        fb.strength = 4;
        rec.settings.triggers.right = fb;

        DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};

        const auto lightingSteps = ProfileApplier::planSteps(rec, key, 1, false, true);
        QCOMPARE(lightingSteps[0].request.operation, CliOperation::LightbarState);
        QCOMPARE(lightingSteps[0].request.payload.value(QStringLiteral("state")).toString(), QStringLiteral("off"));
        QCOMPARE(lightingSteps[1].request.operation, CliOperation::LightbarRgb);
        auto disabledProfile = rec;
        disabledProfile.settings.lighting.enabled = false;
        const auto disabledSteps = ProfileApplier::planSteps(disabledProfile, key, 1, false, true);
        for (const auto& step : disabledSteps) {
            QVERIFY(step.request.operation != CliOperation::LightbarRgb);
        }

        // Fail on the 2nd command (lightbar RGB) -> halts remaining commands and reports partial!
        int callIdx = 0;
        fake.setCustomHandler([&](const QString&, const QStringList&) {
            ++callIdx;
            ProcessOutput out;
            out.started = true;
            out.exitCode = 0;
            if (callIdx == 2) {
                out.stderrText = QStringLiteral("Error: write failed\n");
            }
            return out;
        });

        ProfileApplier applier(&client);
        ProfileApplyReport report;
        QEventLoop loop;
        applier.apply(rec, key, 1, false, true, [&](const ProfileApplyReport& r) {
            report = r;
            loop.quit();
        });
        loop.exec();

        QVERIFY(!report.completed);
        QVERIFY(report.partial);
        QCOMPARE(report.appliedCount, 1);
        QCOMPARE(report.totalCount, 4);
        QCOMPARE(report.skippedLabels.size(), 2);

        // Auto-apply skips mic when allowMicAutoApply == false
        const auto autoStepsNoMic = ProfileApplier::planSteps(rec, key, 1, true, false);
        QCOMPARE(autoStepsNoMic.size(), 3);
        for (const auto& st : autoStepsNoMic) {
            QVERIFY(st.request.operation != CliOperation::Microphone);
        }

        // Verify AppController auto-applies strictly ONCE per connection epoch even across repeated polls
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        AppController::Options opts;
        opts.startInDemo = true;
        opts.enableTray = false;
        opts.enablePlatformDaemons = false;
        opts.storageOverrideDir = dir.path();

        AppController ctrl(opts);
        QSignalSpy toastSpy(&ctrl, &AppController::toastRequested);
        ctrl.startInitialDiscovery();
        QTRY_VERIFY_WITH_TIMEOUT(ctrl.hasSelectedDevice(), 2000);

        // Associate preset-azul with opt-in autoApply
        ctrl.setSelectedDeviceAssociation(QStringLiteral("preset-azul"), true, false);
        toastSpy.clear();

        // Trigger multiple refresh polls -> should auto-apply once on the first poll, NOT repeat on subsequent polls!
        ctrl.refreshDevices();
        QTRY_VERIFY_WITH_TIMEOUT(toastSpy.count() >= 1, 2000);
        const int countAfterFirst = toastSpy.count();

        ctrl.refreshDevices();
        QTest::qWait(250);
        QCOMPARE(toastSpy.count(), countAfterFirst);
    }
};

QTEST_MAIN(TestProfiles)
#include "test_profiles.moc"
