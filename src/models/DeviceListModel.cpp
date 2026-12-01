#include "models/DeviceListModel.h"

namespace sensepanel {

DeviceListModel::DeviceListModel(QObject* parent)
    : QAbstractListModel(parent) {}

int DeviceListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return m_devices.size();
}

QVariant DeviceListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_devices.size()) {
        return {};
    }
    const DeviceSnapshot& d = m_devices[index.row()];
    switch (role) {
    case StableIdRole: return d.key.stableId();
    case SerialRole: return d.key.serial;
    case ShortSerialRole: return d.key.shortSerialSuffix();
    case TransportRole: return transportDisplayLabel(d.key.transport);
    case DisplayNameRole: return d.displayName();
    case ConnectedRole: return d.connected;
    case BatteryPercentRole: return d.battery.percent.value_or(-1);
    case BatteryKnownRole: return d.battery.isKnownEstimate();
    case BatteryStatusRole: return batteryStatusToString(d.battery.status);
    case BatteryStaleRole: return d.battery.stale;
    case BatteryTimestampRole: return d.battery.timestamp.isValid() ? d.battery.timestamp.toLocalTime().toString(QStringLiteral("HH:mm:ss")) : QString();
    case AccessStateRole: return accessStateToString(d.accessState);
    case AmbiguousRole: return d.ambiguousSerial;
    case CanWriteRole: return d.canAcceptWrites();
    case IsDemoRole: return d.isDemo;
    case LastErrorRole: return d.lastError;
    case EpochRole: return QVariant::fromValue(d.epoch);
    default: return {};
    }
}

QHash<int, QByteArray> DeviceListModel::roleNames() const {
    return {
        {StableIdRole, "stableId"},
        {SerialRole, "serial"},
        {ShortSerialRole, "shortSerial"},
        {TransportRole, "transport"},
        {DisplayNameRole, "displayName"},
        {ConnectedRole, "connected"},
        {BatteryPercentRole, "batteryPercent"},
        {BatteryKnownRole, "batteryKnown"},
        {BatteryStatusRole, "batteryStatus"},
        {BatteryStaleRole, "batteryStale"},
        {BatteryTimestampRole, "batteryTimestamp"},
        {AccessStateRole, "accessState"},
        {AmbiguousRole, "ambiguous"},
        {CanWriteRole, "canWrite"},
        {IsDemoRole, "isDemo"},
        {LastErrorRole, "lastError"},
        {EpochRole, "epoch"}
    };
}

void DeviceListModel::setDevices(const QVector<DeviceSnapshot>& incoming) {
    // Preserve battery, firmware, epoch for devices that remained connected with the same key
    QVector<DeviceSnapshot> merged;
    merged.reserve(incoming.size());

    for (const auto& inc : incoming) {
        DeviceSnapshot next = inc;
        const int existingIdx = indexOf(inc.key);
        if (existingIdx >= 0) {
            const auto& prev = m_devices[existingIdx];
            next.battery = prev.battery;
            next.firmware = prev.firmware;
            next.epoch = prev.epoch;
            if (!next.verifiedModel.has_value()) {
                next.verifiedModel = prev.verifiedModel;
            }
            if (prev.accessState == AccessState::PermissionDenied && !next.ambiguousSerial && next.key.hasTargetableSerial()) {
                next.accessState = prev.accessState;
                next.lastError = prev.lastError;
            }
        }
        merged.push_back(std::move(next));
    }

    const int oldCount = m_devices.size();
    beginResetModel();
    m_devices = std::move(merged);
    endResetModel();
    if (oldCount != m_devices.size()) {
        emit countChanged();
    }
}

void DeviceListModel::updateBattery(const DeviceKey& key, const BatteryReading& reading, AccessState accessState) {
    const int row = indexOf(key);
    if (row < 0) return;
    DeviceSnapshot& d = m_devices[row];
    d.battery = reading;
    if (!d.ambiguousSerial && d.key.hasTargetableSerial()) {
        d.accessState = accessState;
        if (accessState == AccessState::Accessible) {
            d.lastError.clear();
        }
    }
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
}

void DeviceListModel::markBatteryStale(const DeviceKey& key, const QString& error) {
    const int row = indexOf(key);
    if (row < 0) return;
    DeviceSnapshot& d = m_devices[row];
    d.battery.stale = true;
    if (!error.isEmpty()) {
        d.lastError = error;
    }
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
}

void DeviceListModel::updateFirmware(const DeviceKey& key, const FirmwareInfo& info) {
    const int row = indexOf(key);
    if (row < 0) return;
    DeviceSnapshot& d = m_devices[row];
    d.firmware = info;
    // Only identify verified DualSense/Edge model when Sony VID+PID hex appears in Hardware field
    const QString hw = info.hardware.toLower();
    if (hw.contains(QStringLiteral("054c0ce6"))) {
        d.verifiedModel = QStringLiteral("DualSense");
    } else if (hw.contains(QStringLiteral("054c0df2"))) {
        d.verifiedModel = QStringLiteral("DualSense Edge");
    }
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
}

void DeviceListModel::updateAccessError(const DeviceKey& key, AccessState state, const QString& error) {
    const int row = indexOf(key);
    if (row < 0) return;
    DeviceSnapshot& d = m_devices[row];
    d.accessState = state;
    d.lastError = error;
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
}

void DeviceListModel::clear() {
    if (m_devices.isEmpty()) return;
    beginResetModel();
    m_devices.clear();
    endResetModel();
    emit countChanged();
}

int DeviceListModel::indexOf(const DeviceKey& key) const {
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices[i].key == key) {
            return i;
        }
    }
    return -1;
}

int DeviceListModel::indexOfStableId(const QString& stableId) const {
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices[i].key.stableId() == stableId) {
            return i;
        }
    }
    return -1;
}

std::optional<DeviceSnapshot> DeviceListModel::snapshotAt(int row) const {
    if (row < 0 || row >= m_devices.size()) return std::nullopt;
    return m_devices[row];
}

std::optional<DeviceSnapshot> DeviceListModel::snapshotForKey(const DeviceKey& key) const {
    const int row = indexOf(key);
    return row >= 0 ? std::optional<DeviceSnapshot>(m_devices[row]) : std::nullopt;
}

} // namespace sensepanel
