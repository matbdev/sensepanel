#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVector>

namespace sensepanel {

struct InputDeviceInfo {
    int index = -1;
    QString name;
    QString serial;
    quint16 vendorId = 0;
    quint16 productId = 0;
    bool hasRumble = false;
    bool hasTouchpad = false;
    bool hasGyro = false;
    bool isDemo = false;
};

struct InputSnapshot {
    bool active = false;
    bool connected = false;
    QString sourceName;
    QString serial;
    double leftX = 0.0;
    double leftY = 0.0;
    double rightX = 0.0;
    double rightY = 0.0;
    double l2 = 0.0;
    double r2 = 0.0;
    QVariantMap buttons;
    bool touchpadAvailable = false;
    bool touch0Active = false;
    double touch0X = 0.0;
    double touch0Y = 0.0;
    bool touch1Active = false;
    double touch1X = 0.0;
    double touch1Y = 0.0;
    bool gyroAvailable = false;
    bool gyroEnabled = false;
    double gyroX = 0.0;
    double gyroY = 0.0;
    double gyroZ = 0.0;
    bool rumbleSupported = false;
    bool rumbleActive = false;
    QDateTime lastEvent;
};

class IInputProvider : public QObject {
    Q_OBJECT
public:
    static constexpr int kMaxRumbleDurationMs = 1000;

    explicit IInputProvider(QObject* parent = nullptr) : QObject(parent) {}
    ~IInputProvider() override = default;

    virtual bool isBackendAvailable() const = 0;
    virtual QString unavailableReason() const = 0;
    virtual QVector<InputDeviceInfo> enumerateDevices() = 0;
    virtual bool openDevice(int deviceIndex, bool enableGyroSensor = false) = 0;
    virtual void closeDevice() = 0;
    virtual bool isOpen() const = 0;
    virtual void setGyroEnabled(bool enabled) = 0;
    virtual bool triggerRumbleTest(double lowFreqAmp, double highFreqAmp, int durationMs) = 0;
    virtual void stopRumble() = 0;
    virtual InputSnapshot snapshot() const = 0;

signals:
    void snapshotChanged();
    void devicesChanged();
    void rumbleStateChanged(bool active);
};

} // namespace sensepanel
