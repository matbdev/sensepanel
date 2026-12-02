#pragma once

#include "platform/linux/IBlueZClient.h"

namespace sensepanel {

class FakeBlueZClient final : public IBlueZClient {
    Q_OBJECT
public:
    explicit FakeBlueZClient(QObject* parent = nullptr);

    bool isAvailable() const override { return m_available; }
    bool isAdapterPowered() const override { return m_powered; }
    QString statusMessage() const override { return m_status; }
    QVector<BluetoothDeviceInfo> pairedControllers() const override { return m_devices; }

    void refresh() override;
    void connectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) override;
    void disconnectDevice(const QString& address, std::function<void(bool ok, const QString& err)> cb) override;

    void setAvailable(bool available, QString status = {});
    int connectCalls() const { return m_connectCalls; }
    int disconnectCalls() const { return m_disconnectCalls; }

private:
    bool m_available = true;
    bool m_powered = true;
    QString m_status = QStringLiteral("BlueZ demo mode (1 paired DualSense)");
    QVector<BluetoothDeviceInfo> m_devices;
    int m_connectCalls = 0;
    int m_disconnectCalls = 0;
};

} // namespace sensepanel
