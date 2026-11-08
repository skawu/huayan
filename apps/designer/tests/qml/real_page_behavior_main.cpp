// 真实页面行为探针（#1177 / HY-UX-DES-002）
//
// 目的：为页面注册表中 maturity: real 的每一页提供"运行时读写工程事实"的证据，
// 使成熟度声明由行为证明，而不是人工清单。本测试不校验渲染像素，只校验
// 「该页确实消费/产出 ProjectDocumentController（或壳级工程事实）」。
//
// 每页探针（PROBE(Pxx) 标记由一致性门禁解析，禁止只改注册表不补探针）：
//   P01 最近工程列表来自 controller.listProjects
//   P07 模型浏览器：catalog 来自控制器资产目录（非空）
//   P08 模型定义编辑器：saveUserComponentType 后 types +1（写→读闭环）
//   P09 实例配置：读取画布实例快照（P11 写入后 instances>=1）
//   P11 画布：经真实交互路径（P12 双击 → 壳插入）后 canvasWidgets>=1，
//               buildItemsFromCanvas 与之一致
//   P12 组件库：allWidgets 来自控制器资产目录（非空），双击真实插入
//   P15 绑定：提交绑定后壳 objectBindings[选中对象] 非空
//   P19 校验：注入悬空绑定后 validationErrors 非空

#include <QCoreApplication>
#include <QEventLoop>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QString>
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
    check(window->property("activePageId").toString() == QStringLiteral("P04"),
          QStringLiteral("基线：新建工程落 P04（active=%1）")
              .arg(window->property("activePageId").toString()));

    // 为新建工程补一个真实画面页（模拟"工程已建页面"的常态），否则画布投影
    // 因工程无 pages 而被权威拒绝，导致首次拖入的图元随后被重投影清空。
    const QVariantMap projectInfo = window->property("currentProject").toMap();
    const QString projectId = projectInfo.value(QStringLiteral("projectId")).toString();
    const QString projectPath = controller.projectFilePath(projectId);
    if (!projectId.isEmpty()) {
        QVariantMap page;
        page.insert(QStringLiteral("id"), QStringLiteral("page-1"));
        page.insert(QStringLiteral("title"), QStringLiteral("画面 1"));
        page.insert(QStringLiteral("items"), QVariantList());
        QVariantList pages;
        pages.append(page);
        QVariantMap proj;
        proj.insert(QStringLiteral("projectId"), projectId);
        proj.insert(QStringLiteral("name"), QStringLiteral("行为探针工程"));
        proj.insert(QStringLiteral("status"), QStringLiteral("Draft"));
        proj.insert(QStringLiteral("entryPageId"), QStringLiteral("page-1"));
        proj.insert(QStringLiteral("pages"), pages);
        QVariantMap doc;
        doc.insert(QStringLiteral("project"), proj);
        const bool began = controller.beginEditing(doc);
        const bool savedDoc = controller.saveEditingProject(projectPath);
        check(began && savedDoc,
              QStringLiteral("基线：为新工程写入真实画面页（beginEditing=%1 save=%2）")
                  .arg(began).arg(savedDoc));
        const bool reopened = QMetaObject::invokeMethod(
            window, "openProjectAt", Q_ARG(QVariant, QVariant(projectPath)));
        spin(300);
        check(reopened && window->property("activePageId").toString() == QStringLiteral("P11"),
              QStringLiteral("基线：重新打开工程并进入画布（active=%1）")
                  .arg(window->property("activePageId").toString()));
    }

    // ── P12 组件库：读资产目录 + 真实双击插入（走 壳 insertSharedWidget → P11）──
    check(gotoPage(window, "P12"), QStringLiteral("P12 可进入"));
    spin(250);
    QObject* p12 = pageItem(window);
    const int allWidgets = listLen(p12, "allWidgets");
    check(allWidgets > 0,
          QStringLiteral("PROBE(P12) 读取工程事实：allWidgets=%1（控制器资产目录）").arg(allWidgets));

    QString widgetId;
    bool insertEmitted = false;
    if (p12) {
        // 与 shell_page_matrix 的既有真实路径一致：双击普通图元 → 壳 insertSharedWidget
        // → 跳 P11 → pageHost.onLoaded 注入 addCanvasWidget（避免资产 materialize 分支干扰）。
        insertEmitted = QMetaObject::invokeMethod(
            p12, "doubleClicked",
            Q_ARG(QString, QStringLiteral("Button")),
            Q_ARG(QString, QStringLiteral("行为探针")),
            Q_ARG(QVariant, QVariant(QVariantMap())));
    }
    std::printf("DIAG emit: emitted=%d pending=%s active=%s sel=%s immediateWidgets=%d\n",
                insertEmitted ? 1 : 0,
                qPrintable(window->property("pendingCanvasWidgetLabel").toString()),
                qPrintable(window->property("activePageId").toString()),
                qPrintable(window->property("selectedObjectId").toString()),
                pageItem(window)
                    ? pageItem(window)->property("canvasWidgets").value<QVariantList>().size()
                    : -1);

    // ── P11 画布：真实交互插入后应有图元，且序列化一致 ──
    int widgets = 0;
    for (int i = 0; i < 80; ++i) {
        spin(50);
        QObject* pg = pageItem(window);
        if (pg && window->property("activePageId").toString() == QStringLiteral("P11")) {
            widgets = pg->property("canvasWidgets").value<QVariantList>().size();
            if (widgets > 0)
                break;
        }
    }
    QObject* p11 = pageItem(window);
    check(insertEmitted && widgets >= 1,
          QStringLiteral("PROBE(P11) 写入工程事实：emitted=%1 active=%2 pending=%3 canvasWidgets=%4")
              .arg(insertEmitted).arg(window->property("activePageId").toString())
              .arg(window->property("pendingCanvasWidgetLabel").toString()).arg(widgets));

    QVariant builtItems;
    const bool built = p11 && QMetaObject::invokeMethod(
        p11, "buildItemsFromCanvas", Q_RETURN_ARG(QVariant, builtItems));
    check(built && builtItems.toList().size() == widgets,
          QStringLiteral("PROBE(P11) 序列化与画布一致：buildItemsFromCanvas=%1, canvasWidgets=%2")
              .arg(builtItems.toList().size()).arg(widgets));

    // 选中身份由 insertSharedWidget 写入；读回用于 P15/P19。
    const QString selectedId = window->property("selectedObjectId").toString();
    if (!selectedId.isEmpty())
        widgetId = selectedId;

    // ── P09 实例配置：读画布实例快照（语义为"最近载入/保存"的快照）──
    // 先执行真实保存命令，使 P11 把当前画布发布为实例快照，再让 P09 读取。
    QMetaObject::invokeMethod(window, "saveActivePage");
    spin(350);
    check(window->property("projectDirty").toBool() == false,
          QStringLiteral("基线：P11 修改经真实保存命令落盘（projectDirty=false）"));
    check(gotoPage(window, "P09"), QStringLiteral("P09 可进入"));
    spin(250);
    check(listLen(pageItem(window), "instances") >= 1,
          QStringLiteral("PROBE(P09) 读取工程事实：instances=%1（来自画布实例快照）")
              .arg(listLen(pageItem(window), "instances")));

    // ── P07 模型浏览器：读资产目录 ──
    check(gotoPage(window, "P07"), QStringLiteral("P07 可进入"));
    spin(200);
    check(listLen(pageItem(window), "catalog") > 0,
          QStringLiteral("PROBE(P07) 读取工程事实：catalog=%1（控制器资产目录）")
              .arg(listLen(pageItem(window), "catalog")));

    // ── P08 模型定义编辑器：写用户类型 → 重建页面后 types +1 ──
    check(gotoPage(window, "P08"), QStringLiteral("P08 可进入"));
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
    check(gotoPage(window, "P01"), QStringLiteral("P08→P01 中转（强制重建页面）"));
    check(gotoPage(window, "P08"), QStringLiteral("P08 重新进入"));
    spin(200);
    const int typesAfter = listLen(pageItem(window), "types");
    check(savedType && typesAfter == typesBefore + 1,
          QStringLiteral("PROBE(P08) 读写工程事实：新增用户类型后 types %1→%2")
              .arg(typesBefore).arg(typesAfter));

    // ── P15 绑定：提交绑定写入 objectBindings ──
    check(gotoPage(window, "P15"), QStringLiteral("P15 可进入"));
    spin(250);
    QObject* p15 = pageItem(window);
    if (p15) {
        p15->setProperty("bindingProperty", QStringLiteral("value"));
        p15->setProperty("bindingTag", QStringLiteral("pump.current"));
        p15->setProperty("bindingSourcePath", QStringLiteral("value"));
        spin(60);
    }
    const bool committed = p15 && QMetaObject::invokeMethod(p15, "commitBinding");
    spin(250);
    const QVariantMap bindings = window->property("objectBindings").toMap();
    check(committed && !widgetId.isEmpty() && !bindings.value(widgetId).toList().isEmpty(),
          QStringLiteral("PROBE(P15) 写入工程事实：objectBindings[%1] 条目=%2")
              .arg(widgetId).arg(bindings.value(widgetId).toList().size()));

    // ── P19 校验：悬空绑定产生真实错误 ──
    QVariantMap danglingBinding;
    danglingBinding.insert(QStringLiteral("sourceRef"), QStringLiteral("no.such.tag"));
    danglingBinding.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
    QVariantList danglingList;
    danglingList.append(danglingBinding);
    QVariantMap seededBindings = window->property("objectBindings").toMap();
    seededBindings.insert(QStringLiteral("probe-dangling-object"), danglingList);
    window->setProperty("objectBindings", seededBindings);
    QMetaObject::invokeMethod(window, "runValidation");
    spin(150);
    check(gotoPage(window, "P19"), QStringLiteral("P19 可进入"));
    spin(250);
    check(listLen(pageItem(window), "validationErrors") >= 1,
          QStringLiteral("PROBE(P19) 读取工程事实：validationErrors=%1（悬空绑定）")
              .arg(listLen(pageItem(window), "validationErrors")));

    // ── P01 启动页：最近工程来自控制器 ──
    QMetaObject::invokeMethod(window, "refreshRecentProjects");
    spin(150);
    check(gotoPage(window, "P01"), QStringLiteral("P01 可进入"));
    spin(200);
    check(listLen(pageItem(window), "recentProjects") >= 1,
          QStringLiteral("PROBE(P01) 读取工程事实：recentProjects=%1（controller.listProjects）")
              .arg(listLen(pageItem(window), "recentProjects")));

    if (g_failures > 0) {
        std::printf("REAL_PAGE_BEHAVIOR_FAIL (%d)\n", g_failures);
        return 2;
    }
    std::printf("REAL_PAGE_BEHAVIOR_OK\n");
    return 0;
}
