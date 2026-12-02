#pragma once

#include "domain/Types.h"
#include "platform/linux/XdgPaths.h"

#include <QHash>
#include <QJsonObject>
#include <QVector>

namespace sensepanel {

struct ProfileValidationResult {
    bool ok = false;
    ProfileRecord profile;
    QString error;
};

class ProfileRepository {
public:
    static constexpr qint64 kMaxImportBytes = 256 * 1024;

    explicit ProfileRepository(const XdgPaths& paths, bool demoMode = false);

    void setDemoMode(bool demoMode);
    bool isDemoMode() const { return m_demoMode; }

    QVector<ProfileRecord> listAll() const;
    QVector<ProfileRecord> builtInPresets() const;
    std::optional<ProfileRecord> findById(const QString& id) const;

    bool saveProfile(const ProfileRecord& record, QString* errorOut = nullptr);
    bool deleteProfile(const QString& id, QString* errorOut = nullptr);

    ProfileValidationResult importFromFile(const QString& filePath);
    bool exportToFile(const ProfileRecord& record, const QString& filePath, QString* errorOut = nullptr) const;

    // Strict JSON schema v1 serialization/parsing
    static QJsonObject toJson(const ProfileRecord& record);
    static ProfileValidationResult fromJsonBytes(const QByteArray& bytes, bool assignNewUuidIfNeeded = false);

    // Local per-device serial associations (never exported with profiles)
    QHash<QString, DeviceAssociation> loadAssociations() const;
    bool saveAssociations(const QHash<QString, DeviceAssociation>& associations) const;

private:
    QString profileFilePath(const QString& id) const;
    bool isValidUuid(const QString& id) const;

    XdgPaths m_paths;
    bool m_demoMode = false;
};

} // namespace sensepanel
