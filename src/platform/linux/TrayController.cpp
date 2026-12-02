#include "platform/linux/TrayController.h"

#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

namespace sensepanel {

bool LowBatteryNotifier::evaluate(const BatteryReading& reading, int thresholdPercent, bool demoMode) {
    if (demoMode || !reading.isKnownEstimate() || !reading.percent.has_value()) {
        return false;
    }
    const int pct = *reading.percent;
    if (reading.status == BatteryStatus::Charging ||
        reading.status == BatteryStatus::Full ||
        pct >= thresholdPercent + 10) {
        m_armed = true;
        return false;
    }
    if (m_armed && reading.status == BatteryStatus::Discharging && pct <= thresholdPercent) {
        m_armed = false;
        return true;
    }
    return false;
}

void LowBatteryNotifier::reset() {
    m_armed = true;
}

TrayController::TrayController(QObject* parent)
    : QObject(parent) {}

TrayController::~TrayController() {
    if (m_tray) {
        m_tray->hide();
    }
    delete m_menu;
}

void TrayController::initialize(bool allowTray) {
    if (!allowTray) {
        m_available = false;
        emit availabilityChanged();
        return;
    }
    m_available = QSystemTrayIcon::isSystemTrayAvailable();
    if (!m_available) {
        emit availabilityChanged();
        return;
    }

    m_menu = new QMenu();
    QAction* openAct = m_menu->addAction(tr("Open SensePanel"));
    connect(openAct, &QAction::triggered, this, &TrayController::openWindowRequested);

    QAction* refreshAct = m_menu->addAction(tr("Refresh devices"));
    connect(refreshAct, &QAction::triggered, this, &TrayController::refreshRequested);

    m_deviceSubmenu = m_menu->addMenu(tr("Devices"));
    m_deviceSubmenu->menuAction()->setVisible(false);

    m_powerOffAction = m_menu->addAction(tr("Power off Bluetooth controller..."));
    m_powerOffAction->setEnabled(false);
    connect(m_powerOffAction, &QAction::triggered, this, &TrayController::powerOffBtRequested);

    m_menu->addSeparator();
    QAction* quitAct = m_menu->addAction(tr("Quit"));
    connect(quitAct, &QAction::triggered, this, &TrayController::quitRequested);

    m_tray = new QSystemTrayIcon(this);
    m_tray->setContextMenu(m_menu);
    m_tray->setIcon(renderBatteryIcon(std::nullopt));
    m_tray->setToolTip(tr("SensePanel — No controller selected"));
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            emit openWindowRequested();
        }
    });
    m_tray->show();
    emit availabilityChanged();
}

void TrayController::updateDevices(const QVector<DeviceSnapshot>& devices,
                                   const std::optional<DeviceSnapshot>& selected) {
    if (!m_available || !m_tray || !m_menu) return;

    // Device submenu when > 1 device
    m_deviceSubmenu->clear();
    m_deviceSubmenu->menuAction()->setVisible(devices.size() > 1);
    for (const auto& d : devices) {
        const QString label = QStringLiteral("%1 (%2 · %3)")
            .arg(d.displayName(), transportDisplayLabel(d.key.transport), d.key.shortSerialSuffix());
        QAction* act = m_deviceSubmenu->addAction(label);
        act->setCheckable(true);
        act->setChecked(selected.has_value() && selected->key == d.key);
        const QString stableId = d.key.stableId();
        connect(act, &QAction::triggered, this, [this, stableId]() {
            emit selectDeviceRequested(stableId);
        });
    }

    const bool canPowerOff = selected.has_value() &&
                             selected->connected &&
                             selected->key.transport == Transport::Bluetooth &&
                             selected->canAcceptWrites();
    m_powerOffAction->setEnabled(canPowerOff);

    int bucket = -1;
    QString tip;
    if (!selected.has_value()) {
        tip = tr("SensePanel — No controller connected");
    } else {
        const QString batStr = selected->battery.isKnownEstimate()
            ? QStringLiteral("~%1% (%2)").arg(*selected->battery.percent).arg(batteryStatusToString(selected->battery.status))
            : tr("Battery unknown");
        tip = QStringLiteral("SensePanel — %1 · %2 · %3%4")
            .arg(selected->displayName(),
                 transportDisplayLabel(selected->key.transport),
                 batStr,
                 selected->isDemo ? QStringLiteral(" [DEMO]") : QString());
        if (selected->battery.isKnownEstimate()) {
            bucket = (*selected->battery.percent) / 10;
        }
    }

    if (tip != m_lastTooltip) {
        m_lastTooltip = tip;
        m_tray->setToolTip(tip);
    }
    if (bucket != m_lastBucket) {
        m_lastBucket = bucket;
        m_tray->setIcon(renderBatteryIcon(selected));
    }
}

void TrayController::showLowBatteryNotification(const QString& title, const QString& body) {
    if (m_available && m_tray && m_tray->supportsMessages()) {
        m_tray->showMessage(title, body, QSystemTrayIcon::Information, 6000);
    }
}

QIcon TrayController::renderBatteryIcon(const std::optional<DeviceSnapshot>& selected) const {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Base graphite rounded square with electric blue arc
    p.setBrush(QColor(QStringLiteral("#171A20")));
    p.setPen(QPen(QColor(QStringLiteral("#72ABFF")), 3));
    p.drawRoundedRect(4, 4, 56, 56, 14, 14);

    if (selected.has_value() && selected->battery.isKnownEstimate() && selected->battery.percent.has_value()) {
        const int pct = qBound(0, *selected->battery.percent, 100);
        QColor barColor(QStringLiteral("#72ABFF"));
        if (pct <= 15) barColor = QColor(QStringLiteral("#F18D92"));
        else if (pct <= 25) barColor = QColor(QStringLiteral("#E5B567"));
        else if (selected->battery.status == BatteryStatus::Charging || selected->battery.status == BatteryStatus::Full) {
            barColor = QColor(QStringLiteral("#79C7A5"));
        }

        // Battery outline
        p.setPen(QPen(QColor(QStringLiteral("#F4F4F1")), 3));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(13, 22, 34, 20, 4, 4);
        p.fillRect(48, 28, 4, 8, QColor(QStringLiteral("#F4F4F1")));

        // Fill bar
        const int fillW = qMax(2, static_cast<int>(28.0 * pct / 100.0));
        p.setPen(Qt::NoPen);
        p.setBrush(barColor);
        p.drawRoundedRect(16, 25, fillW, 14, 2, 2);
    } else {
        // Two-arc SensePanel geometric glyph
        p.setPen(QPen(QColor(QStringLiteral("#F4F4F1")), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(16, 18, 32, 32, 0, 180 * 16);
        p.setPen(QPen(QColor(QStringLiteral("#72ABFF")), 3.5, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(23, 25, 18, 18, 0, 180 * 16);
    }
    p.end();
    return QIcon(pm);
}

} // namespace sensepanel
