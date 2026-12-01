#include "domain/Validators.h"

#include <QDir>
#include <QRegularExpression>
#include <QStandardPaths>
#include <cmath>

namespace sensepanel::Validators {

std::optional<int> parseStrictInt(const QString& text, int minVal, int maxVal) {
    static const QRegularExpression intRe(QStringLiteral("^[0-9]+$"));
    if (text.isEmpty() || !intRe.match(text).hasMatch()) {
        return std::nullopt;
    }
    bool ok = false;
    const qlonglong val = text.toLongLong(&ok, 10);
    if (!ok || val < minVal || val > maxVal) {
        return std::nullopt;
    }
    return static_cast<int>(val);
}

std::optional<int> parseStrictVariantInt(const QVariant& value, int minVal, int maxVal) {
    if (!value.isValid() || value.isNull()) {
        return std::nullopt;
    }
    const int typeId = value.typeId();
    if (typeId == QMetaType::Bool) {
        return std::nullopt;
    }
    if (typeId == QMetaType::Int || typeId == QMetaType::UInt ||
        typeId == QMetaType::LongLong || typeId == QMetaType::ULongLong ||
        typeId == QMetaType::Short || typeId == QMetaType::UShort) {
        bool ok = false;
        const qlonglong v = value.toLongLong(&ok);
        if (!ok || v < minVal || v > maxVal) {
            return std::nullopt;
        }
        return static_cast<int>(v);
    }
    if (typeId == QMetaType::Double || typeId == QMetaType::Float) {
        const double d = value.toDouble();
        if (!std::isfinite(d) || std::floor(d) != d) {
            return std::nullopt;
        }
        if (d < static_cast<double>(minVal) || d > static_cast<double>(maxVal)) {
            return std::nullopt;
        }
        return static_cast<int>(d);
    }
    if (typeId == QMetaType::QString) {
        return parseStrictInt(value.toString(), minVal, maxVal);
    }
    return std::nullopt;
}

ValidationResult validateSerial(const QString& serial, QString* normalizedOut) {
    // Reject control characters, newlines, whitespace padding or non-MAC formats
    for (const QChar c : serial) {
        if (c.isSpace() || c.category() == QChar::Other_Control) {
            return ValidationResult::invalid(QStringLiteral("Serial contains invalid whitespace or control characters."));
        }
    }
    const QString upper = serial.toUpper();
    static const QRegularExpression macRe(QStringLiteral("^([0-9A-F]{2}:){5}[0-9A-F]{2}$"));
    if (!macRe.match(upper).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Serial must match XX:XX:XX:XX:XX:XX hexadecimal format."));
    }
    if (normalizedOut) {
        *normalizedOut = upper;
    }
    return ValidationResult::valid();
}

ValidationResult validateHexColor(const QString& hex, std::array<int, 3>* rgbOut) {
    static const QRegularExpression hexRe(QStringLiteral("^#([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})$"));
    const QRegularExpressionMatch m = hexRe.match(hex.trimmed());
    if (!m.hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Color must be formatted as #RRGGBB."));
    }
    if (rgbOut) {
        (*rgbOut)[0] = m.captured(1).toInt(nullptr, 16);
        (*rgbOut)[1] = m.captured(2).toInt(nullptr, 16);
        (*rgbOut)[2] = m.captured(3).toInt(nullptr, 16);
    }
    return ValidationResult::valid();
}

QString rgbToHex(int r, int g, int b) {
    const int cr = qBound(0, r, 255);
    const int cg = qBound(0, g, 255);
    const int cb = qBound(0, b, 255);
    return QStringLiteral("#%1%2%3")
        .arg(cr, 2, 16, QLatin1Char('0'))
        .arg(cg, 2, 16, QLatin1Char('0'))
        .arg(cb, 2, 16, QLatin1Char('0'))
        .toUpper();
}

ValidationResult validateRgb(int r, int g, int b, std::optional<int> brightness) {
    if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) {
        return ValidationResult::invalid(QStringLiteral("RGB channels must each be between 0 and 255."));
    }
    if (brightness.has_value() && (*brightness < 0 || *brightness > 255)) {
        return ValidationResult::invalid(QStringLiteral("Brightness must be between 0 and 255."));
    }
    return ValidationResult::valid();
}

ValidationResult validateLedBrightness(int level) {
    if (level < 0 || level > 2) {
        return ValidationResult::invalid(QStringLiteral("Auxiliary LED brightness must be between 0 and 2."));
    }
    return ValidationResult::valid();
}

ValidationResult validatePlayerLeds(int pattern) {
    if (pattern < 0 || pattern > 7) {
        return ValidationResult::invalid(QStringLiteral("Player LED pattern must be between 0 and 7."));
    }
    return ValidationResult::valid();
}

ValidationResult validateVolume(int volume) {
    if (volume < 0 || volume > 255) {
        return ValidationResult::invalid(QStringLiteral("Volume must be between 0 and 255."));
    }
    return ValidationResult::valid();
}

ValidationResult validateAttenuation(int rumble, int trigger) {
    if (rumble < 0 || rumble > 7) {
        return ValidationResult::invalid(QStringLiteral("Rumble attenuation must be between 0 and 7."));
    }
    if (trigger < 0 || trigger > 7) {
        return ValidationResult::invalid(QStringLiteral("Trigger attenuation must be between 0 and 7."));
    }
    return ValidationResult::valid();
}

ValidationResult validateTriggerEffect(const TriggerEffectSpec& spec, bool allowExpertRaw) {
    switch (spec.type) {
    case TriggerEffectType::Off:
        return ValidationResult::valid();

    case TriggerEffectType::Feedback:
        if (spec.position < 0 || spec.position > 9) {
            return ValidationResult::invalid(QStringLiteral("Feedback position must be between 0 and 9."));
        }
        if (spec.strength < 1 || spec.strength > 8) {
            return ValidationResult::invalid(QStringLiteral("Feedback strength must be between 1 and 8."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::Weapon:
        if (spec.start < 2 || spec.start > 7) {
            return ValidationResult::invalid(QStringLiteral("Weapon start must be between 2 and 7."));
        }
        if (spec.stop < 3 || spec.stop > 8 || spec.stop <= spec.start) {
            return ValidationResult::invalid(QStringLiteral("Weapon stop must be between start+1 and 8."));
        }
        if (spec.strength < 1 || spec.strength > 8) {
            return ValidationResult::invalid(QStringLiteral("Weapon strength must be between 1 and 8."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::Bow:
        if (spec.start < 1 || spec.start > 7) {
            return ValidationResult::invalid(QStringLiteral("Bow start must be between 1 and 7."));
        }
        if (spec.stop < 2 || spec.stop > 8 || spec.stop <= spec.start) {
            return ValidationResult::invalid(QStringLiteral("Bow stop must be between start+1 and 8."));
        }
        if (spec.strength < 1 || spec.strength > 8) {
            return ValidationResult::invalid(QStringLiteral("Bow strength must be between 1 and 8."));
        }
        if (spec.snap < 1 || spec.snap > 8) {
            return ValidationResult::invalid(QStringLiteral("Bow snap force must be between 1 and 8."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::Galloping: {
        if (spec.start < 0 || spec.start > 8) {
            return ValidationResult::invalid(QStringLiteral("Galloping start must be between 0 and 8."));
        }
        if (spec.stop < 1 || spec.stop > 9 || spec.stop <= spec.start) {
            return ValidationResult::invalid(QStringLiteral("Galloping stop must be between start+1 and 9."));
        }
        if (spec.first < 0 || spec.first > 6) {
            return ValidationResult::invalid(QStringLiteral("Galloping first foot must be between 0 and 6."));
        }
        if (spec.second < 1 || spec.second > 7 || spec.second <= spec.first) {
            return ValidationResult::invalid(QStringLiteral("Galloping second foot must be between first+1 and 7."));
        }
        if (spec.frequency < 1 || spec.frequency > 255) {
            return ValidationResult::invalid(QStringLiteral("Galloping frequency must be between 1 and 255."));
        }
        QString warn;
        if (spec.frequency > 8) {
            warn = QStringLiteral("Galloping frequency above 8 may produce erratic vibration (<=8 recommended).");
        }
        return ValidationResult::valid(warn);
    }

    case TriggerEffectType::Machine:
        if (spec.start < 1 || spec.start > 8) {
            return ValidationResult::invalid(QStringLiteral("Machine start must be between 1 and 8."));
        }
        if (spec.stop < 2 || spec.stop > 9 || spec.stop <= spec.start) {
            return ValidationResult::invalid(QStringLiteral("Machine stop must be between start+1 and 9."));
        }
        if (spec.strengthA < 0 || spec.strengthA > 7 || spec.strengthB < 0 || spec.strengthB > 7) {
            return ValidationResult::invalid(QStringLiteral("Machine strengths A and B must be between 0 and 7."));
        }
        if (spec.frequency < 1 || spec.frequency > 255) {
            return ValidationResult::invalid(QStringLiteral("Machine frequency must be between 1 and 255."));
        }
        if (spec.period < 0 || spec.period > 255) {
            return ValidationResult::invalid(QStringLiteral("Machine period must be between 0 and 255."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::Vibration:
        if (spec.position < 0 || spec.position > 9) {
            return ValidationResult::invalid(QStringLiteral("Vibration position must be between 0 and 9."));
        }
        if (spec.amplitude < 1 || spec.amplitude > 8) {
            return ValidationResult::invalid(QStringLiteral("Vibration amplitude must be between 1 and 8."));
        }
        if (spec.frequency < 1 || spec.frequency > 255) {
            return ValidationResult::invalid(QStringLiteral("Vibration frequency must be between 1 and 255."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::FeedbackRaw:
        for (int i = 0; i < 10; ++i) {
            if (spec.zones[static_cast<size_t>(i)] < 0 || spec.zones[static_cast<size_t>(i)] > 8) {
                return ValidationResult::invalid(
                    QStringLiteral("Feedback-raw zone %1 must be between 0 and 8.").arg(i));
            }
        }
        return ValidationResult::valid();

    case TriggerEffectType::VibrationRaw:
        for (int i = 0; i < 10; ++i) {
            if (spec.zones[static_cast<size_t>(i)] < 0 || spec.zones[static_cast<size_t>(i)] > 8) {
                return ValidationResult::invalid(
                    QStringLiteral("Vibration-raw zone %1 must be between 0 and 8.").arg(i));
            }
        }
        if (spec.frequency < 1 || spec.frequency > 255) {
            return ValidationResult::invalid(QStringLiteral("Vibration-raw frequency must be between 1 and 255."));
        }
        return ValidationResult::valid();

    case TriggerEffectType::ExpertRaw:
        if (!allowExpertRaw) {
            return ValidationResult::invalid(
                QStringLiteral("Expert numeric raw trigger mode is not permitted here."));
        }
        if (spec.expertMode < 0 || spec.expertMode > 255) {
            return ValidationResult::invalid(QStringLiteral("Expert trigger mode must be between 0 and 255."));
        }
        if (spec.expertParams.size() > 9) {
            return ValidationResult::invalid(QStringLiteral("Expert trigger accepts at most 9 parameter bytes."));
        }
        for (int i = 0; i < spec.expertParams.size(); ++i) {
            if (spec.expertParams[i] < 0 || spec.expertParams[i] > 255) {
                return ValidationResult::invalid(
                    QStringLiteral("Expert parameter %1 must be between 0 and 255.").arg(i + 1));
            }
        }
        return ValidationResult::valid(
            QStringLiteral("Expert raw trigger bytes bypass safety presets; verify values carefully."));
    }

    return ValidationResult::invalid(QStringLiteral("Unknown trigger effect type."));
}

ValidationResult validateProfileName(const QString& name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 80) {
        return ValidationResult::invalid(QStringLiteral("Profile name must be between 1 and 80 characters."));
    }
    for (const QChar c : trimmed) {
        if (c.category() == QChar::Other_Control) {
            return ValidationResult::invalid(QStringLiteral("Profile name must not contain control characters."));
        }
    }
    return ValidationResult::valid();
}

std::array<bool, 5> playerLedBits(int pattern) {
    // From DUALSENSECTL.md:
    // 0=00000, 1=00100, 2=01010, 3=10101, 4=11011, 5=11111, 6=10001, 7=01110
    static constexpr std::array<uint8_t, 8> kMasks = {
        0b00000, // 0
        0b00100, // 1
        0b01010, // 2
        0b10101, // 3
        0b11011, // 4
        0b11111, // 5
        0b10001, // 6
        0b01110  // 7
    };
    const int idx = (pattern >= 0 && pattern <= 7) ? pattern : 0;
    const uint8_t mask = kMasks[static_cast<size_t>(idx)];
    return {
        (mask & 0b10000) != 0,
        (mask & 0b01000) != 0,
        (mask & 0b00100) != 0,
        (mask & 0b00010) != 0,
        (mask & 0b00001) != 0
    };
}

QString redactSensitiveText(const QString& input) {
    QString out = input;
    static const QRegularExpression macColonRe(
        QStringLiteral("([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}"));
    static const QRegularExpression macUnderscoreRe(
        QStringLiteral("dev_([0-9A-Fa-f]{2}_){5}[0-9A-Fa-f]{2}"));
    out.replace(macColonRe, QStringLiteral("[REDACTED-SERIAL]"));
    out.replace(macUnderscoreRe, QStringLiteral("dev_[REDACTED-ADDR]"));

    const QString home = QDir::homePath();
    if (!home.isEmpty() && home != QStringLiteral("/")) {
        out.replace(home, QStringLiteral("$HOME"));
    }
    return out;
}

} // namespace sensepanel::Validators
