#pragma once

#include <QString>

namespace sensepanel {

class XdgPaths {
public:
    explicit XdgPaths(QString baseOverrideDir = {});

    QString configDir() const;
    QString dataDir() const;
    QString profilesDir(bool demoMode) const;
    QString associationsFile(bool demoMode) const;
    QString desiredSettingsFile(bool demoMode) const;
    QString settingsFile() const;
    QString autostartDir() const;
    QString autostartDesktopFile() const;

    bool ensureDirectories(bool demoMode) const;

private:
    QString m_baseOverride;
};

} // namespace sensepanel
