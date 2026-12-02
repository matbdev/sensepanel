#include "app/AppController.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

Q_IMPORT_QML_PLUGIN(SensePanelPlugin)

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SensePanel"));
    app.setApplicationVersion(QStringLiteral(SENSEPANEL_VERSION));
    app.setOrganizationName(QStringLiteral("SensePanel"));
    app.setDesktopFileName(QStringLiteral(SENSEPANEL_APP_ID));
    app.setWindowIcon(QIcon(QStringLiteral(":/SensePanel/assets/icons/sensepanel.svg")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("SensePanel — Linux desktop utility for DualSense controllers"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption demoOpt(QStringLiteral("demo"), QStringLiteral("Start in isolated demo mode (synthetic data, no hardware writes)."));
    QCommandLineOption noTrayOpt(QStringLiteral("no-tray"), QStringLiteral("Disable system tray integration."));
    QCommandLineOption storageOpt(QStringLiteral("storage-dir"), QStringLiteral("Override local config/data directory."), QStringLiteral("dir"));
    QCommandLineOption captureDirOpt(QStringLiteral("capture-screenshots"), QStringLiteral("Render actual UI pages to PNGs in directory and exit."), QStringLiteral("dir"));
    QCommandLineOption themeOpt(QStringLiteral("theme"), QStringLiteral("Force theme override (dark|light) for capture."), QStringLiteral("mode"));
    QCommandLineOption sizeOpt(QStringLiteral("window-size"), QStringLiteral("Override initial window size WxH."), QStringLiteral("WxH"));
    QCommandLineOption pageOpt(QStringLiteral("page"), QStringLiteral("Initial route name (overview|lighting|triggers|audio|haptics|input|profiles|diagnostics|preferences)."), QStringLiteral("route"));

    parser.addOptions({demoOpt, noTrayOpt, storageOpt, captureDirOpt, themeOpt, sizeOpt, pageOpt});
    parser.process(app);

    sensepanel::AppController::Options opts;
    opts.startInDemo = parser.isSet(demoOpt);
    opts.enableTray = !parser.isSet(noTrayOpt) && !parser.isSet(captureDirOpt);
    opts.enablePlatformDaemons = !parser.isSet(captureDirOpt);
    opts.storageOverrideDir = parser.value(storageOpt);

    sensepanel::AppController controller(opts);

    if (parser.isSet(themeOpt)) {
        auto* settings = qobject_cast<sensepanel::AppSettings*>(controller.settingsObject());
        if (settings) settings->setThemeMode(parser.value(themeOpt));
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral(":/"));
    engine.setInitialProperties({{QStringLiteral("appController"), QVariant::fromValue(&controller)}});

    const QUrl url(QStringLiteral("qrc:/SensePanel/qml/App.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // Re-translate QML dynamically whenever language changes
    QObject::connect(&controller, &sensepanel::AppController::languageChanged, &engine, [&engine]() {
        engine.retranslate();
    });

    engine.load(url);
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (window) {
        if (parser.isSet(sizeOpt)) {
            const QStringList parts = parser.value(sizeOpt).split(QChar('x'));
            if (parts.size() == 2) {
                window->resize(parts[0].toInt(), parts[1].toInt());
            }
        }
        if (parser.isSet(pageOpt)) {
            window->setProperty("activeRoute", parser.value(pageOpt));
        }
    }

    controller.startInitialDiscovery();

    // Automated real-render screenshot capture mode for visual quality gates
    if (parser.isSet(captureDirOpt) && window) {
        const QString outDir = parser.value(captureDirOpt);
        QDir().mkpath(outDir);
        const QString themeTag = controller.isDarkTheme() ? QStringLiteral("dark") : QStringLiteral("light");
        const QString sizeTag = QStringLiteral("%1x%2").arg(window->width()).arg(window->height());
        const QStringList routes = parser.isSet(pageOpt)
            ? QStringList{parser.value(pageOpt)}
            : QStringList{QStringLiteral("overview"), QStringLiteral("lighting"), QStringLiteral("triggers"),
                          QStringLiteral("profiles"), QStringLiteral("input")};

        auto idx = std::make_shared<int>(0);
        auto* stepTimer = new QTimer(&app);
        stepTimer->setInterval(450);
        QObject::connect(stepTimer, &QTimer::timeout, &app, [&, window, outDir, themeTag, sizeTag, routes, idx, stepTimer]() {
            if (*idx >= routes.size()) {
                stepTimer->stop();
                app.quit();
                return;
            }
            const QString route = routes[*idx];
            window->setProperty("activeRoute", route);
            if (route == QStringLiteral("input") && controller.demoMode()) {
                controller.openInputDevice(0, true);
            }
            QTimer::singleShot(250, &app, [window, outDir, themeTag, sizeTag, route, idx, routes, &app]() {
                const QImage img = window->grabWindow();
                if (!img.isNull()) {
                    const QString fileName = QStringLiteral("%1_%2_%3.png").arg(route, themeTag, sizeTag);
                    img.save(QDir(outDir).filePath(fileName));
                }
                ++(*idx);
                if (*idx >= routes.size()) {
                    app.quit();
                }
            });
        });
        QTimer::singleShot(600, stepTimer, [stepTimer]() { stepTimer->start(); });
    }

    return app.exec();
}
