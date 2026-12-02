#include "platform/linux/FakeInputProvider.h"

#include <cmath>

namespace sensepanel {

FakeInputProvider::FakeInputProvider(QObject* parent)
    : IInputProvider(parent) {
    m_demoTimer.setInterval(33); // ~30 Hz demo animation ONLY while open
    connect(&m_demoTimer, &QTimer::timeout, this, &FakeInputProvider::advanceDemoAnimation);

    m_rumbleTimer.setSingleShot(true);
    connect(&m_rumbleTimer, &QTimer::timeout, this, &FakeInputProvider::stopRumble);
}

void FakeInputProvider::setAvailable(bool available, QString reason) {
    m_available = available;
    m_reason = std::move(reason);
}

void FakeInputProvider::setFeatureFlags(bool rumble, bool touchpad, bool gyro) {
    m_hasRumble = rumble;
    m_hasTouchpad = touchpad;
    m_hasGyro = gyro;
}

QVector<InputDeviceInfo> FakeInputProvider::enumerateDevices() {
    if (!m_available) return {};
    InputDeviceInfo d;
    d.index = 0;
    d.name = QStringLiteral("DualSense (Demo Virtual Input)");
    d.serial = QStringLiteral("00:11:22:33:44:55");
    d.vendorId = 0x054c;
    d.productId = 0x0ce6;
    d.hasRumble = m_hasRumble;
    d.hasTouchpad = m_hasTouchpad;
    d.hasGyro = m_hasGyro;
    d.isDemo = true;
    return {d};
}

bool FakeInputProvider::openDevice(int deviceIndex, bool enableGyroSensor) {
    if (!m_available || deviceIndex != 0) return false;
    m_open = true;
    m_snapshot = InputSnapshot{};
    m_snapshot.active = true;
    m_snapshot.connected = true;
    m_snapshot.sourceName = QStringLiteral("DualSense (Demo Virtual Input)");
    m_snapshot.serial = QStringLiteral("00:11:22:33:44:55");
    m_snapshot.touchpadAvailable = m_hasTouchpad;
    m_snapshot.gyroAvailable = m_hasGyro;
    m_snapshot.gyroEnabled = m_hasGyro && enableGyroSensor;
    m_snapshot.rumbleSupported = m_hasRumble;
    m_snapshot.lastEvent = QDateTime::currentDateTimeUtc();
    m_demoTimer.start();
    emit snapshotChanged();
    return true;
}

void FakeInputProvider::closeDevice() {
    m_demoTimer.stop();
    stopRumble();
    m_open = false;
    m_snapshot = InputSnapshot{};
    emit snapshotChanged();
}

void FakeInputProvider::setGyroEnabled(bool enabled) {
    if (!m_open || !m_hasGyro) return;
    m_snapshot.gyroEnabled = enabled;
    if (!enabled) {
        m_snapshot.gyroX = m_snapshot.gyroY = m_snapshot.gyroZ = 0.0;
    }
    emit snapshotChanged();
}

bool FakeInputProvider::triggerRumbleTest(double lowFreqAmp, double highFreqAmp, int durationMs) {
    if (!m_open || !m_hasRumble) return false;
    Q_UNUSED(lowFreqAmp);
    Q_UNUSED(highFreqAmp);
    const int clamped = qBound(50, durationMs, kMaxRumbleDurationMs);
    ++m_rumbleStartCount;
    m_snapshot.rumbleActive = true;
    m_rumbleTimer.start(clamped);
    emit rumbleStateChanged(true);
    emit snapshotChanged();
    return true;
}

void FakeInputProvider::stopRumble() {
    m_rumbleTimer.stop();
    if (m_snapshot.rumbleActive) {
        ++m_rumbleStopCount;
        m_snapshot.rumbleActive = false;
        emit rumbleStateChanged(false);
        emit snapshotChanged();
    }
}

void FakeInputProvider::injectInputState(double lx, double ly, double rx, double ry, double l2, double r2, const QVariantMap& buttons) {
    if (!m_open) return;
    m_demoTimer.stop();
    m_snapshot.leftX = qBound(-1.0, lx, 1.0);
    m_snapshot.leftY = qBound(-1.0, ly, 1.0);
    m_snapshot.rightX = qBound(-1.0, rx, 1.0);
    m_snapshot.rightY = qBound(-1.0, ry, 1.0);
    m_snapshot.l2 = qBound(0.0, l2, 1.0);
    m_snapshot.r2 = qBound(0.0, r2, 1.0);
    m_snapshot.buttons = buttons;
    m_snapshot.lastEvent = QDateTime::currentDateTimeUtc();
    emit snapshotChanged();
}

void FakeInputProvider::advanceDemoAnimation() {
    if (!m_open) return;
    ++m_phase;
    const double t = m_phase * 0.08;
    m_snapshot.leftX = 0.65 * std::sin(t);
    m_snapshot.leftY = 0.65 * std::cos(t);
    m_snapshot.rightX = 0.45 * std::cos(t * 1.3);
    m_snapshot.rightY = 0.45 * std::sin(t * 1.3);
    m_snapshot.l2 = 0.5 + 0.5 * std::sin(t * 0.9);
    m_snapshot.r2 = 0.5 + 0.5 * std::cos(t * 0.9);

    QVariantMap btn;
    btn.insert(QStringLiteral("south"), (m_phase % 60) < 15);
    btn.insert(QStringLiteral("east"), (m_phase % 60) >= 15 && (m_phase % 60) < 30);
    btn.insert(QStringLiteral("west"), (m_phase % 60) >= 30 && (m_phase % 60) < 45);
    btn.insert(QStringLiteral("north"), (m_phase % 60) >= 45);
    btn.insert(QStringLiteral("l1"), m_snapshot.l2 > 0.8);
    btn.insert(QStringLiteral("r1"), m_snapshot.r2 > 0.8);
    m_snapshot.buttons = btn;

    if (m_snapshot.touchpadAvailable) {
        m_snapshot.touch0Active = true;
        m_snapshot.touch0X = 0.5 + 0.3 * std::sin(t * 0.7);
        m_snapshot.touch0Y = 0.5 + 0.25 * std::cos(t * 0.7);
    }
    if (m_snapshot.gyroAvailable && m_snapshot.gyroEnabled) {
        m_snapshot.gyroX = 0.15 * std::sin(t);
        m_snapshot.gyroY = 0.10 * std::cos(t * 0.8);
        m_snapshot.gyroZ = 0.05 * std::sin(t * 0.5);
    }
    m_snapshot.lastEvent = QDateTime::currentDateTimeUtc();
    emit snapshotChanged();
}

} // namespace sensepanel
