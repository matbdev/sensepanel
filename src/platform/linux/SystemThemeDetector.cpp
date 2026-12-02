#include "platform/linux/SystemThemeDetector.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QPalette>

namespace sensepanel {

SystemThemeDetector::SystemThemeDetector(QObject* parent)
    : QObject(parent) {
    // Qt 6.4 fallback based on active palette
    if (qApp) {
        m_prefersDark = qApp->palette().color(QPalette::Window).lightness() < 128;
    }

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        bus.connect(QStringLiteral("org.freedesktop.portal.Desktop"),
                    QStringLiteral("/org/freedesktop/portal/desktop"),
                    QStringLiteral("org.freedesktop.portal.Settings"),
                    QStringLiteral("SettingChanged"),
                    this,
                    SLOT(onPortalSettingChanged(QString,QString,QDBusVariant)));
        queryPortalAsync();
    }
}

void SystemThemeDetector::queryPortalAsync() {
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.portal.Desktop"),
        QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Settings"),
        QStringLiteral("Read"));
    call << QStringLiteral("org.freedesktop.appearance") << QStringLiteral("color-scheme");

    QDBusPendingCall pending = QDBusConnection::sessionBus().asyncCall(call, 1500);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        QDBusPendingReply<QDBusVariant> reply = *w;
        if (reply.isError()) return;
        const QVariant inner = reply.value().variant();
        if (inner.canConvert<QDBusVariant>()) {
            updateFromPortalScheme(inner.value<QDBusVariant>().variant().toUInt());
        } else {
            updateFromPortalScheme(inner.toUInt());
        }
    });
}

void SystemThemeDetector::onPortalSettingChanged(const QString& ns, const QString& key, const QDBusVariant& value) {
    if (ns == QStringLiteral("org.freedesktop.appearance") && key == QStringLiteral("color-scheme")) {
        updateFromPortalScheme(value.variant().toUInt());
    }
}

void SystemThemeDetector::updateFromPortalScheme(uint scheme) {
    // FreeDesktop portal spec: 1 = prefer dark, 2 = prefer light, 0 = no preference
    bool nextDark = m_prefersDark;
    if (scheme == 1) nextDark = true;
    else if (scheme == 2) nextDark = false;

    if (m_prefersDark != nextDark) {
        m_prefersDark = nextDark;
        emit systemPrefersDarkChanged();
    }
}

} // namespace sensepanel
