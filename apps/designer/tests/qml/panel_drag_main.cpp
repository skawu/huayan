// 面板拖宽真实合成鼠标验证（#1177 负责人复核 7122846712）：
// 不以截图代替拖动实测；用 QTest 合成 press/move/release，断言 contextTreeWidth /
// inspectorWidth 真实改变并受窄屏/宽屏上下限钳制。mapToItem 目标须为 contentItem（Item）。
#include "engineering_helpers.h"
#include <QMetaObject>
#include <QQuickItem>

static QQuickItem* findItem(QObject* root, const QString& name)
{
    return root ? root->findChild<QQuickItem*>(name) : nullptr;
}

static bool dragHandle(QQuickWindow* window, QQuickItem* handle, int dx)
{
    if (!handle || !handle->isVisible()) return false;
    const QPointF c = handle->mapToItem(window->contentItem(),
        QPointF(handle->width() / 2, handle->height() / 2));
    const QPoint from = c.toPoint();
    const QPoint to = from + QPoint(dx, 0);
    QTest::mouseMove(window, from);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from);
    for (int i = 1; i <= 5; ++i) {
        QTest::mouseMove(window, from + QPoint(dx * i / 5, 0));
        QTest::qWait(20);
    }
    QTest::mouseMove(window, to);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, to);
    QTest::qWait(80);
    Q_UNUSED(c);
    return true;
}

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(250);

    // 打开工程让资源树/检查器可见。
    const QString project = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    eng::invokeBool(window, "openProjectAt", QVariant(project));
    QTest::qWait(150);
    eng::activateP11(window);
    QTest::qWait(150);
    // 检查器按产品规则只在有选中对象时出现；拖拽测试先真实选中一个图元。
    QObject* canvas = eng::canvasItem(window);
    const QVariantList widgets = eng::canvasWidgets(window);
    if (canvas && !widgets.isEmpty()) {
        canvas->setProperty("selectedWidgetIndex", QVariant(0));
        QMetaObject::invokeMethod(canvas, "applyWidgetSelection");
        QTest::qWait(80);
    }

    const int treeBefore = window->property("contextTreeWidth").toInt();
    QQuickItem* treeHandle = findItem(window, QStringLiteral("contextTreeResizeHandle"));
    const bool treeDragged = dragHandle(window, treeHandle, 60);
    const int treeAfter = window->property("contextTreeWidth").toInt();
    eng::check(treeDragged && treeAfter > treeBefore,
        QStringLiteral("resource tree drag widens panel: %1 -> %2").arg(treeBefore).arg(treeAfter)
            .toLocal8Bit().constData());

    // 大幅右拖必须被上限钳制（<=360）。
    dragHandle(window, treeHandle, 500);
    const int treeClamped = window->property("contextTreeWidth").toInt();
    eng::check(treeClamped <= 360, "resource tree width clamped to max 360");

    // 检查器手柄反向拖宽（向左拖 => 检查器变宽）。
    const int inspBefore = window->property("inspectorWidth").toInt();
    QQuickItem* inspHandle = findItem(window, QStringLiteral("inspectorResizeHandle"));
    const bool inspDragged = dragHandle(window, inspHandle, -50);
    const int inspAfter = window->property("inspectorWidth").toInt();
    eng::check(inspDragged && inspAfter > inspBefore,
        QStringLiteral("inspector drag widens panel: %1 -> %2").arg(inspBefore).arg(inspAfter)
            .toLocal8Bit().constData());

    std::printf("PANEL-DRAG %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
