#pragma once

#include "platform/linux/XdgPaths.h"
#include "domain/Types.h"

#include <QJsonObject>
#include <QList>

#include <QObject>
#include <QString>

namespace sensepanel {

class AppSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString controllerSkin READ controllerSkin WRITE setControllerSkin NOTIFY controllerSkinChanged)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(int pollingIntervalSec READ pollingIntervalSec WRITE setPollingIntervalSec NOTIFY pollingIntervalSecChanged)
    Q_PROPERTY(int lowBatteryThreshold READ lowBatteryThreshold WRITE setLowBatteryThreshold NOTIFY lowBatteryThresholdChanged)
    Q_PROPERTY(QList<int> lowBatteryLevels READ lowBatteryLevels CONSTANT)
    Q_PROPERTY(QList<int> chargeLevels READ chargeLevels CONSTANT)
    Q_PROPERTY(int chargeThreshold READ chargeThreshold WRITE setChargeThreshold NOTIFY chargeThresholdChanged)
    Q_PROPERTY(bool chargeAlertsEnabled READ chargeAlertsEnabled WRITE setChargeAlertsEnabled NOTIFY chargeAlertsEnabledChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY notificationsEnabledChanged)
    Q_PROPERTY(bool minimizeToTray READ minimizeToTray WRITE setMinimizeToTray NOTIFY minimizeToTrayChanged)
    Q_PROPERTY(bool autostartEnabled READ autostartEnabled WRITE setAutostartEnabled NOTIFY autostartEnabledChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion WRITE setReducedMotion NOTIFY reducedMotionChanged)
    Q_PROPERTY(bool highContrast READ highContrast WRITE setHighContrast NOTIFY highContrastChanged)
    Q_PROPERTY(QString customCliPath READ customCliPath WRITE setCustomCliPath NOTIFY customCliPathChanged)
    Q_PROPERTY(QString storagePath READ storagePath CONSTANT)

public:
    explicit AppSettings(const XdgPaths& paths, QObject* parent = nullptr);

    QString controllerSkin() const { return m_controllerSkin; }
    void setControllerSkin(const QString& skin);

    QString themeMode() const { return m_themeMode; }
    void setThemeMode(const QString& mode);

    QString language() const { return m_language; }
    void setLanguage(const QString& lang);

    int pollingIntervalSec() const { return m_pollingIntervalSec; }
    void setPollingIntervalSec(int sec);

    int lowBatteryThreshold() const { return m_lowBatteryThreshold; }
    void setLowBatteryThreshold(int threshold);

    static QList<int> lowBatteryLevels() { return {5, 15, 25, 35, 45}; }
    static QList<int> chargeLevels() { return {65, 75, 85, 95, 100}; }
    int chargeThreshold() const { return m_chargeThreshold; }
    void setChargeThreshold(int threshold);
    bool chargeAlertsEnabled() const { return m_chargeAlertsEnabled; }
    void setChargeAlertsEnabled(bool enabled);

    enum class BatteryAlert { None, Low, Charged };
    BatteryAlert observeBattery(const DeviceSnapshot& device, const BatteryReading& reading);

    bool notificationsEnabled() const { return m_notificationsEnabled; }
    void setNotificationsEnabled(bool enabled);

    bool minimizeToTray() const { return m_minimizeToTray; }
    void setMinimizeToTray(bool enabled);

    bool autostartEnabled() const { return m_autostartEnabled; }
    void setAutostartEnabled(bool enabled);

    bool reducedMotion() const { return m_reducedMotion; }
    void setReducedMotion(bool enabled);

    bool highContrast() const { return m_highContrast; }
    void setHighContrast(bool enabled);

    QString customCliPath() const { return m_customCliPath; }
    void setCustomCliPath(const QString& path);

    QString storagePath() const { return m_paths.dataDir(); }

    bool load();
    bool save() const;

signals:
    void controllerSkinChanged();
    void themeModeChanged();
    void languageChanged();
    void pollingIntervalSecChanged();
    void lowBatteryThresholdChanged();
    void notificationsEnabledChanged();
    void chargeAlertsEnabledChanged();
    void chargeThresholdChanged();
    void minimizeToTrayChanged();
    void autostartEnabledChanged();
    void reducedMotionChanged();
    void highContrastChanged();
    void customCliPathChanged();

private:
    XdgPaths m_paths;
    QString m_controllerSkin = QStringLiteral("black");
    QString m_themeMode = QStringLiteral("system"); // system | dark | light
    QString m_language = QStringLiteral("pt-BR");   // pt-BR | en-US
    int m_pollingIntervalSec = 5;                   // 3, 5, 10, 15, 30
    int m_lowBatteryThreshold = 25;
    int m_chargeThreshold = 85;
    bool m_chargeAlertsEnabled = false;
    QJsonObject m_batteryCycles;
    bool m_notificationsEnabled = false;            // opt-in
    bool m_minimizeToTray = false;                  // opt-in
    bool m_autostartEnabled = false;                // opt-in
    bool m_reducedMotion = false;
    bool m_highContrast = false;
    QString m_customCliPath;
};

} // namespace sensepanel
