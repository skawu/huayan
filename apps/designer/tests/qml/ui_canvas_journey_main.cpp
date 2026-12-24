// #1177 I5：隔离 Qt 真实 UI 路径的画布用户任务。
// 工程/模型为测试夹具；下面的工具箱选取、放置、鼠标移动/缩放、属性、撤销、
// 保存与重开全部通过真实 QTest 鼠标/键盘命中生产 QML，不直接调 Controller 编辑接口。
#include "engineering_helpers.h"

#include <QKeyEvent>
#include <QQuickItem>
#include <QPointer>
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
QQuickItem* visualItemNamed(QQuickItem* root, const QString& name)
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = visualItemNamed(child, name)) return found;
    }
    return nullptr;
}
QVariantMap widgetById(QObject* canvas, const QString& id)
{
    for (const auto& v : widgets(canvas)) {
        const auto w = v.toMap();
        if (w.value(QStringLiteral("id")).toString() == id) return w;
    }
    return {};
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

    // 集成工作台默认保留画布空间，固定资产工具箱通过真实命令打开。
    eng::check(canvas && !canvas->property("toolboxVisible").toBool(),
               "workbench initially avoids duplicate asset dock");
    auto* toggleDock = visualItemNamed(window->contentItem(), QStringLiteral("canvasToggleAssetDock"));
    eng::check(toggleDock && toggleDock->isVisible(), "asset toolbox command visible");
    if (toggleDock) { click(window, toggleDock); QTest::qWait(200); }
    auto* toolbox = itemNamed(shell, QStringLiteral("canvasAssetToolbox"));
    auto* library = itemNamed(shell, QStringLiteral("canvasDockedLibrary"));
    const QVariantList assetComponents = library ? library->property("assetComponents").toList() : QVariantList();
    eng::check(toolbox && toolbox->isVisible() && library && !assetComponents.isEmpty(),
               "docked toolbox visible with real asset catalog at 1920x1080");

    // 精确定位真实资产卡片（云端提供 assetCard_<id>），核实尺寸/可见性后再点击。
    if (!canvas || !library || assetComponents.isEmpty()) return 1;
    const QString assetId = assetComponents.first().toMap().value(QStringLiteral("id")).toString();

    // 左栏资产视图：真实点击切换视图、点击资产进入 arm、Esc 取消不改变工程与选择。
    auto* assetsViewButton = visualItemNamed(window->contentItem(), QStringLiteral("contextView-assets"));
    eng::check(assetsViewButton && assetsViewButton->isVisible(),
               "context tree assets view switch is visible for real click");
    if (assetsViewButton) {
        click(window, assetsViewButton);
        QTest::qWait(120);
        auto* assetRow = visualItemNamed(window->contentItem(),
                                         QStringLiteral("assetTreeRow-") + assetId);
        eng::check(assetRow && assetRow->isVisible(),
                   "left-panel asset row visible after real view click");
        if (assetRow) {
            const QString selBeforeArm = shell->property("selectedObjectId").toString();
            const bool dirtyBeforeArm = shell->property("projectDirty").toBool();
            click(window, assetRow);
            QTest::qWait(220);
            const QVariant armed = canvas->property("armedAsset");
            eng::check(armed.toMap().value(QStringLiteral("assetId")).toString() == assetId,
                       "left-panel asset click arms the formal asset");
            eng::check(shell->property("selectedObjectId").toString() == selBeforeArm
                       && shell->property("projectDirty").toBool() == dirtyBeforeArm,
                       "left-panel arm keeps selection and dirty state");
            QTest::keyClick(window, Qt::Key_Escape);
            QTest::qWait(120);
            eng::check(canvas->property("armedAsset").toMap().isEmpty(),
                       "Esc cancels arm without creating an object");
        }
    }

    auto* list = visualItemNamed(library, QStringLiteral("assetComponentList"));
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
    const QString selectedBeforeArm = shell->property("selectedObjectId").toString();
    click(window, card);
    eng::check(shell->property("selectedObjectId").toString() == selectedBeforeArm,
               "arming asset does not create a temporary object or change selection");
    std::printf("UI-CANVAS-JOURNEY armed=%s\n", qPrintable(canvas->property("armedAsset").toString()));
    auto* dropZone = visualItemNamed(window->contentItem(), QStringLiteral("canvasDropZone"));
    eng::check(dropZone && dropZone->isVisible(), "canvas drop zone visible");
    if (dropZone) click(window, dropZone);
    QTest::qWait(350);
    QVariantList placed = widgets(canvas);
    eng::check(placed.size() == before + 1, "real toolbox click + canvas click places one widget");

    if (placed.size() != before + 1) return 1;
    const auto created = placed.last().toMap();
    eng::check(created.value(QStringLiteral("assetId")).toString() == assetId
               && created.value(QStringLiteral("fromAssetCatalog")).toBool()
               && !created.value(QStringLiteral("sourceVersion")).toString().isEmpty(),
               "placed widget carries formal catalog assetId/version/flag");
    const QString widgetId = created.value(QStringLiteral("id")).toString();
    const QString cardName = QStringLiteral("canvasWidget_") + widgetId;
    QPointer<QQuickItem> widgetCard;
    for (int i = 0; i < 20 && !widgetCard; ++i) {
        widgetCard = visualItemNamed(window->contentItem(), cardName);
        if (!widgetCard) QTest::qWait(50);
    }
    eng::check(widgetCard && widgetCard->width() > 1 && widgetCard->height() > 1,
               "newly placed widget has a real visible delegate by stable id");
    if (!widgetCard) return 1;
    auto* hit = visualItemNamed(widgetCard, QStringLiteral("widgetHitArea"));
    eng::check(hit != nullptr, "actual widget pointer hit area is visible");
    if (!hit) return 1;
    click(window, hit);
    widgetCard = visualItemNamed(window->contentItem(), cardName);
    hit = visualItemNamed(widgetCard, QStringLiteral("widgetHitArea"));
    if (!hit) return 1;
    drag(window, hit, QPointF(-65, -45));
    const auto moved = widgetById(canvas, widgetId);
    eng::check(moved.value(QStringLiteral("x")) != created.value(QStringLiteral("x"))
              || moved.value(QStringLiteral("y")) != created.value(QStringLiteral("y")),
              "pointer drag changes actual widget coordinates");
    widgetCard = visualItemNamed(window->contentItem(), cardName);
    if (!widgetCard) return 1;
    click(window, visualItemNamed(widgetCard, QStringLiteral("widgetHitArea")));
    widgetCard = visualItemNamed(window->contentItem(), cardName);
    auto* handle = visualItemNamed(widgetCard, QStringLiteral("widgetResizeHandle"));
    eng::check(handle != nullptr, "selected widget displays resize handles");
    if (!handle) return 1;
    drag(window, handle, QPointF(-25, -20));
    const auto resized = widgetById(canvas, widgetId);
    eng::check(resized.value(QStringLiteral("w")) != moved.value(QStringLiteral("w"))
              || resized.value(QStringLiteral("h")) != moved.value(QStringLiteral("h")),
              "pointer resize changes actual widget dimensions");
    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
    QTest::qWait(160);
    const auto undone = widgetById(canvas, widgetId);
    eng::check(undone.value(QStringLiteral("w")) == moved.value(QStringLiteral("w"))
              && undone.value(QStringLiteral("h")) == moved.value(QStringLiteral("h")),
              "keyboard undo restores preceding size");
    // 撤销重投影后重新选中同一图元，恢复统一选择上下文（真实点击命中层）。
    widgetCard = visualItemNamed(window->contentItem(), cardName);
    if (widgetCard) click(window, visualItemNamed(widgetCard, QStringLiteral("widgetHitArea")));
    QTest::qWait(150);
    // 真实检查器输入：点击标题字段、选中原文、键入新标题并回车提交。
    auto* inspector = visualItemNamed(window->contentItem(), QStringLiteral("globalInspector"));
    std::printf("UI-CANVAS-JOURNEY inspector=%p expanded=%d selected=%s\n", static_cast<void*>(inspector),
        shell->property("inspectorExpanded").toBool() ? 1 : 0,
        qPrintable(shell->property("selectedObjectId").toString()));
    auto* labelField = inspector ? qobject_cast<QQuickItem*>(inspector->findChild<QObject*>(QStringLiteral("inspLabel"))) : nullptr;
    if (!labelField) labelField = visualItemNamed(window->contentItem(), QStringLiteral("inspLabel"));
    eng::check(labelField && labelField->isVisible(), "inspector label field visible for selected widget");
    const QString newLabel = QStringLiteral("UI 输送段");
    if (labelField) {
        click(window, labelField);
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Delete);
        for (const QChar& ch : newLabel) {
            QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyPress,
                Qt::Key_unknown, Qt::NoModifier, QString(ch)));
            QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyRelease,
                Qt::Key_unknown, Qt::NoModifier, QString(ch)));
            QCoreApplication::processEvents();
        }
        QTest::qWait(80);
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(220);
    }
    const auto labeled = widgetById(canvas, widgetId);
    eng::check(labeled.value(QStringLiteral("label")).toString() == newLabel,
               "real inspector typing edits the selected widget label");

    auto* save = visualItemNamed(window->contentItem(), QStringLiteral("topbar-save"));
    eng::check(click(window, save), "actual top-bar save button clicked");
    QTest::qWait(200);
    eng::check(!shell->property("projectDirty").toBool(), "save clears dirty only on success");
    ProjectDocumentController reopened;
    const auto doc = reopened.loadProject(path);
    bool persisted = false;
    for (const auto& page : doc.value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList()) {
        for (const auto& item : page.toMap().value(QStringLiteral("items")).toList()) {
            const auto v = item.toMap();
            if (v.value(QStringLiteral("id")).toString() == widgetId) {
                persisted = v.value(QStringLiteral("x")).toDouble() == undone.value(QStringLiteral("x")).toDouble()
                         && v.value(QStringLiteral("y")).toDouble() == undone.value(QStringLiteral("y")).toDouble()
                         && v.value(QStringLiteral("width")).toDouble() == undone.value(QStringLiteral("w")).toDouble()
                         && v.value(QStringLiteral("height")).toDouble() == undone.value(QStringLiteral("h")).toDouble();
            }
        }
    }
    eng::check(persisted, "independent disk read preserves pointer-edited widget geometry");

    // 两页闭环：Shell 新增画面命令 → 第二页存在 → 切回第一页仍保留原图元与标题。
    QMetaObject::invokeMethod(shell, "requestCreateScreen");
    QTest::qWait(600);
    QObject* twoPageCanvas = canvasOf(shell);
    const int pageCount = twoPageCanvas ? twoPageCanvas->property("pageModel").toList().size() : 0;
    eng::check(pageCount == 2, "UI create-screen command adds a second real page");
    if (twoPageCanvas) QMetaObject::invokeMethod(twoPageCanvas, "applyPageIndex",
                                                  Q_ARG(QVariant, QVariant(0)));
    QTest::qWait(500);
    twoPageCanvas = canvasOf(shell);
    const auto firstPageWidget = widgetById(twoPageCanvas, widgetId);
    eng::check(firstPageWidget.value(QStringLiteral("label")).toString() == newLabel
               && firstPageWidget.value(QStringLiteral("w")).toDouble() == undone.value(QStringLiteral("w")).toDouble(),
               "switching back to first page keeps widget label and geometry");
    auto* save2 = visualItemNamed(window->contentItem(), QStringLiteral("topbar-save"));
    if (save2) click(window, save2);
    QTest::qWait(250);
    ProjectDocumentController reopened2;
    const auto doc2 = reopened2.loadProject(path);
    const auto pages2 = doc2.value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList();
    eng::check(pages2.size() == 2, "independent disk read keeps both pages after save");

    // 宽窄窗口：缩小到常见小屏后，保存入口、画布落位区与左栏视图切换仍可见且在窗口内。
    const int compactSizes[][2] = {{1366, 768}, {1280, 720}};
    for (const auto& size : compactSizes) {
        window->resize(size[0], size[1]);
        QTest::qWait(240);
        auto* saveAtSize = visualItemNamed(window->contentItem(), QStringLiteral("topbar-save"));
        auto* dropAtSize = visualItemNamed(window->contentItem(), QStringLiteral("canvasDropZone"));
        auto* viewAtSize = visualItemNamed(window->contentItem(), QStringLiteral("contextView-resources"));
        const QString label = QStringLiteral("%1x%2").arg(size[0]).arg(size[1]);
        eng::check(saveAtSize && dropAtSize && viewAtSize,
                   qPrintable(QStringLiteral("key workbench regions stay visible at ") + label));
        auto withinWindow = [window](QQuickItem* item) {
            if (!item) return false;
            const QRectF r = item->mapRectToItem(window->contentItem(),
                QRectF(0, 0, item->width(), item->height()));
            return r.left() >= -1 && r.top() >= -1
                && r.right() <= window->width() + 1 && r.bottom() <= window->height() + 1;
        };
        // 画布落位区在 Flickable 内容坐标内，其映射矩形会超出视口；只对窗口层控件断言边界。
        eng::check(withinWindow(saveAtSize) && withinWindow(viewAtSize),
                   qPrintable(QStringLiteral("shell controls stay within window bounds at ") + label));
    }
    window->resize(1920, 1080);
    QTest::qWait(120);

    // This is an isolated Qt pointer journey, not a headed Windows acceptance.
    // Real desktop drag/drop remains separate.

    std::printf(eng::g_failures == 0 ? "UI-CANVAS-JOURNEY PASS\n" : "UI-CANVAS-JOURNEY FAIL (%d)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
