#pragma once

#include "platform/linux/XdgPaths.h"

#include <QString>

namespace sensepanel {

class AutostartManager {
public:
    explicit AutostartManager(const XdgPaths& paths);

    bool isEnabled() const;
    bool setEnabled(bool enabled, const QString& executablePath, QString* errorOut = nullptr) const;
    QString desktopFilePath() const { return m_paths.autostartDesktopFile(); }

private:
    XdgPaths m_paths;
};

} // namespace sensepanel
