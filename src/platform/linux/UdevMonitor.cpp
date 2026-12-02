#include "platform/linux/UdevMonitor.h"

#ifdef SENSEPANEL_HAS_UDEV
#include <libudev.h>
#endif

namespace sensepanel {

UdevMonitor::UdevMonitor(QObject* parent)
    : QObject(parent) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(350);
    connect(&m_debounce, &QTimer::timeout, this, &UdevMonitor::hidrawChanged);

#ifdef SENSEPANEL_HAS_UDEV
    m_udev = udev_new();
    if (!m_udev) return;
    m_monitor = udev_monitor_new_from_netlink(m_udev, "udev");
    if (!m_monitor) return;
    if (udev_monitor_filter_add_match_subsystem_devtype(m_monitor, "hidraw", nullptr) < 0) {
        return;
    }
    if (udev_monitor_enable_receiving(m_monitor) < 0) {
        return;
    }
    const int fd = udev_monitor_get_fd(m_monitor);
    if (fd >= 0) {
        m_notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(m_notifier, &QSocketNotifier::activated, this, &UdevMonitor::onSocketActivated);
        m_active = true;
    }
#endif
}

UdevMonitor::~UdevMonitor() {
#ifdef SENSEPANEL_HAS_UDEV
    if (m_notifier) {
        m_notifier->setEnabled(false);
    }
    if (m_monitor) {
        udev_monitor_unref(m_monitor);
        m_monitor = nullptr;
    }
    if (m_udev) {
        udev_unref(m_udev);
        m_udev = nullptr;
    }
#endif
}

void UdevMonitor::onSocketActivated() {
#ifdef SENSEPANEL_HAS_UDEV
    if (!m_monitor) return;
    while (struct udev_device* dev = udev_monitor_receive_device(m_monitor)) {
        udev_device_unref(dev);
        m_debounce.start();
    }
#endif
}

} // namespace sensepanel
