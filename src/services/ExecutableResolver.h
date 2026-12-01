#pragma once

#include <QString>
#include <QStringList>

namespace sensepanel {

struct ResolvedExecutable {
    bool found = false;
    QString canonicalPath;
    bool trustedLocation = false;
    bool userWritableWarning = false;
    QString error;
    QString warning;
};

class ExecutableResolver {
public:
    static ResolvedExecutable resolveDualSenseCtl(const QString& explicitUserPath = {},
                                                  const QStringList& trustedSearchDirs = {
                                                      QStringLiteral("/usr/bin"),
                                                      QStringLiteral("/usr/local/bin")
                                                  });

    static ResolvedExecutable validateCandidate(const QString& absolutePath,
                                                const QStringList& trustedSearchDirs = {
                                                    QStringLiteral("/usr/bin"),
                                                    QStringLiteral("/usr/local/bin")
                                                });
};

} // namespace sensepanel
