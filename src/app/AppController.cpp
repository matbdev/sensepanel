#include "app/AppController.h"
#include "domain/Validators.h"
#include "platform/linux/BlueZClient.h"
#include "platform/linux/SdlInputProvider.h"
#include "services/CliParser.h"
#include "services/CommandBuilder.h"
#include "services/ExecutableResolver.h"

#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QFileInfo>
#include <QUrl>
#include <QUuid>
#include <memory>

namespace sensepanel {

AppController::AppController(const Options& opts, QObject* parent)
    : QObject(parent),
      m_options(opts),
      m_paths(opts.storageOverrideDir),
      m_settings(new AppSettings(m_paths, this)),
      m_autostart(m_paths),
      m_profileRepo(m_paths, opts.startInDemo) {

    // Initialize runners & clients cleanly isolated between Real and Demo
    m_realRunner = new QProcessRunner(this);
    m_demoRunner = new FakeProcessRunner(this);
    m_realClient = new DualSenseClient(m_realRunner, this);
    m_demoClient = new DualSenseClient(m_demoRunner, this);

    m_realApplier = new ProfileApplier(m_realClient, this);
    m_demoApplier = new ProfileApplier(m_demoClient, this);

    // Initialize platform adapters
    if (opts.enablePlatformDaemons) {
        m_realBluez = new BlueZClient(this);
        m_realInput = new SdlInputProvider(this);
        m_udev = new UdevMonitor(this);
        connect(m_udev, &UdevMonitor::hidrawChanged, this, [this]() {
            if (!m_demoMode) {
                appendLog(QStringLiteral("udev hidraw hotplug event detected; refreshing devices."));
                refreshDevices();
            }
        });
    } else {
        m_realBluez = new FakeBlueZClient(this);
        static_cast<FakeBlueZClient*>(m_realBluez)->setAvailable(false, QStringLiteral("Disabled in headless test mode."));
        m_realInput = new FakeInputProvider(this);
        static_cast<FakeInputProvider*>(m_realInput)->setAvailable(false, QStringLiteral("Disabled in headless test mode."));
    }
    m_demoBluez = new FakeBlueZClient(this);
    m_demoInput = new FakeInputProvider(this);

    // Set sensible initial desired defaults (not written to hardware until user explicitly applies!)
    m_desired.lighting.enabled = true;
    m_desired.lighting.rgb = std::array<int, 3>{0, 112, 255};
    m_desired.lighting.brightness = 220;
    m_desired.lighting.playerLeds = 1;
    m_desired.lighting.ledBrightness = 0;
    m_lastCommittedLighting = m_desired.lighting;

    m_desired.audio.micEnabled = true;
    m_desired.audio.micLed = MicLedState::Off;
    m_desired.audio.micMode = MicMode::Chat;
    m_desired.audio.micVolume = 128;
    m_desired.audio.speakerRoute = SpeakerRoute::Internal;
    m_desired.audio.outputVolume = 160;

    m_desired.haptics.rumbleAttenuation = 0;
    m_desired.haptics.triggerAttenuation = 0;

    // Connect client signals
    auto wireClient = [this](DualSenseClient* c) {
        connect(c, &DualSenseClient::busyChanged, this, &AppController::busyChanged);
        connect(c, &DualSenseClient::capabilitiesUpdated, this, &AppController::capabilitiesChanged);
        connect(c, &DualSenseClient::diagnosticEntry, this, &AppController::appendLog);
    };
    wireClient(m_realClient);
    wireClient(m_demoClient);

    // Connect BlueZ signals
    auto wireBluez = [this](IBlueZClient* b) {
        connect(b, &IBlueZClient::stateChanged, this, &AppController::bluezChanged);
        connect(b, &IBlueZClient::deviceEventDetected, this, [this]() {
            if (!m_demoMode) refreshDevices();
        });
    };
    wireBluez(m_realBluez);
    wireBluez(m_demoBluez);

    // Connect input provider signals
    auto wireInput = [this](IInputProvider* in) {
        connect(in, &IInputProvider::snapshotChanged, this, &AppController::inputSnapshotChanged);
        connect(in, &IInputProvider::devicesChanged, this, &AppController::inputChanged);
        connect(in, &IInputProvider::rumbleStateChanged, this, &AppController::inputSnapshotChanged);
    };
    wireInput(m_realInput);
    wireInput(m_demoInput);

    // Connect settings & theme
    connect(m_settings, &AppSettings::themeModeChanged, this, &AppController::themeChanged);
    connect(&m_themeDetector, &SystemThemeDetector::systemPrefersDarkChanged, this, &AppController::themeChanged);
    connect(m_settings, &AppSettings::reducedMotionChanged, this, &AppController::settingsVisualChanged);
    connect(m_settings, &AppSettings::highContrastChanged, this, &AppController::settingsVisualChanged);
    connect(m_settings, &AppSettings::pollingIntervalSecChanged, this, &AppController::schedulePolling);
    connect(m_settings, &AppSettings::languageChanged, this, [this]() {
        applyTranslator(m_settings->language());
        emit languageChanged();
    });

    // Sync autostart toggle state with actual disk entry
    if (m_settings->autostartEnabled() != m_autostart.isEnabled()) {
        m_settings->setAutostartEnabled(m_autostart.isEnabled());
    }

    // Initialize tray (gracefully degrades if COSMIC lacks SNI)
    m_tray.initialize(opts.enableTray);
    connect(&m_tray, &TrayController::availabilityChanged, this, &AppController::platformChanged);
    connect(&m_tray, &TrayController::openWindowRequested, this, &AppController::openMainWindowRequested);
    connect(&m_tray, &TrayController::refreshRequested, this, &AppController::rescanDevices);
    connect(&m_tray, &TrayController::selectDeviceRequested, this, &AppController::selectDevice);
    connect(&m_tray, &TrayController::powerOffBtRequested, this, &AppController::showPowerOffConfirmRequested);
    connect(&m_tray, &TrayController::quitRequested, this, &AppController::quitApplicationRequested);

    // Polling & live preview timers
    connect(&m_listPollTimer, &QTimer::timeout, this, &AppController::refreshDevices);
    connect(&m_batteryPollTimer, &QTimer::timeout, this, &AppController::pollBatteries);

    m_livePreviewDebounce.setSingleShot(true);
    m_livePreviewDebounce.setInterval(180);
    connect(&m_livePreviewDebounce, &QTimer::timeout, this, [this]() {
        const auto snap = currentSelectedSnapshot();
        if (!m_liveLightingPreview || profileApplyRunning() || !snap.has_value() ||
            snap->key.stableId() != m_livePreviewTarget || snap->epoch != m_livePreviewEpoch) return;
        sendLighting(false);
    });

    // Apply language
    applyTranslator(m_settings->language());

    // Initial mode
    m_demoMode = opts.startInDemo;
    m_profileRepo.setDemoMode(m_demoMode);
    m_associations = m_profileRepo.loadAssociations();

    // Probe demo client capabilities once
    m_demoClient->setExecutablePath(QStringLiteral("/demo/dualsensectl"), true);
    m_demoClient->probeCapabilities();

    resolveAndProbeRealCli();
    schedulePolling();
}

AppController::~AppController() {
    m_listPollTimer.stop();
    m_batteryPollTimer.stop();
    m_livePreviewDebounce.stop();
    if (m_realInput) m_realInput->closeDevice();
    if (m_demoInput) m_demoInput->closeDevice();
    if (m_realClient) m_realClient->cancelAll();
    if (m_demoClient) m_demoClient->cancelAll();
}

DualSenseClient* AppController::activeClient() const {
    return m_demoMode ? m_demoClient : m_realClient;
}

IBlueZClient* AppController::activeBluez() const {
    return m_demoMode ? static_cast<IBlueZClient*>(m_demoBluez) : m_realBluez;
}

IInputProvider* AppController::activeInput() const {
    return m_demoMode ? static_cast<IInputProvider*>(m_demoInput) : m_realInput;
}

bool AppController::isBusy() const {
    return activeClient()->isBusy();
}

bool AppController::isDarkTheme() const {
    const QString mode = m_settings->themeMode();
    if (mode == QStringLiteral("dark")) return true;
    if (mode == QStringLiteral("light")) return false;
    return m_themeDetector.systemPrefersDark();
}

bool AppController::cliAvailable() const {
    if (m_demoMode) return true;
    return !m_realClient->executablePath().isEmpty();
}

QString AppController::cliPath() const {
    return m_demoMode ? QStringLiteral("demo://virtual-dualsensectl") : m_realClient->executablePath();
}

QString AppController::cliVersion() const {
    return activeClient()->capabilities().cliVersion;
}

bool AppController::cliTrustedLocation() const {
    return m_demoMode ? true : m_realClient->isTrustedLocation();
}

bool AppController::cliReadOnlyFallback() const {
    return activeClient()->capabilities().readOnlyFallback;
}

bool AppController::monoHeadphoneSupported() const {
    return activeClient()->capabilities().monoHeadphone == CapabilityState::Available;
}

bool AppController::hasSelectedDevice() const {
    return currentSelectedSnapshot().has_value();
}

std::optional<DeviceSnapshot> AppController::currentSelectedSnapshot() const {
    if (m_selectedDeviceId.isEmpty()) return std::nullopt;
    const int row = m_deviceModel.indexOfStableId(m_selectedDeviceId);
    return m_deviceModel.snapshotAt(row);
}

QVariantMap AppController::selectedDeviceMap() const {
    QVariantMap m;
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value()) {
        m.insert(QStringLiteral("connected"), false);
        return m;
    }
    m.insert(QStringLiteral("stableId"), snap->key.stableId());
    m.insert(QStringLiteral("connectionEpoch"), QVariant::fromValue<qulonglong>(snap->epoch));
    m.insert(QStringLiteral("serial"), snap->key.serial);
    m.insert(QStringLiteral("shortSerial"), snap->key.shortSerialSuffix());
    m.insert(QStringLiteral("transport"), transportDisplayLabel(snap->key.transport));
    m.insert(QStringLiteral("isBluetooth"), snap->key.transport == Transport::Bluetooth);
    m.insert(QStringLiteral("displayName"), snap->displayName());
    m.insert(QStringLiteral("modelVerified"), snap->verifiedModel.has_value());
    m.insert(QStringLiteral("connected"), snap->connected);
    m.insert(QStringLiteral("batteryPercent"), snap->battery.percent.value_or(-1));
    m.insert(QStringLiteral("batteryKnown"), snap->battery.isKnownEstimate());
    m.insert(QStringLiteral("batteryStatus"), batteryStatusToString(snap->battery.status));
    m.insert(QStringLiteral("batteryStale"), snap->battery.stale);
    m.insert(QStringLiteral("batteryTimestamp"),
             snap->battery.timestamp.isValid() ? snap->battery.timestamp.toLocalTime().toString(QStringLiteral("HH:mm:ss")) : QString());
    m.insert(QStringLiteral("accessState"), accessStateToString(snap->accessState));
    m.insert(QStringLiteral("ambiguous"), snap->ambiguousSerial);
    m.insert(QStringLiteral("canWrite"), snap->canAcceptWrites() && !cliReadOnlyFallback());
    m.insert(QStringLiteral("isDemo"), snap->isDemo);
    m.insert(QStringLiteral("lastError"), snap->lastError);
    if (snap->firmware.has_value()) {
        m.insert(QStringLiteral("hasFirmware"), true);
        m.insert(QStringLiteral("fwHardware"), snap->firmware->hardware);
        m.insert(QStringLiteral("fwBuildDate"), snap->firmware->buildDate);
        m.insert(QStringLiteral("fwFirmware"), snap->firmware->firmware);
        m.insert(QStringLiteral("fwVersion"), snap->firmware->fwVersion);
        m.insert(QStringLiteral("fwSwSeries"), snap->firmware->swSeries);
        m.insert(QStringLiteral("fwUpdateVersion"), snap->firmware->updateVersion);
    } else {
        m.insert(QStringLiteral("hasFirmware"), false);
    }
    return m;
}

void AppController::setDemoMode(bool demo) {
    if (m_demoMode == demo) return;

    m_livePreviewDebounce.stop();
    ++m_lightingRevision;
    // Close active input stream & cancel in-flight ops before switching domains
    activeInput()->closeDevice();
    activeClient()->cancelAll();

    m_demoMode = demo;
    m_profileRepo.setDemoMode(m_demoMode);
    m_associations = m_profileRepo.loadAssociations();
    m_autoAppliedEpochs.clear();
    m_firmwareFetchedEpochs.clear();
    m_deviceModel.clear();
    m_selectedDeviceId.clear();

    appendLog(m_demoMode
                  ? QStringLiteral("Switched to isolated DEMO mode (no real hardware commands permitted).")
                  : QStringLiteral("Switched to REAL hardware mode."));

    emit demoModeChanged();
    emit capabilitiesChanged();
    emit selectedDeviceChanged();
    emit profilesChanged();
    emit associationsChanged();
    emit bluezChanged();
    emit inputChanged();
    emit inputSnapshotChanged();

    if (m_demoMode) {
        m_demoClient->probeCapabilities([this](const DeviceCapabilities&) {
            emit capabilitiesChanged();
            refreshDevices();
        });
    } else {
        resolveAndProbeRealCli();
        refreshDevices();
    }
}

void AppController::setDemoScenario(int scenario) {
    const int clamped = qBound(0, scenario, 5);
    m_demoRunner->setScenario(static_cast<FakeProcessRunner::DemoScenario>(clamped));
    emit demoScenarioChanged();
    if (m_demoMode) {
        m_demoClient->probeCapabilities([this](const DeviceCapabilities&) {
            emit capabilitiesChanged();
            refreshDevices();
        });
    }
}

void AppController::resolveAndProbeRealCli() {
    const QString explicitPath = !m_options.explicitCliOverride.isEmpty()
        ? m_options.explicitCliOverride
        : m_settings->customCliPath();

    const auto resolved = ExecutableResolver::resolveDualSenseCtl(explicitPath);
    if (!resolved.found) {
        m_realClient->setExecutablePath({}, false);
        m_cliStatusMessage = resolved.error;
        m_cliWarning.clear();
        appendLog(QStringLiteral("CLI detection: ") + resolved.error);
        emit capabilitiesChanged();
        return;
    }

    m_realClient->setExecutablePath(resolved.canonicalPath, resolved.trustedLocation);
    m_cliWarning = resolved.warning;
    m_cliStatusMessage = QStringLiteral("dualsensectl resolved at %1").arg(resolved.canonicalPath);
    appendLog(m_cliStatusMessage);

    m_realClient->probeCapabilities([this](const DeviceCapabilities& caps) {
        if (caps.cliVersionVerified) {
            m_cliStatusMessage = QStringLiteral("dualsensectl %1 verified").arg(caps.cliVersion);
        } else if (!caps.cliVersion.isEmpty()) {
            m_cliStatusMessage = QStringLiteral("dualsensectl %1 unverified — read-only fallback active").arg(caps.cliVersion);
        }
        emit capabilitiesChanged();
        emit selectedDeviceChanged();
    });
}

void AppController::startInitialDiscovery() {
    m_initialLoading = true;
    emit initialLoadingChanged();
    refreshDevices();
}

void AppController::schedulePolling() {
    const int baseMs = m_settings->pollingIntervalSec() * 1000;
    const int effectiveMs = activeClient()->recommendedBackoffMs(baseMs);
    m_listPollTimer.start(qMax(4000, effectiveMs));
    m_batteryPollTimer.start(effectiveMs);
}

void AppController::rescanDevices() {
    if (!m_demoMode && !cliAvailable()) resolveAndProbeRealCli();
    refreshDevices();
}

void AppController::refreshDevices() {
    if (!cliAvailable()) {
        m_initialLoading = false;
        emit initialLoadingChanged();
        m_deviceModel.clear();
        m_selectedDeviceId.clear();
        emit selectedDeviceChanged();
        syncTrayState();
        return;
    }

    const bool forDemo = m_demoMode;
    activeClient()->enqueue(CommandBuilder::makeListRequest(), [this, forDemo](const CliResult& res) {
        if (forDemo != m_demoMode) return; // Mode switched mid-flight

        m_initialLoading = false;
        emit initialLoadingChanged();

        if (res.status == CliStatus::NoDevice) {
            // Cancel pending writes for previously connected devices
            for (const auto& prev : m_deviceModel.snapshots()) {
                activeClient()->cancelForDevice(prev.key, true);
            }
            m_livePreviewDebounce.stop();
            ++m_lightingRevision;
            m_deviceModel.clear();
            m_selectedDeviceId.clear();
            emit selectedDeviceChanged();
            syncTrayState();
            schedulePolling();
            return;
        }

        if (res.status != CliStatus::Success) {
            if (!res.message.isEmpty()) {
                m_cliStatusMessage = res.message;
                emit capabilitiesChanged();
            }
            schedulePolling();
            return;
        }

        auto parsed = CliParser::parseList(res.stdoutText, res.stderrText, res.exitCode.value_or(0));
        if (parsed.status != CliStatus::Success) {
            schedulePolling();
            return;
        }

        // Tag demo flag and check disconnected previous devices
        QSet<QString> incomingIds;
        for (auto& d : parsed.devices) {
            d.isDemo = forDemo;
            d.epoch = activeClient()->currentEpoch(d.key);
            incomingIds.insert(d.key.stableId());
        }
        for (const auto& prev : m_deviceModel.snapshots()) {
            if (!incomingIds.contains(prev.key.stableId())) {
                activeClient()->cancelForDevice(prev.key, true);
            }
        }

        m_deviceModel.setDevices(parsed.devices);

        // Maintain current selection if still present; otherwise pick first device
        if (m_selectedDeviceId.isEmpty() || m_deviceModel.indexOfStableId(m_selectedDeviceId) < 0) {
            m_livePreviewDebounce.stop();
            ++m_lightingRevision;
            m_selectedDeviceId = parsed.devices.isEmpty() ? QString() : parsed.devices.first().key.stableId();
        }

        emit selectedDeviceChanged();
        emit associationsChanged();
        syncTrayState();
        schedulePolling();

        // Read battery & info for selected device, and check opt-in auto-apply
        pollBatteries();
        if (const auto sel = currentSelectedSnapshot()) {
            fetchFirmwareIfNeeded(*sel);
            checkAutoApplyForDevice(*sel);
        }
    }, false);
}

void AppController::selectDevice(const QString& stableId) {
    if (stableId == m_selectedDeviceId) return;
    if (m_deviceModel.indexOfStableId(stableId) < 0) return;

    m_livePreviewDebounce.stop();
    ++m_lightingRevision;
    // Bump epoch / cancel pending reads for old target so stale results never pollute new selection
    if (const auto prev = currentSelectedSnapshot()) {
        activeClient()->cancelForDevice(prev->key, false);
    }

    m_selectedDeviceId = stableId;
    emit selectedDeviceChanged();
    emit associationsChanged();
    syncTrayState();

    pollBatteries();
    if (const auto sel = currentSelectedSnapshot()) {
        fetchFirmwareIfNeeded(*sel);
    }
}

void AppController::pollBatteries() {
    const bool monitorAll = !m_demoMode && (m_settings->notificationsEnabled() || m_settings->chargeAlertsEnabled());
    for (const auto& device : m_deviceModel.snapshots()) {
        if (monitorAll || device.key.stableId() == m_selectedDeviceId) pollBattery(device);
    }
}

void AppController::pollBattery(const DeviceSnapshot& device) {
    if (!device.connected || device.ambiguousSerial || !device.key.hasTargetableSerial()) return;
    const bool forDemo = m_demoMode;
    const DeviceKey key = device.key;
    const quint64 epoch = activeClient()->currentEpoch(key);

    activeClient()->enqueue(CommandBuilder::makeBatteryRequest(key, epoch), [this, forDemo, key, epoch](const CliResult& res) {
        if (forDemo != m_demoMode) return;
        const auto cur = m_deviceModel.snapshotForKey(key);
        if (!cur || cur->ambiguousSerial || activeClient()->currentEpoch(key) != epoch) return;

        if (res.status == CliStatus::Success) {
            const auto parsed = CliParser::parseBattery(res.stdoutText, res.stderrText, res.exitCode.value_or(0));
            if (parsed.status == CliStatus::Success) {
                m_deviceModel.updateBattery(key, parsed.reading, AccessState::Accessible);
                const auto alert = m_settings->observeBattery(*cur, parsed.reading);
                const auto name = QStringLiteral("%1 · %2").arg(cur->displayName(), key.shortSerialSuffix());
                if (alert == AppSettings::BatteryAlert::Low) {
                    m_tray.showBatteryNotification(tr("Bateria baixa"),
                        tr("%1 está com aproximadamente %2% de bateria.").arg(name).arg(*parsed.reading.percent));
                } else if (alert == AppSettings::BatteryAlert::Charged) {
                    m_tray.showBatteryNotification(tr("Limite de carga atingido"),
                        tr("%1 está com aproximadamente %2% de bateria. Você já pode desconectar o cabo.")
                            .arg(name).arg(*parsed.reading.percent));
                }
            } else {
                m_deviceModel.markBatteryStale(key, parsed.message);
            }
        } else if (res.status == CliStatus::PermissionDenied) {
            m_deviceModel.updateAccessError(key, AccessState::PermissionDenied, res.message);
            m_deviceModel.markBatteryStale(key, res.message);
        } else if (res.status != CliStatus::Cancelled) {
            m_deviceModel.markBatteryStale(key, res.message);
        }
        if (key.stableId() == m_selectedDeviceId) {
            emit selectedDeviceChanged();
            syncTrayState();
        }
    }, false);
}

void AppController::fetchFirmwareIfNeeded(const DeviceSnapshot& snap) {
    if (!snap.connected || !snap.key.hasTargetableSerial()) return;
    const QString epochKey = QStringLiteral("%1#%2").arg(snap.key.stableId()).arg(snap.epoch);
    if (m_firmwareFetchedEpochs.contains(epochKey)) return;
    m_firmwareFetchedEpochs.insert(epochKey);

    const bool forDemo = m_demoMode;
    const DeviceKey key = snap.key;
    const quint64 epoch = snap.epoch;

    activeClient()->enqueue(CommandBuilder::makeInfoRequest(key, epoch), [this, forDemo, key, epoch](const CliResult& res) {
        if (forDemo != m_demoMode) return;
        if (res.status == CliStatus::Success) {
            const auto parsed = CliParser::parseInfo(res.stdoutText, res.stderrText, res.exitCode.value_or(0));
            if (parsed.status == CliStatus::Success) {
                m_deviceModel.updateFirmware(key, parsed.info);
                emit selectedDeviceChanged();
                syncTrayState();
            }
        }
    }, false);
}

void AppController::refreshSelectedDeviceInfo() {
    const auto sel = currentSelectedSnapshot();
    if (!sel.has_value()) return;
    const QString epochKey = QStringLiteral("%1#%2").arg(sel->key.stableId()).arg(sel->epoch);
    m_firmwareFetchedEpochs.remove(epochKey);
    fetchFirmwareIfNeeded(*sel);
    pollBatteries();
}

void AppController::checkAutoApplyForDevice(const DeviceSnapshot& snap) {
    if (!snap.canAcceptWrites() || cliReadOnlyFallback()) return;
    const QString normSerial = snap.key.normalizedSerial();
    if (!m_associations.contains(normSerial)) return;

    const DeviceAssociation assoc = m_associations.value(normSerial);
    if (!assoc.autoApplyOnConnect || assoc.profileId.isEmpty()) return;

    // Auto-apply strictly AT MOST ONCE per confirmed connection epoch
    const QString epochKey = QStringLiteral("%1#%2").arg(snap.key.stableId()).arg(snap.epoch);
    if (m_autoAppliedEpochs.contains(epochKey)) return;

    const auto profile = m_profileRepo.findById(assoc.profileId);
    if (!profile.has_value()) return;

    m_autoAppliedEpochs.insert(epochKey);
    appendLog(QStringLiteral("Opt-in auto-apply profile '%1' for connected epoch %2.").arg(profile->name).arg(snap.epoch));

    ProfileApplier* applier = m_demoMode ? m_demoApplier : m_realApplier;
    applier->apply(*profile, snap.key, snap.epoch, true, assoc.allowMicAutoApply, [this, name = profile->name](const ProfileApplyReport& rep) {
        m_lastApplyReport = rep;
        emit profileApplyChanged();
        if (rep.completed) {
            emit toastRequested(tr("Profile '%1' auto-applied (%2 commands sent, unverified).").arg(name).arg(rep.appliedCount), QStringLiteral("info"));
        } else {
            emit toastRequested(tr("Auto-apply of '%1' partially failed: %2").arg(name, rep.errorMessage), QStringLiteral("warning"));
        }
    });
}

void AppController::powerOffSelectedBluetooth(bool explicitConfirmed) {
    if (!explicitConfirmed) return;
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites() || snap->key.transport != Transport::Bluetooth) {
        emit toastRequested(tr("Power-off is only available for an accessible Bluetooth controller."), QStringLiteral("warning"));
        return;
    }

    activeClient()->enqueue(CommandBuilder::makePowerOffRequest(snap->key, snap->epoch, true), [this](const CliResult& r) {
        if (r.status == CliStatus::SentUnverified || r.status == CliStatus::Success) {
            emit toastRequested(tr("Bluetooth power-off command sent."), QStringLiteral("success"));
            QTimer::singleShot(400, this, &AppController::refreshDevices);
        } else {
            emit toastRequested(tr("Power-off failed: %1").arg(r.message), QStringLiteral("error"));
        }
    }, true);
}

// --- Lighting ---

QVariantMap AppController::desiredLightingMap() const {
    QVariantMap m;
    const auto& l = m_desired.lighting;
    const auto rgb = l.rgb.value_or(std::array<int, 3>{0, 112, 255});
    m.insert(QStringLiteral("enabled"), l.enabled.value_or(true));
    m.insert(QStringLiteral("red"), rgb[0]);
    m.insert(QStringLiteral("green"), rgb[1]);
    m.insert(QStringLiteral("blue"), rgb[2]);
    m.insert(QStringLiteral("hex"), Validators::rgbToHex(rgb[0], rgb[1], rgb[2]));
    m.insert(QStringLiteral("brightness"), l.brightness.value_or(220));
    m.insert(QStringLiteral("playerLeds"), l.playerLeds.value_or(1));
    m.insert(QStringLiteral("playerLedsInstant"), l.playerLedsInstant);
    m.insert(QStringLiteral("ledBrightness"), l.ledBrightness.value_or(0));
    m.insert(QStringLiteral("syncState"), writeDeliveryStateToString(l.sync.state));
    m.insert(QStringLiteral("lastSent"), l.sync.lastSentAt.isValid() ? l.sync.lastSentAt.toLocalTime().toString(QStringLiteral("HH:mm:ss")) : QString());
    m.insert(QStringLiteral("lastError"), l.sync.lastError);
    return m;
}

void AppController::setLiveLightingPreview(bool enabled) {
    if (m_liveLightingPreview != enabled) {
        m_liveLightingPreview = enabled;
        if (!enabled) m_livePreviewDebounce.stop();
        emit liveLightingPreviewChanged();
    }
}

void AppController::updateDesiredLighting(bool enabled, int r, int g, int b, int brightness, int playerLeds, bool instant, int ledBrightness) {
    if (!m_liveLightingPreview) setLiveLightingPreview(true);
    m_desired.lighting.enabled = enabled;
    m_desired.lighting.rgb = std::array<int, 3>{qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255)};
    m_desired.lighting.brightness = qBound(0, brightness, 255);
    m_desired.lighting.playerLeds = qBound(0, playerLeds, 7);
    m_desired.lighting.playerLedsInstant = instant;
    m_desired.lighting.ledBrightness = qBound(0, ledBrightness, 2);
    ++m_lightingRevision;
    m_desired.lighting.sync.state = WriteDeliveryState::Desired;
    m_desired.lighting.sync.lastError.clear();
    emit desiredStateChanged();
    scheduleLightingPreview();
}

void AppController::scheduleLightingPreview() {
    m_livePreviewDebounce.stop();
    const auto snap = currentSelectedSnapshot();
    if (!m_liveLightingPreview || profileApplyRunning() || !snap.has_value() || !snap->canAcceptWrites() || cliReadOnlyFallback()) return;
    m_livePreviewTarget = snap->key.stableId();
    m_livePreviewEpoch = snap->epoch;
    m_livePreviewDebounce.start();
}

QVariantMap AppController::parseHexColor(const QString& hex) const {
    std::array<int, 3> rgb{0, 0, 0};
    const auto check = Validators::validateHexColor(hex, &rgb);
    return {
        {QStringLiteral("ok"), check.ok},
        {QStringLiteral("error"), check.error},
        {QStringLiteral("red"), rgb[0]},
        {QStringLiteral("green"), rgb[1]},
        {QStringLiteral("blue"), rgb[2]}
    };
}

QVariantList AppController::playerLedBitmask(int pattern) const {
    const auto bits = Validators::playerLedBits(pattern);
    QVariantList list;
    for (bool bit : bits) list.append(bit);
    return list;
}

void AppController::applyLighting() {
    sendLighting(true);
}

void AppController::sendLighting(bool notify, bool lightbar, bool player, bool auxiliary) {
    m_livePreviewDebounce.stop();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites() || cliReadOnlyFallback()) {
        if (notify) emit toastRequested(tr("No writable controller selected. Check connection, permissions and CLI version."), QStringLiteral("warning"));
        return;
    }

    // Capture the desired state and device once. Never let an older batch overwrite newer edits.
    const auto requested = m_desired.lighting;
    const auto revision = ++m_lightingRevision;
    const auto key = snap->key;
    const auto epoch = snap->epoch;
    const bool demo = m_demoMode;
    QVector<CliRequest> requests;
    if (lightbar) {
        const bool enabled = requested.enabled.value_or(true);
        // Upstream issues #12/#49: "lightbar on" selects the firmware default
        // and can lock out custom RGB. Release the lightbar before writing RGB.
        requests.append(CommandBuilder::makeLightbarStateRequest(key, epoch, false));
        if (enabled) {
            const auto c = requested.rgb.value_or(std::array<int, 3>{0, 112, 255});
            requests.append(CommandBuilder::makeLightbarRgbRequest(key, epoch, c[0], c[1], c[2], requested.brightness));
        }
    }
    if (player) requests.append(CommandBuilder::makePlayerLedsRequest(key, epoch, requested.playerLeds.value_or(1), requested.playerLedsInstant));
    if (auxiliary) requests.append(CommandBuilder::makeLedBrightnessRequest(key, epoch, requested.ledBrightness.value_or(0)));
    if (requests.isEmpty()) return;

    struct Batch {
        int pending = 0;
        bool failed = false;
        bool uncertain = false;
        QStringList errors;
    };
    const auto batch = std::make_shared<Batch>();
    batch->pending = requests.size();
    m_desired.lighting.sync.lastRequestedAt = QDateTime::currentDateTimeUtc();
    m_desired.lighting.sync.state = WriteDeliveryState::Desired;
    m_desired.lighting.sync.lastError.clear();
    emit desiredStateChanged();

    auto* client = activeClient();
    for (auto& req : requests) {
        // Coalesce superseded pending writes, without cancelling a write already sent.
        req.coalesceKey = QStringLiteral("lighting:%1:%2").arg(key.stableId()).arg(static_cast<int>(req.operation));
        client->enqueue(req, [this, batch, requested, revision, key, epoch, demo, notify, lightbar, player, auxiliary](const CliResult& result) {
            if (result.status != CliStatus::SentUnverified) {
                if (result.status == CliStatus::Cancelled) batch->uncertain = true;
                else batch->failed = true;
                batch->errors.append(result.message.isEmpty() ? tr("Lighting command failed.") : result.message);
            }
            if (--batch->pending != 0) return;
            const auto current = currentSelectedSnapshot();
            if (revision != m_lightingRevision || demo != m_demoMode || !current.has_value() ||
                !(current->key == key) || current->epoch != epoch) return;

            auto& sync = m_desired.lighting.sync;
            if (batch->failed || batch->uncertain) {
                sync.state = batch->failed ? WriteDeliveryState::Failed : WriteDeliveryState::Uncertain;
                sync.lastError = batch->errors.join(QStringLiteral("\n"));
                if (notify) emit toastRequested(tr("Lighting write failed: %1").arg(sync.lastError), QStringLiteral("error"));
            } else {
                sync.state = WriteDeliveryState::SentUnverified;
                sync.lastSentAt = QDateTime::currentDateTimeUtc();
                sync.lastError.clear();
                if (notify && lightbar && player && auxiliary) m_lastCommittedLighting = requested;
                if (notify) emit toastRequested(tr("Lighting settings sent (not hardware-verified)."), QStringLiteral("success"));
            }
            emit desiredStateChanged();
        }, true);
    }
}

void AppController::applyLightbarStateOnly(bool enabled) {
    m_desired.lighting.enabled = enabled;
    sendLighting(true, true, false, false);
}

void AppController::applyPlayerLedsOnly() {
    sendLighting(true, false, true, false);
}

void AppController::applyLedBrightnessOnly() {
    sendLighting(true, false, false, true);
}

void AppController::revertLightingEdits() {
    m_livePreviewDebounce.stop();
    ++m_lightingRevision;
    m_desired.lighting = m_lastCommittedLighting;
    emit desiredStateChanged();
}

void AppController::resetLightingDefaults() {
    m_livePreviewDebounce.stop();
    ++m_lightingRevision;
    m_desired.lighting.enabled = true;
    m_desired.lighting.rgb = std::array<int, 3>{0, 112, 255};
    m_desired.lighting.brightness = 220;
    m_desired.lighting.playerLeds = 1;
    m_desired.lighting.playerLedsInstant = false;
    m_desired.lighting.ledBrightness = 0;
    m_desired.lighting.sync.state = WriteDeliveryState::Desired;
    emit desiredStateChanged();
}

// --- Triggers ---

TriggerEffectSpec AppController::triggerSpecFromMap(const QVariantMap& m, bool* okOut) {
    TriggerEffectSpec s;
    const auto type = triggerEffectTypeFromString(m.value(QStringLiteral("effect"), QStringLiteral("off")).toString());
    if (!type.has_value()) {
        if (okOut) *okOut = false;
        return s;
    }
    s.type = *type;
    s.position = m.value(QStringLiteral("position"), 0).toInt();
    s.start = m.value(QStringLiteral("start"), 2).toInt();
    s.stop = m.value(QStringLiteral("stop"), 5).toInt();
    s.strength = m.value(QStringLiteral("strength"), 4).toInt();
    s.snap = m.value(QStringLiteral("snap"), 4).toInt();
    s.first = m.value(QStringLiteral("first"), 1).toInt();
    s.second = m.value(QStringLiteral("second"), 4).toInt();
    s.strengthA = m.value(QStringLiteral("a"), 3).toInt();
    s.strengthB = m.value(QStringLiteral("b"), 5).toInt();
    s.amplitude = m.value(QStringLiteral("amplitude"), 4).toInt();
    s.frequency = m.value(QStringLiteral("frequency"), 4).toInt();
    s.period = m.value(QStringLiteral("period"), 10).toInt();

    const QVariantList z = m.value(QStringLiteral("zones")).toList();
    if (z.size() == 10) {
        for (int i = 0; i < 10; ++i) s.zones[static_cast<size_t>(i)] = z[i].toInt();
    }
    s.expertMode = m.value(QStringLiteral("expertMode"), 0).toInt();
    const QVariantList ep = m.value(QStringLiteral("expertParams")).toList();
    for (const QVariant& v : ep) s.expertParams.push_back(v.toInt());

    if (okOut) *okOut = true;
    return s;
}

QVariantMap AppController::triggerSpecToMap(const TriggerEffectSpec& s) {
    QVariantList zones;
    for (int z : s.zones) zones.append(z);
    return {
        {QStringLiteral("effect"), triggerEffectTypeToString(s.type)},
        {QStringLiteral("position"), s.position},
        {QStringLiteral("start"), s.start},
        {QStringLiteral("stop"), s.stop},
        {QStringLiteral("strength"), s.strength},
        {QStringLiteral("snap"), s.snap},
        {QStringLiteral("first"), s.first},
        {QStringLiteral("second"), s.second},
        {QStringLiteral("a"), s.strengthA},
        {QStringLiteral("b"), s.strengthB},
        {QStringLiteral("amplitude"), s.amplitude},
        {QStringLiteral("frequency"), s.frequency},
        {QStringLiteral("period"), s.period},
        {QStringLiteral("zones"), zones}
    };
}

QVariantMap AppController::desiredTriggersMap() const {
    const TriggerEffectSpec defOff;
    return {
        {QStringLiteral("left"), triggerSpecToMap(m_desired.triggers.left.value_or(defOff))},
        {QStringLiteral("right"), triggerSpecToMap(m_desired.triggers.right.value_or(defOff))},
        {QStringLiteral("leftSyncState"), writeDeliveryStateToString(m_desired.triggers.leftSync.state)},
        {QStringLiteral("rightSyncState"), writeDeliveryStateToString(m_desired.triggers.rightSync.state)},
        {QStringLiteral("leftError"), m_desired.triggers.leftSync.lastError},
        {QStringLiteral("rightError"), m_desired.triggers.rightSync.lastError}
    };
}

QVariantMap AppController::validateTriggerSpec(const QVariantMap& specMap, bool allowExpertRaw) const {
    bool ok = false;
    const auto spec = triggerSpecFromMap(specMap, &ok);
    if (!ok) {
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), tr("Unknown trigger effect.")}, {QStringLiteral("warning"), QString()}};
    }
    const auto check = Validators::validateTriggerEffect(spec, allowExpertRaw);
    return {
        {QStringLiteral("ok"), check.ok},
        {QStringLiteral("error"), check.error},
        {QStringLiteral("warning"), check.warning}
    };
}

void AppController::applyTriggerEffect(const QString& targetStr, const QVariantMap& specMap) {
    const auto target = triggerTargetFromString(targetStr);
    if (!target.has_value()) return;

    bool ok = false;
    const TriggerEffectSpec spec = triggerSpecFromMap(specMap, &ok);
    const auto val = Validators::validateTriggerEffect(spec, false);
    if (!ok || !val.ok) {
        emit toastRequested(val.error.isEmpty() ? tr("Invalid trigger parameters.") : val.error, QStringLiteral("error"));
        return;
    }

    if (*target == TriggerTarget::Left || *target == TriggerTarget::Both) {
        m_desired.triggers.left = spec;
        m_desired.triggers.leftSync.state = WriteDeliveryState::Desired;
    }
    if (*target == TriggerTarget::Right || *target == TriggerTarget::Both) {
        m_desired.triggers.right = spec;
        m_desired.triggers.rightSync.state = WriteDeliveryState::Desired;
    }
    emit desiredStateChanged();

    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) {
        emit toastRequested(tr("No writable controller selected."), QStringLiteral("warning"));
        return;
    }

    const auto key = snap->key;
    const auto epoch = snap->epoch;
    const bool demo = m_demoMode;
    activeClient()->enqueue(CommandBuilder::makeTriggerRequest(key, epoch, *target, spec, false),
                            [this, key, epoch, demo, tgt = *target](const CliResult& r) {
        const auto current = currentSelectedSnapshot();
        if (demo != m_demoMode || !current.has_value() || !(current->key == key) || current->epoch != epoch || r.status == CliStatus::Cancelled) return;
        const WriteDeliveryState nextState = (r.status == CliStatus::SentUnverified)
            ? WriteDeliveryState::SentUnverified
            : (r.status == CliStatus::Cancelled ? WriteDeliveryState::Uncertain : WriteDeliveryState::Failed);
        const QString err = (r.status == CliStatus::SentUnverified) ? QString() : r.message;

        if (tgt == TriggerTarget::Left || tgt == TriggerTarget::Both) {
            m_desired.triggers.leftSync.state = nextState;
            m_desired.triggers.leftSync.lastError = err;
            if (nextState == WriteDeliveryState::SentUnverified) m_desired.triggers.leftSync.lastSentAt = QDateTime::currentDateTimeUtc();
        }
        if (tgt == TriggerTarget::Right || tgt == TriggerTarget::Both) {
            m_desired.triggers.rightSync.state = nextState;
            m_desired.triggers.rightSync.lastError = err;
            if (nextState == WriteDeliveryState::SentUnverified) m_desired.triggers.rightSync.lastSentAt = QDateTime::currentDateTimeUtc();
        }
        emit desiredStateChanged();
        if (nextState == WriteDeliveryState::SentUnverified) {
            if (!r.warning.isEmpty()) emit toastRequested(r.warning, QStringLiteral("warning"));
        } else {
            emit toastRequested(tr("Trigger write failed: %1").arg(r.message), QStringLiteral("error"));
        }
    }, true);
}

void AppController::disableTrigger(const QString& targetStr) {
    QVariantMap off;
    off.insert(QStringLiteral("effect"), QStringLiteral("off"));
    applyTriggerEffect(targetStr, off);
}

void AppController::applyExpertRawTrigger(const QString& targetStr, int mode, const QVariantList& params, bool explicitConfirmed) {
    if (!explicitConfirmed) {
        emit toastRequested(tr("Expert raw trigger command requires explicit confirmation."), QStringLiteral("warning"));
        return;
    }
    const auto target = triggerTargetFromString(targetStr);
    const auto snap = currentSelectedSnapshot();
    if (!target.has_value() || !snap.has_value() || !snap->canAcceptWrites()) {
        emit toastRequested(tr("No writable controller selected."), QStringLiteral("warning"));
        return;
    }

    TriggerEffectSpec spec;
    spec.type = TriggerEffectType::ExpertRaw;
    spec.expertMode = mode;
    for (const QVariant& v : params) {
        const auto parsed = Validators::parseStrictVariantInt(v, 0, 255);
        if (!parsed.has_value()) {
            emit toastRequested(tr("All expert bytes must be integers between 0 and 255."), QStringLiteral("error"));
            return;
        }
        spec.expertParams.push_back(*parsed);
    }

    const auto check = Validators::validateTriggerEffect(spec, true);
    if (!check.ok) {
        emit toastRequested(check.error, QStringLiteral("error"));
        return;
    }

    // Note: expert raw is intentionally NOT stored in DesiredSettings or profiles
    activeClient()->enqueue(CommandBuilder::makeTriggerRequest(snap->key, snap->epoch, *target, spec, true),
                            [this](const CliResult& r) {
        if (r.status == CliStatus::SentUnverified) {
            emit toastRequested(tr("Expert raw trigger bytes sent (not verified; not saved in profiles)."), QStringLiteral("warning"));
        } else {
            emit toastRequested(tr("Expert raw trigger failed: %1").arg(r.message), QStringLiteral("error"));
        }
    }, true);
}

// --- Audio ---

QVariantMap AppController::desiredAudioMap() const {
    const auto& a = m_desired.audio;
    return {
        {QStringLiteral("micEnabled"), a.micEnabled.value_or(true)},
        {QStringLiteral("micLed"), micLedStateToString(a.micLed.value_or(MicLedState::Off))},
        {QStringLiteral("micMode"), micModeToString(a.micMode.value_or(MicMode::Chat))},
        {QStringLiteral("micVolume"), a.micVolume.value_or(128)},
        {QStringLiteral("speakerRoute"), speakerRouteToString(a.speakerRoute.value_or(SpeakerRoute::Internal))},
        {QStringLiteral("outputVolume"), a.outputVolume.value_or(160)},
        {QStringLiteral("syncState"), writeDeliveryStateToString(a.sync.state)},
        {QStringLiteral("lastSent"), a.sync.lastSentAt.isValid() ? a.sync.lastSentAt.toLocalTime().toString(QStringLiteral("HH:mm:ss")) : QString()},
        {QStringLiteral("lastError"), a.sync.lastError}
    };
}

void AppController::updateDesiredAudio(bool micEnabled, const QString& micLed, const QString& micMode, int micVolume, const QString& speakerRoute, int outputVolume) {
    m_desired.audio.micEnabled = micEnabled;
    if (const auto ml = micLedStateFromString(micLed)) m_desired.audio.micLed = *ml;
    if (const auto mm = micModeFromString(micMode)) m_desired.audio.micMode = *mm;
    m_desired.audio.micVolume = qBound(0, micVolume, 255);
    if (const auto sr = speakerRouteFromString(speakerRoute)) m_desired.audio.speakerRoute = *sr;
    m_desired.audio.outputVolume = qBound(0, outputVolume, 255);
    m_desired.audio.sync.state = WriteDeliveryState::Desired;
    emit desiredStateChanged();
}

void AppController::applyMicEnabled(bool enabled) {
    m_desired.audio.micEnabled = enabled;
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) return;
    activeClient()->enqueue(CommandBuilder::makeMicrophoneRequest(snap->key, snap->epoch, enabled), [this](const CliResult& r) {
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
        emit toastRequested(r.status == CliStatus::SentUnverified ? tr("Microphone state sent (unverified).") : r.message,
                            r.status == CliStatus::SentUnverified ? QStringLiteral("success") : QStringLiteral("error"));
    }, true);
}

void AppController::applyMicLed(const QString& state) {
    const auto ml = micLedStateFromString(state);
    if (!ml) return;
    m_desired.audio.micLed = *ml;
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) return;
    activeClient()->enqueue(CommandBuilder::makeMicrophoneLedRequest(snap->key, snap->epoch, *ml), [this](const CliResult& r) {
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
    }, true);
}

void AppController::applyMicMode(const QString& mode) {
    const auto mm = micModeFromString(mode);
    if (!mm) return;
    m_desired.audio.micMode = *mm;
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) return;
    activeClient()->enqueue(CommandBuilder::makeMicrophoneModeRequest(snap->key, snap->epoch, *mm), [this](const CliResult& r) {
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
        emit toastRequested(r.status == CliStatus::SentUnverified ? tr("Microphone mode sent (shared audio flags; unverified).") : r.message,
                            r.status == CliStatus::SentUnverified ? QStringLiteral("success") : QStringLiteral("error"));
    }, true);
}

void AppController::applyMicVolume(int volume) {
    m_desired.audio.micVolume = qBound(0, volume, 255);
    m_desired.audio.sync.state = WriteDeliveryState::Desired;
    m_desired.audio.sync.lastError.clear();
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites() || cliReadOnlyFallback()) return;
    auto req = CommandBuilder::makeMicrophoneVolumeRequest(snap->key, snap->epoch, *m_desired.audio.micVolume);
    req.coalesceKey = QStringLiteral("live:%1:%2").arg(snap->key.stableId()).arg(static_cast<int>(req.operation));
    const auto key = snap->key;
    const auto epoch = snap->epoch;
    const bool demo = m_demoMode;
    activeClient()->enqueue(req, [this, key, epoch, demo](const CliResult& r) {
        const auto current = currentSelectedSnapshot();
        if (demo != m_demoMode || !current.has_value() || !(current->key == key) || current->epoch != epoch || r.status == CliStatus::Cancelled) return;
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
    }, true);
}

void AppController::applySpeakerRoute(const QString& route) {
    const auto sr = speakerRouteFromString(route);
    if (!sr) return;
    m_desired.audio.speakerRoute = *sr;
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) return;
    activeClient()->enqueue(CommandBuilder::makeSpeakerRequest(snap->key, snap->epoch, *sr), [this](const CliResult& r) {
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
        emit toastRequested(r.status == CliStatus::SentUnverified ? tr("Output routing sent (shared audio flags; unverified).") : r.message,
                            r.status == CliStatus::SentUnverified ? QStringLiteral("success") : QStringLiteral("error"));
    }, true);
}

void AppController::applyOutputVolume(int volume) {
    m_desired.audio.outputVolume = qBound(0, volume, 255);
    m_desired.audio.sync.state = WriteDeliveryState::Desired;
    m_desired.audio.sync.lastError.clear();
    emit desiredStateChanged();
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites() || cliReadOnlyFallback()) return;
    auto req = CommandBuilder::makeVolumeRequest(snap->key, snap->epoch, *m_desired.audio.outputVolume);
    req.coalesceKey = QStringLiteral("live:%1:%2").arg(snap->key.stableId()).arg(static_cast<int>(req.operation));
    const auto key = snap->key;
    const auto epoch = snap->epoch;
    const bool demo = m_demoMode;
    activeClient()->enqueue(req, [this, key, epoch, demo](const CliResult& r) {
        const auto current = currentSelectedSnapshot();
        if (demo != m_demoMode || !current.has_value() || !(current->key == key) || current->epoch != epoch || r.status == CliStatus::Cancelled) return;
        m_desired.audio.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
        m_desired.audio.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
        if (r.status == CliStatus::SentUnverified) m_desired.audio.sync.lastSentAt = QDateTime::currentDateTimeUtc();
        emit desiredStateChanged();
    }, true);
}

// --- Haptics ---

QVariantMap AppController::desiredHapticsMap() const {
    const auto& h = m_desired.haptics;
    return {
        {QStringLiteral("rumbleAttenuation"), h.rumbleAttenuation.value_or(0)},
        {QStringLiteral("triggerAttenuation"), h.triggerAttenuation.value_or(0)},
        {QStringLiteral("syncState"), writeDeliveryStateToString(h.sync.state)},
        {QStringLiteral("lastSent"), h.sync.lastSentAt.isValid() ? h.sync.lastSentAt.toLocalTime().toString(QStringLiteral("HH:mm:ss")) : QString()},
        {QStringLiteral("lastError"), h.sync.lastError}
    };
}

void AppController::updateDesiredHaptics(int rumbleAttenuation, int triggerAttenuation) {
    m_desired.haptics.rumbleAttenuation = qBound(0, rumbleAttenuation, 7);
    m_desired.haptics.triggerAttenuation = qBound(0, triggerAttenuation, 7);
    m_desired.haptics.sync.state = WriteDeliveryState::Desired;
    emit desiredStateChanged();
}

void AppController::applyAttenuation(int rumbleAttenuation, int triggerAttenuation) {
    updateDesiredHaptics(rumbleAttenuation, triggerAttenuation);
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->canAcceptWrites()) {
        emit toastRequested(tr("No writable controller selected."), QStringLiteral("warning"));
        return;
    }
    auto req = CommandBuilder::makeAttenuationRequest(snap->key, snap->epoch, *m_desired.haptics.rumbleAttenuation, *m_desired.haptics.triggerAttenuation);
    req.coalesceKey = QStringLiteral("live:%1:attenuation").arg(snap->key.stableId());
    const auto key = snap->key;
    const auto epoch = snap->epoch;
    const bool demo = m_demoMode;
    activeClient()->enqueue(req,
        [this, key, epoch, demo](const CliResult& r) {
            const auto current = currentSelectedSnapshot();
            if (demo != m_demoMode || !current.has_value() || !(current->key == key) || current->epoch != epoch || r.status == CliStatus::Cancelled) return;
            m_desired.haptics.sync.state = (r.status == CliStatus::SentUnverified) ? WriteDeliveryState::SentUnverified : WriteDeliveryState::Failed;
            m_desired.haptics.sync.lastError = (r.status == CliStatus::SentUnverified) ? QString() : r.message;
            if (r.status == CliStatus::SentUnverified) m_desired.haptics.sync.lastSentAt = QDateTime::currentDateTimeUtc();
            emit desiredStateChanged();
            if (r.status != CliStatus::SentUnverified) emit toastRequested(r.message, QStringLiteral("error"));
        }, true);
}

void AppController::runSafeRumbleTest() {
    auto* input = activeInput();
    if (!input->isBackendAvailable()) {
        emit toastRequested(tr("SDL rumble backend is unavailable."), QStringLiteral("warning"));
        return;
    }
    if (!input->isOpen()) {
        const auto devs = input->enumerateDevices();
        if (devs.isEmpty() || !input->openDevice(devs.first().index, false)) {
            emit toastRequested(tr("No supported SDL controller open for rumble test."), QStringLiteral("warning"));
            return;
        }
    }
    // Conservative low amplitude (0.25/0.30), bounded <= 600ms
    if (!input->triggerRumbleTest(0.25, 0.30, 600)) {
        emit toastRequested(tr("Controller does not report SDL rumble capability."), QStringLiteral("warning"));
    } else {
        emit toastRequested(tr("Short low-amplitude rumble test triggered (600 ms)."), QStringLiteral("info"));
    }
}

void AppController::stopRumbleTest() {
    activeInput()->stopRumble();
}

// --- Profiles ---

QVariantList AppController::profilesList() const {
    QVariantList list;
    const auto all = m_profileRepo.listAll();
    for (const auto& p : all) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), p.id);
        m.insert(QStringLiteral("name"), p.name);
        m.insert(QStringLiteral("isBuiltIn"), p.isBuiltInPreset);
        m.insert(QStringLiteral("updatedAt"), p.updatedAt.isValid() ? p.updatedAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QString());
        m.insert(QStringLiteral("diffSteps"), ProfileApplier::summarizeDiff(p, false, true));
        list.append(m);
    }
    return list;
}

bool AppController::profileApplyRunning() const {
    return (m_demoMode ? m_demoApplier : m_realApplier)->isRunning();
}

QVariantMap AppController::profileApplyReportMap() const {
    return {
        {QStringLiteral("completed"), m_lastApplyReport.completed},
        {QStringLiteral("partial"), m_lastApplyReport.partial},
        {QStringLiteral("cancelled"), m_lastApplyReport.cancelled},
        {QStringLiteral("appliedCount"), m_lastApplyReport.appliedCount},
        {QStringLiteral("totalCount"), m_lastApplyReport.totalCount},
        {QStringLiteral("appliedLabels"), m_lastApplyReport.appliedLabels},
        {QStringLiteral("failedLabel"), m_lastApplyReport.failedLabel},
        {QStringLiteral("errorMessage"), m_lastApplyReport.errorMessage},
        {QStringLiteral("skippedLabels"), m_lastApplyReport.skippedLabels}
    };
}

QVariantMap AppController::selectedAssociationMap() const {
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->key.hasTargetableSerial()) {
        return {{QStringLiteral("hasSerial"), false}, {QStringLiteral("profileId"), QString()}, {QStringLiteral("autoApplyOnConnect"), false}, {QStringLiteral("allowMicAutoApply"), false}};
    }
    const auto assoc = m_associations.value(snap->key.normalizedSerial());
    return {
        {QStringLiteral("hasSerial"), true},
        {QStringLiteral("shortSerial"), snap->key.shortSerialSuffix()},
        {QStringLiteral("profileId"), assoc.profileId},
        {QStringLiteral("autoApplyOnConnect"), assoc.autoApplyOnConnect},
        {QStringLiteral("allowMicAutoApply"), assoc.allowMicAutoApply}
    };
}

bool AppController::createProfileFromDesired(const QString& name) {
    ProfileRecord rec;
    rec.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    rec.name = name.trimmed();
    rec.settings = m_desired;
    // Strip any accidental expert raw from triggers
    if (rec.settings.triggers.left.has_value() && rec.settings.triggers.left->type == TriggerEffectType::ExpertRaw) {
        rec.settings.triggers.left.reset();
    }
    if (rec.settings.triggers.right.has_value() && rec.settings.triggers.right->type == TriggerEffectType::ExpertRaw) {
        rec.settings.triggers.right.reset();
    }
    QString err;
    if (!m_profileRepo.saveProfile(rec, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    emit profilesChanged();
    emit toastRequested(tr("Profile '%1' saved from desired settings.").arg(rec.name), QStringLiteral("success"));
    return true;
}

bool AppController::renameProfile(const QString& id, const QString& newName) {
    auto existing = m_profileRepo.findById(id);
    if (!existing.has_value() || existing->isBuiltInPreset) {
        emit toastRequested(tr("Built-in presets cannot be renamed."), QStringLiteral("warning"));
        return false;
    }
    existing->name = newName.trimmed();
    QString err;
    if (!m_profileRepo.saveProfile(*existing, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    emit profilesChanged();
    emit toastRequested(tr("Profile renamed."), QStringLiteral("success"));
    return true;
}

bool AppController::duplicateProfile(const QString& id) {
    auto existing = m_profileRepo.findById(id);
    if (!existing.has_value()) return false;
    ProfileRecord copy = *existing;
    copy.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    copy.isBuiltInPreset = false;
    copy.name = (existing->name + QStringLiteral(" (Copy)")).left(80);
    copy.createdAt = QDateTime::currentDateTimeUtc();
    QString err;
    if (!m_profileRepo.saveProfile(copy, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    emit profilesChanged();
    emit toastRequested(tr("Profile duplicated as '%1'.").arg(copy.name), QStringLiteral("success"));
    return true;
}

bool AppController::deleteProfile(const QString& id) {
    QString err;
    if (!m_profileRepo.deleteProfile(id, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    emit profilesChanged();
    emit toastRequested(tr("Profile deleted."), QStringLiteral("info"));
    return true;
}

bool AppController::importProfileFromPath(const QString& fileUrlOrPath) {
    const QUrl url(fileUrlOrPath);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : fileUrlOrPath;
    const auto res = m_profileRepo.importFromFile(localPath);
    if (!res.ok) {
        emit toastRequested(tr("Profile import rejected: %1").arg(res.error), QStringLiteral("error"));
        return false;
    }
    emit profilesChanged();
    emit toastRequested(tr("Profile '%1' imported.").arg(res.profile.name), QStringLiteral("success"));
    return true;
}

bool AppController::exportProfileToPath(const QString& id, const QString& fileUrlOrPath) {
    const auto existing = m_profileRepo.findById(id);
    if (!existing.has_value()) return false;
    const QUrl url(fileUrlOrPath);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : fileUrlOrPath;
    QString err;
    if (!m_profileRepo.exportToFile(*existing, localPath, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    emit toastRequested(tr("Profile exported to JSON (without local device serials)."), QStringLiteral("success"));
    return true;
}

QStringList AppController::previewProfileDiff(const QString& id) const {
    const auto existing = m_profileRepo.findById(id);
    if (!existing.has_value()) return {};
    return ProfileApplier::summarizeDiff(*existing, false, true);
}

void AppController::applyProfileById(const QString& id) {
    const auto snap = currentSelectedSnapshot();
    const auto profile = m_profileRepo.findById(id);
    if (!snap.has_value() || !snap->canAcceptWrites() || !profile.has_value()) {
        emit toastRequested(tr("Select a writable controller before applying a profile."), QStringLiteral("warning"));
        return;
    }
    ProfileApplier* applier = m_demoMode ? m_demoApplier : m_realApplier;
    emit profileApplyChanged();
    applier->apply(*profile, snap->key, snap->epoch, false, true, [this, name = profile->name](const ProfileApplyReport& rep) {
        m_lastApplyReport = rep;
        emit profileApplyChanged();
        if (rep.completed) {
            emit toastRequested(tr("Profile '%1' applied (%2 commands sent, not hardware-verified).").arg(name).arg(rep.appliedCount), QStringLiteral("success"));
        } else if (rep.cancelled) {
            emit toastRequested(tr("Profile apply cancelled (%1/%2 sent).").arg(rep.appliedCount).arg(rep.totalCount), QStringLiteral("warning"));
        } else {
            emit toastRequested(tr("Profile apply stopped at '%1': %2").arg(rep.failedLabel, rep.errorMessage), QStringLiteral("error"));
        }
    });
    emit profileApplyChanged();
}

void AppController::cancelProfileApply() {
    (m_demoMode ? m_demoApplier : m_realApplier)->cancel();
    emit profileApplyChanged();
}

void AppController::setSelectedDeviceAssociation(const QString& profileId, bool autoApplyOnConnect, bool allowMicAutoApply) {
    const auto snap = currentSelectedSnapshot();
    if (!snap.has_value() || !snap->key.hasTargetableSerial()) return;
    const QString norm = snap->key.normalizedSerial();
    if (profileId.isEmpty()) {
        m_associations.remove(norm);
    } else {
        DeviceAssociation assoc;
        assoc.serial = norm;
        assoc.profileId = profileId;
        assoc.autoApplyOnConnect = autoApplyOnConnect;
        assoc.allowMicAutoApply = allowMicAutoApply;
        m_associations.insert(norm, assoc);
    }
    m_profileRepo.saveAssociations(m_associations);
    emit associationsChanged();
    emit toastRequested(tr("Local device profile association updated."), QStringLiteral("info"));
}

// --- BlueZ ---

bool AppController::bluezAvailable() const { return activeBluez()->isAvailable(); }
bool AppController::bluezAdapterPowered() const { return activeBluez()->isAdapterPowered(); }
QString AppController::bluezStatus() const { return activeBluez()->statusMessage(); }

QVariantList AppController::pairedBluetoothDevicesList() const {
    QVariantList list;
    for (const auto& d : activeBluez()->pairedControllers()) {
        list.append(QVariantMap{
            {QStringLiteral("address"), d.address},
            {QStringLiteral("shortAddress"), d.address.right(5)},
            {QStringLiteral("name"), d.name},
            {QStringLiteral("paired"), d.paired},
            {QStringLiteral("connected"), d.connected}
        });
    }
    return list;
}

void AppController::refreshBluez() { activeBluez()->refresh(); }

void AppController::bluezConnect(const QString& address) {
    activeBluez()->connectDevice(address, [this](bool ok, const QString& msg) {
        emit toastRequested(msg, ok ? QStringLiteral("success") : QStringLiteral("error"));
        if (ok) QTimer::singleShot(600, this, &AppController::refreshDevices);
    });
}

void AppController::bluezDisconnect(const QString& address) {
    activeBluez()->disconnectDevice(address, [this](bool ok, const QString& msg) {
        emit toastRequested(msg, ok ? QStringLiteral("info") : QStringLiteral("error"));
        if (ok) QTimer::singleShot(400, this, &AppController::refreshDevices);
    });
}

// --- Input Tester ---

bool AppController::inputBackendAvailable() const { return activeInput()->isBackendAvailable(); }
QString AppController::inputUnavailableReason() const { return activeInput()->unavailableReason(); }
bool AppController::inputTesterOpen() const { return activeInput()->isOpen(); }

QVariantList AppController::inputDevicesList() const {
    QVariantList list;
    for (const auto& d : activeInput()->enumerateDevices()) {
        list.append(QVariantMap{
            {QStringLiteral("index"), d.index},
            {QStringLiteral("name"), d.name},
            {QStringLiteral("hasRumble"), d.hasRumble},
            {QStringLiteral("hasTouchpad"), d.hasTouchpad},
            {QStringLiteral("hasGyro"), d.hasGyro},
            {QStringLiteral("isDemo"), d.isDemo}
        });
    }
    return list;
}

QVariantMap AppController::inputSnapshotMap() const {
    const auto s = activeInput()->snapshot();
    return {
        {QStringLiteral("active"), s.active},
        {QStringLiteral("connected"), s.connected},
        {QStringLiteral("sourceName"), s.sourceName},
        {QStringLiteral("leftX"), s.leftX},
        {QStringLiteral("leftY"), s.leftY},
        {QStringLiteral("rightX"), s.rightX},
        {QStringLiteral("rightY"), s.rightY},
        {QStringLiteral("l2"), s.l2},
        {QStringLiteral("r2"), s.r2},
        {QStringLiteral("buttons"), s.buttons},
        {QStringLiteral("touchpadAvailable"), s.touchpadAvailable},
        {QStringLiteral("touch0Active"), s.touch0Active},
        {QStringLiteral("touch0X"), s.touch0X},
        {QStringLiteral("touch0Y"), s.touch0Y},
        {QStringLiteral("touch1Active"), s.touch1Active},
        {QStringLiteral("touch1X"), s.touch1X},
        {QStringLiteral("touch1Y"), s.touch1Y},
        {QStringLiteral("gyroAvailable"), s.gyroAvailable},
        {QStringLiteral("gyroEnabled"), s.gyroEnabled},
        {QStringLiteral("gyroX"), s.gyroX},
        {QStringLiteral("gyroY"), s.gyroY},
        {QStringLiteral("gyroZ"), s.gyroZ},
        {QStringLiteral("rumbleSupported"), s.rumbleSupported},
        {QStringLiteral("rumbleActive"), s.rumbleActive},
        {QStringLiteral("lastEvent"), s.lastEvent.isValid() ? s.lastEvent.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz")) : QString()}
    };
}

bool AppController::rumbleTestActive() const {
    return activeInput()->snapshot().rumbleActive;
}

void AppController::setInputTesterPageActive(bool active) {
    m_inputPageActive = active;
    if (!active) {
        // Strictly stop background input capture & rumble immediately when leaving page
        activeInput()->closeDevice();
        emit inputChanged();
        emit inputSnapshotChanged();
    } else {
        emit inputChanged();
    }
}

void AppController::refreshInputDevices() {
    emit inputChanged();
}

bool AppController::openInputDevice(int deviceIndex, bool enableGyro) {
    const bool ok = activeInput()->openDevice(deviceIndex, enableGyro);
    emit inputChanged();
    emit inputSnapshotChanged();
    return ok;
}

void AppController::closeInputDevice() {
    activeInput()->closeDevice();
    emit inputChanged();
    emit inputSnapshotChanged();
}

void AppController::setInputGyroEnabled(bool enabled) {
    activeInput()->setGyroEnabled(enabled);
    emit inputSnapshotChanged();
}

// --- Diagnostics & Settings ---

QString AppController::sessionType() const {
    return qEnvironmentVariable("XDG_SESSION_TYPE", QStringLiteral("unknown"));
}

QString AppController::desktopEnvironment() const {
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP", QStringLiteral("unknown"));
}

void AppController::appendLog(const QString& entry) {
    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")) + QStringLiteral(" ") + Validators::redactSensitiveText(entry);
    m_logs.append(line);
    if (m_logs.size() > 200) {
        m_logs.removeFirst();
    }
    emit diagnosticLogsChanged();
}

QString AppController::buildRedactedDiagnosticsReport() const {
    QStringList lines;
    lines << QStringLiteral("SensePanel Diagnostic Report (Redacted)");
    lines << QStringLiteral("App Version: %1").arg(appVersion());
    lines << QStringLiteral("Mode: %1").arg(m_demoMode ? QStringLiteral("DEMO") : QStringLiteral("REAL"));
    lines << QStringLiteral("Qt Runtime: %1").arg(QString::fromLatin1(qVersion()));
    lines << QStringLiteral("Session: %1 / Desktop: %2").arg(sessionType(), desktopEnvironment());
    lines << QStringLiteral("CLI Path: %1 (trusted=%2)").arg(Validators::redactSensitiveText(cliPath()), cliTrustedLocation() ? QStringLiteral("yes") : QStringLiteral("no"));
    lines << QStringLiteral("CLI Version: %1 (verified=%2, readOnlyFallback=%3)")
                 .arg(cliVersion(),
                      activeClient()->capabilities().cliVersionVerified ? QStringLiteral("yes") : QStringLiteral("no"),
                      cliReadOnlyFallback() ? QStringLiteral("yes") : QStringLiteral("no"));
    lines << QStringLiteral("monoheadphone supported: %1").arg(monoHeadphoneSupported() ? QStringLiteral("yes") : QStringLiteral("no"));
    lines << QStringLiteral("BlueZ: available=%1, powered=%2 (%3)")
                 .arg(bluezAvailable() ? QStringLiteral("yes") : QStringLiteral("no"),
                      bluezAdapterPowered() ? QStringLiteral("yes") : QStringLiteral("no"),
                      Validators::redactSensitiveText(bluezStatus()));
    lines << QStringLiteral("SDL Input: available=%1 (%2)")
                 .arg(inputBackendAvailable() ? QStringLiteral("yes") : QStringLiteral("no"),
                      inputUnavailableReason());
    lines << QStringLiteral("System Tray: %1 | udev monitor: %2")
                 .arg(trayAvailable() ? QStringLiteral("available") : QStringLiteral("unavailable"),
                      udevMonitorActive() ? QStringLiteral("active") : QStringLiteral("inactive"));
    lines << QStringLiteral("Connected devices count: %1").arg(m_deviceModel.rowCount());
    lines << QStringLiteral("--- Recent Redacted Log ---");
    for (const QString& l : m_logs) {
        lines << Validators::redactSensitiveText(l);
    }
    return lines.join(QChar('\n'));
}

void AppController::copyDiagnosticsToClipboard() {
    if (auto* cb = QApplication::clipboard()) {
        cb->setText(buildRedactedDiagnosticsReport());
        emit toastRequested(tr("Redacted diagnostics copied to clipboard."), QStringLiteral("info"));
    }
}

bool AppController::applyCustomCliPath(const QString& path) {
    const QString trimmed = path.trimmed();
    if (!trimmed.isEmpty()) {
        const auto res = ExecutableResolver::validateCandidate(trimmed);
        if (!res.found) {
            emit toastRequested(res.error, QStringLiteral("error"));
            return false;
        }
        m_settings->setCustomCliPath(res.canonicalPath);
    } else {
        m_settings->setCustomCliPath({});
    }
    resolveAndProbeRealCli();
    return true;
}

void AppController::clearDesiredSettings() {
    m_desired = DesiredSettings{};
    resetLightingDefaults();
    m_desired.audio.micEnabled = true;
    m_desired.audio.micLed = MicLedState::Off;
    m_desired.audio.micMode = MicMode::Chat;
    m_desired.audio.micVolume = 128;
    m_desired.audio.speakerRoute = SpeakerRoute::Internal;
    m_desired.audio.outputVolume = 160;
    m_desired.haptics.rumbleAttenuation = 0;
    m_desired.haptics.triggerAttenuation = 0;
    emit desiredStateChanged();
    emit toastRequested(tr("Desired settings cleared to app defaults (profiles preserved)."), QStringLiteral("info"));
}

bool AppController::setAutostartEnabled(bool enabled) {
    QString err;
    const QString exe = QCoreApplication::applicationFilePath();
    if (!m_autostart.setEnabled(enabled, exe, &err)) {
        emit toastRequested(err, QStringLiteral("error"));
        return false;
    }
    m_settings->setAutostartEnabled(enabled);
    emit toastRequested(enabled ? tr("Autostart desktop entry created.") : tr("Autostart desktop entry removed."), QStringLiteral("info"));
    return true;
}

void AppController::toggleThemeQuick() {
    m_settings->setThemeMode(isDarkTheme() ? QStringLiteral("light") : QStringLiteral("dark"));
}

bool AppController::shouldMinimizeOnClose() const {
    return m_settings->minimizeToTray() && m_tray.isAvailable();
}

void AppController::applyTranslator(const QString& language) {
    QCoreApplication::removeTranslator(&m_translator);
    const QString code = (language == QStringLiteral("en-US")) ? QStringLiteral("en_US") : QStringLiteral("pt_BR");
    const QString qmPath = QStringLiteral(":/i18n/sensepanel_%1.qm").arg(code);
    if (m_translator.load(qmPath)) {
        QCoreApplication::installTranslator(&m_translator);
    }
}

void AppController::syncTrayState() {
    m_tray.updateDevices(m_deviceModel.snapshots(), currentSelectedSnapshot());
}

} // namespace sensepanel
