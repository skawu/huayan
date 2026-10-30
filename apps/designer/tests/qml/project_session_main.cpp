// project_session_main.cpp — #1177 P0-B 任务一：工程切换与失败回滚
//
// 用真实 ProjectDocumentController 驱动真实 Shell/Canvas，验证：
//   1. 成功切换：工程 A(6 对象) → 工程 B(3 对象)；B 成功后不得残留 A 的对象/Binding。
//   2. 取消切换：存在未保存修改时 openProjectAt 进入 保存/放弃/取消 确认，取消后保留 A。
//   3. 失败回滚：打开失败工程（items 类型错误）后完整回滚到上一工程 B（含 Controller
//      内部工程状态），不污染 B 的文件。
// 退出码 0 = 全部通过；非 0 = 有失败项。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QTemporaryDir>
#include <QUuid>
#include <cstdio>

#include "engineering_helpers.h"

namespace {

// 生成单页 canonical JSON（含一个 definition 用于验证 Controller 内部状态恢复）。
QString canonicalJson(const QString& id, const QString& defId, const QStringList& itemIds)
{
    QString itemsJson;
    for (int i = 0; i < itemIds.size(); ++i) {
        const QString& iid = itemIds.at(i);
        if (i) itemsJson += ",\n";
        itemsJson += QStringLiteral(
            "        {\n"
            "          \"id\": \"%1\", \"type\": \"IndustrialMetricCard\",\n"
            "          \"x\": 96, \"y\": %2, \"width\": 240, \"height\": 120,\n"
            "          \"properties\": { \"title\": \"%3\" },\n"
            "          \"bindingModels\": [ { \"id\": \"bm.%1\", \"sourceType\": \"tag\",\n"
            "            \"sourceRef\": \"pressure\", \"targetProperty\": \"value\" } ]\n"
            "        }").arg(iid).arg(90 + i * 130).arg(iid);
    }
    return QStringLiteral(
        "{\n"
        "  \"schemaVersion\": \"1.0.0\",\n"
        "  \"metadata\": { \"id\": \"%1\", \"name\": \"P0B-Session-%1\" },\n"
        "  \"revision\": { \"revisionId\": \"%2\", \"sequence\": 0, \"parentRevision\": null },\n"
        "  \"content\": {\n"
        "    \"definitions\": { \"componentTypes\": [ { \"id\": \"%3\", \"name\": \"def-of-%1\" } ] },\n"
        "    \"presentation\": {\n"
        "      \"entryPageId\": \"page-1\",\n"
        "      \"pages\": [ { \"id\": \"page-1\", \"title\": \"画面\", \"items\": [\n%4\n      ] } ]\n"
        "    }\n"
        "  }\n"
        "}\n").arg(id).arg(QUuid::createUuid().toString(QUuid::WithoutBraces)).arg(defId).arg(itemsJson);
}

// 生成 items 类型错误的文件（fail-close 夹具）。
QString badItemsJson(const QString& id)
{
    return QStringLiteral(
        "{\n"
        "  \"schemaVersion\": \"1.0.0\",\n"
        "  \"metadata\": { \"id\": \"%1\", \"name\": \"bad-items\" },\n"
        "  \"revision\": { \"revisionId\": \"%2\", \"sequence\": 0, \"parentRevision\": null },\n"
        "  \"content\": {\n"
        "    \"presentation\": { \"entryPageId\": \"page-1\",\n"
        "      \"pages\": [ { \"id\": \"page-1\", \"title\": \"画面\", \"items\": \"THIS-IS-NOT-AN-ARRAY\" } ] }\n"
        "  }\n"
        "}\n").arg(id).arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
}

bool writeFile(const QString& path, const QString& content)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    const bool ok = f.write(content.toUtf8()) == content.toUtf8().size();
    f.close();
    return ok;
}

QStringList widgetIds(const QVariantList& widgets)
{
    QStringList ids;
    for (const QVariant& w : widgets) ids << w.toMap().value(QStringLiteral("id")).toString();
    return ids;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    // ── 夹具：A(6 对象, def-A)、B(3 对象, def-B)、bad-items(类型错误) ──
    QTemporaryDir tmp;
    ProjectDocumentController controller;
    QObject::connect(&app, &QGuiApplication::aboutToQuit, &controller, &QObject::deleteLater);
    const QString aPath = tmp.filePath(QStringLiteral("A.hy"));
    const QString bPath = tmp.filePath(QStringLiteral("B.hy"));
    const QString badPath = tmp.filePath(QStringLiteral("baditems.hy"));
    const QString aId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString bId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QStringList aItems, bItems;
    for (int i = 0; i < 6; ++i) aItems << QStringLiteral("a-%1").arg(i);
    for (int i = 0; i < 3; ++i) bItems << QStringLiteral("b-%1").arg(i);
    if (!writeFile(aPath, canonicalJson(aId, QStringLiteral("def-A"), aItems))
            || !writeFile(bPath, canonicalJson(bId, QStringLiteral("def-B"), bItems))
            || !writeFile(bPath, canonicalJson(bId, QStringLiteral("def-B"), bItems))
            || !writeFile(badPath, badItemsJson(QStringLiteral("bad-items-id")))) {
        std::printf("FAIL: fixture creation\n");
        return 1;
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window == nullptr) { std::printf("FAIL: not a window\n"); return 1; }
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(300);

    eng::activateP11(window);

    // ── 1. 成功切换：A → B，B 成功后不得残留 A 的对象/Binding ──
    eng::openAndLoad(window, aPath);
    {
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        const QVariantMap binds = window->property("objectBindings").toMap();
        eng::check(curId == aId && n == 6 && binds.isEmpty(),
            QStringLiteral("open A: projectId=%1 widgets=%2 bindings=%3").arg(curId).arg(n).arg(binds.size()).toLocal8Bit().constData());
    }

    eng::openAndLoad(window, bPath);
    {
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        const QStringList ids = widgetIds(eng::canvasWidgets(window));
        const QVariantMap binds = window->property("objectBindings").toMap();
        // 成功切换后：身份为 B、画布为 B 的 3 对象、无 A 残留（对象与跨页绑定地图均无 A 污染）。
        bool noResidualA = true;
        for (const QString& id : ids) if (id.startsWith(QStringLiteral("a-"))) noResidualA = false;
        bool noResidualBindingsA = true;
        for (const QString& k : binds.keys()) if (k.startsWith(QStringLiteral("a-"))) noResidualBindingsA = false;
        eng::check(curId == bId && n == 3 && noResidualA && noResidualBindingsA,
            QStringLiteral("success switch A->B: projectId=%1 widgets=%2 noResidualA=%3 noResidualBindingsA=%4")
                .arg(curId).arg(n).arg(noResidualA).arg(noResidualBindingsA).toLocal8Bit().constData());
    }

    // ── 2. 取消切换：存在未保存修改时进入确认，取消后保留 B（含未保存修改） ──
    window->setProperty("projectDirty", true);
    const bool deferred = !eng::invokeBool(window, "openProjectAt", QVariant(aPath));
    QTest::qWait(100);
    {
        const QVariantMap oc = window->property("openConfirm").toMap();
        const QString curId = window->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        eng::check(deferred && oc.value(QStringLiteral("active")).toBool() && curId == bId,
            QStringLiteral("cancel-switch: deferred=%1 confirmActive=%2 currentProject=%3").arg(deferred).arg(oc.value(QStringLiteral("active")).toBool()).arg(curId).toLocal8Bit().constData());
    }
    eng::invokeVoid0(window, "confirmOpenCancel");
    QTest::qWait(100);
    {
        const QVariantMap oc = window->property("openConfirm").toMap();
        const QString curId = window->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        eng::check(!oc.value(QStringLiteral("active")).toBool() && curId == bId,
            QStringLiteral("after cancel: confirmActive=%1 currentProject=%2").arg(oc.value(QStringLiteral("active")).toBool()).arg(curId).toLocal8Bit().constData());
    }

    // ── 3. 失败回滚（含 #6 Controller 内部状态）+ #5 不注入失败工程组件 ──
    window->setProperty("projectDirty", false);
    // 先清掉任何待注入组件，避免误判。
    window->setProperty("pendingCanvasWidgetLabel", QString());
    window->setProperty("pendingCanvasObjectId", QString());
    window->setProperty("pendingCanvasWidgetInfo", QVariantMap());
    window->setProperty("pendingCanvasKitInfo", QVariantMap());
    eng::openAndLoad(window, badPath);
    {
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        const QString err = window->property("lastOpenError").toString();
        // 失败回滚后：身份恢复为 B、画布为 B 的 3 对象、报告打开失败。
        // #6：Controller 内部工程状态恢复为 B（userComponentCatalog 含 def-B，而非 bad-items 的空/def-A）。
        const QVariantMap cat = controller.userComponentCatalog();
        const QVariantList comps = cat.value(QStringLiteral("components")).toList();
        bool catalogIsB = false;
        for (const QVariant& c : comps)
            if (c.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("def-B")) catalogIsB = true;
        // #5：失败工程 bad-items 不得残留待注入组件。
        const bool noPending = window->property("pendingCanvasWidgetLabel").toString().isEmpty()
            && window->property("pendingCanvasKitInfo").toMap().isEmpty();
        eng::check(curId == bId && n == 3 && !err.isEmpty() && catalogIsB && noPending,
            QStringLiteral("fail-rollback: projectId=%1 widgets=%2 errorReported=%3 catalogIsB=%4 noPending=%5")
                .arg(curId).arg(n).arg(!err.isEmpty()).arg(catalogIsB).arg(noPending).toLocal8Bit().constData());
    }
    // #6 续：回滚后保存 B，验证文件仍为 B 的内容（Controller 状态已恢复，不污染 B）。
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(150);
    {
        const QVariantMap raw = eng::readRaw(bPath);
        const QVariantList pages = raw.value(QStringLiteral("content")).toMap()
            .value(QStringLiteral("presentation")).toMap()
            .value(QStringLiteral("pages")).toList();
        int totalItems = 0;
        for (const QVariant& pg : pages)
            totalItems += pg.toMap().value(QStringLiteral("items")).toList().size();
        const QVariantList defs = raw.value(QStringLiteral("content")).toMap()
            .value(QStringLiteral("definitions")).toMap()
            .value(QStringLiteral("componentTypes")).toList();
        bool hasDefB = false;
        for (const QVariant& d : defs)
            if (d.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("def-B")) hasDefB = true;
        eng::check(totalItems == 3 && hasDefB,
            QStringLiteral("post-rollback save B: items=%1 defB=%2").arg(totalItems).arg(hasDefB).toLocal8Bit().constData());
    }

    std::printf(eng::g_failures == 0
        ? "PROJECT-SESSION PASS (switch/cancel/rollback, controller-state restored, no residual)\n"
        : "PROJECT-SESSION FAIL (%d failures)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
