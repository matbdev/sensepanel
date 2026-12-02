#include "services/CliParser.h"
#include "services/CommandBuilder.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

using namespace sensepanel;

class TestCliParser : public QObject {
    Q_OBJECT

private:
    QJsonObject findFixture(const QString& id) {
        QFile f(QStringLiteral(SENSEPANEL_SOURCE_DIR) + QStringLiteral("/fixtures/cli-fixtures.json"));
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        const QJsonArray cases = doc.object().value(QStringLiteral("cases")).toArray();
        for (const QJsonValue& v : cases) {
            if (v.toObject().value(QStringLiteral("id")).toString() == id) {
                return v.toObject();
            }
        }
        return {};
    }

private slots:
    // T03: Fixture-driven parser verification
    void testListFixtures() {
        {
            const auto fx = findFixture(QStringLiteral("list-multiple"));
            const auto r = CliParser::parseList(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.devices.size(), 2);
            QCOMPARE(r.devices[0].key.serial, QStringLiteral("00:11:22:33:44:55"));
            QCOMPARE(r.devices[0].key.transport, Transport::Bluetooth);
            QVERIFY(r.devices[0].canAcceptWrites());
            QCOMPARE(r.devices[1].key.serial, QStringLiteral("66:77:88:99:AA:BB"));
            QCOMPARE(r.devices[1].key.transport, Transport::Usb);
            QVERIFY(r.devices[1].canAcceptWrites());
        }
        {
            const auto fx = findFixture(QStringLiteral("list-duplicate"));
            const auto r = CliParser::parseList(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.devices.size(), 2);
            QVERIFY(r.devices[0].ambiguousSerial);
            QVERIFY(r.devices[1].ambiguousSerial);
            QCOMPARE(r.devices[0].accessState, AccessState::Ambiguous);
            QVERIFY(!r.devices[0].canAcceptWrites());
            QVERIFY(!r.devices[1].canAcceptWrites());
        }
        {
            const auto fx = findFixture(QStringLiteral("list-unknown"));
            const auto r = CliParser::parseList(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.devices.size(), 1);
            QCOMPARE(r.devices[0].accessState, AccessState::Unaddressable);
            QVERIFY(!r.devices[0].canAcceptWrites());
        }
        {
            const auto fx = findFixture(QStringLiteral("list-none"));
            const auto r = CliParser::parseList(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::NoDevice);
        }
        {
            const auto fx = findFixture(QStringLiteral("list-invalid"));
            const auto r = CliParser::parseList(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::ParseError);
        }
    }

    void testBatteryFixtures() {
        {
            const auto fx = findFixture(QStringLiteral("battery-discharging"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.reading.percent.value_or(-1), 85);
            QCOMPARE(r.reading.status, BatteryStatus::Discharging);
            QVERIFY(r.reading.isKnownEstimate());
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-charging"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.reading.percent.value_or(-1), 95);
            QCOMPARE(r.reading.status, BatteryStatus::Charging);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-full"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.reading.percent.value_or(-1), 100);
            QCOMPARE(r.reading.status, BatteryStatus::Full);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-not-charging"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QVERIFY(!r.reading.percent.has_value());
            QVERIFY(!r.reading.isKnownEstimate());
            QCOMPARE(r.reading.status, BatteryStatus::NotCharging);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-unknown"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QVERIFY(!r.reading.percent.has_value());
            QVERIFY(!r.reading.isKnownEstimate());
            QCOMPARE(r.reading.status, BatteryStatus::Unknown);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-crlf"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.reading.percent.value_or(-1), 45);
            QCOMPARE(r.reading.status, BatteryStatus::Charging);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-invalid"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::ParseError);
        }
        {
            const auto fx = findFixture(QStringLiteral("battery-timeout"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QVERIFY(r.status == CliStatus::Timeout || r.status == CliStatus::HardwareError);
        }
        {
            const auto fx = findFixture(QStringLiteral("permission"));
            const auto r = CliParser::parseBattery(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::PermissionDenied);
        }
    }

    void testInfoAndWriteFixtures() {
        {
            const auto fx = findFixture(QStringLiteral("info-good"));
            const auto r = CliParser::parseInfo(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::Success);
            QCOMPARE(r.info.hardware, QStringLiteral("1234"));
            QCOMPARE(r.info.fwVersion, QStringLiteral("1 2 3"));
            QCOMPARE(r.info.updateVersion, QStringLiteral("0307"));
        }
        {
            const auto fx = findFixture(QStringLiteral("info-zero-error"));
            const auto r = CliParser::parseInfo(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt());
            QCOMPARE(r.status, CliStatus::HardwareError);
        }
        {
            const auto fx = findFixture(QStringLiteral("write-good"));
            DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};
            const auto req = CommandBuilder::makeLightbarRgbRequest(key, 1, 0, 112, 255, 160);
            const auto r = CliParser::classifyWrite(req, fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt(), 12, {});
            QCOMPARE(r.status, CliStatus::SentUnverified);
        }
        {
            const auto fx = findFixture(QStringLiteral("write-zero-error"));
            DeviceKey key{QStringLiteral("00:11:22:33:44:55"), Transport::Bluetooth};
            const auto req = CommandBuilder::makeLightbarRgbRequest(key, 1, 0, 112, 255, 160);
            const auto r = CliParser::classifyWrite(req, fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt(), 12, {});
            QCOMPARE(r.status, CliStatus::HardwareError);
        }
    }

    void testVersionAndCapabilities() {
        const auto fx = findFixture(QStringLiteral("version"));
        QCOMPARE(CliParser::parseVersion(fx["stdout"].toString(), fx["stderr"].toString(), fx["exitCode"].toInt()),
                 QStringLiteral("0.7.0"));

        const QString fullHelp = QStringLiteral("-l battery info power-off lightbar trigger speaker attenuation");
        const auto caps07 = CliParser::evaluateCapabilities(QStringLiteral("/usr/local/bin/dualsensectl"), true, QStringLiteral("0.7.0"), fullHelp);
        QVERIFY(caps07.cliVersionVerified);
        QVERIFY(!caps07.readOnlyFallback);
        QCOMPARE(caps07.monoHeadphone, CapabilityState::Available);

        const auto capsUnknown = CliParser::evaluateCapabilities(QStringLiteral("/usr/local/bin/dualsensectl"), true, QStringLiteral("9.9.9"), fullHelp);
        QVERIFY(!capsUnknown.cliVersionVerified);
        QVERIFY(capsUnknown.readOnlyFallback);
        QCOMPARE(capsUnknown.listAndRead, CapabilityState::Available);
        QCOMPARE(capsUnknown.lighting, CapabilityState::Unsupported);
    }
};

QTEST_MAIN(TestCliParser)
#include "test_cli_parser.moc"
