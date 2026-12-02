#include "platform/linux/BlueZClient.h"
#include "domain/Validators.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace sensepanel {

BlueZClient::BlueZClient(QObject* parent)
    : IBlueZClient(parent) {
    qDBusRegisterMetaType<DBusInterfaceMap>();
    qDBusRegisterMetaType<DBusManagedObjectMap>();

    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected()) {
        m_available = false;
        m_statusMessage = QStringLiteral("System D-Bus is unavailable.");
        return;
    }

    bus.connect(QStringLiteral("org.bluez"),
                QString(),
                QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"),
                this,
                SLOT(onPropertiesChanged(QString,QVariantMap,QStringList)));
    bus.connect(QStringLiteral("org.bluez"),
                QStringLiteral("/"),
                QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                QStringLiteral("InterfacesAdded"),
                this,
                SLOT(onInterfacesChanged()));
    bus.connect(QStringLiteral("org.bluez"),
                QStringLiteral("/"),
                QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                QStringLiteral("InterfacesRemoved"),
                this,
                SLOT(onInterfacesChanged()));

    refresh();
}

bool BlueZClient::isVerifiedDualSenseDevice(const QVariantMap& props) {
    const QString modalias = props.value(QStringLiteral("Modalias")).toString().toUpper();
    if (modalias.contains(QStringLiteral("V054CP0CE6")) ||
        modalias.contains(QStringLiteral("V054CP0DF2"))) {
        return true;
    }
    const QString name = props.value(QStringLiteral("Name")).toString();
    const QStringList uuids = props.value(QStringLiteral("UUIDs")).toStringList();
    const bool hasHid = uuids.contains(QStringLiteral("00001124-0000-1000-8000-00805f9b34fb"), Qt::CaseInsensitive);
    if (hasHid && (name.contains(QStringLiteral("DualSense"), Qt::CaseInsensitive) ||
                   name.compare(QStringLiteral("Wireless Controller"), Qt::CaseInsensitive) == 0)) {
        return true;
    }
    return false;
}

void BlueZClient::refresh() {
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected()) {
        m_available = false;
        m_statusMessage = QStringLiteral("System D-Bus unavailable.");
        emit stateChanged();
        return;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.bluez"),
        QStringLiteral("/"),
        QStringLiteral("org.freedesktop.DBus.ObjectManager"),
        QStringLiteral("GetManagedObjects"));

    QDBusPendingCall pending = bus.asyncCall(call, 3000);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        QDBusPendingReply<DBusManagedObjectMap> reply = *w;
        if (reply.isError()) {
            m_available = false;
            m_adapterPowered = false;
            m_devices.clear();
            m_statusMessage = QStringLiteral("BlueZ unavailable: %1").arg(reply.error().message());
            emit stateChanged();
            return;
        }

        m_available = true;
        m_adapterPowered = false;
        QVector<BluetoothDeviceInfo> found;

        const DBusManagedObjectMap objects = reply.value();
        for (auto it = objects.constBegin(); it != objects.constEnd(); ++it) {
            const DBusInterfaceMap& ifaces = it.value();
            if (ifaces.contains(QStringLiteral("org.bluez.Adapter1"))) {
                if (ifaces.value(QStringLiteral("org.bluez.Adapter1")).value(QStringLiteral("Powered")).toBool()) {
                    m_adapterPowered = true;
                }
            }
            if (ifaces.contains(QStringLiteral("org.bluez.Device1"))) {
                const QVariantMap props = ifaces.value(QStringLiteral("org.bluez.Device1"));
                const bool paired = props.value(QStringLiteral("Paired")).toBool();
                if (!paired || !isVerifiedDualSenseDevice(props)) {
                    continue;
                }
                QString normAddr;
                if (!Validators::validateSerial(props.value(QStringLiteral("Address")).toString(), &normAddr).ok) {
                    continue;
                }
                BluetoothDeviceInfo info;
                info.objectPath = it.key().path();
                info.address = normAddr;
                info.name = props.value(QStringLiteral("Name")).toString();
                info.paired = paired;
                info.connected = props.value(QStringLiteral("Connected")).toBool();
                info.verifiedDualSense = true;
                found.push_back(info);
            }
        }

        for (auto& d : found) {
            d.adapterPowered = m_adapterPowered;
        }
        m_devices = std::move(found);
        m_statusMessage = m_adapterPowered
            ? QStringLiteral("BlueZ active (%1 paired DualSense found)").arg(m_devices.size())
            : QStringLiteral("Bluetooth adapter is powered off.");
        emit stateChanged();
    });
}

QString BlueZClient::findObjectPath(const QString& address) const {
    const QString norm = address.trimmed().toUpper();
    for (const auto& d : m_devices) {
        if (d.address == norm && d.paired) {
            return d.objectPath;
        }
    }
    return {};
}

void BlueZClient::connectDevice(const QString& address, std::function<void(bool, const QString&)> cb) {
    const QString path = findObjectPath(address);
    if (path.isEmpty()) {
        if (cb) cb(false, QStringLiteral("Controller is not paired in BlueZ; pair it first in COSMIC Bluetooth settings."));
        return;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.bluez"),
        path,
        QStringLiteral("org.bluez.Device1"),
        QStringLiteral("Connect"));
    QDBusPendingCall pending = QDBusConnection::systemBus().asyncCall(call, 8000);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, cb = std::move(cb)](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        QDBusPendingReply<> reply = *w;
        if (reply.isError()) {
            if (cb) cb(false, QStringLiteral("BlueZ Connect failed: %1").arg(reply.error().message()));
        } else {
            refresh();
            if (cb) cb(true, QStringLiteral("Bluetooth connection requested."));
        }
    });
}

void BlueZClient::disconnectDevice(const QString& address, std::function<void(bool, const QString&)> cb) {
    const QString path = findObjectPath(address);
    if (path.isEmpty()) {
        if (cb) cb(false, QStringLiteral("Controller is not registered as a paired BlueZ device."));
        return;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.bluez"),
        path,
        QStringLiteral("org.bluez.Device1"),
        QStringLiteral("Disconnect"));
    QDBusPendingCall pending = QDBusConnection::systemBus().asyncCall(call, 6000);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, cb = std::move(cb)](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        QDBusPendingReply<> reply = *w;
        if (reply.isError()) {
            if (cb) cb(false, QStringLiteral("BlueZ Disconnect failed: %1").arg(reply.error().message()));
        } else {
            refresh();
            if (cb) cb(true, QStringLiteral("Bluetooth disconnect completed."));
        }
    });
}

void BlueZClient::onPropertiesChanged(const QString& interfaceName, const QVariantMap&, const QStringList&) {
    if (interfaceName == QStringLiteral("org.bluez.Device1") ||
        interfaceName == QStringLiteral("org.bluez.Adapter1")) {
        refresh();
        emit deviceEventDetected();
    }
}

void BlueZClient::onInterfacesChanged() {
    refresh();
    emit deviceEventDetected();
}

} // namespace sensepanel
