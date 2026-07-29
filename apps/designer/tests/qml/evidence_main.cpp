// AT-01 1920x1080 状态矩阵证据渲染：以 offscreen + 软件渲染加载 StateMatrixPage，
// 驱动真实事件（聚焦 / 悬停 / 按下）后抓取整窗为 PNG。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQmlApplicationEngine>
#include <QLibraryInfo>
#include <QTimer>
#include <QUrl>
#include <QDir>
#include <QImage>
#include <QPointF>
#include <QMouseEvent>
#include <QDebug>

#ifndef DS_TEST_QML_DIR
#define DS_TEST_QML_DIR ""
#endif
#ifndef DS_DESIGN_SYSTEM_SRC
#define DS_DESIGN_SYSTEM_SRC ""
#endif

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QLibraryInfo::path(QLibraryInfo::Qml2ImportsPath));
    engine.addImportPath("qrc:/");
    engine.addImportPath(QStringLiteral(DS_DESIGN_SYSTEM_SRC));

    const QString page = QStringLiteral(DS_TEST_QML_DIR) + "/StateMatrixPage.qml";
    engine.load(QUrl::fromLocalFile(page));
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "StateMatrixPage 加载失败";
        return 1;
    }
    QQuickWindow *win = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!win) {
        qCritical() << "根对象不是 QQuickWindow";
        return 1;
    }
    win->show();

    QTimer::singleShot(400, [&]() {
        auto find = [&](const QString &name) -> QQuickItem * {
            return win->findChild<QQuickItem *>(name);
        };
        if (QQuickItem *b = find("focusBtn"))
            b->forceActiveFocus();
        if (QQuickItem *h = find("hoverBtn")) {
            const QPointF p = h->mapToScene(QPointF(h->width() / 2.0, h->height() / 2.0));
            QCoreApplication::postEvent(win,
                new QMouseEvent(QEvent::MouseMove, p, Qt::NoButton, Qt::NoButton, Qt::NoModifier));
        }
        if (QQuickItem *p = find("pressBtn")) {
            const QPointF pp = p->mapToScene(QPointF(p->width() / 2.0, p->height() / 2.0));
            QCoreApplication::postEvent(win,
                new QMouseEvent(QEvent::MouseButtonPress, pp, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier));
        }
        QCoreApplication::processEvents();

        if (QQuickItem *b = find("focusBtn"))
            qInfo() << "EVIDENCE focusBtn.controlState =" << b->property("controlState").toString();
        if (QQuickItem *h = find("hoverBtn"))
            qInfo() << "EVIDENCE hoverBtn.controlState =" << h->property("controlState").toString();
        if (QQuickItem *p = find("pressBtn"))
            qInfo() << "EVIDENCE pressBtn.controlState =" << p->property("controlState").toString();

        QTimer::singleShot(500, [&]() {
            auto grab = win->contentItem()->grabToImage();
            if (!grab) {
                qWarning() << "grabToImage 失败";
                app.exit(1);
                return;
            }
            QObject::connect(grab.data(), &QQuickItemGrabResult::ready,
                [grab, &app, argc, argv]() {
                    const QString out = (argc > 1)
                        ? QString::fromLocal8Bit(argv[1])
                        : QDir::tempPath() + "/design-system-state-matrix.png";
                    const bool ok = grab->image().save(out);
                    qInfo() << "状态矩阵证据已保存:" << out << "saved=" << ok;
                    app.quit();
                });
        });
    });

    return app.exec();
}
