#include "profiles/ProfileRepository.h"
#include "domain/Validators.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

namespace sensepanel {

namespace {

bool checkAllowedKeys(const QJsonObject& obj, const QSet<QString>& allowed, QString* errOut) {
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
        if (!allowed.contains(it.key())) {
            if (errOut) {
                *errOut = QStringLiteral("Unknown field in profile JSON: '%1'.").arg(it.key());
            }
            return false;
        }
    }
    return true;
}

std::optional<int> strictJsonInt(const QJsonValue& val, int minVal, int maxVal) {
    if (!val.isDouble()) return std::nullopt;
    return Validators::parseStrictVariantInt(val.toDouble(), minVal, maxVal);
}

QJsonObject triggerSpecToJson(const TriggerEffectSpec& spec) {
    QJsonObject obj;
    obj.insert(QStringLiteral("effect"), triggerEffectTypeToString(spec.type));
    switch (spec.type) {
    case TriggerEffectType::Off:
        break;
    case TriggerEffectType::Feedback:
        obj.insert(QStringLiteral("position"), spec.position);
        obj.insert(QStringLiteral("strength"), spec.strength);
        break;
    case TriggerEffectType::Weapon:
        obj.insert(QStringLiteral("start"), spec.start);
        obj.insert(QStringLiteral("stop"), spec.stop);
        obj.insert(QStringLiteral("strength"), spec.strength);
        break;
    case TriggerEffectType::Bow:
        obj.insert(QStringLiteral("start"), spec.start);
        obj.insert(QStringLiteral("stop"), spec.stop);
        obj.insert(QStringLiteral("strength"), spec.strength);
        obj.insert(QStringLiteral("snap"), spec.snap);
        break;
    case TriggerEffectType::Galloping:
        obj.insert(QStringLiteral("start"), spec.start);
        obj.insert(QStringLiteral("stop"), spec.stop);
        obj.insert(QStringLiteral("first"), spec.first);
        obj.insert(QStringLiteral("second"), spec.second);
        obj.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    case TriggerEffectType::Machine:
        obj.insert(QStringLiteral("start"), spec.start);
        obj.insert(QStringLiteral("stop"), spec.stop);
        obj.insert(QStringLiteral("a"), spec.strengthA);
        obj.insert(QStringLiteral("b"), spec.strengthB);
        obj.insert(QStringLiteral("frequency"), spec.frequency);
        obj.insert(QStringLiteral("period"), spec.period);
        break;
    case TriggerEffectType::Vibration:
        obj.insert(QStringLiteral("position"), spec.position);
        obj.insert(QStringLiteral("amplitude"), spec.amplitude);
        obj.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    case TriggerEffectType::FeedbackRaw: {
        QJsonArray arr;
        for (int z : spec.zones) arr.append(z);
        obj.insert(QStringLiteral("zones"), arr);
        break;
    }
    case TriggerEffectType::VibrationRaw: {
        QJsonArray arr;
        for (int z : spec.zones) arr.append(z);
        obj.insert(QStringLiteral("zones"), arr);
        obj.insert(QStringLiteral("frequency"), spec.frequency);
        break;
    }
    case TriggerEffectType::ExpertRaw:
        // Never serialize expert raw into profiles
        obj.insert(QStringLiteral("effect"), QStringLiteral("off"));
        break;
    }
    return obj;
}

bool parseTriggerSpecJson(const QJsonObject& obj, TriggerEffectSpec* out, QString* errOut) {
    if (!obj.contains(QStringLiteral("effect")) || !obj.value(QStringLiteral("effect")).isString()) {
        if (errOut) *errOut = QStringLiteral("Trigger section requires string 'effect'.");
        return false;
    }
    const auto type = triggerEffectTypeFromString(obj.value(QStringLiteral("effect")).toString());
    if (!type.has_value() || *type == TriggerEffectType::ExpertRaw) {
        if (errOut) *errOut = QStringLiteral("Unsupported or disallowed trigger effect in profile.");
        return false;
    }
    TriggerEffectSpec spec;
    spec.type = *type;

    switch (*type) {
    case TriggerEffectType::Off:
        if (!checkAllowedKeys(obj, {QStringLiteral("effect")}, errOut)) return false;
        break;
    case TriggerEffectType::Feedback: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("position"), QStringLiteral("strength")}, errOut)) return false;
        auto pos = strictJsonInt(obj.value(QStringLiteral("position")), 0, 9);
        auto str = strictJsonInt(obj.value(QStringLiteral("strength")), 1, 8);
        if (!pos || !str) { if (errOut) *errOut = QStringLiteral("Invalid feedback parameters."); return false; }
        spec.position = *pos;
        spec.strength = *str;
        break;
    }
    case TriggerEffectType::Weapon: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("start"), QStringLiteral("stop"), QStringLiteral("strength")}, errOut)) return false;
        auto start = strictJsonInt(obj.value(QStringLiteral("start")), 2, 7);
        auto stop = strictJsonInt(obj.value(QStringLiteral("stop")), 3, 8);
        auto str = strictJsonInt(obj.value(QStringLiteral("strength")), 1, 8);
        if (!start || !stop || !str) { if (errOut) *errOut = QStringLiteral("Invalid weapon parameters."); return false; }
        spec.start = *start;
        spec.stop = *stop;
        spec.strength = *str;
        break;
    }
    case TriggerEffectType::Bow: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("start"), QStringLiteral("stop"), QStringLiteral("strength"), QStringLiteral("snap")}, errOut)) return false;
        auto start = strictJsonInt(obj.value(QStringLiteral("start")), 1, 7);
        auto stop = strictJsonInt(obj.value(QStringLiteral("stop")), 2, 8);
        auto str = strictJsonInt(obj.value(QStringLiteral("strength")), 1, 8);
        auto snap = strictJsonInt(obj.value(QStringLiteral("snap")), 1, 8);
        if (!start || !stop || !str || !snap) { if (errOut) *errOut = QStringLiteral("Invalid bow parameters."); return false; }
        spec.start = *start;
        spec.stop = *stop;
        spec.strength = *str;
        spec.snap = *snap;
        break;
    }
    case TriggerEffectType::Galloping: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("start"), QStringLiteral("stop"), QStringLiteral("first"), QStringLiteral("second"), QStringLiteral("frequency")}, errOut)) return false;
        auto start = strictJsonInt(obj.value(QStringLiteral("start")), 0, 8);
        auto stop = strictJsonInt(obj.value(QStringLiteral("stop")), 1, 9);
        auto first = strictJsonInt(obj.value(QStringLiteral("first")), 0, 6);
        auto second = strictJsonInt(obj.value(QStringLiteral("second")), 1, 7);
        auto freq = strictJsonInt(obj.value(QStringLiteral("frequency")), 1, 255);
        if (!start || !stop || !first || !second || !freq) { if (errOut) *errOut = QStringLiteral("Invalid galloping parameters."); return false; }
        spec.start = *start;
        spec.stop = *stop;
        spec.first = *first;
        spec.second = *second;
        spec.frequency = *freq;
        break;
    }
    case TriggerEffectType::Machine: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("start"), QStringLiteral("stop"), QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("frequency"), QStringLiteral("period")}, errOut)) return false;
        auto start = strictJsonInt(obj.value(QStringLiteral("start")), 1, 8);
        auto stop = strictJsonInt(obj.value(QStringLiteral("stop")), 2, 9);
        auto a = strictJsonInt(obj.value(QStringLiteral("a")), 0, 7);
        auto b = strictJsonInt(obj.value(QStringLiteral("b")), 0, 7);
        auto freq = strictJsonInt(obj.value(QStringLiteral("frequency")), 1, 255);
        auto period = strictJsonInt(obj.value(QStringLiteral("period")), 0, 255);
        if (!start || !stop || !a || !b || !freq || !period) { if (errOut) *errOut = QStringLiteral("Invalid machine parameters."); return false; }
        spec.start = *start;
        spec.stop = *stop;
        spec.strengthA = *a;
        spec.strengthB = *b;
        spec.frequency = *freq;
        spec.period = *period;
        break;
    }
    case TriggerEffectType::Vibration: {
        if (!checkAllowedKeys(obj, {QStringLiteral("effect"), QStringLiteral("position"), QStringLiteral("amplitude"), QStringLiteral("frequency")}, errOut)) return false;
        auto pos = strictJsonInt(obj.value(QStringLiteral("position")), 0, 9);
        auto amp = strictJsonInt(obj.value(QStringLiteral("amplitude")), 1, 8);
        auto freq = strictJsonInt(obj.value(QStringLiteral("frequency")), 1, 255);
        if (!pos || !amp || !freq) { if (errOut) *errOut = QStringLiteral("Invalid vibration parameters."); return false; }
        spec.position = *pos;
        spec.amplitude = *amp;
        spec.frequency = *freq;
        break;
    }
    case TriggerEffectType::FeedbackRaw:
    case TriggerEffectType::VibrationRaw: {
        QSet<QString> keys{QStringLiteral("effect"), QStringLiteral("zones")};
        if (*type == TriggerEffectType::VibrationRaw) keys.insert(QStringLiteral("frequency"));
        if (!checkAllowedKeys(obj, keys, errOut)) return false;
        if (!obj.value(QStringLiteral("zones")).isArray()) {
            if (errOut) *errOut = QStringLiteral("Raw trigger requires 10-element integer array 'zones'.");
            return false;
        }
        const QJsonArray arr = obj.value(QStringLiteral("zones")).toArray();
        if (arr.size() != 10) {
            if (errOut) *errOut = QStringLiteral("Raw trigger 'zones' must contain exactly 10 elements.");
            return false;
        }
        for (int i = 0; i < 10; ++i) {
            const auto z = strictJsonInt(arr[i], 0, 8);
            if (!z) { if (errOut) *errOut = QStringLiteral("Raw zone value must be integer [0..8]."); return false; }
            spec.zones[static_cast<size_t>(i)] = *z;
        }
        if (*type == TriggerEffectType::VibrationRaw) {
            const auto freq = strictJsonInt(obj.value(QStringLiteral("frequency")), 1, 255);
            if (!freq) { if (errOut) *errOut = QStringLiteral("Vibration-raw requires frequency [1..255]."); return false; }
            spec.frequency = *freq;
        }
        break;
    }
    case TriggerEffectType::ExpertRaw:
        return false;
    }

    const auto check = Validators::validateTriggerEffect(spec, false);
    if (!check.ok) {
        if (errOut) *errOut = check.error;
        return false;
    }
    *out = spec;
    return true;
}

} // namespace

ProfileRepository::ProfileRepository(const XdgPaths& paths, bool demoMode)
    : m_paths(paths), m_demoMode(demoMode) {}

void ProfileRepository::setDemoMode(bool demoMode) {
    m_demoMode = demoMode;
}

bool ProfileRepository::isValidUuid(const QString& id) const {
    const QUuid u = QUuid::fromString(id);
    return !u.isNull() && !id.contains(QChar('/')) && !id.contains(QChar('\\')) && !id.contains(QStringLiteral(".."));
}

QString ProfileRepository::profileFilePath(const QString& id) const {
    return QDir(m_paths.profilesDir(m_demoMode)).filePath(id + QStringLiteral(".json"));
}

QVector<ProfileRecord> ProfileRepository::builtInPresets() const {
    const QDateTime epoch = QDateTime::fromSecsSinceEpoch(1767225600, Qt::UTC);

    ProfileRecord blue;
    blue.id = QStringLiteral("preset-azul");
    blue.name = QStringLiteral("Azul");
    blue.createdAt = epoch;
    blue.updatedAt = epoch;
    blue.isBuiltInPreset = true;
    blue.settings.lighting.enabled = true;
    blue.settings.lighting.rgb = std::array<int, 3>{0, 112, 255};
    blue.settings.lighting.brightness = 220;

    ProfileRecord white;
    white.id = QStringLiteral("preset-branco");
    white.name = QStringLiteral("Branco");
    white.createdAt = epoch;
    white.updatedAt = epoch;
    white.isBuiltInPreset = true;
    white.settings.lighting.enabled = true;
    white.settings.lighting.rgb = std::array<int, 3>{244, 244, 241};
    white.settings.lighting.brightness = 200;

    ProfileRecord night;
    night.id = QStringLiteral("preset-noturno");
    night.name = QStringLiteral("Noturno");
    night.createdAt = epoch;
    night.updatedAt = epoch;
    night.isBuiltInPreset = true;
    night.settings.lighting.enabled = true;
    night.settings.lighting.rgb = std::array<int, 3>{36, 100, 208};
    night.settings.lighting.brightness = 55;
    night.settings.lighting.ledBrightness = 2;

    ProfileRecord noFx;
    noFx.id = QStringLiteral("preset-sem-efeitos");
    noFx.name = QStringLiteral("Sem efeitos");
    noFx.createdAt = epoch;
    noFx.updatedAt = epoch;
    noFx.isBuiltInPreset = true;
    TriggerEffectSpec off;
    off.type = TriggerEffectType::Off;
    noFx.settings.triggers.left = off;
    noFx.settings.triggers.right = off;

    return {blue, white, night, noFx};
}

QVector<ProfileRecord> ProfileRepository::listAll() const {
    QVector<ProfileRecord> result = builtInPresets();
    QDir dir(m_paths.profilesDir(m_demoMode));
    if (!dir.exists()) {
        return result;
    }
    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QFileInfo& fi : files) {
        if (fi.isSymLink() || fi.size() > kMaxImportBytes) {
            continue;
        }
        QFile f(fi.absoluteFilePath());
        if (!f.open(QIODevice::ReadOnly)) continue;
        const auto parsed = fromJsonBytes(f.read(kMaxImportBytes + 1), false);
        if (parsed.ok) {
            result.push_back(parsed.profile);
        }
    }
    return result;
}

std::optional<ProfileRecord> ProfileRepository::findById(const QString& id) const {
    for (const auto& p : listAll()) {
        if (p.id == id) return p;
    }
    return std::nullopt;
}

bool ProfileRepository::saveProfile(const ProfileRecord& input, QString* errorOut) {
    if (input.isBuiltInPreset) {
        if (errorOut) *errorOut = QStringLiteral("Built-in presets cannot be overwritten; duplicate to edit.");
        return false;
    }
    const auto nameCheck = Validators::validateProfileName(input.name);
    if (!nameCheck.ok) {
        if (errorOut) *errorOut = nameCheck.error;
        return false;
    }
    ProfileRecord record = input;
    if (record.id.isEmpty() || !isValidUuid(record.id)) {
        record.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (!record.createdAt.isValid()) record.createdAt = now;
    record.updatedAt = now;

    if (!m_paths.ensureDirectories(m_demoMode)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to create profile storage directory.");
        return false;
    }
    const QString path = profileFilePath(record.id);
    if (QFileInfo(path).isSymLink()) {
        if (errorOut) *errorOut = QStringLiteral("Refusing to write through a symbolic link.");
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to open profile file for atomic write.");
        return false;
    }
    file.write(QJsonDocument(toJson(record)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (errorOut) *errorOut = QStringLiteral("Failed to commit profile file.");
        return false;
    }
    return true;
}

bool ProfileRepository::deleteProfile(const QString& id, QString* errorOut) {
    if (!isValidUuid(id)) {
        if (errorOut) *errorOut = QStringLiteral("Cannot delete built-in preset or invalid profile ID.");
        return false;
    }
    const QString path = profileFilePath(id);
    if (QFileInfo(path).isSymLink()) {
        if (errorOut) *errorOut = QStringLiteral("Refusing to delete symlink.");
        return false;
    }
    if (!QFile::exists(path)) {
        if (errorOut) *errorOut = QStringLiteral("Profile not found.");
        return false;
    }
    return QFile::remove(path);
}

ProfileValidationResult ProfileRepository::importFromFile(const QString& filePath) {
    ProfileValidationResult failRes;
    QFileInfo fi(filePath);
    if (!fi.exists() || !fi.isFile()) {
        failRes.error = QStringLiteral("Import file does not exist or is not a regular file.");
        return failRes;
    }
    if (fi.size() > kMaxImportBytes) {
        failRes.error = QStringLiteral("Import file exceeds maximum allowed size (256 KiB).");
        return failRes;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        failRes.error = QStringLiteral("Unable to open import file.");
        return failRes;
    }
    const QByteArray data = f.read(kMaxImportBytes + 1);
    if (data.size() > kMaxImportBytes) {
        failRes.error = QStringLiteral("Import data exceeds 256 KiB limit.");
        return failRes;
    }

    auto parsed = fromJsonBytes(data, true);
    if (!parsed.ok) {
        return parsed;
    }

    // Resolve duplicate ID with a brand-new UUID so existing profiles are never clobbered
    if (findById(parsed.profile.id).has_value() || !isValidUuid(parsed.profile.id)) {
        parsed.profile.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    QString saveErr;
    if (!saveProfile(parsed.profile, &saveErr)) {
        failRes.error = saveErr;
        return failRes;
    }
    return parsed;
}

bool ProfileRepository::exportToFile(const ProfileRecord& record, const QString& filePath, QString* errorOut) const {
    if (QFileInfo(filePath).isSymLink()) {
        if (errorOut) *errorOut = QStringLiteral("Refusing to export through a symbolic link.");
        return false;
    }
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) *errorOut = QStringLiteral("Failed to open export destination.");
        return false;
    }
    file.write(QJsonDocument(toJson(record)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (errorOut) *errorOut = QStringLiteral("Failed to commit exported profile.");
        return false;
    }
    return true;
}

QJsonObject ProfileRepository::toJson(const ProfileRecord& record) {
    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), 1);
    root.insert(QStringLiteral("id"), record.id);
    root.insert(QStringLiteral("name"), record.name.trimmed());
    if (record.createdAt.isValid()) {
        root.insert(QStringLiteral("createdAt"), record.createdAt.toUTC().toString(Qt::ISODate));
    }
    if (record.updatedAt.isValid()) {
        root.insert(QStringLiteral("updatedAt"), record.updatedAt.toUTC().toString(Qt::ISODate));
    }

    QJsonObject settings;

    // Sparse lighting
    const auto& l = record.settings.lighting;
    if (l.enabled.has_value() || l.rgb.has_value() || l.brightness.has_value() ||
        l.playerLeds.has_value() || l.ledBrightness.has_value()) {
        QJsonObject lo;
        if (l.enabled.has_value()) lo.insert(QStringLiteral("enabled"), *l.enabled);
        if (l.rgb.has_value()) {
            QJsonArray arr;
            arr.append((*l.rgb)[0]);
            arr.append((*l.rgb)[1]);
            arr.append((*l.rgb)[2]);
            lo.insert(QStringLiteral("rgb"), arr);
        }
        if (l.brightness.has_value()) lo.insert(QStringLiteral("brightness"), *l.brightness);
        if (l.playerLeds.has_value()) {
            lo.insert(QStringLiteral("playerLeds"), *l.playerLeds);
            if (l.playerLedsInstant) lo.insert(QStringLiteral("playerLedsInstant"), true);
        }
        if (l.ledBrightness.has_value()) lo.insert(QStringLiteral("ledBrightness"), *l.ledBrightness);
        settings.insert(QStringLiteral("lighting"), lo);
    }

    // Sparse triggers (never expert raw)
    const auto& t = record.settings.triggers;
    if (t.left.has_value() || t.right.has_value()) {
        QJsonObject to;
        if (t.left.has_value() && t.left->type != TriggerEffectType::ExpertRaw) {
            to.insert(QStringLiteral("left"), triggerSpecToJson(*t.left));
        }
        if (t.right.has_value() && t.right->type != TriggerEffectType::ExpertRaw) {
            to.insert(QStringLiteral("right"), triggerSpecToJson(*t.right));
        }
        if (!to.isEmpty()) settings.insert(QStringLiteral("triggers"), to);
    }

    // Sparse audio
    const auto& a = record.settings.audio;
    if (a.micEnabled.has_value() || a.micLed.has_value() || a.micMode.has_value() ||
        a.micVolume.has_value() || a.speakerRoute.has_value() || a.outputVolume.has_value()) {
        QJsonObject ao;
        if (a.micEnabled.has_value()) ao.insert(QStringLiteral("micEnabled"), *a.micEnabled);
        if (a.micLed.has_value()) ao.insert(QStringLiteral("micLed"), micLedStateToString(*a.micLed));
        if (a.micMode.has_value()) ao.insert(QStringLiteral("micMode"), micModeToString(*a.micMode));
        if (a.micVolume.has_value()) ao.insert(QStringLiteral("micVolume"), *a.micVolume);
        if (a.speakerRoute.has_value()) ao.insert(QStringLiteral("speakerRoute"), speakerRouteToString(*a.speakerRoute));
        if (a.outputVolume.has_value()) ao.insert(QStringLiteral("outputVolume"), *a.outputVolume);
        settings.insert(QStringLiteral("audio"), ao);
    }

    // Sparse haptics
    const auto& h = record.settings.haptics;
    if (h.rumbleAttenuation.has_value() || h.triggerAttenuation.has_value()) {
        QJsonObject ho;
        if (h.rumbleAttenuation.has_value()) ho.insert(QStringLiteral("rumbleAttenuation"), *h.rumbleAttenuation);
        if (h.triggerAttenuation.has_value()) ho.insert(QStringLiteral("triggerAttenuation"), *h.triggerAttenuation);
        settings.insert(QStringLiteral("haptics"), ho);
    }

    root.insert(QStringLiteral("settings"), settings);
    return root;
}

ProfileValidationResult ProfileRepository::fromJsonBytes(const QByteArray& bytes, bool assignNewUuidIfNeeded) {
    ProfileValidationResult res;
    if (bytes.size() > kMaxImportBytes) {
        res.error = QStringLiteral("Profile JSON exceeds maximum allowed size (256 KiB).");
        return res;
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        res.error = QStringLiteral("Invalid JSON document: %1").arg(err.errorString());
        return res;
    }

    const QJsonObject root = doc.object();
    QString keyErr;
    static const QSet<QString> kRootKeys = {
        QStringLiteral("schemaVersion"), QStringLiteral("id"), QStringLiteral("name"),
        QStringLiteral("createdAt"), QStringLiteral("updatedAt"), QStringLiteral("settings")
    };
    if (!checkAllowedKeys(root, kRootKeys, &keyErr)) {
        res.error = keyErr;
        return res;
    }

    const auto ver = strictJsonInt(root.value(QStringLiteral("schemaVersion")), 1, 1);
    if (!ver) {
        res.error = QStringLiteral("Unsupported or missing schemaVersion (must be integer 1).");
        return res;
    }

    const QString name = root.value(QStringLiteral("name")).toString();
    const auto nameCheck = Validators::validateProfileName(name);
    if (!nameCheck.ok) {
        res.error = nameCheck.error;
        return res;
    }

    ProfileRecord rec;
    rec.schemaVersion = 1;
    rec.name = name.trimmed();
    rec.id = root.value(QStringLiteral("id")).toString().trimmed();
    if (rec.id.isEmpty()) {
        if (assignNewUuidIfNeeded) {
            rec.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        } else {
            res.error = QStringLiteral("Profile ID is required.");
            return res;
        }
    } else if (QUuid::fromString(rec.id).isNull()) {
        res.error = QStringLiteral("Profile ID must be a valid UUID.");
        return res;
    }

    if (root.contains(QStringLiteral("createdAt"))) {
        rec.createdAt = QDateTime::fromString(root.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    }
    if (root.contains(QStringLiteral("updatedAt"))) {
        rec.updatedAt = QDateTime::fromString(root.value(QStringLiteral("updatedAt")).toString(), Qt::ISODate);
    }

    if (!root.value(QStringLiteral("settings")).isObject()) {
        res.error = QStringLiteral("Profile 'settings' must be a JSON object.");
        return res;
    }

    const QJsonObject settings = root.value(QStringLiteral("settings")).toObject();
    static const QSet<QString> kSettingsKeys = {
        QStringLiteral("lighting"), QStringLiteral("triggers"),
        QStringLiteral("audio"), QStringLiteral("haptics")
    };
    if (!checkAllowedKeys(settings, kSettingsKeys, &keyErr)) {
        res.error = keyErr;
        return res;
    }

    // Lighting
    if (settings.contains(QStringLiteral("lighting"))) {
        if (!settings.value(QStringLiteral("lighting")).isObject()) {
            res.error = QStringLiteral("'lighting' section must be an object.");
            return res;
        }
        const QJsonObject lo = settings.value(QStringLiteral("lighting")).toObject();
        static const QSet<QString> kLightKeys = {
            QStringLiteral("enabled"), QStringLiteral("rgb"), QStringLiteral("brightness"),
            QStringLiteral("playerLeds"), QStringLiteral("playerLedsInstant"), QStringLiteral("ledBrightness")
        };
        if (!checkAllowedKeys(lo, kLightKeys, &keyErr)) { res.error = keyErr; return res; }
        if (lo.contains(QStringLiteral("enabled"))) {
            if (!lo.value(QStringLiteral("enabled")).isBool()) { res.error = QStringLiteral("lighting.enabled must be boolean."); return res; }
            rec.settings.lighting.enabled = lo.value(QStringLiteral("enabled")).toBool();
        }
        if (lo.contains(QStringLiteral("rgb"))) {
            if (!lo.value(QStringLiteral("rgb")).isArray() || lo.value(QStringLiteral("rgb")).toArray().size() != 3) {
                res.error = QStringLiteral("lighting.rgb must be a 3-element integer array [0..255].");
                return res;
            }
            const QJsonArray a = lo.value(QStringLiteral("rgb")).toArray();
            auto r = strictJsonInt(a[0], 0, 255);
            auto g = strictJsonInt(a[1], 0, 255);
            auto b = strictJsonInt(a[2], 0, 255);
            if (!r || !g || !b) { res.error = QStringLiteral("lighting.rgb channels must be integers [0..255]."); return res; }
            rec.settings.lighting.rgb = std::array<int, 3>{*r, *g, *b};
        }
        if (lo.contains(QStringLiteral("brightness"))) {
            auto br = strictJsonInt(lo.value(QStringLiteral("brightness")), 0, 255);
            if (!br) { res.error = QStringLiteral("lighting.brightness must be integer [0..255]."); return res; }
            rec.settings.lighting.brightness = *br;
        }
        if (lo.contains(QStringLiteral("playerLeds"))) {
            auto pl = strictJsonInt(lo.value(QStringLiteral("playerLeds")), 0, 7);
            if (!pl) { res.error = QStringLiteral("lighting.playerLeds must be integer [0..7]."); return res; }
            rec.settings.lighting.playerLeds = *pl;
        }
        if (lo.contains(QStringLiteral("playerLedsInstant"))) {
            if (!lo.value(QStringLiteral("playerLedsInstant")).isBool()) { res.error = QStringLiteral("lighting.playerLedsInstant must be boolean."); return res; }
            rec.settings.lighting.playerLedsInstant = lo.value(QStringLiteral("playerLedsInstant")).toBool();
        }
        if (lo.contains(QStringLiteral("ledBrightness"))) {
            auto lb = strictJsonInt(lo.value(QStringLiteral("ledBrightness")), 0, 2);
            if (!lb) { res.error = QStringLiteral("lighting.ledBrightness must be integer [0..2]."); return res; }
            rec.settings.lighting.ledBrightness = *lb;
        }
    }

    // Triggers
    if (settings.contains(QStringLiteral("triggers"))) {
        if (!settings.value(QStringLiteral("triggers")).isObject()) {
            res.error = QStringLiteral("'triggers' section must be an object.");
            return res;
        }
        const QJsonObject to = settings.value(QStringLiteral("triggers")).toObject();
        if (!checkAllowedKeys(to, {QStringLiteral("left"), QStringLiteral("right")}, &keyErr)) { res.error = keyErr; return res; }
        if (to.contains(QStringLiteral("left"))) {
            if (!to.value(QStringLiteral("left")).isObject()) { res.error = QStringLiteral("triggers.left must be an object."); return res; }
            TriggerEffectSpec leftSpec;
            if (!parseTriggerSpecJson(to.value(QStringLiteral("left")).toObject(), &leftSpec, &keyErr)) { res.error = keyErr; return res; }
            rec.settings.triggers.left = leftSpec;
        }
        if (to.contains(QStringLiteral("right"))) {
            if (!to.value(QStringLiteral("right")).isObject()) { res.error = QStringLiteral("triggers.right must be an object."); return res; }
            TriggerEffectSpec rightSpec;
            if (!parseTriggerSpecJson(to.value(QStringLiteral("right")).toObject(), &rightSpec, &keyErr)) { res.error = keyErr; return res; }
            rec.settings.triggers.right = rightSpec;
        }
    }

    // Audio
    if (settings.contains(QStringLiteral("audio"))) {
        if (!settings.value(QStringLiteral("audio")).isObject()) {
            res.error = QStringLiteral("'audio' section must be an object.");
            return res;
        }
        const QJsonObject ao = settings.value(QStringLiteral("audio")).toObject();
        static const QSet<QString> kAudioKeys = {
            QStringLiteral("micEnabled"), QStringLiteral("micLed"), QStringLiteral("micMode"),
            QStringLiteral("micVolume"), QStringLiteral("speakerRoute"), QStringLiteral("outputVolume")
        };
        if (!checkAllowedKeys(ao, kAudioKeys, &keyErr)) { res.error = keyErr; return res; }
        if (ao.contains(QStringLiteral("micEnabled"))) {
            if (!ao.value(QStringLiteral("micEnabled")).isBool()) { res.error = QStringLiteral("audio.micEnabled must be boolean."); return res; }
            rec.settings.audio.micEnabled = ao.value(QStringLiteral("micEnabled")).toBool();
        }
        if (ao.contains(QStringLiteral("micLed"))) {
            const auto ml = micLedStateFromString(ao.value(QStringLiteral("micLed")).toString());
            if (!ml) { res.error = QStringLiteral("Invalid audio.micLed."); return res; }
            rec.settings.audio.micLed = *ml;
        }
        if (ao.contains(QStringLiteral("micMode"))) {
            const auto mm = micModeFromString(ao.value(QStringLiteral("micMode")).toString());
            if (!mm) { res.error = QStringLiteral("Invalid audio.micMode."); return res; }
            rec.settings.audio.micMode = *mm;
        }
        if (ao.contains(QStringLiteral("micVolume"))) {
            const auto mv = strictJsonInt(ao.value(QStringLiteral("micVolume")), 0, 255);
            if (!mv) { res.error = QStringLiteral("audio.micVolume must be integer [0..255]."); return res; }
            rec.settings.audio.micVolume = *mv;
        }
        if (ao.contains(QStringLiteral("speakerRoute"))) {
            const auto sr = speakerRouteFromString(ao.value(QStringLiteral("speakerRoute")).toString());
            if (!sr) { res.error = QStringLiteral("Invalid audio.speakerRoute."); return res; }
            rec.settings.audio.speakerRoute = *sr;
        }
        if (ao.contains(QStringLiteral("outputVolume"))) {
            const auto ov = strictJsonInt(ao.value(QStringLiteral("outputVolume")), 0, 255);
            if (!ov) { res.error = QStringLiteral("audio.outputVolume must be integer [0..255]."); return res; }
            rec.settings.audio.outputVolume = *ov;
        }
    }

    // Haptics
    if (settings.contains(QStringLiteral("haptics"))) {
        if (!settings.value(QStringLiteral("haptics")).isObject()) {
            res.error = QStringLiteral("'haptics' section must be an object.");
            return res;
        }
        const QJsonObject ho = settings.value(QStringLiteral("haptics")).toObject();
        if (!checkAllowedKeys(ho, {QStringLiteral("rumbleAttenuation"), QStringLiteral("triggerAttenuation")}, &keyErr)) { res.error = keyErr; return res; }
        if (ho.contains(QStringLiteral("rumbleAttenuation"))) {
            const auto r = strictJsonInt(ho.value(QStringLiteral("rumbleAttenuation")), 0, 7);
            if (!r) { res.error = QStringLiteral("haptics.rumbleAttenuation must be integer [0..7]."); return res; }
            rec.settings.haptics.rumbleAttenuation = *r;
        }
        if (ho.contains(QStringLiteral("triggerAttenuation"))) {
            const auto t = strictJsonInt(ho.value(QStringLiteral("triggerAttenuation")), 0, 7);
            if (!t) { res.error = QStringLiteral("haptics.triggerAttenuation must be integer [0..7]."); return res; }
            rec.settings.haptics.triggerAttenuation = *t;
        }
    }

    res.ok = true;
    res.profile = std::move(rec);
    return res;
}

QHash<QString, DeviceAssociation> ProfileRepository::loadAssociations() const {
    QHash<QString, DeviceAssociation> map;
    QFile f(m_paths.associationsFile(m_demoMode));
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) {
        return map;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.read(64 * 1024));
    if (!doc.isObject()) return map;
    const QJsonArray arr = doc.object().value(QStringLiteral("associations")).toArray();
    for (const QJsonValue& v : arr) {
        if (!v.isObject()) continue;
        const QJsonObject o = v.toObject();
        QString normSerial;
        if (!Validators::validateSerial(o.value(QStringLiteral("serial")).toString(), &normSerial).ok) continue;
        DeviceAssociation assoc;
        assoc.serial = normSerial;
        assoc.profileId = o.value(QStringLiteral("profileId")).toString();
        assoc.autoApplyOnConnect = o.value(QStringLiteral("autoApplyOnConnect")).toBool(false);
        assoc.allowMicAutoApply = o.value(QStringLiteral("allowMicAutoApply")).toBool(false);
        if (!assoc.profileId.isEmpty()) {
            map.insert(normSerial, assoc);
        }
    }
    return map;
}

bool ProfileRepository::saveAssociations(const QHash<QString, DeviceAssociation>& associations) const {
    if (!m_paths.ensureDirectories(m_demoMode)) return false;
    const QString path = m_paths.associationsFile(m_demoMode);
    if (QFileInfo(path).isSymLink()) return false;

    QJsonArray arr;
    for (const auto& assoc : associations) {
        QJsonObject o;
        o.insert(QStringLiteral("serial"), assoc.serial);
        o.insert(QStringLiteral("profileId"), assoc.profileId);
        o.insert(QStringLiteral("autoApplyOnConnect"), assoc.autoApplyOnConnect);
        o.insert(QStringLiteral("allowMicAutoApply"), assoc.allowMicAutoApply);
        arr.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), 1);
    root.insert(QStringLiteral("associations"), arr);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

} // namespace sensepanel
