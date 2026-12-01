#pragma once

#include "domain/Types.h"

#include <QAbstractListModel>
#include <QVector>

namespace sensepanel {

class DeviceListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        StableIdRole = Qt::UserRole + 1,
        SerialRole,
        ShortSerialRole,
        TransportRole,
        DisplayNameRole,
        ConnectedRole,
        BatteryPercentRole,
        BatteryKnownRole,
        BatteryStatusRole,
        BatteryStaleRole,
        BatteryTimestampRole,
        AccessStateRole,
        AmbiguousRole,
        CanWriteRole,
        IsDemoRole,
        LastErrorRole,
        EpochRole
    };

    explicit DeviceListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setDevices(const QVector<DeviceSnapshot>& snapshots);
    void updateBattery(const DeviceKey& key, const BatteryReading& reading, AccessState accessState = AccessState::Accessible);
    void markBatteryStale(const DeviceKey& key, const QString& error = {});
    void updateFirmware(const DeviceKey& key, const FirmwareInfo& info);
    void updateAccessError(const DeviceKey& key, AccessState state, const QString& error);
    void clear();

    int indexOf(const DeviceKey& key) const;
    int indexOfStableId(const QString& stableId) const;
    std::optional<DeviceSnapshot> snapshotAt(int row) const;
    std::optional<DeviceSnapshot> snapshotForKey(const DeviceKey& key) const;
    const QVector<DeviceSnapshot>& snapshots() const { return m_devices; }

signals:
    void countChanged();

private:
    QVector<DeviceSnapshot> m_devices;
};

} // namespace sensepanel
