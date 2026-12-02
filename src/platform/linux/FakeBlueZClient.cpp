#include "platform/linux/FakeBlueZClient.h"

#include <QTimer>

namespace sensepanel {

FakeBlueZClient::FakeBlueZClient(QObject* parent)
    : IBlueZClient(parent) {
    BluetoothDeviceInfo d;
    d.objectPath = QStringLiteral("/org/bluez/hci0/dev_00_11_22_33_44_55");
    d.address = QStringLiteral("00:11:22:33:44:55");
    d.name = QStringLiteral("DualSense Wireless Controller (Demo)");
    d.paired = true;
    d.connected = true;
    d.adapterPowered = true;
    d.verifiedDualSense = true;
    m_devices.push_back(d);
}

void FakeBlueZClient::setAvailable(bool available, QString status) {
    m_available = available;
    m_status = std::move(status);
    emit stateChanged();
}

void FakeBlueZClient::refresh() {
    emit stateChanged();
}

void FakeBlueZClient::connectDevice(const QString& address, std::function<void(bool, const QString&)> cb) {
    const QString norm = address.trimmed().toUpper();
    QTimer::singleShot(10, this, [this, norm, cb = std::move(cb)]() {
        for (auto& d : m_devices) {
            if (d.address == norm && d.paired) {
                ++m_connectCalls;
                d.connected = true;
                emit stateChanged();
                if (cb) cb(true, QStringLiteral("Connected (simulated)."));
                return;
            }
        }
        if (cb) cb(false, QStringLiteral("Paired device not found."));
    });
}

void FakeBlueZClient::disconnectDevice(const QString& address, std::function<void(bool, const QString&)> cb) {
    const QString norm = address.trimmed().toUpper();
    QTimer::singleShot(10, this, [this, norm, cb = std::move(cb)]() {
        for (auto& d : m_devices) {
            if (d.address == norm && d.paired) {
                ++m_disconnectCalls;
                d.connected = false;
                emit stateChanged();
                if (cb) cb(true, QStringLiteral("Disconnected (simulated)."));
                return;
            }
        }
        if (cb) cb(false, QStringLiteral("Paired device not found."));
    });
}

} // namespace sensepanel
