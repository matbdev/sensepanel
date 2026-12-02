#pragma once

#include <QObject>
#include <QDBusVariant>

namespace sensepanel {

class SystemThemeDetector : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool systemPrefersDark READ systemPrefersDark NOTIFY systemPrefersDarkChanged)

public:
    explicit SystemThemeDetector(QObject* parent = nullptr);

    bool systemPrefersDark() const { return m_prefersDark; }

signals:
    void systemPrefersDarkChanged();

private slots:
    void onPortalSettingChanged(const QString& ns, const QString& key, const QDBusVariant& value);

private:
    void queryPortalAsync();
    void updateFromPortalScheme(uint scheme);

    bool m_prefersDark = true;
};

} // namespace sensepanel
