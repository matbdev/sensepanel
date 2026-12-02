#include "app/AppController.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(SensePanelPlugin)

class QmlTestSetup : public QObject {
    Q_OBJECT
public:
    QmlTestSetup() {
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

public slots:
    void qmlEngineAvailable(QQmlEngine* engine) {
        m_tempDir = std::make_unique<QTemporaryDir>();
        sensepanel::AppController::Options opts;
        opts.startInDemo = true;
        opts.enableTray = false;
        opts.enablePlatformDaemons = false;
        opts.storageOverrideDir = m_tempDir->path();

        m_controller = std::make_unique<sensepanel::AppController>(opts);
        m_controller->startInitialDiscovery();
        engine->addImportPath(QStringLiteral(":/"));
        engine->rootContext()->setContextProperty(QStringLiteral("testAppController"), m_controller.get());
    }

private:
    std::unique_ptr<QTemporaryDir> m_tempDir;
    std::unique_ptr<sensepanel::AppController> m_controller;
};

QUICK_TEST_MAIN_WITH_SETUP(SensePanelQmlUi, QmlTestSetup)
#include "test_qml_ui.moc"
