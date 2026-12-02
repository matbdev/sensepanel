#include "platform/linux/SdlInputProvider.h"

#include <QtGlobal>

#ifdef SENSEPANEL_HAS_SDL2
#include <SDL.h>
#endif

namespace sensepanel {

SdlInputProvider::SdlInputProvider(QObject* parent)
    : IInputProvider(parent) {
    m_pollTimer.setInterval(20); // 50 Hz display cap, active ONLY while open
    connect(&m_pollTimer, &QTimer::timeout, this, &SdlInputProvider::pollOnce);

    m_rumbleStopTimer.setSingleShot(true);
    connect(&m_rumbleStopTimer, &QTimer::timeout, this, &SdlInputProvider::stopRumble);

#ifdef SENSEPANEL_HAS_SDL2
    // Avoid grabbing devices exclusively or conflicting with desktop background events
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_HAPTIC) == 0 ||
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0) {
        m_initialized = true;
    } else {
        m_initialized = false;
        m_initError = QString::fromUtf8(SDL_GetError());
    }
#else
    m_initialized = false;
    m_initError = QStringLiteral("Built without SDL2 support; install libsdl2-dev and rebuild.");
#endif
}

SdlInputProvider::~SdlInputProvider() {
    closeDevice();
#ifdef SENSEPANEL_HAS_SDL2
    if (m_initialized) {
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_HAPTIC);
    }
#endif
}

bool SdlInputProvider::isBackendAvailable() const {
    return m_initialized;
}

QString SdlInputProvider::unavailableReason() const {
    return m_initialized ? QString() : m_initError;
}

double SdlInputProvider::normalizeAxis(int16_t raw) {
    if (raw < 0) {
        return qBound(-1.0, static_cast<double>(raw) / 32768.0, 0.0);
    }
    return qBound(0.0, static_cast<double>(raw) / 32767.0, 1.0);
}

double SdlInputProvider::normalizeTrigger(int16_t raw) {
    return qBound(0.0, static_cast<double>(raw) / 32767.0, 1.0);
}

bool SdlInputProvider::isSupportedDualSense(quint16 vid, quint16 pid, int controllerType) {
#ifdef SENSEPANEL_HAS_SDL2
    if (vid == 0x054c && (pid == 0x0ce6 || pid == 0x0df2)) {
        return true;
    }
    return controllerType == static_cast<int>(SDL_CONTROLLER_TYPE_PS5);
#else
    Q_UNUSED(vid);
    Q_UNUSED(pid);
    Q_UNUSED(controllerType);
    return false;
#endif
}

QVector<InputDeviceInfo> SdlInputProvider::enumerateDevices() {
    QVector<InputDeviceInfo> list;
#ifdef SENSEPANEL_HAS_SDL2
    if (!m_initialized) return list;
    SDL_GameControllerUpdate();
    const int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i) {
        if (!SDL_IsGameController(i)) continue;
        const quint16 vid = SDL_JoystickGetDeviceVendor(i);
        const quint16 pid = SDL_JoystickGetDeviceProduct(i);
        const auto ctype = SDL_GameControllerTypeForIndex(i);
        if (!isSupportedDualSense(vid, pid, static_cast<int>(ctype))) {
            continue;
        }
        InputDeviceInfo info;
        info.index = i;
        info.vendorId = vid;
        info.productId = pid;
        const char* cname = SDL_GameControllerNameForIndex(i);
        info.name = cname ? QString::fromUtf8(cname) : QStringLiteral("DualSense Controller");
        info.hasTouchpad = true;
        info.hasGyro = true;
        info.hasRumble = true;
        list.push_back(info);
    }
#endif
    return list;
}

bool SdlInputProvider::openDevice(int deviceIndex, bool enableGyroSensor) {
    closeDevice();
#ifdef SENSEPANEL_HAS_SDL2
    if (!m_initialized || deviceIndex < 0 || !SDL_IsGameController(deviceIndex)) {
        return false;
    }
    const quint16 vid = SDL_JoystickGetDeviceVendor(deviceIndex);
    const quint16 pid = SDL_JoystickGetDeviceProduct(deviceIndex);
    if (!isSupportedDualSense(vid, pid, static_cast<int>(SDL_GameControllerTypeForIndex(deviceIndex)))) {
        return false;
    }

    m_controller = SDL_GameControllerOpen(deviceIndex);
    if (!m_controller) {
        return false;
    }
    m_openedIndex = deviceIndex;

    m_snapshot = InputSnapshot{};
    m_snapshot.active = true;
    m_snapshot.connected = true;
    const char* name = SDL_GameControllerName(m_controller);
    m_snapshot.sourceName = name ? QString::fromUtf8(name) : QStringLiteral("DualSense");
    const char* ser = SDL_GameControllerGetSerial(m_controller);
    if (ser) {
        m_snapshot.serial = QString::fromUtf8(ser).trimmed().toUpper();
    }
    m_snapshot.touchpadAvailable = (SDL_GameControllerGetNumTouchpads(m_controller) > 0);
    m_snapshot.gyroAvailable = (SDL_GameControllerHasSensor(m_controller, SDL_SENSOR_GYRO) == SDL_TRUE);
    m_snapshot.rumbleSupported = (SDL_GameControllerHasRumble(m_controller) == SDL_TRUE);

    if (m_snapshot.gyroAvailable && enableGyroSensor) {
        if (SDL_GameControllerSetSensorEnabled(m_controller, SDL_SENSOR_GYRO, SDL_TRUE) == 0) {
            m_snapshot.gyroEnabled = true;
        }
    }

    m_pollTimer.start();
    pollOnce();
    return true;
#else
    Q_UNUSED(deviceIndex);
    Q_UNUSED(enableGyroSensor);
    return false;
#endif
}

void SdlInputProvider::closeDevice() {
    m_pollTimer.stop();
    stopRumble();
#ifdef SENSEPANEL_HAS_SDL2
    if (m_controller) {
        if (m_snapshot.gyroEnabled) {
            SDL_GameControllerSetSensorEnabled(m_controller, SDL_SENSOR_GYRO, SDL_FALSE);
        }
        SDL_GameControllerClose(m_controller);
        m_controller = nullptr;
    }
#endif
    m_openedIndex = -1;
    m_snapshot = InputSnapshot{};
    emit snapshotChanged();
}

bool SdlInputProvider::isOpen() const {
    return m_controller != nullptr;
}

void SdlInputProvider::setGyroEnabled(bool enabled) {
#ifdef SENSEPANEL_HAS_SDL2
    if (!m_controller || !m_snapshot.gyroAvailable) return;
    if (SDL_GameControllerSetSensorEnabled(m_controller, SDL_SENSOR_GYRO, enabled ? SDL_TRUE : SDL_FALSE) == 0) {
        m_snapshot.gyroEnabled = enabled;
        if (!enabled) {
            m_snapshot.gyroX = m_snapshot.gyroY = m_snapshot.gyroZ = 0.0;
        }
        emit snapshotChanged();
    }
#else
    Q_UNUSED(enabled);
#endif
}

bool SdlInputProvider::triggerRumbleTest(double lowFreqAmp, double highFreqAmp, int durationMs) {
#ifdef SENSEPANEL_HAS_SDL2
    if (!m_controller || !m_snapshot.rumbleSupported) {
        return false;
    }
    // Enforce conservative amplitude cap (<=0.6) and duration cap (<=1000 ms)
    const double low = qBound(0.0, lowFreqAmp, 0.6);
    const double high = qBound(0.0, highFreqAmp, 0.6);
    const int clampedMs = qBound(50, durationMs, kMaxRumbleDurationMs);
    const Uint16 lowVal = static_cast<Uint16>(low * 65535.0);
    const Uint16 highVal = static_cast<Uint16>(high * 65535.0);

    if (SDL_GameControllerRumble(m_controller, lowVal, highVal, static_cast<Uint32>(clampedMs)) != 0) {
        return false;
    }
    m_snapshot.rumbleActive = true;
    m_rumbleStopTimer.start(clampedMs);
    emit rumbleStateChanged(true);
    emit snapshotChanged();
    return true;
#else
    Q_UNUSED(lowFreqAmp);
    Q_UNUSED(highFreqAmp);
    Q_UNUSED(durationMs);
    return false;
#endif
}

void SdlInputProvider::stopRumble() {
    m_rumbleStopTimer.stop();
#ifdef SENSEPANEL_HAS_SDL2
    if (m_controller && m_snapshot.rumbleSupported) {
        SDL_GameControllerRumble(m_controller, 0, 0, 0);
    }
#endif
    if (m_snapshot.rumbleActive) {
        m_snapshot.rumbleActive = false;
        emit rumbleStateChanged(false);
        emit snapshotChanged();
    }
}

void SdlInputProvider::pollOnce() {
#ifdef SENSEPANEL_HAS_SDL2
    if (!m_controller) return;
    SDL_GameControllerUpdate();
    if (SDL_GameControllerGetAttached(m_controller) != SDL_TRUE) {
        closeDevice();
        emit devicesChanged();
        return;
    }

    m_snapshot.leftX = normalizeAxis(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_LEFTX));
    m_snapshot.leftY = normalizeAxis(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_LEFTY));
    m_snapshot.rightX = normalizeAxis(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_RIGHTX));
    m_snapshot.rightY = normalizeAxis(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_RIGHTY));
    m_snapshot.l2 = normalizeTrigger(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    m_snapshot.r2 = normalizeTrigger(SDL_GameControllerGetAxis(m_controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT));

    QVariantMap btn;
    auto b = [&](SDL_GameControllerButton id) {
        return SDL_GameControllerGetButton(m_controller, id) == 1;
    };
    btn.insert(QStringLiteral("south"), b(SDL_CONTROLLER_BUTTON_A));
    btn.insert(QStringLiteral("east"), b(SDL_CONTROLLER_BUTTON_B));
    btn.insert(QStringLiteral("west"), b(SDL_CONTROLLER_BUTTON_X));
    btn.insert(QStringLiteral("north"), b(SDL_CONTROLLER_BUTTON_Y));
    btn.insert(QStringLiteral("l1"), b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER));
    btn.insert(QStringLiteral("r1"), b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
    btn.insert(QStringLiteral("l3"), b(SDL_CONTROLLER_BUTTON_LEFTSTICK));
    btn.insert(QStringLiteral("r3"), b(SDL_CONTROLLER_BUTTON_RIGHTSTICK));
    btn.insert(QStringLiteral("dpadUp"), b(SDL_CONTROLLER_BUTTON_DPAD_UP));
    btn.insert(QStringLiteral("dpadDown"), b(SDL_CONTROLLER_BUTTON_DPAD_DOWN));
    btn.insert(QStringLiteral("dpadLeft"), b(SDL_CONTROLLER_BUTTON_DPAD_LEFT));
    btn.insert(QStringLiteral("dpadRight"), b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT));
    btn.insert(QStringLiteral("create"), b(SDL_CONTROLLER_BUTTON_BACK));
    btn.insert(QStringLiteral("options"), b(SDL_CONTROLLER_BUTTON_START));
    btn.insert(QStringLiteral("ps"), b(SDL_CONTROLLER_BUTTON_GUIDE));
    btn.insert(QStringLiteral("touchpadClick"), b(SDL_CONTROLLER_BUTTON_TOUCHPAD));
    btn.insert(QStringLiteral("mute"), b(SDL_CONTROLLER_BUTTON_MISC1));
    m_snapshot.buttons = btn;

    if (m_snapshot.touchpadAvailable) {
        Uint8 state0 = 0, state1 = 0;
        float x0 = 0.f, y0 = 0.f, p0 = 0.f;
        float x1 = 0.f, y1 = 0.f, p1 = 0.f;
        if (SDL_GameControllerGetTouchpadFinger(m_controller, 0, 0, &state0, &x0, &y0, &p0) == 0) {
            m_snapshot.touch0Active = (state0 != 0);
            m_snapshot.touch0X = x0;
            m_snapshot.touch0Y = y0;
        }
        if (SDL_GameControllerGetTouchpadFinger(m_controller, 0, 1, &state1, &x1, &y1, &p1) == 0) {
            m_snapshot.touch1Active = (state1 != 0);
            m_snapshot.touch1X = x1;
            m_snapshot.touch1Y = y1;
        }
    }

    if (m_snapshot.gyroAvailable && m_snapshot.gyroEnabled) {
        float data[3] = {0.f, 0.f, 0.f};
        if (SDL_GameControllerGetSensorData(m_controller, SDL_SENSOR_GYRO, data, 3) == 0) {
            m_snapshot.gyroX = data[0];
            m_snapshot.gyroY = data[1];
            m_snapshot.gyroZ = data[2];
        }
    }

    m_snapshot.lastEvent = QDateTime::currentDateTimeUtc();
    emit snapshotChanged();
#endif
}

} // namespace sensepanel
