#pragma once

#include <QObject>
#include <QSocketNotifier>
#include <QTimer>

struct udev;
struct udev_monitor;

namespace sensepanel {

class UdevMonitor : public QObject {
    Q_OBJECT
public:
    explicit UdevMonitor(QObject* parent = nullptr);
    ~UdevMonitor() override;

    bool isActive() const { return m_active; }

signals:
    void hidrawChanged();

private:
    void onSocketActivated();

    bool m_active = false;
    struct udev* m_udev = nullptr;
    struct udev_monitor* m_monitor = nullptr;
    QSocketNotifier* m_notifier = nullptr;
    QTimer m_debounce;
};

} // namespace sensepanel
