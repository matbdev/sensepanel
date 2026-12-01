#pragma once

#include "domain/Types.h"

#include <QString>
#include <QVariant>
#include <array>
#include <optional>

namespace sensepanel {

struct ValidationResult {
    bool ok = true;
    QString error;
    QString warning;

    static ValidationResult valid(QString warn = {}) {
        return ValidationResult{true, {}, std::move(warn)};
    }
    static ValidationResult invalid(QString err) {
        return ValidationResult{false, std::move(err), {}};
    }
};

namespace Validators {

std::optional<int> parseStrictInt(const QString& text, int minVal, int maxVal);
std::optional<int> parseStrictVariantInt(const QVariant& value, int minVal, int maxVal);

ValidationResult validateSerial(const QString& serial, QString* normalizedOut = nullptr);
ValidationResult validateHexColor(const QString& hex, std::array<int, 3>* rgbOut = nullptr);
QString rgbToHex(int r, int g, int b);

ValidationResult validateRgb(int r, int g, int b, std::optional<int> brightness = std::nullopt);
ValidationResult validateLedBrightness(int level);
ValidationResult validatePlayerLeds(int pattern);
ValidationResult validateVolume(int volume);
ValidationResult validateAttenuation(int rumble, int trigger);
ValidationResult validateTriggerEffect(const TriggerEffectSpec& spec, bool allowExpertRaw = false);
ValidationResult validateProfileName(const QString& name);

std::array<bool, 5> playerLedBits(int pattern);
QString redactSensitiveText(const QString& input);

} // namespace Validators

} // namespace sensepanel
