#pragma once

#include "app/AppSettings.h"
#include "domain/Types.h"
#include "models/DeviceListModel.h"
#include "platform/linux/AutostartManager.h"
#include "platform/linux/FakeBlueZClient.h"
#include "platform/linux/FakeInputProvider.h"
#include "platform/linux/IBlueZClient.h"
#include "platform/linux/IInputProvider.h"
#include "platform/linux/SystemThemeDetector.h"
#include "platform/linux/TrayController.h"
#include "platform/linux/UdevMonitor.h"
#include "platform/linux/XdgPaths.h"
#include "profiles/ProfileApplier.h"
#include "profiles/ProfileRepository.h"
#include "services/DualSenseClient.h"
#include "services/FakeProcessRunner.h"
#include "services/QProcessRunner.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QTranslator>
#include <QVariantList>
#include <QVariantMap>

namespace sensepanel {

class AppController : public QObject {
    Q_OBJECT

    // Core mode & status
    Q_PROPERTY(bool demoMode READ demoMode WRITE setDemoMode NOTIFY demoModeChanged)
    Q_PROPERTY(int demoScenario READ demoScenario WRITE setDemoScenario NOTIFY demoScenarioChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(bool initialLoading READ initialLoading NOTIFY initialLoadingChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool isDarkTheme READ isDarkTheme NOTIFY themeChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY settingsVisualChanged)
    Q_PROPERTY(bool highContrast READ highContrast NOTIFY settingsVisualChanged)
    Q_PROPERTY(QString activeLanguage READ activeLanguage NOTIFY languageChanged)

    // CLI & capabilities
    Q_PROPERTY(bool cliAvailable READ cliAvailable NOTIFY capabilitiesChanged)
    Q_PROPERTY(QString cliPath READ cliPath NOTIFY capabilitiesChanged)
    Q_PROPERTY(QString cliVersion READ cliVersion NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool cliTrustedLocation READ cliTrustedLocation NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool cliReadOnlyFallback READ cliReadOnlyFallback NOTIFY capabilitiesChanged)
    Q_PROPERTY(bool monoHeadphoneSupported READ monoHeadphoneSupported NOTIFY capabilitiesChanged)
    Q_PROPERTY(QString cliStatusMessage READ cliStatusMessage NOTIFY capabilitiesChanged)
    Q_PROPERTY(QString cliWarning READ cliWarning NOTIFY capabilitiesChanged)

    // Devices
    Q_PROPERTY(QObject* deviceModel READ deviceModel CONSTANT)
    Q_PROPERTY(QString selectedDeviceId READ selectedDeviceId NOTIFY selectedDeviceChanged)
    Q_PROPERTY(bool hasSelectedDevice READ hasSelectedDevice NOTIFY selectedDeviceChanged)
    Q_PROPERTY(QVariantMap selectedDevice READ selectedDeviceMap NOTIFY selectedDeviceChanged)

    // Desired state & sync indicators
    Q_PROPERTY(QVariantMap desiredLighting READ desiredLightingMap NOTIFY desiredStateChanged)
    Q_PROPERTY(QVariantMap desiredTriggers READ desiredTriggersMap NOTIFY desiredStateChanged)
    Q_PROPERTY(QVariantMap desiredAudio READ desiredAudioMap NOTIFY desiredStateChanged)
    Q_PROPERTY(QVariantMap desiredHaptics READ desiredHapticsMap NOTIFY desiredStateChanged)
    Q_PROPERTY(bool liveLightingPreview READ liveLightingPreview WRITE setLiveLightingPreview NOTIFY liveLightingPreviewChanged)

    // Profiles
    Q_PROPERTY(QVariantList profiles READ profilesList NOTIFY profilesChanged)
    Q_PROPERTY(bool profileApplyRunning READ profileApplyRunning NOTIFY profileApplyChanged)
    Q_PROPERTY(QVariantMap profileApplyReport READ profileApplyReportMap NOTIFY profileApplyChanged)
    Q_PROPERTY(QVariantMap selectedAssociation READ selectedAssociationMap NOTIFY associationsChanged)

    // BlueZ
    Q_PROPERTY(bool bluezAvailable READ bluezAvailable NOTIFY bluezChanged)
    Q_PROPERTY(bool bluezAdapterPowered READ bluezAdapterPowered NOTIFY bluezChanged)
    Q_PROPERTY(QString bluezStatus READ bluezStatus NOTIFY bluezChanged)
    Q_PROPERTY(QVariantList pairedBluetoothDevices READ pairedBluetoothDevicesList NOTIFY bluezChanged)

    // Input Tester & SDL Rumble
    Q_PROPERTY(bool inputBackendAvailable READ inputBackendAvailable NOTIFY inputChanged)
    Q_PROPERTY(QString inputUnavailableReason READ inputUnavailableReason NOTIFY inputChanged)
    Q_PROPERTY(QVariantList inputDevices READ inputDevicesList NOTIFY inputChanged)
    Q_PROPERTY(bool inputTesterOpen READ inputTesterOpen NOTIFY inputChanged)
    Q_PROPERTY(QVariantMap inputSnapshot READ inputSnapshotMap NOTIFY inputSnapshotChanged)
    Q_PROPERTY(bool rumbleTestActive READ rumbleTestActive NOTIFY inputSnapshotChanged)

    // Platform & Diagnostics
    Q_PROPERTY(QObject* settings READ settingsObject CONSTANT)
    Q_PROPERTY(bool trayAvailable READ trayAvailable NOTIFY platformChanged)
    Q_PROPERTY(bool udevMonitorActive READ udevMonitorActive CONSTANT)
    Q_PROPERTY(QString sessionType READ sessionType CONSTANT)
    Q_PROPERTY(QString desktopEnvironment READ desktopEnvironment CONSTANT)
    Q_PROPERTY(QStringList diagnosticLogs READ diagnosticLogs NOTIFY diagnosticLogsChanged)

public:
    struct Options {
        bool startInDemo = false;
        bool enableTray = true;
        bool enablePlatformDaemons = true;
        QString storageOverrideDir;
        QString explicitCliOverride;
    };

    explicit AppController(const Options& opts, QObject* parent = nullptr);
    ~AppController() override;

    // Property getters
    bool demoMode() const { return m_demoMode; }
    void setDemoMode(bool demo);

    int demoScenario() const { return static_cast<int>(m_demoRunner->scenario()); }
    void setDemoScenario(int scenario);

    bool isBusy() const;
    bool initialLoading() const { return m_initialLoading; }
    QString appVersion() const { return QStringLiteral(SENSEPANEL_VERSION); }
    bool isDarkTheme() const;
    bool reducedMotion() const { return m_settings->reducedMotion(); }
    bool highContrast() const { return m_settings->highContrast(); }
    QString activeLanguage() const { return m_settings->language(); }

    bool cliAvailable() const;
    QString cliPath() const;
    QString cliVersion() const;
    bool cliTrustedLocation() const;
    bool cliReadOnlyFallback() const;
    bool monoHeadphoneSupported() const;
    QString cliStatusMessage() const { return m_cliStatusMessage; }
    QString cliWarning() const { return m_cliWarning; }

    QObject* deviceModel() { return &m_deviceModel; }
    QString selectedDeviceId() const { return m_selectedDeviceId; }
    bool hasSelectedDevice() const;
    QVariantMap selectedDeviceMap() const;

    QVariantMap desiredLightingMap() const;
    QVariantMap desiredTriggersMap() const;
    QVariantMap desiredAudioMap() const;
    QVariantMap desiredHapticsMap() const;
    bool liveLightingPreview() const { return m_liveLightingPreview; }
    void setLiveLightingPreview(bool enabled);

    QVariantList profilesList() const;
    bool profileApplyRunning() const;
    QVariantMap profileApplyReportMap() const;
    QVariantMap selectedAssociationMap() const;

    bool bluezAvailable() const;
    bool bluezAdapterPowered() const;
    QString bluezStatus() const;
    QVariantList pairedBluetoothDevicesList() const;

    bool inputBackendAvailable() const;
    QString inputUnavailableReason() const;
    QVariantList inputDevicesList() const;
    bool inputTesterOpen() const;
    QVariantMap inputSnapshotMap() const;
    bool rumbleTestActive() const;

    QObject* settingsObject() { return m_settings; }
    bool trayAvailable() const { return m_tray.isAvailable(); }
    bool udevMonitorActive() const { return m_udev && m_udev->isActive(); }
    QString sessionType() const;
    QString desktopEnvironment() const;
    QStringList diagnosticLogs() const { return m_logs; }

    // QML invokable actions (strongly typed, no arbitrary command bridge!)
    Q_INVOKABLE void startInitialDiscovery();
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void rescanDevices();
    Q_INVOKABLE void selectDevice(const QString& stableId);
    Q_INVOKABLE void refreshSelectedDeviceInfo();
    Q_INVOKABLE void powerOffSelectedBluetooth(bool explicitConfirmed);

    // Lighting
    Q_INVOKABLE void updateDesiredLighting(bool enabled, int r, int g, int b, int brightness, int playerLeds, bool instant, int ledBrightness);
    Q_INVOKABLE QVariantMap parseHexColor(const QString& hex) const;
    Q_INVOKABLE QVariantList playerLedBitmask(int pattern) const;
    Q_INVOKABLE void applyLighting();
    Q_INVOKABLE void applyLightbarStateOnly(bool enabled);
    Q_INVOKABLE void applyPlayerLedsOnly();
    Q_INVOKABLE void applyLedBrightnessOnly();
    Q_INVOKABLE void revertLightingEdits();
    Q_INVOKABLE void resetLightingDefaults();

    // Triggers
    Q_INVOKABLE QVariantMap validateTriggerSpec(const QVariantMap& specMap, bool allowExpertRaw = false) const;
    Q_INVOKABLE void applyTriggerEffect(const QString& targetStr, const QVariantMap& specMap);
    Q_INVOKABLE void disableTrigger(const QString& targetStr);
    Q_INVOKABLE void applyExpertRawTrigger(const QString& targetStr, int mode, const QVariantList& params, bool explicitConfirmed);

    // Audio
    Q_INVOKABLE void updateDesiredAudio(bool micEnabled, const QString& micLed, const QString& micMode, int micVolume, const QString& speakerRoute, int outputVolume);
    Q_INVOKABLE void applyMicEnabled(bool enabled);
    Q_INVOKABLE void applyMicLed(const QString& state);
    Q_INVOKABLE void applyMicMode(const QString& mode);
    Q_INVOKABLE void applyMicVolume(int volume);
    Q_INVOKABLE void applySpeakerRoute(const QString& route);
    Q_INVOKABLE void applyOutputVolume(int volume);

    // Haptics
    Q_INVOKABLE void updateDesiredHaptics(int rumbleAttenuation, int triggerAttenuation);
    Q_INVOKABLE void applyAttenuation(int rumbleAttenuation, int triggerAttenuation);
    Q_INVOKABLE void runSafeRumbleTest();
    Q_INVOKABLE void stopRumbleTest();

    // Profiles
    Q_INVOKABLE bool createProfileFromDesired(const QString& name);
    Q_INVOKABLE bool renameProfile(const QString& id, const QString& newName);
    Q_INVOKABLE bool duplicateProfile(const QString& id);
    Q_INVOKABLE bool deleteProfile(const QString& id);
    Q_INVOKABLE bool importProfileFromPath(const QString& fileUrlOrPath);
    Q_INVOKABLE bool exportProfileToPath(const QString& id, const QString& fileUrlOrPath);
    Q_INVOKABLE QStringList previewProfileDiff(const QString& id) const;
    Q_INVOKABLE void applyProfileById(const QString& id);
    Q_INVOKABLE void cancelProfileApply();
    Q_INVOKABLE void setSelectedDeviceAssociation(const QString& profileId, bool autoApplyOnConnect, bool allowMicAutoApply);

    // BlueZ
    Q_INVOKABLE void refreshBluez();
    Q_INVOKABLE void bluezConnect(const QString& address);
    Q_INVOKABLE void bluezDisconnect(const QString& address);

    // Input Tester
    Q_INVOKABLE void setInputTesterPageActive(bool active);
    Q_INVOKABLE void refreshInputDevices();
    Q_INVOKABLE bool openInputDevice(int deviceIndex, bool enableGyro);
    Q_INVOKABLE void closeInputDevice();
    Q_INVOKABLE void setInputGyroEnabled(bool enabled);

    // Diagnostics & Settings
    Q_INVOKABLE QString buildRedactedDiagnosticsReport() const;
    Q_INVOKABLE void copyDiagnosticsToClipboard();
    Q_INVOKABLE bool applyCustomCliPath(const QString& path);
    Q_INVOKABLE void clearDesiredSettings();
    Q_INVOKABLE bool setAutostartEnabled(bool enabled);
    Q_INVOKABLE void toggleThemeQuick();

    // Accessors for testing / main window integration
    TrayController* trayController() { return &m_tray; }
    bool shouldMinimizeOnClose() const;

signals:
    void demoModeChanged();
    void demoScenarioChanged();
    void busyChanged();
    void initialLoadingChanged();
    void themeChanged();
    void settingsVisualChanged();
    void languageChanged();
    void capabilitiesChanged();
    void selectedDeviceChanged();
    void desiredStateChanged();
    void liveLightingPreviewChanged();
    void profilesChanged();
    void profileApplyChanged();
    void associationsChanged();
    void bluezChanged();
    void inputChanged();
    void inputSnapshotChanged();
    void platformChanged();
    void diagnosticLogsChanged();
    void toastRequested(const QString& message, const QString& kind); // info | success | warning | error
    void showPowerOffConfirmRequested();
    void openMainWindowRequested();
    void quitApplicationRequested();

private:
    DualSenseClient* activeClient() const;
    IBlueZClient* activeBluez() const;
    IInputProvider* activeInput() const;
    std::optional<DeviceSnapshot> currentSelectedSnapshot() const;

    void resolveAndProbeRealCli();
    void schedulePolling();
    void pollBatteries();
    void pollBattery(const DeviceSnapshot& device);
    void fetchFirmwareIfNeeded(const DeviceSnapshot& snap);
    void checkAutoApplyForDevice(const DeviceSnapshot& snap);
    void appendLog(const QString& entry);
    void applyTranslator(const QString& language);
    void syncTrayState();
    void scheduleLightingPreview();
    void sendLighting(bool notify, bool lightbar = true, bool player = true, bool auxiliary = true);
    static TriggerEffectSpec triggerSpecFromMap(const QVariantMap& m, bool* okOut = nullptr);
    static QVariantMap triggerSpecToMap(const TriggerEffectSpec& s);

    Options m_options;
    XdgPaths m_paths;
    AppSettings* m_settings = nullptr;
    AutostartManager m_autostart;
    SystemThemeDetector m_themeDetector;
    TrayController m_tray;
    UdevMonitor* m_udev = nullptr;

    QProcessRunner* m_realRunner = nullptr;
    FakeProcessRunner* m_demoRunner = nullptr;
    DualSenseClient* m_realClient = nullptr;
    DualSenseClient* m_demoClient = nullptr;

    IBlueZClient* m_realBluez = nullptr;
    FakeBlueZClient* m_demoBluez = nullptr;

    IInputProvider* m_realInput = nullptr;
    FakeInputProvider* m_demoInput = nullptr;

    ProfileRepository m_profileRepo;
    ProfileApplier* m_realApplier = nullptr;
    ProfileApplier* m_demoApplier = nullptr;

    DeviceListModel m_deviceModel;
    QString m_selectedDeviceId;
    bool m_demoMode = false;
    bool m_initialLoading = true;
    bool m_liveLightingPreview = true;
    quint64 m_lightingRevision = 0;
    QString m_livePreviewTarget;
    quint64 m_livePreviewEpoch = 0;
    bool m_inputPageActive = false;

    QString m_cliStatusMessage;
    QString m_cliWarning;

    DesiredSettings m_desired;
    DesiredLighting m_lastCommittedLighting;
    ProfileApplyReport m_lastApplyReport;
    QHash<QString, DeviceAssociation> m_associations;
    QSet<QString> m_autoAppliedEpochs;
    QSet<QString> m_firmwareFetchedEpochs;

    QTimer m_listPollTimer;
    QTimer m_batteryPollTimer;
    QTimer m_livePreviewDebounce;

    QStringList m_logs;
    QTranslator m_translator;
};

} // namespace sensepanel
