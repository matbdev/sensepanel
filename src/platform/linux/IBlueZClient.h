#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <functional>

namespace sensepanel {

struct BluetoothDeviceInfo {
    QString objectPath;
    QString address; // Normalized XX:XX:XX:XX:XX:XX
    QString name;
    bool paired = false;
    bool connected = false;
    bool adapterPowered = false;
    bool verifiedDualSense = false;
};

class IBlueZClient : public QObject {
    Q_OBJECT
public:
    explicit IBlueZClient(QObject* parent = nullptr) : QObject(parent) {}
    ~IBlueZClient() override = default;

    virtual bool isAvailable() const = 0;
    virtual bool isAdapterPowered() const = 0;
    virtual QString statusMessage() const = 0;
    virtual QVector<BluetoothDeviceInfo> pairedControllers() const = 0;

    virtual void refresh() = 0;
    virtual void connectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) = 0;
    virtual void disconnectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) = 0;

signals:
    void stateChanged();
    void deviceEventDetected();
};

} // namespace sensepanel
