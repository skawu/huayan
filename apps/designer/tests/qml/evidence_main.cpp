// AT-01 1920x1080 状态矩阵证据渲染：以 offscreen + 软件渲染加载 HyStateMatrixPage，
// 驱动真实事件（真实点击聚焦 / 悬停 / 鼠标按下 / 键盘 Space 按住）后分阶段抓取整窗 PNG。
// 因活动焦点与鼠标抓取互斥，分三个阶段分别产出证据：
//   阶段1 textfield：真实鼠标点击聚焦 HyTextField（focusTf）；
//   阶段2 main：focusBtn 焦点环 + hoverBtn 悬停 + pressBtn 鼠标按下；
//   阶段3 selpress：已选中 HyToolButton（selPressTool）键盘 Space 按住的按下反馈。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QFontDatabase>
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
#include <QKeyEvent>
#include <QFileInfo>
#include <QDebug>
#include <functional>

#ifndef DS_TEST_QML_DIR
#define DS_TEST_QML_DIR ""
#endif
#ifndef DS_DESIGN_SYSTEM_SRC
#define DS_DESIGN_SYSTEM_SRC ""
#endif

static QQuickItem *findItem(QQuickWindow *win, const QString &name)
{
    return win->findChild<QQuickItem *>(name);
}

static QPointF centerOf(QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2.0, item->height() / 2.0));
}

static void grabTo(QQuickWindow *win, const QString &out, std::function<void(bool)> done)
{
    auto grab = win->contentItem()->grabToImage();
    if (!grab) {
        qWarning() << "grabToImage 失败:" << out;
        done(false);
        return;
    }
    QObject::connect(grab.data(), &QQuickItemGrabResult::ready, [grab, out, done]() {
        const bool ok = grab->image().save(out);
        qInfo() << "状态矩阵证据已保存:" << out << "saved=" << ok;
        done(ok);
    });
}

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);

    // 离线/无 Qt 部署字体目录时，引导 QFontDatabase 加载系统字体（含 CJK），
    // 保证 offscreen 截图中文与 Latin 字符正确呈现；不修改主题字体。
    if (QFontDatabase::families().isEmpty()) {
        // Qt 6 行为：addApplicationFont 接受单文件，目录扫描需自行枚举 *.ttf/*.otf。
        const QString sysDir = QStringLiteral("C:/Windows/Fonts");
        QDir d(sysDir);
        if (d.exists()) {
            const QStringList filters = {"*.ttf", "*.otf", "*.ttc"};
            const auto files = d.entryInfoList(filters, QDir::Files | QDir::Readable);
            for (const QFileInfo &fi : files)
                QFontDatabase::addApplicationFont(fi.absoluteFilePath());
        }
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QLibraryInfo::path(QLibraryInfo::Qml2ImportsPath));
    engine.addImportPath("qrc:/");
    engine.addImportPath(QStringLiteral(DS_DESIGN_SYSTEM_SRC));

    const QString page = QStringLiteral(DS_TEST_QML_DIR) + "/HyStateMatrixPage.qml";
    engine.load(QUrl::fromLocalFile(page));
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "HyStateMatrixPage 加载失败";
        return 1;
    }
    QQuickWindow *win = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!win) {
        qCritical() << "根对象不是 QQuickWindow";
        return 1;
    }
    win->show();

    const QString mainOut = (argc > 1)
        ? QString::fromLocal8Bit(argv[1])
        : QDir::tempPath() + "/design-system-state-matrix.png";
    const QFileInfo fi(mainOut);
    const QString base = fi.absolutePath() + "/" + fi.completeBaseName();
    const QString tfOut = base + "-textfield." + fi.suffix();
    const QString spOut = base + "-selpressed." + fi.suffix();

    QTimer::singleShot(400, [&, mainOut, tfOut, spOut]() {
        // ── 阶段1：真实鼠标点击聚焦输入框 ──
        if (QQuickItem *tf = findItem(win, "focusTf")) {
            const QPointF p = centerOf(tf);
            QCoreApplication::postEvent(win,
                new QMouseEvent(QEvent::MouseButtonPress, p, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier));
            QCoreApplication::postEvent(win,
                new QMouseEvent(QEvent::MouseButtonRelease, p, Qt::LeftButton, Qt::NoButton, Qt::NoModifier));
        }
        QCoreApplication::processEvents();
        if (QQuickItem *tf = findItem(win, "focusTf"))
            qInfo() << "EVIDENCE focusTf.controlState =" << tf->property("controlState").toString();

        grabTo(win, tfOut, [&, mainOut, spOut](bool ok1) {
            if (!ok1) { app.exit(1); return; }
            // ── 阶段2：焦点环 + 悬停 + 鼠标按下 ──
            if (QQuickItem *b = findItem(win, "focusBtn"))
                b->forceActiveFocus();
            if (QQuickItem *h = findItem(win, "hoverBtn")) {
                const QPointF p = centerOf(h);
                QCoreApplication::postEvent(win,
                    new QMouseEvent(QEvent::MouseMove, p, Qt::NoButton, Qt::NoButton, Qt::NoModifier));
            }
            if (QQuickItem *p = findItem(win, "pressBtn")) {
                const QPointF pp = centerOf(p);
                QCoreApplication::postEvent(win,
                    new QMouseEvent(QEvent::MouseButtonPress, pp, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier));
            }
            QCoreApplication::processEvents();
            if (QQuickItem *b = findItem(win, "focusBtn"))
                qInfo() << "EVIDENCE focusBtn.controlState =" << b->property("controlState").toString();
            if (QQuickItem *h = findItem(win, "hoverBtn"))
                qInfo() << "EVIDENCE hoverBtn.controlState =" << h->property("controlState").toString();
            if (QQuickItem *p = findItem(win, "pressBtn"))
                qInfo() << "EVIDENCE pressBtn.controlState =" << p->property("controlState").toString();

            grabTo(win, mainOut, [&, spOut](bool ok2) {
                if (!ok2) { app.exit(1); return; }
                // ── 阶段3：已选中项键盘 Space 按住的按下反馈 ──
                if (QQuickItem *p = findItem(win, "pressBtn")) {
                    const QPointF pp = centerOf(p);
                    QCoreApplication::postEvent(win,
                        new QMouseEvent(QEvent::MouseButtonRelease, pp, Qt::LeftButton, Qt::NoButton, Qt::NoModifier));
                }
                if (QQuickItem *sp = findItem(win, "selPressTool")) {
                    sp->forceActiveFocus();
                    QCoreApplication::postEvent(win,
                        new QKeyEvent(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" ")));
                }
                QCoreApplication::processEvents();
                if (QQuickItem *sp = findItem(win, "selPressTool"))
                    qInfo() << "EVIDENCE selPressTool.controlState =" << sp->property("controlState").toString();

                grabTo(win, spOut, [&](bool ok3) {
                    app.exit(ok3 ? 0 : 1);
                });
            });
        });
    });

    return app.exec();
}
