#pragma once

#include "platform/linux/IBlueZClient.h"

#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QMap>
#include <QVariantMap>

namespace sensepanel {

using DBusInterfaceMap = QMap<QString, QVariantMap>;
using DBusManagedObjectMap = QMap<QDBusObjectPath, DBusInterfaceMap>;

class BlueZClient final : public IBlueZClient {
    Q_OBJECT
public:
    explicit BlueZClient(QObject* parent = nullptr);

    bool isAvailable() const override { return m_available; }
    bool isAdapterPowered() const override { return m_adapterPowered; }
    QString statusMessage() const override { return m_statusMessage; }
    QVector<BluetoothDeviceInfo> pairedControllers() const override { return m_devices; }

    void refresh() override;
    void connectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) override;
    void disconnectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) override;

    static bool isVerifiedDualSenseDevice(const QVariantMap& props);

private slots:
    void onPropertiesChanged(const QString& interfaceName, const QVariantMap& changed, const QStringList& invalidated);
    void onInterfacesChanged();

private:
    QString findObjectPath(const QString& address) const;

    bool m_available = false;
    bool m_adapterPowered = false;
    QString m_statusMessage;
    QVector<BluetoothDeviceInfo> m_devices;
};

} // namespace sensepanel

Q_DECLARE_METATYPE(sensepanel::DBusInterfaceMap)
Q_DECLARE_METATYPE(sensepanel::DBusManagedObjectMap)
