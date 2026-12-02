#include "platform/linux/AutostartManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace sensepanel {

AutostartManager::AutostartManager(const XdgPaths& paths)
    : m_paths(paths) {}

bool AutostartManager::isEnabled() const {
    const QFileInfo fi(m_paths.autostartDesktopFile());
    return fi.exists() && fi.isFile() && !fi.isSymLink();
}

bool AutostartManager::setEnabled(bool enabled, const QString& executablePath, QString* errorOut) const {
    const QString path = m_paths.autostartDesktopFile();
    const QFileInfo fi(path);
    if (fi.isSymLink()) {
        if (errorOut) *errorOut = QStringLiteral("Refusing to modify symlinked autostart file.");
        return false;
    }

    if (!enabled) {
        if (!fi.exists()) return true;
        if (!QFile::remove(path)) {
            if (errorOut) *errorOut = QStringLiteral("Failed to remove autostart desktop entry.");
            return false;
        }
        return true;
    }

    if (executablePath.trimmed().isEmpty() || !QDir::isAbsolutePath(executablePath)) {
        if (errorOut) *errorOut = QStringLiteral("Autostart requires an absolute application executable path.");
        return false;
    }

    if (!QDir().mkpath(m_paths.autostartDir())) {
        if (errorOut) *errorOut = QStringLiteral("Failed to create XDG autostart directory.");
        return false;
    }

    // Quote Exec safely without shell interpolation
    QString escapedExec = executablePath;
    escapedExec.replace(QChar('\\'), QStringLiteral("\\\\"));
    escapedExec.replace(QChar('"'), QStringLiteral("\\\""));

    const QString content = QStringLiteral(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Version=1.0\n"
        "Name=SensePanel\n"
        "Comment=DualSense controller manager for Linux\n"
        "Exec=\"%1\"\n"
        "Icon=io.github.sensepanel.SensePanel\n"
        "Terminal=false\n"
        "Categories=Utility;Game;\n"
        "X-GNOME-Autostart-enabled=true\n").arg(escapedExec);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to open autostart desktop file.");
        return false;
    }
    file.write(content.toUtf8());
    if (!file.commit()) {
        if (errorOut) *errorOut = QStringLiteral("Failed to write autostart desktop file.");
        return false;
    }
    return true;
}

} // namespace sensepanel
