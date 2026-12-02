#pragma once

#include "domain/Types.h"

#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <QVector>

namespace sensepanel {

class LowBatteryNotifier {
public:
    // Returns true ONLY on the crossing below threshold; rearms when charging or >= threshold + 10
    bool evaluate(const BatteryReading& reading, int thresholdPercent, bool demoMode);
    void reset();
    bool isArmed() const { return m_armed; }

private:
    bool m_armed = true;
};

class TrayController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ isAvailable NOTIFY availabilityChanged)

public:
    explicit TrayController(QObject* parent = nullptr);
    ~TrayController() override;

    bool isAvailable() const { return m_available; }
    void initialize(bool allowTray);
    void updateDevices(const QVector<DeviceSnapshot>& devices, const std::optional<DeviceSnapshot>& selected);
    void showLowBatteryNotification(const QString& title, const QString& body);

signals:
    void availabilityChanged();
    void openWindowRequested();
    void refreshRequested();
    void selectDeviceRequested(const QString& stableId);
    void powerOffBtRequested();
    void quitRequested();

private:
    QIcon renderBatteryIcon(const std::optional<DeviceSnapshot>& selected) const;

    bool m_available = false;
    QSystemTrayIcon* m_tray = nullptr;
    QMenu* m_menu = nullptr;
    QMenu* m_deviceSubmenu = nullptr;
    QAction* m_powerOffAction = nullptr;
    QString m_lastTooltip;
    int m_lastBucket = -2;
};

} // namespace sensepanel
