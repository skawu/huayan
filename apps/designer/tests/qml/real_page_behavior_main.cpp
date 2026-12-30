// 真实页面行为探针（#1177 / HY-UX-DES-002）
//
// 目的：为页面注册表中 maturity: real 的每一页提供"运行时读写工程事实"的证据，
// 使成熟度声明由行为证明，而不是人工清单。本测试不校验渲染像素，只校验
// 「该页确实消费/产出 ProjectDocumentController（或壳级工程事实）」。
//
// 每页探针（PROBE(Pxx) 标记由一致性门禁解析，禁止只改注册表不补探针）：
//   welcome 最近工程列表来自 controller.listProjects
//   modelBrowser 模型浏览器：objects 来自四类工业业务对象权威投影（样例可为空）
//   modelDefinition 模型定义编辑器：saveUserComponentType 后 types +1（写→读闭环）
//   modelInstances 实例配置：读取画布实例快照（canvas 写入后 instances>=1）
//   canvas 画布：经真实交互路径（library 双击 → 壳插入）后 canvasWidgets>=1，
//               buildItemsFromCanvas 与之一致
//   library 组件库：allWidgets 来自控制器资产目录（非空），双击真实插入
//   bindings 绑定：提交绑定后壳 objectBindings[选中对象] 非空
//   validation 校验：注入悬空绑定后 validationErrors 非空
//   tags 新建点位：写入工程事实→校验可见→保存→重开仍在（原型页局部探针）
//   publish 工程副本导出：真实文件 + 真实 SHA-256 + 未保存修改时拒绝（原型页局部探针）

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {

int g_failures = 0;

void check(bool ok, const QString& what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", qPrintable(what));
    if (!ok)
        ++g_failures;
}

void spin(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

QObject* pageItem(QObject* window)
{
    QObject* host = window ? window->findChild<QObject*>(QStringLiteral("pageHost")) : nullptr;
    return host ? host->property("item").value<QObject*>() : nullptr;
}

bool gotoPage(QObject* window, const QString& id)
{
    const bool invoked = QMetaObject::invokeMethod(
        window, "activatePage", Q_ARG(QVariant, QVariant(id)));
    for (int i = 0; i < 40; ++i) {
        if (window->property("activePageId").toString() == id && pageItem(window) != nullptr)
            return invoked;
        spin(40);
    }
    return false;
}

int listLen(QObject* obj, const char* prop)
{
    return obj ? obj->property(prop).value<QVariantList>().size() : -1;
}

// 向窗口发送真实按键事件（经 QQuickWindow 转发给 activeFocusItem），
// 用于验证快捷键路径，而不是绕过 UI 直接调用 undo()/removeSelectedWidgets()。
void sendKey(QObject* window, int key, Qt::KeyboardModifiers mods)
{
    if (!window) return;
    QKeyEvent press(QEvent::KeyPress, key, mods);
    QKeyEvent release(QEvent::KeyRelease, key, mods);
    QCoreApplication::sendEvent(window, &press);
    QCoreApplication::sendEvent(window, &release);
}

}  // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    // 真实工程控制器：本测试校验"页面消费/产出工程事实"，不能用替身。
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell did not load\n");
        return 1;
    }
    QObject* window = engine.rootObjects().constFirst();
    spin(250);

    QMetaObject::invokeMethod(window, "createAndOpenNewProject",
                              Q_ARG(QVariant, QVariant(QStringLiteral("行为探针工程"))));
    spin(350);
    check(window->property("activePageId").toString() == QStringLiteral("projectOverview"),
          QStringLiteral("基线：新建工程落 projectOverview（active=%1）")
              .arg(window->property("activePageId").toString()));

    // 反例：概览页必须提供可发现的「另存为」入口与真实工程文件位置。
    // 修复前概览页只显示业务工程名，工程位置不可见、另存为无法一步到达。
    {
        QObject* overview = pageItem(window);
        QObject* saveAsBtn = overview
            ? overview->findChild<QObject*>(QStringLiteral("overviewSaveAsButton")) : nullptr;
        const bool saveAsUsable = saveAsBtn && saveAsBtn->property("enabled").toBool();
        const QString fileName = overview ? overview->property("projectFileName").toString() : QString();
        const QString filePath = overview ? overview->property("projectFilePath").toString() : QString();
        check(saveAsUsable && !fileName.isEmpty() && !filePath.isEmpty(),
              QStringLiteral("PROBE(projectOverview) 工程位置可见且另存为可达：saveAs=%1 file=%2 path=%3")
                  .arg(saveAsUsable).arg(fileName).arg(filePath.isEmpty() ? QStringLiteral("(空)") : filePath));
    }

    // 创建后、进画布前：权威会话应已含默认画面（首存前由 loadProject 的会话回退提供）。
    {
        const QString pid = window->property("currentProject").toMap()
                                .value(QStringLiteral("projectId")).toString();
        const QVariantMap reloaded = controller.loadProject(controller.projectFilePath(pid));
        const int seededPages = reloaded.value(QStringLiteral("project")).toMap()
                                    .value(QStringLiteral("pages")).toList().size();
        check(seededPages == 1,
              QStringLiteral("基线：新建工程权威可读到默认画面（pages=%1）").arg(seededPages));
    }

    // 决策①基线：新建空白工程即应有一张可编辑的空白画面（稳定 id / 名称 / entryPageId），
    // 使首次拖入的图元能被权威接受并持久化。此处走真实新建路径，不再手工补页面。
    check(gotoPage(window, "canvas"), QStringLiteral("新建后打开画布（canvas）"));
    spin(300);
    QObject* freshCanvas = pageItem(window);
    const QVariantList freshPages = freshCanvas
        ? freshCanvas->property("pageModel").value<QVariantList>() : QVariantList();
    const QString firstPageName = freshPages.isEmpty()
        ? QString()
        : freshPages.first().toMap().value(QStringLiteral("pageName")).toString();
    const QString firstPageId = freshPages.isEmpty()
        ? QString()
        : freshPages.first().toMap().value(QStringLiteral("templateName")).toString();
    check(freshPages.size() == 1 && firstPageName == QStringLiteral("画面 1")
              && firstPageId == QStringLiteral("page-1"),
          QStringLiteral("PROBE(canvas) 新建工程自带空白画面：pages=%1 id=%2 name=%3")
              .arg(freshPages.size()).arg(firstPageId).arg(firstPageName));



    // ── library 组件库：读资产目录 + 真实双击插入（走 壳 insertSharedWidget → canvas）──
    check(gotoPage(window, "library"), QStringLiteral("library 可进入"));
    spin(250);
    QObject* p12 = pageItem(window);
    const int allWidgets = listLen(p12, "allWidgets");
    check(allWidgets > 0,
          QStringLiteral("PROBE(library) 读取工程事实：allWidgets=%1（控制器资产目录）").arg(allWidgets));

    QString widgetId;
    bool insertEmitted = false;
    if (p12) {
        // 与 shell_page_matrix 的既有真实路径一致：双击普通图元 → 壳 insertSharedWidget
        // → 跳 canvas → pageHost.onLoaded 注入 addCanvasWidget（避免资产 materialize 分支干扰）。
        insertEmitted = QMetaObject::invokeMethod(
            p12, "doubleClicked",
            Q_ARG(QString, QStringLiteral("Button")),
            Q_ARG(QString, QStringLiteral("行为探针")),
            Q_ARG(QVariant, QVariant(QVariantMap())));
    }


    // ── canvas 画布：真实交互插入后应有图元，且序列化一致 ──
    int widgets = 0;
    for (int i = 0; i < 80; ++i) {
        spin(50);
        QObject* pg = pageItem(window);
        if (pg && window->property("activePageId").toString() == QStringLiteral("canvas")) {
            widgets = pg->property("canvasWidgets").value<QVariantList>().size();
            if (widgets > 0)
                break;
        }
    }
    QObject* p11 = pageItem(window);
    check(insertEmitted && widgets >= 1,
          QStringLiteral("PROBE(canvas) 写入工程事实：emitted=%1 active=%2 pending=%3 canvasWidgets=%4")
              .arg(insertEmitted).arg(window->property("activePageId").toString())
              .arg(window->property("pendingCanvasWidgetLabel").toString()).arg(widgets));

    QVariant builtItems;
    const bool built = p11 && QMetaObject::invokeMethod(
        p11, "buildItemsFromCanvas", Q_RETURN_ARG(QVariant, builtItems));
    check(built && builtItems.toList().size() == widgets,
          QStringLiteral("PROBE(canvas) 序列化与画布一致：buildItemsFromCanvas=%1, canvasWidgets=%2")
              .arg(builtItems.toList().size()).arg(widgets));

    // 首次落件回归（决策①的验收点）：等待权威重投影后图元仍在。
    // 修复前此处会变成 0（插入后 reloadFromEditingDocument 以空页覆盖）。
    spin(1200);
    const int widgetsSettled = listLen(pageItem(window), "canvasWidgets");
    check(widgetsSettled == widgets,
          QStringLiteral("PROBE(canvas) 首次落件不被权威重投影清空：settled=%1 expect=%2")
              .arg(widgetsSettled).arg(widgets));

    // 选中身份由 insertSharedWidget 写入；读回用于 bindings/validation。
    const QString selectedId = window->property("selectedObjectId").toString();
    if (!selectedId.isEmpty())
        widgetId = selectedId;

    // PROBE(canvas) 撤销/重做（HY-UX-DES-002「编辑支持撤销重做」）：
    // 新增可回退、可重做，且数量回到原值。放在读取选中身份之后，
    // 避免撤销引起的选择清空影响后续 bindings 探针。
    {
        QObject* canvas = pageItem(window);
        const int beforeUndo = listLen(canvas, "canvasWidgets");
        const bool undoOk = canvas && QMetaObject::invokeMethod(canvas, "undo");
        spin(150);
        const int afterUndo = listLen(pageItem(window), "canvasWidgets");
        const bool redoOk = pageItem(window) && QMetaObject::invokeMethod(pageItem(window), "redo");
        spin(150);
        const int afterRedo = listLen(pageItem(window), "canvasWidgets");
        check(undoOk && redoOk && afterUndo == beforeUndo - 1 && afterRedo == beforeUndo,
              QStringLiteral("PROBE(canvas) 撤销/重做：%1 → undo %2 → redo %3")
                  .arg(beforeUndo).arg(afterUndo).arg(afterRedo));
        // 恢复选中身份，供 bindings 继续使用（撤销/重做会清空选择）。
        QMetaObject::invokeMethod(window, "selectWidgetById", Q_ARG(QVariant, QVariant(widgetId)));
        spin(120);
    }

    // PROBE(canvas) 缩放手柄：单步提交几何（位置+尺寸）且可撤销；右键菜单已就位。
    {
        QObject* canvas = pageItem(window);
        const QVariantList ws = canvas ? canvas->property("canvasWidgets").toList() : QVariantList();
        bool geoOk = false;
        if (!ws.isEmpty()) {
            const QVariantMap w0 = ws.first().toMap();
            const int oldW = w0.value(QStringLiteral("w")).toInt();
            const int newW = oldW + 40;
            const int newH = w0.value(QStringLiteral("h")).toInt() + 20;
            const bool applied = QMetaObject::invokeMethod(
                canvas, "applyWidgetGeometry",
                Q_ARG(QVariant, QVariant(0)),
                Q_ARG(QVariant, QVariant(w0.value(QStringLiteral("x")))),
                Q_ARG(QVariant, QVariant(w0.value(QStringLiteral("y")))),
                Q_ARG(QVariant, QVariant(newW)),
                Q_ARG(QVariant, QVariant(newH)));
            spin(150);
            const int w1 = pageItem(window)->property("canvasWidgets").toList()
                               .first().toMap().value(QStringLiteral("w")).toInt();
            QMetaObject::invokeMethod(pageItem(window), "undo");
            spin(150);
            const int w2 = pageItem(window)->property("canvasWidgets").toList()
                               .first().toMap().value(QStringLiteral("w")).toInt();
            QMetaObject::invokeMethod(pageItem(window), "redo");
            spin(150);
            geoOk = applied && w1 == newW && w2 == oldW;
        }
        check(geoOk, QStringLiteral("PROBE(canvas) 缩放手柄单步提交几何并可撤销"));
        check(canvas && canvas->findChild<QObject*>(QStringLiteral("canvasContextMenu")) != nullptr,
              QStringLiteral("PROBE(canvas) 图元右键上下文菜单存在"));
        // 撤销/重做清空选择，恢复身份供 bindings 使用。
        QMetaObject::invokeMethod(window, "selectWidgetById", Q_ARG(QVariant, QVariant(widgetId)));
        spin(120);
    }

    // PROBE(canvas) 批量排版：全选后左对齐使 x 一致，且可撤销；框选层已就位。
    {
        QObject* canvas = pageItem(window);
        const bool addedSecond = canvas && QMetaObject::invokeMethod(
            canvas, "addCanvasWidget",
            Q_ARG(QVariant, QVariant(QStringLiteral("第二图元"))),
            Q_ARG(QVariant, QVariant(300)), Q_ARG(QVariant, QVariant(300)),
            Q_ARG(QVariant, QVariant(QString())),
            Q_ARG(QVariant, QVariant(QVariantMap())));
        spin(150);
        QMetaObject::invokeMethod(pageItem(window), "selectAllWidgets");
        spin(100);
        // 工具栏「对齐」按钮的可用性来自 selectionCount 联动。
        QObject* toolbar = canvas ? canvas->findChild<QObject*>(QStringLiteral("canvasToolbar")) : nullptr;
        check(toolbar != nullptr && toolbar->property("selectionCount").toInt() >= 2,
              QStringLiteral("PROBE(canvas) 工具栏选择数量联动：selectionCount=%1")
                  .arg(toolbar ? toolbar->property("selectionCount").toInt() : -1));
        check(toolbar && toolbar->findChild<QObject*>(QStringLiteral("canvasMoreMenu")) != nullptr,
              QStringLiteral("PROBE(canvas) 工具栏溢出菜单存在（低频操作可发现）"));
        const bool aligned = QMetaObject::invokeMethod(
            pageItem(window), "alignSelected",
            Q_ARG(QVariant, QVariant(QStringLiteral("left"))));
        spin(150);
        const QVariantList ws = pageItem(window)->property("canvasWidgets").toList();
        bool sameX = ws.size() >= 2;
        const int x0 = ws.isEmpty() ? -1 : ws.first().toMap().value(QStringLiteral("x")).toInt();
        for (int i = 1; i < ws.size(); ++i) {
            if (ws.at(i).toMap().value(QStringLiteral("x")).toInt() != x0)
                sameX = false;
        }
        QMetaObject::invokeMethod(pageItem(window), "undo");
        spin(150);
        check(addedSecond && aligned && sameX,
              QStringLiteral("PROBE(canvas) 批量对齐：%1 个图元左对齐后 x 一致（x=%2）")
                  .arg(ws.size()).arg(x0));
        check(canvas && canvas->findChild<QObject*>(QStringLiteral("canvasMarquee")) != nullptr
                  && canvas->findChild<QObject*>(QStringLiteral("canvasBlankArea")) != nullptr,
              QStringLiteral("PROBE(canvas) 框选层与空白命中区存在"));
        QMetaObject::invokeMethod(window, "selectWidgetById", Q_ARG(QVariant, QVariant(widgetId)));
        spin(120);
    }

    // ── modelInstances 实例配置：读画布实例快照（语义为"最近载入/保存"的快照）──
    // 先执行真实保存命令，使 canvas 把当前画布发布为实例快照，再让 modelInstances 读取。
    QMetaObject::invokeMethod(window, "saveActivePage");
    spin(350);
    check(window->property("projectDirty").toBool() == false,
          QStringLiteral("基线：canvas 修改经真实保存命令落盘（projectDirty=false）"));
    check(gotoPage(window, "modelInstances"), QStringLiteral("modelInstances 可进入"));
    spin(250);
    check(listLen(pageItem(window), "instances") >= 1,
          QStringLiteral("PROBE(modelInstances) 读取工程事实：instances=%1（来自画布实例快照）")
              .arg(listLen(pageItem(window), "instances")));

    // ── modelBrowser 模型浏览器：读四类工业业务对象权威投影 ──
    // 表现资产已归画面工作区；样例工程可能没有工业对象定义，空投影也是真实事实。
    check(gotoPage(window, "modelBrowser"), QStringLiteral("modelBrowser 可进入"));
    spin(200);
    QObject* modelPage = pageItem(window);
    check(modelPage && modelPage->property("objects").isValid(),
          QStringLiteral("PROBE(modelBrowser) 读取工程事实：objects=%1（四类工业业务对象权威投影）")
              .arg(modelPage ? listLen(modelPage, "objects") : -1));

    // ── modelDefinition 模型定义编辑器：写用户类型 → 重建页面后 types +1 ──
    check(gotoPage(window, "modelDefinition"), QStringLiteral("modelDefinition 可进入"));
    spin(150);
    const int typesBefore = listLen(pageItem(window), "types");
    QVariantMap typeDef;
    typeDef.insert(QStringLiteral("id"), QStringLiteral("user.probe.type"));
    typeDef.insert(QStringLiteral("type"), QStringLiteral("ProbeType"));
    typeDef.insert(QStringLiteral("name"), QStringLiteral("行为探针类型"));
    typeDef.insert(QStringLiteral("category"), QStringLiteral("用户组件"));
    typeDef.insert(QStringLiteral("defaultWidth"), 120);
    typeDef.insert(QStringLiteral("defaultHeight"), 80);
    QVariantMap typeDefaults;
    typeDefaults.insert(QStringLiteral("title"), QStringLiteral("探针"));
    typeDef.insert(QStringLiteral("defaultProperties"), typeDefaults);
    const bool savedType = controller.saveUserComponentType(typeDef);
    spin(200);
    check(gotoPage(window, "welcome"), QStringLiteral("modelDefinition→welcome 中转（强制重建页面）"));
    check(gotoPage(window, "modelDefinition"), QStringLiteral("modelDefinition 重新进入"));
    spin(200);
    const int typesAfter = listLen(pageItem(window), "types");
    check(savedType && typesAfter == typesBefore + 1,
          QStringLiteral("PROBE(modelDefinition) 读写工程事实：新增用户类型后 types %1→%2")
              .arg(typesBefore).arg(typesAfter));

    // ── bindings 绑定：提交绑定写入 objectBindings ──
    // 绑定写入必须引用当前工程真实点位；先经真实 addProjectTag 建立探针点位。
    const QString bindTagName = QStringLiteral("probe.bind.pressure");
    QVariantMap bindTagDef;
    bindTagDef.insert(QStringLiteral("name"), bindTagName);
    bindTagDef.insert(QStringLiteral("dataType"), QStringLiteral("double"));
    bindTagDef.insert(QStringLiteral("unit"), QStringLiteral("MPa"));
    bindTagDef.insert(QStringLiteral("description"), QStringLiteral("绑定探针点位"));
    QVariant bindAddResult;
    const bool bindTagAdded = QMetaObject::invokeMethod(window, "addProjectTag",
        Q_RETURN_ARG(QVariant, bindAddResult), Q_ARG(QVariant, QVariant::fromValue(bindTagDef)));
    spin(80);
    check(bindTagAdded && bindAddResult.isValid() && bindAddResult.toBool(),
          QStringLiteral("PROBE(bindings) 建立真实工程点位：%1").arg(bindTagName));

    check(gotoPage(window, "bindings"), QStringLiteral("bindings 普通导航可进入"));
    spin(200);
    QObject* emptyBinding = pageItem(window);
    check(emptyBinding && !emptyBinding->property("hasSelectedObject").toBool()
        && emptyBinding->property("bindingList").toList().isEmpty()
        && window->property("selectedObjectId").toString().isEmpty(),
        QStringLiteral("PROBE(bindings) 普通导航无历史对象投影"));
    check(gotoPage(window, "canvas"), QStringLiteral("回到画布选择真实绑定目标"));
    spin(250);

    // The first ordinary Button intentionally has no declared value target.
    // Verify the real editor rejects the old invalid probe without any write.
    const QString buttonId = widgetId;
    const QVariantMap beforeInvalid = window->property("objectBindings").toMap();
    QVariant selectedButton, openedButton;
    const bool buttonReady = QMetaObject::invokeMethod(window, "selectWidgetById",
        Q_RETURN_ARG(QVariant, selectedButton), Q_ARG(QVariant, QVariant(buttonId)))
        && selectedButton.toBool()
        && QMetaObject::invokeMethod(window, "openCanvasBindingEditor",
            Q_RETURN_ARG(QVariant, openedButton), Q_ARG(QVariant, QVariant(buttonId)))
        && openedButton.toBool();
    check(buttonReady, QStringLiteral("PROBE(bindings) 普通按钮显式选择可进入绑定编辑器"));
    if (!buttonReady) return 1;
    spin(200);
    QObject* buttonEditor = pageItem(window);
    check(buttonEditor && buttonEditor->property("hasSelectedObject").toBool()
        && !buttonEditor->property("bindingPropertyOptions").toStringList().contains(QStringLiteral("value")),
        QStringLiteral("PROBE(bindings) 普通按钮不声明 value 属性"));
    if (!buttonEditor) return 1;
    buttonEditor->setProperty("bindingProperty", QStringLiteral("value"));
    buttonEditor->setProperty("bindingTag", bindTagName);
    spin(80);
    QObject* invalidApply = buttonEditor->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    const bool invalidInvoked = QMetaObject::invokeMethod(buttonEditor, "commitBinding");
    spin(100);
    check(invalidInvoked && invalidApply && !invalidApply->property("enabled").toBool()
        && !buttonEditor->property("bindingFallbackError").toString().isEmpty()
        && window->property("objectBindings").toMap() == beforeInvalid,
        QStringLiteral("PROBE(bindings) 普通按钮非法 value 绑定被拒绝且零写入"));

    // Positive probe: use the exact installed, versioned metric-card contract.
    // Do not attach invented properties or inherit an unrelated default tag.
    check(gotoPage(window, "canvas"), QStringLiteral("回到画布放置真实指标卡片"));
    spin(250);
    QVariantMap metric;
    int metricMatches = 0;
    for (const QVariant& value : controller.assetCatalog().value(QStringLiteral("components")).toList()) {
        const QVariantMap entry = value.toMap();
        if (entry.value(QStringLiteral("id")).toString() == QStringLiteral("component.industrial.metric-card")) {
            metric = entry;
            ++metricMatches;
        }
    }
    const bool metricContract = metricMatches == 1
        && metric.value(QStringLiteral("bindablePropertyIds")).toStringList().contains(QStringLiteral("value"))
        && !metric.value(QStringLiteral("version")).toString().isEmpty()
        && !metric.value(QStringLiteral("designerEntryUri")).toString().isEmpty()
        && !metric.value(QStringLiteral("runtimeEntryUri")).toString().isEmpty();
    check(metricContract, QStringLiteral("PROBE(bindings) 安装目录唯一真实指标卡片声明 value"));
    if (!metricContract) return 1;
    metric.insert(QStringLiteral("label"), QStringLiteral("绑定探针指标卡片"));
    metric.insert(QStringLiteral("displayName"), QStringLiteral("绑定探针指标卡片"));
    metric.insert(QStringLiteral("fromAssetCatalog"), true);
    metric.insert(QStringLiteral("catalogSource"), QStringLiteral("installed"));
    metric.insert(QStringLiteral("bindingModels"), QVariantList{});
    QObject* metricCanvas = pageItem(window);
    QVariant metricPlaced;
    const bool metricOk = metricCanvas && QMetaObject::invokeMethod(metricCanvas, "insertCanvasComponent",
        Q_RETURN_ARG(QVariant, metricPlaced), Q_ARG(QVariant, QVariant(metric)),
        Q_ARG(QVariant, QVariant(420)), Q_ARG(QVariant, QVariant(260))) && metricPlaced.toBool();
    spin(200);
    QString metricId;
    int placedMatches = 0;
    if (metricCanvas) {
        for (const QVariant& value : metricCanvas->property("canvasWidgets").toList()) {
            const QVariantMap entry = value.toMap();
            if (entry.value(QStringLiteral("assetId")).toString() == QStringLiteral("component.industrial.metric-card")
                && entry.value(QStringLiteral("label")).toString() == QStringLiteral("绑定探针指标卡片")) {
                metricId = entry.value(QStringLiteral("id")).toString();
                ++placedMatches;
            }
        }
    }
    const bool uniqueMetric = metricOk && placedMatches == 1 && !metricId.isEmpty() && metricId != buttonId;
    check(uniqueMetric, QStringLiteral("PROBE(bindings) 真实画布落位获得独立稳定指标卡片身份"));
    if (!uniqueMetric) return 1;
    widgetId = metricId;
    QVariant selectedForBinding, openedBinding;
    const bool explicitTargetReady = QMetaObject::invokeMethod(window, "selectWidgetById", Q_RETURN_ARG(QVariant, selectedForBinding),
                                      Q_ARG(QVariant, QVariant(widgetId))) && selectedForBinding.toBool()
        && QMetaObject::invokeMethod(window, "openCanvasBindingEditor", Q_RETURN_ARG(QVariant, openedBinding),
                                      Q_ARG(QVariant, QVariant(widgetId))) && openedBinding.toBool();
    check(explicitTargetReady, QStringLiteral("bindings 显式画布目标可进入"));
    if (!explicitTargetReady) return 1; // The prerequisite project/canvas failed; do not dereference a different page.
    spin(250);
    check(window->property("selectedObjectId").toString() == widgetId,
          QStringLiteral("PROBE(bindings) 跨工作区保留画布选中身份：expected=%1 actual=%2")
              .arg(widgetId, window->property("selectedObjectId").toString()));
    QObject* bindingsPage = pageItem(window);
    check(bindingsPage && bindingsPage->property("bindingPropertyOptions").toStringList().contains(QStringLiteral("value")),
          QStringLiteral("PROBE(bindings) 实际指标卡片编辑器提供正式 value 属性"));
    // 回归反例：选中对象且工程有点位时，用户未点任何下拉，「添加绑定」也不得静默禁用。
    // 修复前 bindingTag 为空但下拉显示首项，按钮 enabled 条件恒 false；
    // 修复后 filteredTags 变化链经 ensureInitialTag() 自动补齐首个点位。
    if (bindingsPage) {
        bindingsPage->setProperty("bindingProperty", QStringLiteral("value"));
        bindingsPage->setProperty("bindingTag", QString());
        bindingsPage->setProperty("tagSearch", QStringLiteral("__probe_reset__"));
        spin(60);
        bindingsPage->setProperty("tagSearch", QString());
        spin(100);
        QObject* applyBtn = bindingsPage->findChild<QObject*>(QStringLiteral("applyBindingButton"));
        const bool applyEnabled = applyBtn && applyBtn->property("enabled").toBool();
        const QString autoTag = bindingsPage->property("bindingTag").toString();
        check(!autoTag.isEmpty() && applyEnabled,
              QStringLiteral("PROBE(bindings) 点位默认值补齐后添加绑定可用：autoTag=%1 enabled=%2")
                  .arg(autoTag).arg(applyEnabled));
    }
    if (bindingsPage) {
        bindingsPage->setProperty("bindingProperty", QStringLiteral("value"));
        bindingsPage->setProperty("bindingTag", bindTagName);
        QObject* sourcePathField = bindingsPage->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
        check(sourcePathField != nullptr, QStringLiteral("PROBE(bindings) real sourcePath field exists"));
        sourcePathField->setProperty("text", QVariant(QStringLiteral("value")));
        spin(60);
        check(bindingsPage->property("bindingSourcePath").toString() == QStringLiteral("value")
              && bindingsPage->property("bindingSourcePathEditState").toInt() == 2,
              QStringLiteral("PROBE(bindings) sourcePath user edit enters modified state"));
    }
    const bool committed = bindingsPage && QMetaObject::invokeMethod(bindingsPage, "commitBinding");
    spin(250);
    check(bindingsPage && bindingsPage->property("bindingFallbackError").toString().isEmpty(),
          QStringLiteral("PROBE(bindings) 绑定提交无错误：%1")
              .arg(bindingsPage ? bindingsPage->property("bindingFallbackError").toString() : QStringLiteral("no-page")));
    const QVariantMap bindings = window->property("objectBindings").toMap();
    check(committed && !widgetId.isEmpty() && !bindings.value(widgetId).toList().isEmpty(),
          QStringLiteral("PROBE(bindings) 写入工程事实：objectBindings[%1] 条目=%2")
              .arg(widgetId).arg(bindings.value(widgetId).toList().size()));
    bool exactBindingFound = false;
    for (const QVariant& bv : bindings.value(widgetId).toList()) {
        const QVariantMap bm = bv.toMap();
        if (bm.value(QStringLiteral("sourceRef")).toString() == bindTagName
            && bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
            && bm.value(QStringLiteral("sourcePath")).toString() == QStringLiteral("value"))
            exactBindingFound = true;
    }
    check(exactBindingFound,
          QStringLiteral("PROBE(bindings) 精确写入 sourceRef/targetProperty/sourcePath 三元组：%1/value/value")
              .arg(bindTagName));

    // ── validation：区分已删除图元的孤立覆盖与真实权威图元的悬空绑定 ──
    QVariantMap danglingBinding;
    danglingBinding.insert(QStringLiteral("sourceRef"), QStringLiteral("no.such.tag"));
    danglingBinding.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
    danglingBinding.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
    const QVariantList danglingList{danglingBinding};
    const QVariantMap originalBindings = window->property("objectBindings").toMap();
    QVariantMap orphan = originalBindings;
    orphan.insert(QStringLiteral("probe-dangling-object"), danglingList);
    window->setProperty("objectBindings", orphan);
    QMetaObject::invokeMethod(window, "runValidation");
    spin(150);
    bool orphanIgnored = true;
    for (const QVariant& e : window->property("validationErrors").toList())
        if (e.toMap().value(QStringLiteral("objectId")).toString() == QStringLiteral("probe-dangling-object"))
            orphanIgnored = false;
    check(orphanIgnored, QStringLiteral("PROBE(validation) detached overlay does not become an engineering object"));

    // 仍走真实 Shell 校验入口；故意注入当前已存在图元上的错误来源，以验证负向定位，
    // 不要求正式编辑写入允许无效来源，也不使样本工程永久损坏。
    QVariantMap seededBindings = originalBindings;
    seededBindings.insert(widgetId, danglingList);
    window->setProperty("objectBindings", seededBindings);
    QMetaObject::invokeMethod(window, "runValidation");
    spin(150);
    check(gotoPage(window, "validation"), QStringLiteral("validation 可进入"));
    spin(250);
    check(listLen(pageItem(window), "validationErrors") >= 1,
          QStringLiteral("PROBE(validation) 读取工程事实：validationErrors=%1（悬空绑定）")
              .arg(listLen(pageItem(window), "validationErrors")));
    // 问题文本不得暴露内部 objectId，真实定位则必须保留当前图元及错误点位身份。
    {
        const QVariantList vErrs = window->property("validationErrors").toList();
        bool hidesInternalId = false;
        bool keepsCanonicalId = false;
        for (const QVariant& e : vErrs) {
            const QVariantMap em = e.toMap();
            if (em.value(QStringLiteral("objectId")).toString() != widgetId
                || em.value(QStringLiteral("code")).toString() != QStringLiteral("BINDING_SOURCE_NOT_FOUND")
                || em.value(QStringLiteral("sourceRef")).toString() != QStringLiteral("no.such.tag"))
                continue;
            const QString msg = em.value(QStringLiteral("message")).toString();
            hidesInternalId = !msg.isEmpty() && !msg.contains(widgetId)
                && msg.contains(QStringLiteral("图元"));
            keepsCanonicalId = !em.value(QStringLiteral("pageId")).toString().isEmpty();
        }
        check(!widgetId.isEmpty() && hidesInternalId && keepsCanonicalId,
              QStringLiteral("PROBE(validation) 悬空绑定文案用用户语言、定位仍按 canonical id：hide=%1 keep=%2")
                  .arg(hidesInternalId).arg(keepsCanonicalId));
    }
    window->setProperty("objectBindings", originalBindings);
    QMetaObject::invokeMethod(window, "runValidation");

    // ── welcome 启动页：最近工程来自控制器 ──
    QMetaObject::invokeMethod(window, "refreshRecentProjects");
    spin(150);
    check(gotoPage(window, "welcome"), QStringLiteral("welcome 可进入"));
    spin(200);
    check(listLen(pageItem(window), "recentProjects") >= 1,
          QStringLiteral("PROBE(welcome) 读取工程事实：recentProjects=%1（controller.listProjects）")
              .arg(listLen(pageItem(window), "recentProjects")));

    // ── PROBE(tags) 新建点位垂直切片：写入工程事实 → 校验可见 → 保存 → 重开仍在 ──
    // tags 仍为 prototype（导入/删除/查询按钮未接线），此探针只证明「新建点位」这一条
    // 已接上同一份 canonical 权威，不据此把整页升级为 real。
    {
        const int tagCountBefore = listLen(window, "projectTags");
        const QString tagName = QStringLiteral("probe.pressure");
        QVariantMap def;
        def.insert(QStringLiteral("name"), tagName);
        def.insert(QStringLiteral("dataType"), QStringLiteral("double"));
        def.insert(QStringLiteral("unit"), QStringLiteral("MPa"));
        def.insert(QStringLiteral("description"), QStringLiteral("探针点位"));
        QVariant addResult;
        const bool added = QMetaObject::invokeMethod(
            window, "addProjectTag", Q_RETURN_ARG(QVariant, addResult),
            Q_ARG(QVariant, QVariant::fromValue(def)));
        spin(150);
        const int tagCount = listLen(window, "projectTags");

        // 校验可见：引用新点位不应产生「悬空绑定」错误。
        QVariantMap binds = window->property("objectBindings").toMap();
        QVariantMap goodBinding;
        goodBinding.insert(QStringLiteral("sourceRef"), tagName);
        goodBinding.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
        QVariantList goodList;
        goodList.append(goodBinding);
        binds.insert(QStringLiteral("probe-tag-object"), goodList);
        window->setProperty("objectBindings", binds);
        QMetaObject::invokeMethod(window, "runValidation");
        spin(150);
        bool tagVisibleToValidation = true;
        const QVariantList errs = window->property("validationErrors").toList();
        for (const QVariant& e : errs) {
            const QVariantMap em = e.toMap();
            if (em.value(QStringLiteral("sourceFb")).toString() == tagName
                    || em.value(QStringLiteral("objectId")).toString() == QStringLiteral("probe-tag-object"))
                tagVisibleToValidation = false;
        }

        // 保存（welcome 活动页 → commitProject 路径）后重开，点位定义必须仍在。
        const QString projectPath = window->property("currentProjectFilePath").toString();
        const bool saved = QMetaObject::invokeMethod(window, "saveActivePage");
        spin(300);
        const bool reopened = QMetaObject::invokeMethod(
            window, "openProjectAt", Q_ARG(QVariant, QVariant(projectPath)));
        spin(400);
        bool tagRestored = false;
        const QVariantList tagsAfter = window->property("projectTags").toList();
        for (const QVariant& t : tagsAfter) {
            if (t.toMap().value(QStringLiteral("name")).toString() == tagName)
                tagRestored = true;
        }
        check(added && addResult.isValid() && addResult.toBool()
              && tagCount == tagCountBefore + 1 && tagVisibleToValidation && saved && reopened && tagRestored,
              QStringLiteral("PROBE(tags) 新建点位：added=%1 count=%2 校验可见=%3 saved=%4 reopened=%5 重开仍在=%6")
                  .arg(added).arg(tagCount).arg(tagVisibleToValidation).arg(saved).arg(reopened).arg(tagRestored));
    }

    // ── PROBE(reopen-save) 回归反例：打开/恢复后的工程必须能真实保存与另存 ──
    // 缺陷：_doOpen 清空 _loadedPages/_loadedPagesProjectId 后未重建，commitProject
    // 的 fail-closed 质量门会拒绝保存且不写盘（用户可见的保存/另存为全部失效）。
    // 同时验证 showStatus 的反馈真正进入底部状态栏，而非被硬编码文案覆盖。
    {
        const QString projectPath = window->property("currentProjectFilePath").toString();
        QVariant saveRet;
        const bool invoked = QMetaObject::invokeMethod(
            window, "saveActivePage", Q_RETURN_ARG(QVariant, saveRet));
        spin(300);
        const QString status = window->property("statusMessage").toString();
        check(invoked && saveRet.toBool() && status.startsWith(QStringLiteral("已保存")),
              QStringLiteral("PROBE(reopen-save) 重开后概览页保存：invoked=%1 ret=%2 status=%3")
                  .arg(invoked).arg(saveRet.toBool()).arg(status));

        QMetaObject::invokeMethod(window, "showStatus",
            Q_ARG(QVariant, QVariant(QStringLiteral("PROBE-STATUS-FEEDBACK"))));
        spin(100);
        bool footerShowsStatus = false;
        const QObjectList allObjects = window->findChildren<QObject*>();
        for (QObject* obj : allObjects) {
            if (obj->property("text").toString().contains(QStringLiteral("PROBE-STATUS-FEEDBACK"))) {
                footerShowsStatus = true;
                break;
            }
        }
        check(footerShowsStatus, QStringLiteral("PROBE(reopen-save) 状态栏显示 showStatus 反馈"));
        QMetaObject::invokeMethod(window, "showStatus", Q_ARG(QVariant, QVariant(QString())));

        // 另存为必须逐字节保真：全新路径不得经 QML 投影重建而丢失 canonical slot。
        const QString copyPath = QDir::tempPath()
            + QStringLiteral("/huayan-saveas-probe-") + QString::number(QDateTime::currentMSecsSinceEpoch())
            + QStringLiteral(".hy");
        QFile::remove(copyPath);
        QVariant copyRet;
        const bool copyInvoked = QMetaObject::invokeMethod(
            window, "saveProjectToPath", Q_RETURN_ARG(QVariant, copyRet),
            Q_ARG(QVariant, QVariant(copyPath)));
        spin(300);
        QFile srcFile(projectPath);
        QFile copyFile(copyPath);
        const bool srcOk = srcFile.open(QIODevice::ReadOnly);
        const bool copyOk = copyFile.open(QIODevice::ReadOnly);
        const QByteArray srcBytes = srcOk ? srcFile.readAll() : QByteArray();
        const QByteArray copyBytes = copyOk ? copyFile.readAll() : QByteArray();
        srcFile.close();
        copyFile.close();
        check(copyInvoked && copyRet.toBool() && !srcBytes.isEmpty() && srcBytes == copyBytes,
              QStringLiteral("PROBE(reopen-save) 另存逐字节保真：invoked=%1 ret=%2 src=%3 copy=%4")
                  .arg(copyInvoked).arg(copyRet.toBool()).arg(srcBytes.size()).arg(copyBytes.size()));
        window->setProperty("currentProjectFilePath", projectPath);
        QFile::remove(copyPath);
    }

    // ── PROBE(publish) 工程副本导出：真实文件 + 真实 SHA-256 + dirty 负例 ──
    // 明确不是 RuntimePackage；仅验证「导出真实 canonical 工程副本」这一条能力。
    {
        const QString exportPath = QDir::tempPath()
            + QStringLiteral("/huayan-export-probe-") + QString::number(QDateTime::currentMSecsSinceEpoch())
            + QStringLiteral(".hy");
        QFile::remove(exportPath);
        QVariant exported;
        const bool invoked = QMetaObject::invokeMethod(
            window, "exportEngineeringCopy", Q_RETURN_ARG(QVariant, exported),
            Q_ARG(QVariant, QVariant(exportPath)));
        const QVariantMap r = exported.toMap();
        const QString sha = r.value(QStringLiteral("sha256")).toString();
        const qint64 bytes = r.value(QStringLiteral("bytes")).toLongLong();
        const bool shaOk = (sha.length() == 64);
        QFile exportedFile(exportPath);
        const bool fileOk = exportedFile.exists() && exportedFile.size() == bytes;
        QByteArray content;
        if (exportedFile.open(QIODevice::ReadOnly)) {
            content = exportedFile.readAll();
            exportedFile.close();
        }
        const bool canonicalOk = content.contains("\"schemaVersion\"");
        check(invoked && r.value(QStringLiteral("ok")).toBool() && bytes > 0
                  && shaOk && fileOk && canonicalOk,
              QStringLiteral("PROBE(publish) 真实导出：ok=%1 bytes=%2 sha256=%3 文件一致=%4 canonical=%5")
                  .arg(r.value(QStringLiteral("ok")).toBool()).arg(bytes)
                  .arg(sha.left(12)).arg(fileOk).arg(canonicalOk));

        // 负例：存在未保存修改时拒绝导出（避免导出陈旧内容）。
        window->setProperty("projectDirty", true);
        QVariant rejected;
        QMetaObject::invokeMethod(window, "exportEngineeringCopy",
                                  Q_RETURN_ARG(QVariant, rejected),
                                  Q_ARG(QVariant, QVariant(exportPath + QStringLiteral(".2"))));
        window->setProperty("projectDirty", false);
        check(rejected.toMap().value(QStringLiteral("ok")).toBool() == false,
              QStringLiteral("PROBE(publish) 未保存修改时拒绝导出"));
        QFile::remove(exportPath);

        // publish is no longer a disabled/placeholder page. Exercise its real
        // user-facing route and distinct paths without publishing anything.
        // This is Qt offscreen QML behavior, not a claim of Windows UIA.
        // Qt's synthetic click goes through the actual visible toolbar
        // control (not activatePage() or a fake QML method call). This is a
        // real QML event path but not a Windows UI Automation certification.
        QObject* publishControl = window->findChild<QObject*>(
            QStringLiteral("topbar-publish"));
        QQuickItem* publishItem = qobject_cast<QQuickItem*>(publishControl);
        QQuickWindow* productWindow = qobject_cast<QQuickWindow*>(window);
        bool clickedPublish = false;
        if (publishItem && productWindow && publishItem->isVisible()
            && publishItem->isEnabled()) {
            const QPointF center = publishItem->mapToItem(
                productWindow->contentItem(),
                QPointF(publishItem->width() / 2.0, publishItem->height() / 2.0));
            QTest::mouseClick(productWindow, Qt::LeftButton, Qt::NoModifier,
                              center.toPoint());
            spin(100);
            clickedPublish = true;
        }
        // offscreen 下 ApplicationWindow header 的 Repeater delegate 不实例化，
        // 顶栏按钮无法被合成鼠标命中。回退到该按钮 onClicked 调用的同一生产命令，
        // 并如实标注方法等级；不把回退冒充真实鼠标点击。
        bool routedByCommand = false;
        if (!clickedPublish) {
            routedByCommand = QMetaObject::invokeMethod(
                window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("publish"))));
            spin(100);
        }
        const bool routed = (clickedPublish || routedByCommand)
            && window->property("activePageId").toString() == QStringLiteral("publish");
        QObject* p23 = routed ? pageItem(window) : nullptr;
        check(routed && p23,
              QStringLiteral("PROBE(publish) %1 后进入独立发布页")
                  .arg(clickedPublish
                       ? QStringLiteral("真实顶栏发布按钮合成点击")
                       : QStringLiteral("生产命令 activatePage（offscreen 顶栏 Repeater 未实例化，非真实鼠标）")));
        if (p23) {
            QObject* jsonField = p23->findChild<QObject*>(
                QStringLiteral("compatibilityJsonPath"));
            QObject* formalField = p23->findChild<QObject*>(
                QStringLiteral("formalDirectory"));
            QObject* bundleField = p23->findChild<QObject*>(
                QStringLiteral("signedBundlePath"));
            QVariant returnedFormal;
            QVariant returnedJson;
            const bool gotFormal = QMetaObject::invokeMethod(
                p23, "defaultFormalDir", Q_RETURN_ARG(QVariant, returnedFormal));
            const bool gotJson = QMetaObject::invokeMethod(
                p23, "defaultTarget", Q_RETURN_ARG(QVariant, returnedJson));
            const QString formal = returnedFormal.toString();
            const QString json = returnedJson.toString();
            const bool distinct = gotFormal && gotJson && json.endsWith(
                QStringLiteral("-runtime-package.json"))
                && formal.endsWith(QStringLiteral("-runtime-package"))
                && !formal.endsWith(QStringLiteral(".json-formal"))
                && formal != json;
            check(distinct && jsonField && formalField && bundleField
                  && jsonField->property("text").toString() == json
                  && formalField->property("text").toString() == formal,
                  QStringLiteral("PROBE(publish) 兼容 JSON 与正式目录独立且默认路径不混用"));

            // The UI must not call a signer or publish without a signed bundle.
            if (distinct && bundleField) {
                bundleField->setProperty("text", QString());
                QMetaObject::invokeMethod(
                    p23, "runPublishFormal", Q_ARG(QVariant, QVariant(formal)));
                const QVariantMap noSignature = p23->property("exportResult").toMap();
                check(!noSignature.value(QStringLiteral("ok")).toBool()
                      && !noSignature.value(QStringLiteral("error")).toString().isEmpty(),
                      QStringLiteral("PROBE(publish) 缺已签名发布凭证时明确拒绝，无正式发布"));

                // Editing the source project invalidates any previously
                // selected signed credential; the native gate remains intact.
                bundleField->setProperty("text",
                    QStringLiteral("old-project-old-revision-signed.json"));
                window->setProperty("projectDirty", true);
                spin(80);
                check(bundleField->property("text").toString().isEmpty(),
                      QStringLiteral("PROBE(publish) 未保存修改立即清除旧修订签名凭证"));
                window->setProperty("projectDirty", false);
            }
        }
    }

    // ── PROBE(bindings) 建点位→绑点位：下拉消费同一份工程事实，可真实提交绑定 ──
    {
        const QString boundTag = QStringLiteral("probe.pressure");
        // 重新选中一个画布对象，供 commitBinding 写入共享 objectBindings。
        check(gotoPage(window, "canvas"), QStringLiteral("回到画布选取绑定对象"));
        spin(250);
        const QString bindTargetId = widgetId;
        const QVariantList cw = pageItem(window)
            ? pageItem(window)->property("canvasWidgets").toList() : QVariantList();
        int targetMatches = 0;
        for (const QVariant& v : cw) {
            const QVariantMap item = v.toMap();
            if (item.value(QStringLiteral("id")).toString() == bindTargetId
                && item.value(QStringLiteral("assetId")).toString() == QStringLiteral("component.industrial.metric-card"))
                ++targetMatches;
        }
        QVariant selectedAgain;
        const bool targetReady = targetMatches == 1 && QMetaObject::invokeMethod(window, "selectWidgetById",
            Q_RETURN_ARG(QVariant, selectedAgain), Q_ARG(QVariant, QVariant(bindTargetId)))
            && selectedAgain.toBool();
        check(targetReady, QStringLiteral("PROBE(bindings) 保存重开后同一指标卡片身份可选择"));
        if (!targetReady) return 1;
        spin(120);

        QVariant openedTarget;
        check(QMetaObject::invokeMethod(window, "openCanvasBindingEditor", Q_RETURN_ARG(QVariant, openedTarget),
            Q_ARG(QVariant, QVariant(bindTargetId))) && openedTarget.toBool(),
            QStringLiteral("bindings 显式选择画布目标后可进入"));
        spin(200);
        QObject* bindingsPanel = pageItem(window);
        bool tagInDropdown = false;
        if (bindingsPanel) {
            const QVariantList offered = bindingsPanel->property("projectTags").toList();
            for (const QVariant& t : offered) {
                if (t.toString() == boundTag)
                    tagInDropdown = true;
            }
        }
        check(tagInDropdown,
              QStringLiteral("PROBE(bindings) 新建点位出现在绑定下拉（工程事实同源）"));

        if (bindingsPanel && !bindTargetId.isEmpty()) {
            bindingsPanel->setProperty("bindingProperty", QStringLiteral("value"));
            bindingsPanel->setProperty("bindingTag", boundTag);
            QMetaObject::invokeMethod(bindingsPanel, "commitBinding");
            spin(180);
        }
        bool bindingWritten = false;
        const QVariantMap ob = window->property("objectBindings").toMap();
        for (const QVariant& b : ob.value(bindTargetId).toList()) {
            const QVariantMap row = b.toMap();
            if (row.value(QStringLiteral("sourceRef")).toString() == boundTag
                && row.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value"))
                bindingWritten = true;
        }
        check(bindingWritten,
              QStringLiteral("PROBE(bindings) 绑定到新建点位写入共享绑定表"));
    }

    // ── PROBE(canvas) 键盘快捷键真实路径：Delete 删除 + Ctrl+Z 撤销 ──
    // 之前只验证过直接调用 undo()；这里经 QQuickWindow 发送真实按键事件，
    // 覆盖 Keys.onPressed 的焦点分发链。
    {
        check(gotoPage(window, "canvas"), QStringLiteral("回到画布发送按键"));
        QObject* canvas = pageItem(window);
        if (canvas)
            QMetaObject::invokeMethod(canvas, "forceActiveFocus");
        spin(150);
        const int beforeKeys = listLen(canvas, "canvasWidgets");
        if (canvas)
            QMetaObject::invokeMethod(canvas, "selectAllWidgets");
        spin(100);

        sendKey(window, Qt::Key_Delete, Qt::NoModifier);
        spin(200);
        const int afterDelete = listLen(pageItem(window), "canvasWidgets");

        sendKey(window, Qt::Key_Z, Qt::ControlModifier);
        spin(200);
        const int afterUndo = listLen(pageItem(window), "canvasWidgets");

        check(beforeKeys > 0 && afterDelete == 0 && afterUndo == beforeKeys,
              QStringLiteral("PROBE(canvas) 真实按键：Delete %1→%2，Ctrl+Z 恢复→%3")
                  .arg(beforeKeys).arg(afterDelete).arg(afterUndo));
    }

    // ── PROBE(validation) 真实分级校验（不再只扫描悬空绑定）──
    // 负例文档：重复 item id、图元越界、入口页不存在、点位缺单位。
    {
        QVariantMap item1;
        item1.insert(QStringLiteral("id"), QStringLiteral("dup"));
        item1.insert(QStringLiteral("x"), 10);
        item1.insert(QStringLiteral("y"), 10);
        item1.insert(QStringLiteral("width"), 100);
        item1.insert(QStringLiteral("height"), 50);
        QVariantMap item2;
        item2.insert(QStringLiteral("id"), QStringLiteral("dup"));
        item2.insert(QStringLiteral("x"), -5);
        item2.insert(QStringLiteral("y"), 10);
        item2.insert(QStringLiteral("width"), 100);
        item2.insert(QStringLiteral("height"), 50);
        QVariantList items;
        items.append(item1);
        items.append(item2);
        QVariantMap page;
        page.insert(QStringLiteral("id"), QStringLiteral("page-1"));
        page.insert(QStringLiteral("width"), 1920);
        page.insert(QStringLiteral("height"), 1080);
        page.insert(QStringLiteral("items"), items);
        QVariantList pages;
        pages.append(page);
        QVariantMap tag;
        tag.insert(QStringLiteral("name"), QStringLiteral("probe.pressure"));
        QVariantList tags;
        tags.append(tag);
        QVariantMap proj;
        proj.insert(QStringLiteral("projectId"), QStringLiteral("probe"));
        proj.insert(QStringLiteral("entryPageId"), QStringLiteral("missing-page"));
        proj.insert(QStringLiteral("pages"), pages);
        proj.insert(QStringLiteral("tags"), tags);
        QVariantMap doc;
        doc.insert(QStringLiteral("project"), proj);

        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        const QVariantList warns = res.value(QStringLiteral("warnings")).toList();
        const QVariantList infos = res.value(QStringLiteral("infos")).toList();
        const QVariantMap counts = res.value(QStringLiteral("counts")).toMap();
        QStringList codes;
        for (const QVariant& e : errs)
            codes.append(e.toMap().value(QStringLiteral("code")).toString());
        QStringList warnCodes;
        for (const QVariant& w : warns)
            warnCodes.append(w.toMap().value(QStringLiteral("code")).toString());

        check(!res.value(QStringLiteral("ok")).toBool()
                  && codes.contains(QStringLiteral("DUPLICATE_ITEM_ID"))
                  && codes.contains(QStringLiteral("ITEM_OUT_OF_BOUNDS"))
                  && codes.contains(QStringLiteral("ENTRY_PAGE_MISSING"))
                  && warnCodes.contains(QStringLiteral("TAG_WITHOUT_UNIT"))
                  && !infos.isEmpty()
                  && counts.value(QStringLiteral("items")).toInt() == 2,
              QStringLiteral("PROBE(validation) 真实校验：errors=%1 warnings=%2 infos=%3 items=%4")
                  .arg(errs.size()).arg(warns.size()).arg(infos.size())
                  .arg(counts.value(QStringLiteral("items")).toInt()));

        // 壳「校验」命令必须把 C++ 分级结果带进问题中心（不是只显示悬空绑定）。
        QMetaObject::invokeMethod(window, "runValidation");
        spin(200);
        const QVariantList shellWarnings = window->property("validationWarnings").toList();
        check(!shellWarnings.isEmpty(),
              QStringLiteral("PROBE(validation) 壳校验暴露警告分级：warnings=%1")
                  .arg(shellWarnings.size()));
    }

    if (g_failures > 0) {
        std::printf("REAL_PAGE_BEHAVIOR_FAIL (%d)\n", g_failures);
        return 2;
    }
    std::printf("REAL_PAGE_BEHAVIOR_OK\n");
    return 0;
}
