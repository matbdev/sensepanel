#pragma once

#include "platform/linux/IInputProvider.h"

#include <QTimer>

namespace sensepanel {

class FakeInputProvider final : public IInputProvider {
    Q_OBJECT
public:
    explicit FakeInputProvider(QObject* parent = nullptr);

    bool isBackendAvailable() const override { return m_available; }
    QString unavailableReason() const override { return m_available ? QString() : m_reason; }
    QVector<InputDeviceInfo> enumerateDevices() override;
    bool openDevice(int deviceIndex, bool enableGyroSensor = false) override;
    void closeDevice() override;
    bool isOpen() const override { return m_open; }
    void setGyroEnabled(bool enabled) override;
    bool triggerRumbleTest(double lowFreqAmp, double highFreqAmp, int durationMs) override;
    void stopRumble() override;
    InputSnapshot snapshot() const override { return m_snapshot; }

    // Test & demo simulation helpers
    void setAvailable(bool available, QString reason = {});
    void setFeatureFlags(bool rumble, bool touchpad, bool gyro);
    void injectInputState(double lx, double ly, double rx, double ry, double l2, double r2, const QVariantMap& buttons);
    int rumbleStartCount() const { return m_rumbleStartCount; }
    int rumbleStopCount() const { return m_rumbleStopCount; }

private:
    void advanceDemoAnimation();

    bool m_available = true;
    QString m_reason;
    bool m_hasRumble = true;
    bool m_hasTouchpad = true;
    bool m_hasGyro = true;
    bool m_open = false;
    int m_phase = 0;
    int m_rumbleStartCount = 0;
    int m_rumbleStopCount = 0;
    QTimer m_demoTimer;
    QTimer m_rumbleTimer;
    InputSnapshot m_snapshot;
};

} // namespace sensepanel
