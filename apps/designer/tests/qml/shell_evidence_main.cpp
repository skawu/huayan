#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QSGRendererInterface>
#include <QSize>
#include <QTimer>
#include <QUrl>

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QGuiApplication app(argc, argv);

    const QString output = argc > 1
        ? QString::fromLocal8Bit(argv[1])
        : QDir::tempPath() + QStringLiteral("/designer-at02-shell-1920x1080.png");
    QDir().mkpath(QFileInfo(output).absolutePath());

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.load(QUrl(QStringLiteral("qrc:/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window == nullptr) {
        return 1;
    }
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();

    QTimer::singleShot(500, [window, output, &app]() {
        const auto grab = window->contentItem()->grabToImage(QSize(1920, 1080));
        if (!grab) {
            app.exit(1);
            return;
        }
        QObject::connect(grab.data(), &QQuickItemGrabResult::ready, [grab, output, &app]() {
            const QImage image = grab->image();
            const bool validSize = image.size() == QSize(1920, 1080);
            const bool saved = validSize && image.save(output, "PNG");
            app.exit(saved ? 0 : 1);
        });
    });

    return app.exec();
}
