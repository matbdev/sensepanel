#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SensePanel"));
    app.setApplicationVersion(QStringLiteral(SENSEPANEL_VERSION));
    app.setOrganizationName(QStringLiteral("SensePanel"));
    app.setDesktopFileName(QStringLiteral(SENSEPANEL_APP_ID));
    app.setWindowIcon(QIcon(QStringLiteral(":/SensePanel/assets/icons/sensepanel.svg")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    const QUrl url(QStringLiteral("qrc:/SensePanel/qml/App.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
