#include "services/ExecutableResolver.h"

#include <QDir>
#include <QFileInfo>

namespace sensepanel {

ResolvedExecutable ExecutableResolver::validateCandidate(const QString& absolutePath,
                                                         const QStringList& trustedSearchDirs) {
    ResolvedExecutable res;
    if (absolutePath.isEmpty() || !QDir::isAbsolutePath(absolutePath)) {
        res.error = QStringLiteral("Executable path must be an absolute path.");
        return res;
    }
    if (absolutePath.contains(QChar('\n')) || absolutePath.contains(QChar('\r')) || absolutePath.contains(QChar('\0'))) {
        res.error = QStringLiteral("Executable path contains invalid control characters.");
        return res;
    }

    const QFileInfo fi(absolutePath);
    if (!fi.exists()) {
        res.error = QStringLiteral("Executable does not exist: %1").arg(absolutePath);
        return res;
    }

    const QString canonical = fi.canonicalFilePath();
    if (canonical.isEmpty()) {
        res.error = QStringLiteral("Unable to canonicalize executable path.");
        return res;
    }

    const QFileInfo cfi(canonical);
    if (!cfi.isFile() || !cfi.isExecutable()) {
        res.error = QStringLiteral("Target is not a regular executable file: %1").arg(canonical);
        return res;
    }

    bool inTrustedDir = false;
    const QString parentDir = cfi.absolutePath();
    for (const QString& td : trustedSearchDirs) {
        const QString cleanTrusted = QFileInfo(td).canonicalFilePath();
        if (!cleanTrusted.isEmpty() && parentDir == cleanTrusted) {
            inTrustedDir = true;
            break;
        }
    }

    const bool worldWritable = cfi.permission(QFile::WriteOther);
    const bool userWritable = cfi.isWritable();
    if (worldWritable) {
        res.error = QStringLiteral("Refusing world-writable executable: %1").arg(canonical);
        return res;
    }

    res.found = true;
    res.canonicalPath = canonical;
    res.trustedLocation = inTrustedDir;
    if (!inTrustedDir) {
        res.userWritableWarning = userWritable;
        res.warning = userWritable
            ? QStringLiteral("Custom CLI binary is outside trusted system directories and writable by current user.")
            : QStringLiteral("Custom CLI binary is outside standard trusted system directories.");
    }
    return res;
}

ResolvedExecutable ExecutableResolver::resolveDualSenseCtl(const QString& explicitUserPath,
                                                           const QStringList& trustedSearchDirs) {
    if (!explicitUserPath.trimmed().isEmpty()) {
        return validateCandidate(explicitUserPath.trimmed(), trustedSearchDirs);
    }

    for (const QString& dir : trustedSearchDirs) {
        const QString candidate = QDir(dir).filePath(QStringLiteral("dualsensectl"));
        const auto res = validateCandidate(candidate, trustedSearchDirs);
        if (res.found) {
            return res;
        }
    }

    ResolvedExecutable missing;
    missing.found = false;
    missing.error = QStringLiteral("dualsensectl was not found in /usr/bin or /usr/local/bin.");
    return missing;
}

} // namespace sensepanel
