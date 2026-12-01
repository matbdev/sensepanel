#include "services/CliParser.h"
#include "domain/Validators.h"

#include <QHash>
#include <QRegularExpression>

namespace sensepanel {

CliStatus CliParser::classifyStderr(const QString& stderrText, int exitCode) {
    const QString lower = stderrText.toLower();
    if (lower.contains(QStringLiteral("permission denied")) ||
        (lower.contains(QStringLiteral("failed to open")) && lower.contains(QStringLiteral("permission")))) {
        return CliStatus::PermissionDenied;
    }
    if (lower.contains(QStringLiteral("no devices found")) ||
        lower.contains(QStringLiteral("device not found"))) {
        return CliStatus::NoDevice;
    }
    if (lower.contains(QStringLiteral("timeout"))) {
        return CliStatus::Timeout;
    }
    if (lower.contains(QStringLiteral("invalid feature report")) ||
        lower.contains(QStringLiteral("error:")) ||
        lower.contains(QStringLiteral("write failed")) ||
        lower.contains(QStringLiteral("failed to open"))) {
        return CliStatus::HardwareError;
    }
    if (lower.contains(QStringLiteral("invalid")) || lower.contains(QStringLiteral("unknown command"))) {
        return CliStatus::InvalidInput;
    }
    if (exitCode != 0) {
        return CliStatus::HardwareError;
    }
    return CliStatus::Success;
}

ParsedList CliParser::parseList(const QString& stdoutText, const QString& stderrText, int exitCode) {
    ParsedList out;
    const QString errTrim = stderrText.trimmed();
    if (!errTrim.isEmpty()) {
        out.status = classifyStderr(errTrim, exitCode);
        out.message = errTrim;
        if (out.status != CliStatus::Success) {
            return out;
        }
    }
    if (exitCode != 0) {
        out.status = CliStatus::HardwareError;
        out.message = QStringLiteral("CLI exited with status %1 while listing devices.").arg(exitCode);
        return out;
    }

    QString normalized = stdoutText;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QChar('\r'), QChar('\n'));

    const QStringList rawLines = normalized.split(QChar('\n'), Qt::SkipEmptyParts);
    if (rawLines.isEmpty()) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Empty output from device list command.");
        return out;
    }

    // Parse lines: optional header like "Devices:" followed by " <serial> (USB|Bluetooth)"
    static const QRegularExpression entryRe(QStringLiteral("^\\s*(.+?)\\s+\\((USB|Bluetooth)\\)\\s*$"),
                                            QRegularExpression::CaseInsensitiveOption);
    bool sawHeader = false;
    QVector<DeviceSnapshot> parsed;

    for (const QString& rawLine : rawLines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (line.compare(QStringLiteral("Devices:"), Qt::CaseInsensitive) == 0) {
            sawHeader = true;
            continue;
        }
        const QRegularExpressionMatch m = entryRe.match(line);
        if (!m.hasMatch()) {
            out.status = CliStatus::ParseError;
            out.message = QStringLiteral("Unrecognized device list line: %1").arg(line.left(120));
            return out;
        }
        DeviceSnapshot snap;
        snap.connected = true;
        const QString rawSerial = m.captured(1).trimmed();
        snap.key.transport = transportFromString(m.captured(2));
        QString normSerial;
        if (Validators::validateSerial(rawSerial, &normSerial).ok) {
            snap.key.serial = normSerial;
            snap.accessState = AccessState::Accessible;
        } else {
            snap.key.serial = rawSerial;
            snap.accessState = AccessState::Unaddressable;
            snap.lastError = QStringLiteral("Device serial is unavailable or not in MAC format; writes are disabled.");
        }
        parsed.push_back(snap);
    }

    if (parsed.isEmpty() && !sawHeader) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Malformed device list response.");
        return out;
    }

    // Detect duplicate normalized serials (especially across USB + Bluetooth)
    QHash<QString, int> serialCounts;
    for (const auto& d : parsed) {
        if (d.key.hasTargetableSerial()) {
            serialCounts[d.key.normalizedSerial()] += 1;
        }
    }
    for (auto& d : parsed) {
        if (d.key.hasTargetableSerial() && serialCounts.value(d.key.normalizedSerial()) > 1) {
            d.ambiguousSerial = true;
            d.accessState = AccessState::Ambiguous;
            d.lastError = QStringLiteral("Same serial detected on multiple transports; disconnect one transport before writing.");
        }
    }

    out.status = parsed.isEmpty() ? CliStatus::NoDevice : CliStatus::Success;
    out.devices = std::move(parsed);
    return out;
}

ParsedBattery CliParser::parseBattery(const QString& stdoutText, const QString& stderrText, int exitCode, const QDateTime& now) {
    ParsedBattery out;
    const QString errTrim = stderrText.trimmed();
    if (!errTrim.isEmpty()) {
        out.status = classifyStderr(errTrim, exitCode);
        out.message = errTrim;
        if (out.status != CliStatus::Success) {
            return out;
        }
    }
    if (exitCode != 0) {
        out.status = CliStatus::HardwareError;
        out.message = QStringLiteral("Battery command exited with status %1.").arg(exitCode);
        return out;
    }

    QString line = stdoutText;
    line.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    line = line.trimmed();
    const QStringList tokens = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (tokens.size() != 2) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Unexpected battery output format: %1").arg(line.left(80));
        return out;
    }

    const auto pct = Validators::parseStrictInt(tokens[0], 0, 100);
    if (!pct.has_value()) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Battery percentage out of valid range [0..100]: %1").arg(tokens[0]);
        return out;
    }

    const QString stStr = tokens[1].toLower();
    if (stStr != QStringLiteral("discharging") &&
        stStr != QStringLiteral("charging") &&
        stStr != QStringLiteral("full") &&
        stStr != QStringLiteral("not-charging") &&
        stStr != QStringLiteral("unknown")) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Unknown battery status token: %1").arg(tokens[1]);
        return out;
    }

    BatteryReading reading;
    reading.status = batteryStatusFromString(stStr);
    reading.timestamp = now;
    reading.stale = false;
    // Per DUALSENSECTL.md & fixtures: "0 unknown" / "0 not-charging" mean unknown estimate, not literal 0%
    if ((reading.status == BatteryStatus::Unknown || reading.status == BatteryStatus::NotCharging) && *pct == 0) {
        reading.percent = std::nullopt;
    } else {
        reading.percent = *pct;
    }

    out.status = CliStatus::Success;
    out.reading = reading;
    return out;
}

ParsedInfo CliParser::parseInfo(const QString& stdoutText, const QString& stderrText, int exitCode, const QDateTime& now) {
    ParsedInfo out;
    const QString errTrim = stderrText.trimmed();
    if (!errTrim.isEmpty()) {
        out.status = classifyStderr(errTrim, exitCode);
        if (out.status == CliStatus::Success) {
            out.status = CliStatus::HardwareError;
        }
        out.message = errTrim;
        return out;
    }
    if (exitCode != 0) {
        out.status = CliStatus::HardwareError;
        out.message = QStringLiteral("Info command exited with status %1.").arg(exitCode);
        return out;
    }

    QString normalized = stdoutText;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QChar('\r'), QChar('\n'));

    const QStringList lines = normalized.split(QChar('\n'), Qt::SkipEmptyParts);
    if (lines.isEmpty()) {
        out.status = CliStatus::HardwareError;
        out.message = QStringLiteral("Empty response from controller info command.");
        return out;
    }

    FirmwareInfo info;
    info.timestamp = now;
    int validPairs = 0;

    for (const QString& raw : lines) {
        const int sep = raw.indexOf(QChar(':'));
        if (sep <= 0) {
            continue;
        }
        const QString key = raw.left(sep).trimmed();
        const QString val = raw.mid(sep + 1).trimmed();
        if (key.isEmpty()) {
            continue;
        }
        ++validPairs;
        if (key.compare(QStringLiteral("Hardware"), Qt::CaseInsensitive) == 0) {
            info.hardware = val;
        } else if (key.compare(QStringLiteral("Build date"), Qt::CaseInsensitive) == 0) {
            info.buildDate = val;
        } else if (key.compare(QStringLiteral("Firmware"), Qt::CaseInsensitive) == 0) {
            info.firmware = val;
        } else if (key.compare(QStringLiteral("Fw version"), Qt::CaseInsensitive) == 0) {
            info.fwVersion = val;
        } else if (key.compare(QStringLiteral("Sw series"), Qt::CaseInsensitive) == 0) {
            info.swSeries = val;
        } else if (key.compare(QStringLiteral("Update version"), Qt::CaseInsensitive) == 0) {
            info.updateVersion = val;
        } else {
            info.extraFields.insert(key, val);
        }
    }

    if (validPairs == 0) {
        out.status = CliStatus::ParseError;
        out.message = QStringLiteral("Controller info response contained no recognizable key-value pairs.");
        return out;
    }

    out.status = CliStatus::Success;
    out.info = info;
    return out;
}

CliResult CliParser::classifyWrite(const CliRequest& req,
                                   const QString& stdoutText,
                                   const QString& stderrText,
                                   int exitCode,
                                   qint64 elapsedMs,
                                   const QStringList& args) {
    CliResult res;
    res.operation = req.operation;
    res.target = req.target;
    res.stdoutText = stdoutText;
    res.stderrText = stderrText;
    res.exitCode = exitCode;
    res.elapsedMs = elapsedMs;
    res.epoch = req.epoch;
    res.sequence = req.sequence;
    res.executedArgs = args;

    const QString errTrim = stderrText.trimmed();
    const QString outTrim = stdoutText.trimmed();

    // Check stderr even when exit code is 0 (dualsense_send_output_report logs Error: and returns 0)
    if (!errTrim.isEmpty()) {
        res.status = classifyStderr(errTrim, exitCode);
        if (res.status == CliStatus::Success) {
            res.status = CliStatus::HardwareError;
        }
        res.message = errTrim;
        return res;
    }

    if (exitCode != 0) {
        res.status = CliStatus::HardwareError;
        res.message = outTrim.isEmpty()
            ? QStringLiteral("Command failed with exit code %1.").arg(exitCode)
            : outTrim;
        return res;
    }

    // Known benign stdout warning on galloping frequency > 8
    if (req.operation == CliOperation::TriggerGalloping && !outTrim.isEmpty()) {
        res.warning = outTrim;
    }

    // Writes have no hardware readback -> SentUnverified
    res.status = CliStatus::SentUnverified;
    res.message = QStringLiteral("Command sent (not hardware-verified).");
    return res;
}

QString CliParser::parseVersion(const QString& stdoutText, const QString& stderrText, int exitCode) {
    if (exitCode != 0 || !stderrText.trimmed().isEmpty()) {
        return {};
    }
    const QString trimmed = stdoutText.trimmed();
    static const QRegularExpression verRe(QStringLiteral("^v?([0-9]+\\.[0-9]+(?:\\.[0-9]+)?(?:-[A-Za-z0-9._-]+)?)$"));
    const auto m = verRe.match(trimmed);
    return m.hasMatch() ? m.captured(1) : trimmed.left(40);
}

DeviceCapabilities CliParser::evaluateCapabilities(const QString& cliPath,
                                                   bool trustedLocation,
                                                   const QString& versionText,
                                                   const QString& helpText) {
    DeviceCapabilities caps;
    caps.cliPath = cliPath;
    caps.cliTrustedLocation = trustedLocation;
    caps.cliVersion = versionText.trimmed();

    if (cliPath.isEmpty()) {
        caps.listAndRead = CapabilityState::Unsupported;
        return caps;
    }

    const bool hasList = helpText.contains(QStringLiteral("-l"));
    const bool hasBattery = helpText.contains(QStringLiteral("battery"));
    const bool hasInfo = helpText.contains(QStringLiteral("info"));
    const bool hasLightbar = helpText.contains(QStringLiteral("lightbar"));
    const bool hasTrigger = helpText.contains(QStringLiteral("trigger"));
    const bool hasSpeaker = helpText.contains(QStringLiteral("speaker"));
    const bool hasAttenuation = helpText.contains(QStringLiteral("attenuation"));
    const bool hasPowerOff = helpText.contains(QStringLiteral("power-off"));

    caps.listAndRead = (hasList && hasBattery && hasInfo)
        ? CapabilityState::Available
        : CapabilityState::Unknown;

    const bool isVerified07 = (caps.cliVersion == QStringLiteral("0.7.0")) &&
                              hasList && hasBattery && hasInfo &&
                              hasLightbar && hasTrigger && hasSpeaker && hasAttenuation;

    caps.cliVersionVerified = isVerified07;
    caps.readOnlyFallback = !isVerified07;

    if (isVerified07) {
        caps.lighting = CapabilityState::Available;
        caps.triggers = CapabilityState::Available;
        caps.audio = CapabilityState::Available;
        caps.monoHeadphone = CapabilityState::Available; // Confirmed in inspected 0.7.0 source
        caps.haptics = CapabilityState::Available;
        caps.powerOff = hasPowerOff ? CapabilityState::Available : CapabilityState::Unsupported;
        caps.expertRaw = CapabilityState::Available;
    } else {
        // Unknown CLI version: safe read-only fallback until schema verified
        caps.lighting = CapabilityState::Unsupported;
        caps.triggers = CapabilityState::Unsupported;
        caps.audio = CapabilityState::Unsupported;
        caps.monoHeadphone = CapabilityState::Unsupported;
        caps.haptics = CapabilityState::Unsupported;
        caps.powerOff = CapabilityState::Unsupported;
        caps.expertRaw = CapabilityState::Unsupported;
    }

    return caps;
}

} // namespace sensepanel
