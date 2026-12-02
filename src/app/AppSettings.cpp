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
        QStringLiteral("camo")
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
    const int norm = (threshold <= 15) ? 15 : 25;
    if (m_lowBatteryThreshold != norm) {
        m_lowBatteryThreshold = norm;
        save();
        emit lowBatteryThresholdChanged();
    }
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
    m_lowBatteryThreshold = (lowBat <= 15) ? 15 : 25;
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
