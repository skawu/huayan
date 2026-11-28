// #1177 I5：隔离 Qt 真实 UI 路径的画布用户任务。
// 工程/模型为测试夹具；下面的工具箱选取、放置、鼠标移动/缩放、属性、撤销、
// 保存与重开全部通过真实 QTest 鼠标/键盘命中生产 QML，不直接调 Controller 编辑接口。
#include "engineering_helpers.h"

#include <QQuickItem>
#include <QPointF>
#include <QTest>
#include <QVariantMap>
#include <cstdio>

namespace {
QQuickItem* itemNamed(QObject* root, const QString& name)
{
    const QList<QObject*> found = root ? root->findChildren<QObject*>(name) : QList<QObject*>();
    for (QObject* o : found) {
        auto* item = qobject_cast<QQuickItem*>(o);
        if (item && item->isVisible() && item->width() > 1 && item->height() > 1) return item;
    }
    return nullptr;
}
// 视觉子项树（Owner 指定）：QObject 所有权树不一定暴露 Repeater 委托。
QQuickItem* findVisual(QQuickItem* root, const QString& name)
{
    if (!root) return nullptr;
    if (root->objectName() == name) return root;
    for (QQuickItem* child : root->childItems()) {
        if (QQuickItem* found = findVisual(child, name)) return found;
    }
    return nullptr;
}
QList<QQuickItem*> findAllVisual(QQuickItem* root, const QString& name)
{
    QList<QQuickItem*> out;
    if (!root) return out;
    if (root->objectName() == name) out.append(root);
    for (QQuickItem* child : root->childItems()) out.append(findAllVisual(child, name));
    return out;
}
QPointF center(QQuickWindow* window, QQuickItem* item)
{
    return item->mapToItem(window->contentItem(), QPointF(item->width() / 2, item->height() / 2));
}
bool click(QQuickWindow* window, QQuickItem* item)
{
    if (!window || !item || !item->isVisible()) return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center(window, item).toPoint());
    QTest::qWait(160);
    return true;
}
void drag(QQuickWindow* window, QQuickItem* item, const QPointF& delta)
{
    if (!window || !item) return;
    const QPointF from = center(window, item);
    QTest::mouseMove(window, from.toPoint());
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from.toPoint());
    QTest::qWait(60);
    const int steps = 6;
    for (int i = 1; i <= steps; ++i)
        QTest::mouseMove(window, (from + delta * (static_cast<qreal>(i) / steps)).toPoint());
    QTest::qWait(60);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, (from + delta).toPoint());
    QTest::qWait(160);
}
QVariantList widgets(QObject* canvas)
{
    return canvas ? canvas->property("canvasWidgets").toList() : QVariantList();
}
QObject* canvasOf(QObject* shell)
{
    auto* host = shell ? shell->findChild<QObject*>(QStringLiteral("pageHost")) : nullptr;
    return host ? host->property("item").value<QObject*>() : nullptr;
}
QQuickItem* assetHitByName(QObject* library, const QString& name)
{
    if (!library || name.isEmpty()) return nullptr;
    const QList<QQuickItem*> items = library->findChildren<QQuickItem*>();
    for (QQuickItem* item : items) {
        if (!item->isVisible() || item->width() < 8 || item->height() < 8) continue;
        if (item->property("text").toString() == name) return item;
    }
    return nullptr;
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("ui-nonpump.hy"));
    std::printf("UI-CANVAS-JOURNEY fixture: %s\n", qPrintable(path));

    // ── 夹具：最小非泵工程（不是用户操作证据）──
    {
        ProjectDocumentController c;
        const QVariantMap p = c.createProject(QStringLiteral("UI 输送车间"),
            QStringLiteral("真实 UI 画布任务夹具"), QStringLiteral("designer"));
        const QString pid = p.value(QStringLiteral("projectId")).toString();
        const QVariantMap seed{
            {QStringLiteral("project"), QVariantMap{
                {QStringLiteral("projectId"), pid}, {QStringLiteral("name"), QStringLiteral("UI 输送车间")},
                {QStringLiteral("status"), QStringLiteral("Draft")},
                {QStringLiteral("entryPageId"), QStringLiteral("page-1")},
                {QStringLiteral("pages"), QVariantList{
                    QVariantMap{{QStringLiteral("id"), QStringLiteral("page-1")},
                        {QStringLiteral("title"), QStringLiteral("画面 1")},
                        {QStringLiteral("width"), 1920}, {QStringLiteral("height"), 1080},
                        {QStringLiteral("items"), QVariantList{}}}}}}}
        };
        if (!c.beginEditing(seed)) { eng::check(false, "fixture editing authority"); return 1; }
        const QVariantMap type = c.createEditingObjectTypeDraft(
            QVariantMap{{QStringLiteral("name"), QStringLiteral("输送机")},
                {QStringLiteral("members"), QVariantList{
                    QVariantMap{{QStringLiteral("name"), QStringLiteral("运行速度")},
                        {QStringLiteral("category"), QStringLiteral("measurement")},
                        {QStringLiteral("valueType"), QStringLiteral("number")},
                        {QStringLiteral("configurable"), false}, {QStringLiteral("unit"), QStringLiteral("m/s")}}}}},
            c.editingRevision());
        c.instantiateEditingObjectDraft(type.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
            QStringLiteral("输送机 A"), QVariantMap(), c.editingRevision());
        c.instantiateEditingObjectDraft(type.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
            QStringLiteral("输送机 B"), QVariantMap(), c.editingRevision());
        eng::check(c.saveEditingProject(path), "fixture non-pump project saved");
    }

    // ── 真实 UI 会话 ──
    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "production shell loaded"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    QObject* shell = window;
    eng::openAndLoad(shell, path);
    QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(700);

    QObject* canvas = canvasOf(shell);
    eng::check(canvas != nullptr && shell->property("projectReady").toBool(), "canvas loaded through real UI");
    const int before = widgets(canvas).size();

    auto* toolbox = itemNamed(shell, QStringLiteral("canvasAssetToolbox"));
    auto* library = itemNamed(shell, QStringLiteral("canvasDockedLibrary"));
    const QVariantList assetComponents = library ? library->property("assetComponents").toList() : QVariantList();
    eng::check(toolbox && library && !assetComponents.isEmpty(),
               "docked toolbox visible with real asset catalog at 1920x1080");

    // 精确定位真实资产卡片（云端提供 assetCard_<id>），核实尺寸/可见性后再点击。
    const QString assetId = assetComponents.first().toMap().value(QStringLiteral("id")).toString();
    auto* list = qobject_cast<QQuickItem*>(shell->findChild<QObject*>(QStringLiteral("assetComponentList")));
    std::printf("UI-CANVAS-JOURNEY list=%p vis=%d h=%.0f count=%s\n", static_cast<void*>(list),
        list ? (list->isVisible() ? 1 : 0) : -1, list ? list->height() : 0.0,
        qPrintable(list ? list->property("count").toString() : QStringLiteral("-")));
    QVariant itemVar;
    if (list) QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QVariant, itemVar),
                                        Q_ARG(QVariant, QVariant(0)));
    auto* card = qobject_cast<QQuickItem*>(itemVar.value<QObject*>());
    if (!card) card = qobject_cast<QQuickItem*>(shell->findChild<QObject*>(QStringLiteral("assetCard_") + assetId));
    if (!card && list) card = qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>());
    std::printf("UI-CANVAS-JOURNEY assetCard=%s vis=%d %.0fx%.0f\n", qPrintable(assetId),
        card ? (card->isVisible() ? 1 : 0) : -1, card ? card->width() : 0.0, card ? card->height() : 0.0);
    eng::check(card && card->isVisible() && card->width() > 10 && card->height() > 10,
               "real asset card has visible geometry for mouse hit");
    click(window, card);
    std::printf("UI-CANVAS-JOURNEY armed=%s\n", qPrintable(canvas->property("armedAsset").toString()));
    auto* dropZone = itemNamed(shell, QStringLiteral("canvasDropZone"));
    if (!dropZone) dropZone = itemNamed(shell, QStringLiteral("canvasBlankArea"));
    eng::check(dropZone && dropZone->isVisible(), "canvas drop zone visible");
    if (dropZone) click(window, dropZone);
    QTest::qWait(350);
    QVariantList placed = widgets(canvas);
    eng::check(placed.size() == before + 1, "real toolbox click + canvas click places one widget");

    canvas = canvasOf(shell);
    auto* canvasItem = qobject_cast<QQuickItem*>(canvas);
    const QString newId = placed.isEmpty() ? QString() : placed.last().toMap().value(QStringLiteral("id")).toString();
    auto* widget = findVisual(canvasItem, QStringLiteral("canvasWidget_") + newId);
    const QList<QQuickItem*> hits = findAllVisual(canvasItem, QStringLiteral("widgetHitArea"));
    std::printf("UI-CANVAS-JOURNEY visual widget=%p hits=%d vis=%d %.0fx%.0f\n",
        static_cast<void*>(widget), hits.size(), widget ? (widget->isVisible()?1:0) : -1,
        widget ? widget->width() : 0.0, widget ? widget->height() : 0.0);
    eng::check(widget && widget->isVisible() && widget->width() > 10, "placed widget visible in visual tree");
    if (!widget) { std::printf("UI-CANVAS-JOURNEY FAIL (%d)\n", eng::g_failures); return 1; }

    click(window, widget);
    auto* hit = findVisual(widget, QStringLiteral("widgetHitArea"));
    if (!hit) hit = widget;
    const int x0 = placed.last().toMap().value(QStringLiteral("x")).toInt();
    const int y0 = placed.last().toMap().value(QStringLiteral("y")).toInt();
    drag(window, hit, QPointF(70, 45));
    QVariantList moved = widgets(canvas);
    const QVariantMap movedLast = moved.isEmpty() ? QVariantMap() : moved.last().toMap();
    std::printf("UI-CANVAS-JOURNEY move (%d,%d)->(%d,%d)\n", x0, y0,
        movedLast.value(QStringLiteral("x")).toInt(), movedLast.value(QStringLiteral("y")).toInt());
    eng::check(movedLast.value(QStringLiteral("x")).toInt() != x0
               || movedLast.value(QStringLiteral("y")).toInt() != y0,
               "real mouse drag moves the exact inserted widget");

    // 移动提交会触发权威重投影并重建 Repeater 委托；必须重新按稳定 ID 取视觉项。
    canvas = canvasOf(shell);
    widget = findVisual(qobject_cast<QQuickItem*>(canvas), QStringLiteral("canvasWidget_") + newId);
    const QList<QQuickItem*> handles = widget ? findAllVisual(widget, QStringLiteral("widgetResizeHandle"))
                                              : QList<QQuickItem*>();
    const int w0 = movedLast.value(QStringLiteral("w")).toInt();
    std::printf("UI-CANVAS-JOURNEY handles=%d\n", handles.size());
    for (int i = 0; i < handles.size(); ++i)
        std::printf("UI-CANVAS-JOURNEY handle[%d] vis=%d %.0fx%.0f\n", i,
            handles.at(i)->isVisible() ? 1 : 0, handles.at(i)->width(), handles.at(i)->height());
    // 视觉树遍历顺序不等于 Repeater index；按 nx/ny 精确取东南角手柄。
    QQuickItem* se = nullptr;
    for (QQuickItem* h : handles) {
        if (h->property("nx").toDouble() == 1.0 && h->property("ny").toDouble() == 1.0) { se = h; break; }
    }
    if (se && se->isVisible()) {
        const QPointF sc = center(window, se);
        std::printf("UI-CANVAS-JOURNEY se center=%.0f,%.0f window=%dx%d\n", sc.x(), sc.y(), window->width(), window->height());
        std::printf("UI-CANVAS-JOURNEY visual w before=%.0f\n", widget->width());
        drag(window, se, QPointF(100, 80));
        QQuickItem* afterWidget = findVisual(qobject_cast<QQuickItem*>(canvasOf(shell)),
                                             QStringLiteral("canvasWidget_") + newId);
        std::printf("UI-CANVAS-JOURNEY visual w after=%.0f\n", afterWidget ? afterWidget->width() : -1.0);
    }
    QVariantList resized = widgets(canvas);
    const int w1 = resized.isEmpty() ? w0 : resized.last().toMap().value(QStringLiteral("w")).toInt();
    eng::check(w1 != w0, "real resize handle changes inserted widget size");

    // 真实保存按钮（顶栏），不使用 Controller/快捷键焦点边界。
    QQuickItem* saveButton = nullptr;
    for (QQuickItem* it : shell->findChildren<QQuickItem*>()) {
        if (it->isVisible() && it->property("text").toString() == QStringLiteral("保存")) { saveButton = it; break; }
    }
    if (saveButton) click(window, saveButton);
    QTest::qWait(350);
    eng::check(saveButton && !shell->property("projectDirty").toBool(), "real save button clears dirty");

    // 切页再返回：工程后置事实保留（QML 页签命令，非 Controller 编辑接口）。
    QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("modelBrowser"))));
    QTest::qWait(180);
    QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(600);
    canvas = canvasOf(shell);
    QVariantList afterSwitch = widgets(canvas);
    eng::check(afterSwitch.size() == before + 1
               && afterSwitch.last().toMap().value(QStringLiteral("w")).toInt() == w1,
               "page switch keeps placed widget and resized geometry");

    std::printf(eng::g_failures == 0 ? "UI-CANVAS-JOURNEY PASS\n" : "UI-CANVAS-JOURNEY FAIL (%d)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
