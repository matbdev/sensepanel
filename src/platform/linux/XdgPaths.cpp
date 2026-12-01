#include "platform/linux/XdgPaths.h"

#include <QDir>
#include <QStandardPaths>

namespace sensepanel {

XdgPaths::XdgPaths(QString baseOverrideDir)
    : m_baseOverride(std::move(baseOverrideDir)) {}

QString XdgPaths::configDir() const {
    if (!m_baseOverride.isEmpty()) {
        return QDir(m_baseOverride).filePath(QStringLiteral("config"));
    }
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
}

QString XdgPaths::dataDir() const {
    if (!m_baseOverride.isEmpty()) {
        return QDir(m_baseOverride).filePath(QStringLiteral("data"));
    }
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString XdgPaths::profilesDir(bool demoMode) const {
    const QString sub = demoMode ? QStringLiteral("demo/profiles") : QStringLiteral("profiles");
    return QDir(dataDir()).filePath(sub);
}

QString XdgPaths::associationsFile(bool demoMode) const {
    const QString sub = demoMode ? QStringLiteral("demo/associations.json") : QStringLiteral("associations.json");
    return QDir(dataDir()).filePath(sub);
}

QString XdgPaths::desiredSettingsFile(bool demoMode) const {
    const QString sub = demoMode ? QStringLiteral("demo/desired.json") : QStringLiteral("desired.json");
    return QDir(dataDir()).filePath(sub);
}

QString XdgPaths::settingsFile() const {
    return QDir(configDir()).filePath(QStringLiteral("settings.json"));
}

QString XdgPaths::autostartDir() const {
    if (!m_baseOverride.isEmpty()) {
        return QDir(m_baseOverride).filePath(QStringLiteral("autostart"));
    }
    const QString xdgConfig = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return QDir(xdgConfig).filePath(QStringLiteral("autostart"));
}

QString XdgPaths::autostartDesktopFile() const {
    return QDir(autostartDir()).filePath(QStringLiteral("io.github.sensepanel.SensePanel.desktop"));
}

bool XdgPaths::ensureDirectories(bool demoMode) const {
    QDir dir;
    return dir.mkpath(configDir())
        && dir.mkpath(dataDir())
        && dir.mkpath(profilesDir(demoMode));
}

} // namespace sensepanel
