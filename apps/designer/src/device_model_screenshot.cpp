#include <QGuiApplication>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QImage>
#include <QTimer>
#include <QDir>
#include <QDebug>
#include <QQuickItemGrabResult>

// Global state shared via QObject context
class ScreenshotController : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    QQuickWindow *window = nullptr;
    QQuickItem *rootItem = nullptr;
    QString outDirPath;
    int captureStep = 0;

    void start() {
        if (!rootItem || !window) {
            qCritical() << "No root or window set";
            QCoreApplication::quit();
            return;
        }
        outDirPath = "/home/hdzk/workspace/scada/huayan/.omo/evidence/visual-fidelity";
        QDir().mkpath(outDirPath);

        // Let the UI render first
        QTimer::singleShot(2000, this, &ScreenshotController::captureNext);
    }

    QQuickItem *findTabBar() {
        const auto all = rootItem->findChildren<QQuickItem *>();
        for (auto *it : all) {
            if (QString::fromLatin1(it->metaObject()->className()).contains(QStringLiteral("TabBar")))
                return it;
        }
        return nullptr;
    }

private Q_SLOTS:
    void captureNext() {
        static const char *names[] = {
            "task-23-device-model-full.png",
            "task-23-communication.png",
            "task-23-advanced.png",
            "task-23-basic-info.png"
        };

        if (captureStep >= 4) {
            qInfo() << "All screenshots done.";
            QCoreApplication::quit();
            return;
        }

        // Switch to the right tab before capture
        QQuickItem *tb = findTabBar();
        if (tb) {
            if (captureStep == 0 || captureStep == 3)
                tb->setProperty("currentIndex", 0);
            else if (captureStep == 1)
                tb->setProperty("currentIndex", 1);
            else if (captureStep == 2)
                tb->setProperty("currentIndex", 2);
        }

        // Wait for UI update
        QTimer::singleShot(600, this, [this]() {
            doCapture();
        });
    }

    void doCapture() {
        static const char *names[] = {
            "task-23-device-model-full.png",
            "task-23-communication.png",
            "task-23-advanced.png",
            "task-23-basic-info.png"
        };

        auto grab = window->contentItem()->grabToImage();
        connect(grab.data(), &QQuickItemGrabResult::ready, this, [this, grab, name = names[captureStep]]() {
            QImage img = grab->image();
            QString path = QDir(outDirPath).filePath(name);
            if (img.save(path))
                qInfo() << "Saved:" << path << "size:" << img.size();
            else
                qWarning() << "Failed to save:" << path;

            captureStep++;
            captureNext();
        });
    }
};

#include "device_model_screenshot.moc"

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);

    QQmlEngine engine;
    engine.addImportPath("/home/hdzk/workspace/scada/huayan/apps/designer/qml");

    QQmlComponent component(&engine,
        "/home/hdzk/workspace/scada/huayan/apps/designer/qml/components/DesignerDeviceModelPrototype.qml");
    if (component.isError()) {
        for (const auto &err : component.errors())
            qCritical() << "QML Error:" << err.toString();
        return 1;
    }

    QObject *obj = component.create();
    QQuickItem *rootItem = qobject_cast<QQuickItem *>(obj);
    if (!rootItem) {
        qCritical() << "Root is not a QQuickItem";
        return 1;
    }

    QQuickWindow window;
    window.resize(1440, 900);
    window.setColor(QColor("#FFFFFF"));
    rootItem->setParentItem(window.contentItem());
    rootItem->setSize(QSizeF(window.width(), window.height()));
    window.show();

    auto *ctrl = new ScreenshotController(&app);
    ctrl->window = &window;
    ctrl->rootItem = rootItem;
    ctrl->start();

    return app.exec();
}
