#pragma once

#include "platform/linux/IInputProvider.h"

#include <QTimer>

struct _SDL_GameController;

namespace sensepanel {

class SdlInputProvider final : public IInputProvider {
    Q_OBJECT
public:
    explicit SdlInputProvider(QObject* parent = nullptr);
    ~SdlInputProvider() override;

    bool isBackendAvailable() const override;
    QString unavailableReason() const override;
    QVector<InputDeviceInfo> enumerateDevices() override;
    bool openDevice(int deviceIndex, bool enableGyroSensor = false) override;
    void closeDevice() override;
    bool isOpen() const override;
    void setGyroEnabled(bool enabled) override;
    bool triggerRumbleTest(double lowFreqAmp, double highFreqAmp, int durationMs) override;
    void stopRumble() override;
    InputSnapshot snapshot() const override { return m_snapshot; }

private:
    void pollOnce();
    static double normalizeAxis(int16_t raw);
    static double normalizeTrigger(int16_t raw);
    static bool isSupportedDualSense(quint16 vid, quint16 pid, int controllerType);

    bool m_initialized = false;
    QString m_initError;
    _SDL_GameController* m_controller = nullptr;
    int m_openedIndex = -1;
    QTimer m_pollTimer;
    QTimer m_rumbleStopTimer;
    InputSnapshot m_snapshot;
};

} // namespace sensepanel
