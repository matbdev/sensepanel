#pragma once

#include "domain/Types.h"

#include <QVector>

namespace sensepanel {

struct ParsedList {
    CliStatus status = CliStatus::Success;
    QVector<DeviceSnapshot> devices;
    QString message;
};

struct ParsedBattery {
    CliStatus status = CliStatus::Success;
    BatteryReading reading;
    QString message;
};

struct ParsedInfo {
    CliStatus status = CliStatus::Success;
    FirmwareInfo info;
    QString message;
};

class CliParser {
public:
    static CliStatus classifyStderr(const QString& stderrText, int exitCode);
    static ParsedList parseList(const QString& stdoutText, const QString& stderrText, int exitCode);
    static ParsedBattery parseBattery(const QString& stdoutText, const QString& stderrText, int exitCode, const QDateTime& now = QDateTime::currentDateTimeUtc());
    static ParsedInfo parseInfo(const QString& stdoutText, const QString& stderrText, int exitCode, const QDateTime& now = QDateTime::currentDateTimeUtc());
    static CliResult classifyWrite(const CliRequest& req, const QString& stdoutText, const QString& stderrText, int exitCode, qint64 elapsedMs, const QStringList& args);
    static QString parseVersion(const QString& stdoutText, const QString& stderrText, int exitCode);
    static DeviceCapabilities evaluateCapabilities(const QString& cliPath, bool trustedLocation, const QString& versionText, const QString& helpText);
};

} // namespace sensepanel
