#include "app/AppSettings.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

namespace sensepanel {
namespace {
QString validatedSkin(const QString& skin) {
    static const QSet<QString> valid = {
        QStringLiteral("black"), QStringLiteral("white"), QStringLiteral("chroma-green"),
        QStringLiteral("galactic"), QStringLiteral("retro"), QStringLiteral("chroma-blue"),
        QStringLiteral("starlight"), QStringLiteral("purple"), QStringLiteral("edge"),
        QStringLiteral("camo"),
        QStringLiteral("cosmic-red"),
        QStringLiteral("nova-pink"),
        QStringLiteral("ice-blue"),
        QStringLiteral("volcanic-red"),
        QStringLiteral("cobalt-blue"),
        QStringLiteral("sterling-silver"),
        QStringLiteral("chroma-pearl"),
        QStringLiteral("techno-red"),
        QStringLiteral("remix-green"),
        QStringLiteral("rhythm-blue"),
        QStringLiteral("edge-black"),
        QStringLiteral("edge-retro"),
        QStringLiteral("gow-ragnarok"),
        QStringLiteral("hogwarts"),
        QStringLiteral("lebron"),
        QStringLiteral("ffxvi"),
        QStringLiteral("spider-man-2"),
        QStringLiteral("concord"),
        QStringLiteral("astro-bot"),
        QStringLiteral("astro-bot-joyful"),
        QStringLiteral("fortnite"),
        QStringLiteral("helldivers-2"),
        QStringLiteral("monster-hunter-wilds"),
        QStringLiteral("last-of-us"),
        QStringLiteral("death-stranding-2"),
        QStringLiteral("ghost-yotei-gold"),
        QStringLiteral("ghost-yotei-black"),
        QStringLiteral("gow-20"),
        QStringLiteral("icon-blue"),
        QStringLiteral("genshin"),
        QStringLiteral("marathon"),
        QStringLiteral("007-first-light"),
        QStringLiteral("wolverine-yellow"),
        QStringLiteral("wolverine-adamantium"),
        QStringLiteral("gta-vi-white"),
        QStringLiteral("lisa"),
        QStringLiteral("gran-turismo"),
        QStringLiteral("prism-orange"),
        QStringLiteral("prism-green"),
        QStringLiteral("prism-gray")
    };
    return valid.contains(skin) ? skin : QStringLiteral("black");
}
}


AppSettings::AppSettings(const XdgPaths& paths, QObject* parent)
    : QObject(parent), m_paths(paths) {
    load();
}

void AppSettings::setControllerSkin(const QString& skin) {
    const auto norm = validatedSkin(skin);
    if (m_controllerSkin != norm) {
        m_controllerSkin = norm;
        save();
        emit controllerSkinChanged();
    }
}

void AppSettings::setThemeMode(const QString& mode) {
    static const QSet<QString> kValid = {
        QStringLiteral("system"), QStringLiteral("dark"), QStringLiteral("light")
    };
    const QString norm = kValid.contains(mode) ? mode : QStringLiteral("system");
    if (m_themeMode != norm) {
        m_themeMode = norm;
        save();
        emit themeModeChanged();
    }
}

void AppSettings::setLanguage(const QString& lang) {
    const QString norm = (lang == QStringLiteral("en-US"))
        ? QStringLiteral("en-US")
        : QStringLiteral("pt-BR");
    if (m_language != norm) {
        m_language = norm;
        save();
        emit languageChanged();
    }
}

void AppSettings::setPollingIntervalSec(int sec) {
    static const QSet<int> kAllowed = {3, 5, 10, 15, 30};
    const int norm = kAllowed.contains(sec) ? sec : 5;
    if (m_pollingIntervalSec != norm) {
        m_pollingIntervalSec = norm;
        save();
        emit pollingIntervalSecChanged();
    }
}

void AppSettings::setLowBatteryThreshold(int threshold) {
    if (lowBatteryLevels().contains(threshold) && m_lowBatteryThreshold != threshold) {
        m_lowBatteryThreshold = threshold;
        save();
        emit lowBatteryThresholdChanged();
    }
}

void AppSettings::setChargeThreshold(int threshold) {
    if (!chargeLevels().contains(threshold) || m_chargeThreshold == threshold) return;
    m_chargeThreshold = threshold;
    save();
    emit chargeThresholdChanged();
}

void AppSettings::setChargeAlertsEnabled(bool enabled) {
    if (m_chargeAlertsEnabled == enabled) return;
    m_chargeAlertsEnabled = enabled;
    save();
    emit chargeAlertsEnabledChanged();
}

AppSettings::BatteryAlert AppSettings::observeBattery(const DeviceSnapshot& device, const BatteryReading& reading) {
    if (device.isDemo || !device.connected || device.ambiguousSerial || !device.key.hasTargetableSerial()
        || reading.stale || !reading.isKnownEstimate()) return BatteryAlert::None;

    const QString serial = device.key.normalizedSerial();
    const int percent = *reading.percent;
    const auto previous = m_batteryCycles.value(serial).toObject();
    auto cycle = previous;
    const QString low = QStringLiteral("lowThreshold");
    const QString charged = QStringLiteral("charged");

    BatteryAlert alert = BatteryAlert::None;
    if (reading.status == BatteryStatus::Discharging) {
        if (percent < m_chargeThreshold) cycle.remove(charged);
        // Use the threshold that fired so editing a preference cannot rearm at rest.
        if (cycle.contains(low) && percent >= cycle.value(low).toInt() + 10) cycle.remove(low);
        if (!cycle.contains(low) && m_notificationsEnabled && percent <= m_lowBatteryThreshold) {
            cycle.insert(low, m_lowBatteryThreshold);
            alert = BatteryAlert::Low;
        }
    } else {
        cycle.remove(low);
        if (!cycle.contains(charged) && m_chargeAlertsEnabled && percent >= m_chargeThreshold) {
            cycle.insert(charged, true);
            alert = BatteryAlert::Charged;
        }
    }
    if (cycle != previous) {
        if (cycle.isEmpty()) m_batteryCycles.remove(serial);
        else m_batteryCycles.insert(serial, cycle);
        save();
    }
    return alert;
}

void AppSettings::setNotificationsEnabled(bool enabled) {
    if (m_notificationsEnabled != enabled) {
        m_notificationsEnabled = enabled;
        save();
        emit notificationsEnabledChanged();
    }
}

void AppSettings::setMinimizeToTray(bool enabled) {
    if (m_minimizeToTray != enabled) {
        m_minimizeToTray = enabled;
        save();
        emit minimizeToTrayChanged();
    }
}

void AppSettings::setAutostartEnabled(bool enabled) {
    if (m_autostartEnabled != enabled) {
        m_autostartEnabled = enabled;
        save();
        emit autostartEnabledChanged();
    }
}

void AppSettings::setReducedMotion(bool enabled) {
    if (m_reducedMotion != enabled) {
        m_reducedMotion = enabled;
        save();
        emit reducedMotionChanged();
    }
}

void AppSettings::setHighContrast(bool enabled) {
    if (m_highContrast != enabled) {
        m_highContrast = enabled;
        save();
        emit highContrastChanged();
    }
}

void AppSettings::setCustomCliPath(const QString& path) {
    const QString trimmed = path.trimmed();
    if (m_customCliPath != trimmed) {
        m_customCliPath = trimmed;
        save();
        emit customCliPathChanged();
    }
}

bool AppSettings::load() {
    QFile file(m_paths.settingsFile());
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray raw = file.read(64 * 1024);
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("schemaVersion")).toInt(1) != 1) {
        return false;
    }
    m_controllerSkin = validatedSkin(obj.value(QStringLiteral("controllerSkin")).toString(QStringLiteral("black")));
    const QString theme = obj.value(QStringLiteral("themeMode")).toString(QStringLiteral("system"));
    if (theme == QStringLiteral("dark") || theme == QStringLiteral("light") || theme == QStringLiteral("system")) {
        m_themeMode = theme;
    }
    const QString lang = obj.value(QStringLiteral("language")).toString(QStringLiteral("pt-BR"));
    if (lang == QStringLiteral("pt-BR") || lang == QStringLiteral("en-US")) {
        m_language = lang;
    }
    const int poll = obj.value(QStringLiteral("pollingIntervalSec")).toInt(5);
    if (poll == 3 || poll == 5 || poll == 10 || poll == 15 || poll == 30) {
        m_pollingIntervalSec = poll;
    }
    const int lowBat = obj.value(QStringLiteral("lowBatteryThreshold")).toInt(25);
    m_lowBatteryThreshold = lowBatteryLevels().contains(lowBat) ? lowBat : 25;
    const int charge = obj.value(QStringLiteral("chargeThreshold")).toInt(85);
    m_chargeThreshold = chargeLevels().contains(charge) ? charge : 85;
    m_chargeAlertsEnabled = obj.value(QStringLiteral("chargeAlertsEnabled")).toBool();
    m_batteryCycles = obj.value(QStringLiteral("batteryCycles")).toObject();
    m_notificationsEnabled = obj.value(QStringLiteral("notificationsEnabled")).toBool(false);
    m_minimizeToTray = obj.value(QStringLiteral("minimizeToTray")).toBool(false);
    m_autostartEnabled = obj.value(QStringLiteral("autostartEnabled")).toBool(false);
    m_reducedMotion = obj.value(QStringLiteral("reducedMotion")).toBool(false);
    m_highContrast = obj.value(QStringLiteral("highContrast")).toBool(false);
    m_customCliPath = obj.value(QStringLiteral("customCliPath")).toString().trimmed();
    return true;
}

bool AppSettings::save() const {
    if (!m_paths.ensureDirectories(false)) {
        return false;
    }
    const QString targetPath = m_paths.settingsFile();
    const QFileInfo fi(targetPath);
    if (fi.isSymLink()) {
        return false;
    }
    QJsonObject obj;
    obj.insert(QStringLiteral("schemaVersion"), 1);
    obj.insert(QStringLiteral("controllerSkin"), m_controllerSkin);
    obj.insert(QStringLiteral("themeMode"), m_themeMode);
    obj.insert(QStringLiteral("language"), m_language);
    obj.insert(QStringLiteral("pollingIntervalSec"), m_pollingIntervalSec);
    obj.insert(QStringLiteral("lowBatteryThreshold"), m_lowBatteryThreshold);
    obj.insert(QStringLiteral("chargeThreshold"), m_chargeThreshold);
    obj.insert(QStringLiteral("chargeAlertsEnabled"), m_chargeAlertsEnabled);
    obj.insert(QStringLiteral("batteryCycles"), m_batteryCycles);
    obj.insert(QStringLiteral("notificationsEnabled"), m_notificationsEnabled);
    obj.insert(QStringLiteral("minimizeToTray"), m_minimizeToTray);
    obj.insert(QStringLiteral("autostartEnabled"), m_autostartEnabled);
    obj.insert(QStringLiteral("reducedMotion"), m_reducedMotion);
    obj.insert(QStringLiteral("highContrast"), m_highContrast);
    obj.insert(QStringLiteral("customCliPath"), m_customCliPath);

    QSaveFile file(targetPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return file.commit();
}

} // namespace sensepanel
