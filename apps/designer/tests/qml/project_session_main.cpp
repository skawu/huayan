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
#include <QQmlError>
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
#include <QImage>
#include <QElapsedTimer>
#include <QQuickItem>
#include <QPointF>
#include <cstdio>

#include "engineering_helpers.h"

namespace {

// 生成合法 canonical 1.0.0 单页夹具（含一个 definition 验证 Controller 内部状态恢复）。
// 必填 revision 字段与 schemas/project-document.schema.json 一致；不能绕过真实 Reader。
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
        "  \"metadata\": { \"id\": \"%1\", \"name\": \"session-%1\" },\n"
        "  \"revision\": { \"revisionId\": \"%2\", \"sequence\": 0, \"parentRevision\": null,\n"
        "    \"committedAt\": \"2026-12-22T00:00:00Z\", \"committedBy\": \"project-session-test\",\n"
        "    \"changeSummary\": \"ProjectSession fixture\" },\n"
        "  \"content\": {\n"
        "    \"definitions\": { \"componentTypes\": [ { \"id\": \"%3\", \"name\": \"def-of-%1\" } ] },\n"
        "    \"presentation\": {\n"
        "      \"entryPageId\": \"page-1\",\n"
        "      \"pages\": [ { \"id\": \"page-1\", \"title\": \"画面\", \"items\": [\n%4\n      ] } ]\n"
        "    }\n"
        "  }\n"
        "}\n").arg(id).arg(QUuid::createUuid().toString(QUuid::WithoutBraces)).arg(defId).arg(itemsJson);
}

// 仅使 items 类型错误：metadata ID 和 revision 仍合法，确保不是在 envelope 校验处提前失败。
QString badItemsJson(const QString& id)
{
    return QStringLiteral(
        "{\n"
        "  \"schemaVersion\": \"1.0.0\",\n"
        "  \"metadata\": { \"id\": \"%1\", \"name\": \"bad-items\" },\n"
        "  \"revision\": { \"revisionId\": \"%2\", \"sequence\": 0, \"parentRevision\": null,\n"
        "    \"committedAt\": \"2026-12-22T00:00:00Z\", \"committedBy\": \"project-session-test\",\n"
        "    \"changeSummary\": \"ProjectSession fixture\" },\n"
        "  \"content\": {\n"
        "    \"presentation\": { \"entryPageId\": \"page-1\",\n"
        "      \"pages\": [ { \"id\": \"page-1\", \"title\": \"画面\", \"items\": \"THIS-IS-NOT-AN-ARRAY\" } ] }\n"
        "  }\n"
        "}\n").arg(id).arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
}

// 生成完全无法解析的损坏文件（Controller 首次读取即失败 → 回滚路径一）。
QString corruptJson(const QString& id)
{
    Q_UNUSED(id);
    return QStringLiteral("{ this is not valid json at all {{[[");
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
    const QString badItemsPath = tmp.filePath(QStringLiteral("baditems.hy"));
    const QString corruptPath = tmp.filePath(QStringLiteral("corrupt.hy"));
    const QString aId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString bId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QStringList aItems, bItems;
    for (int i = 0; i < 6; ++i) aItems << QStringLiteral("a-%1").arg(i);
    for (int i = 0; i < 3; ++i) bItems << QStringLiteral("b-%1").arg(i);
    if (!writeFile(aPath, canonicalJson(aId, QStringLiteral("def-A"), aItems))
            || !writeFile(bPath, canonicalJson(bId, QStringLiteral("def-B"), bItems))
            || !writeFile(badItemsPath, badItemsJson(QUuid::createUuid().toString(QUuid::WithoutBraces)))
            || !writeFile(corruptPath, corruptJson(QStringLiteral("corrupt-id")))) {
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

    // ── 1. 打开 A：工程身份生效，6 个真实对象及其编辑投影/正式 Binding 都要保真恢复 ──
    // #3073 R3 正式契约：mapItems 为每个载入 widget 建立 objectBindings 投影键（即使没有
    // 简单 bindings，readList(undefined) 也返回空数组），并把 canonical bindingModels
    // 恢复进画布。故 binds.size() == 6 是契约要求的保真结果，不是污染；旧断言 isEmpty() 已过时。
    eng::openAndLoad(window, aPath);
    {
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        const QVariantMap binds = window->property("objectBindings").toMap();
        bool keysAreExactlyA = (binds.size() == 6);
        for (int i = 0; i < 6; ++i)
            if (!binds.contains(QStringLiteral("a-%1").arg(i))) keysAreExactlyA = false;
        bool noResidualB = true;
        for (auto it = binds.constBegin(); it != binds.constEnd(); ++it)
            if (it.key().startsWith(QStringLiteral("b-"))) noResidualB = false;
        // 正式 bindingModels 必须随对象一起恢复（不能只剩空投影键）。
        bool formalBindingsIntact = true;
        for (const QVariant& w : eng::canvasWidgets(window)) {
            const QVariantList bms = w.toMap().value(QStringLiteral("bindingModels")).toList();
            bool hasPressureValue = false;
            for (const QVariant& b : bms) {
                const QVariantMap bm = b.toMap();
                if (bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                        && bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure"))
                    hasPressureValue = true;
            }
            if (!hasPressureValue) formalBindingsIntact = false;
        }
        const bool openedA = curId == aId && n == 6 && keysAreExactlyA && noResidualB && formalBindingsIntact;
        eng::check(openedA,
            QStringLiteral("open A: projectId=%1 widgets=%2 bindings=%3 exactAKeys=%4 noResidualB=%5 formalBindingsIntact=%6")
                .arg(curId).arg(n).arg(binds.size()).arg(keysAreExactlyA).arg(noResidualB).arg(formalBindingsIntact)
                .toLocal8Bit().constData());
        // 先决场景失败时保留该失败，不继续对空画布执行 at(0) 或产生误导性级联结果。
        if (!openedA) return 1;
    }

    // ── B. 真实画布编辑自动标记未保存（不注入 projectDirty）──
    {
        // 真实移动 m-0 → 画布应自动把 root.projectDirty 置 true；移动落盘吸附到网格，仅校验位置确实改变。
        QObject* p11 = eng::canvasItem(window);
        const double origX = eng::canvasWidgets(window).at(0).toMap().value(QStringLiteral("x")).toDouble();
        eng::invokeVoidArgs(p11, "updateWidgetPos", QVariantList() << 0 << 130 << 160);
        QTest::qWait(50);
        const bool dirtyAuto = window->property("projectDirty").toBool();
        const double mx = eng::canvasWidgets(window).at(0).toMap().value(QStringLiteral("x")).toDouble();
        // 保存 → dirty 清除；位置保留（重开核对应保留移动后的位置）。
        eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(120);
        const bool dirtyAfterSave = window->property("projectDirty").toBool();
        eng::check(dirtyAuto && (mx != origX) && !dirtyAfterSave,
            QStringLiteral("real-edit dirty auto-detect: dirtyAuto=%1 origX=%2 movedX=%3 dirtyAfterSave=%4").arg(dirtyAuto).arg(origX).arg(mx).arg(dirtyAfterSave).toLocal8Bit().constData());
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

    // ── A. 切换确认四态（真实 saveActivePage 行为：保存成功/保存失败/取消/放弃）──
    // 用真实画布编辑让 B 产生未保存修改（不注入 projectDirty）。
    {
        QObject* p11 = eng::canvasItem(window);
        eng::invokeVoidArgs(p11, "updateWidgetPos", QVariantList() << 0 << 140 << 150);
        QTest::qWait(50);
        const bool dirtyB = window->property("projectDirty").toBool();
        // 取消：保留 B（含未保存编辑与 dirty）。
        const bool deferred = !eng::invokeBool(window, "openProjectAt", QVariant(aPath));
        QTest::qWait(60);
        const bool confirmActive = window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::invokeVoid0(window, "confirmOpenCancel");
        QTest::qWait(60);
        const QString curAfterCancel = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool dirtyAfterCancel = window->property("projectDirty").toBool();
        const bool confirmClosed = !window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::check(deferred && dirtyB && confirmActive && curAfterCancel == bId && dirtyAfterCancel && confirmClosed,
            QStringLiteral("A-cancel: deferred=%1 dirtyB=%2 confirmActive=%3 cur=%4 dirtyAfter=%5 closed=%6")
                .arg(deferred).arg(dirtyB).arg(confirmActive).arg(curAfterCancel).arg(dirtyAfterCancel).arg(confirmClosed).toLocal8Bit().constData());
    }
    // 放弃：未保存编辑被丢弃，仍打开 A。
    {
        const bool deferred = !eng::invokeBool(window, "openProjectAt", QVariant(aPath));
        QTest::qWait(60);
        const bool confirmActive = window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::invokeVoid0(window, "confirmOpenDiscard");
        QTest::qWait(60);
        // confirmOpenDiscard 打开 A 后按设计落 projectOverview；须显式进入 canvas 才会载入画布。
        eng::activateP11(window);
        eng::invokeVoid0(window, "ensureCanvasLoaded");
        QTest::qWait(200);
        const QString cur = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool confirmClosed = !window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::check(deferred && confirmActive && cur == aId && confirmClosed,
            QStringLiteral("A-discard: deferred=%1 confirmActive=%2 cur=%3 closed=%4").arg(deferred).arg(confirmActive).arg(cur).arg(confirmClosed).toLocal8Bit().constData());
    }
    // 保存成功：A 产生真实未保存修改后选择「保存」→ 保存成功并打开 B。
    {
        QObject* p11 = eng::canvasItem(window);
        // 相对当前位置产生变更：固定坐标可能恰好等于当前吸附位置而被 updateWidgetPos
        // 当作 no-op（位置不变不标脏是正确产品行为），导致测试假失败。
        const QVariantList wsA = eng::canvasWidgets(window);
        const double curX = wsA.isEmpty() ? 96.0
            : wsA.at(0).toMap().value(QStringLiteral("x")).toDouble();
        eng::invokeVoidArgs(p11, "updateWidgetPos", QVariantList() << 0 << (curX + 37) << 120);
        QTest::qWait(50);
        const bool deferred = !eng::invokeBool(window, "openProjectAt", QVariant(bPath));
        QTest::qWait(60);
        const bool confirmActive = window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::invokeVoid0(window, "confirmOpenSave");
        QTest::qWait(60);
        eng::activateP11(window);
        eng::invokeVoid0(window, "ensureCanvasLoaded");
        QTest::qWait(200);
        const QString cur = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool confirmClosed = !window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::check(deferred && confirmActive && cur == bId && confirmClosed,
            QStringLiteral("A-save-success: deferred=%1 confirmActive=%2 cur=%3 closed=%4").arg(deferred).arg(confirmActive).arg(cur).arg(confirmClosed).toLocal8Bit().constData());
    }
    // 保存失败：B 产生真实未保存修改后选择「保存」，但当前工程源路径不可写 → 保存失败 → 保留 B。
    {
        QObject* p11 = eng::canvasItem(window);
        const QVariantList wsB1 = eng::canvasWidgets(window);
        const double curX2 = wsB1.isEmpty() ? 96.0
            : wsB1.at(0).toMap().value(QStringLiteral("x")).toDouble();
        eng::invokeVoidArgs(p11, "updateWidgetPos", QVariantList() << 0 << (curX2 + 37) << 150);
        QTest::qWait(50);
        const bool deferred = !eng::invokeBool(window, "openProjectAt", QVariant(aPath));
        QTest::qWait(60);
        const bool confirmActive = window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        // 让当前画布源路径指向一个不可写的位置（目录本身），使 saveCanvasLayout 必然失败。
        p11->setProperty("projectSourcePath", tmp.path());
        eng::invokeVoid0(window, "confirmOpenSave");
        QTest::qWait(60);
        const QString cur = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool dirtyAfterFail = window->property("projectDirty").toBool();
        const QString err = window->property("lastOpenError").toString();
        const bool confirmClosed = !window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::check(deferred && confirmActive && cur == bId && dirtyAfterFail && !err.isEmpty() && confirmClosed,
            QStringLiteral("A-save-failure: deferred=%1 confirmActive=%2 cur=%3 dirty=%4 err=%5 closed=%6")
                .arg(deferred).arg(confirmActive).arg(cur).arg(dirtyAfterFail).arg(!err.isEmpty()).arg(confirmClosed).toLocal8Bit().constData());
        // 还原可写源路径，保证后续保存落到 B.hy。
        p11->setProperty("projectSourcePath", bPath);
        eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(150);
    }

    // ── F. 两种打开失败路径（分别验证，不混为一谈）──
    // 路径一：Controller 首次读取工程即失败（损坏文件）→ 旧工程（含未保存编辑）完全未被修改。
    {
        // B 产生真实未保存修改（相对位移，避免固定坐标恰好等于吸附位置而被当 no-op）。
        QObject* p11 = eng::canvasItem(window);
        const QVariantList wsB2 = eng::canvasWidgets(window);
        const double curX3 = wsB2.isEmpty() ? 96.0
            : wsB2.at(0).toMap().value(QStringLiteral("x")).toDouble();
        eng::invokeVoidArgs(p11, "updateWidgetPos", QVariantList() << 0 << (curX3 + 37) << 160);
        QTest::qWait(50);
        const bool dirtyBefore = window->property("projectDirty").toBool();
        const int nBefore = eng::canvasWidgets(window).size();
        // 直接调用 _doOpen（绕过确认），模拟 Controller 读取失败。
        QVariant openResult;
        const bool invoked = QMetaObject::invokeMethod(window, "_doOpen", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, openResult), Q_ARG(QVariant, QVariant(corruptPath)),
            Q_ARG(QVariant, QVariant(false)));
        eng::check(invoked, "F-path1 actual open transaction was invoked");
        const bool opened = openResult.toBool();
        QTest::qWait(60);
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int nAfter = eng::canvasWidgets(window).size();
        const bool dirtyAfter = window->property("projectDirty").toBool();
        const QVariantMap cat = controller.userComponentCatalog();
        bool catalogIsB = false;
        for (const QVariant& c : cat.value(QStringLiteral("components")).toList())
            if (c.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("def-B")) catalogIsB = true;
        eng::check(!opened && dirtyBefore && curId == bId && nAfter == nBefore && dirtyAfter && catalogIsB,
            QStringLiteral("F-path1 controller-read-fail: opened=%1 dirtyBefore=%2 cur=%3 nBefore=%4 nAfter=%5 dirtyAfter=%6 catalogIsB=%7")
                .arg(opened).arg(dirtyBefore).arg(curId).arg(nBefore).arg(nAfter).arg(dirtyAfter).arg(catalogIsB).toLocal8Bit().constData());
        // 清理本步产生的未保存修改（保存回 B.hy），回到干净态。
        window->setProperty("currentProjectFilePath", bPath);
        eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(150);
    }
    // 路径二：Controller 已解析目标工程，但画布装载失败 → 恢复旧工程 B 的完整编辑态与 Controller 状态。
    {
        const bool dirtyBefore = window->property("projectDirty").toBool();
        // 失败路径只需 _doOpen 解析/装载失败并回滚，不进入 canvas（进入会触发额外画布行为）。
        eng::invokeBool(window, "openProjectAt", QVariant(badItemsPath));
        QTest::qWait(250);
        const QVariantMap m = window->property("currentProject").toMap();
        const QString curId = m.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        const QString err = window->property("lastOpenError").toString();
        const QVariantMap cat = controller.userComponentCatalog();
        bool catalogIsB = false;
        for (const QVariant& c : cat.value(QStringLiteral("components")).toList())
            if (c.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("def-B")) catalogIsB = true;
        const bool noPending = window->property("pendingCanvasWidgetLabel").toString().isEmpty()
            && window->property("pendingCanvasKitInfo").toMap().isEmpty();
        eng::check(dirtyBefore == false && curId == bId && n == 3 && !err.isEmpty() && catalogIsB && noPending,
            QStringLiteral("F-path2 canvas-load-fail: dirtyBefore=%1 cur=%2 widgets=%3 errorReported=%4 catalogIsB=%5 noPending=%6")
                .arg(dirtyBefore).arg(curId).arg(n).arg(!err.isEmpty()).arg(catalogIsB).arg(noPending).toLocal8Bit().constData());
    }
    // #6 续：路径二回滚后保存 B，验证文件仍为 B 的内容（Controller 状态已恢复，不污染 B）。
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

    // ── G. 新建工程 / 退出保护 + 真实鼠标点击确认对话框（不调用内部函数）──
    {
        window->setProperty("allowRealQuit", false);  // 测试中不真正退出进程
        // 载入 A 并产生真实未保存修改。
        eng::openAndLoad(window, aPath);
        eng::invokeVoidArgs(eng::canvasItem(window), "updateWidgetPos", QVariantList() << 0 << 200 << 200);
        QTest::qWait(50);
        const bool dirtyG = window->property("projectDirty").toBool();

        // 新建保护：dirty 时 requestNewProject 不得直接创建（openConfirm 拦截，action=new）。
        eng::invokeVoidArgs(window, "requestNewProject", QVariantList() << QVariant(QStringLiteral("session-newguard")));
        QTest::qWait(50);
        const QVariantMap nc = window->property("openConfirm").toMap();
        const QString curAfterNewReq = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        eng::check(dirtyG && nc.value(QStringLiteral("active")).toBool()
            && nc.value(QStringLiteral("action")).toString() == QStringLiteral("new") && curAfterNewReq == aId,
            QStringLiteral("G-new-guard: dirty=%1 confirmActive=%2 action=%3 cur=%4").arg(dirtyG)
                .arg(nc.value(QStringLiteral("active")).toBool()).arg(nc.value(QStringLiteral("action")).toString()).arg(curAfterNewReq).toLocal8Bit().constData());
        // 放弃 → 真正新建（新身份，非 A）。
        eng::invokeVoid0(window, "confirmOpenDiscard");
        QTest::qWait(150);
        const QString newProjId = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool readyNew = window->property("projectReady").toBool();
        eng::check(!newProjId.isEmpty() && newProjId != aId && readyNew,
            QStringLiteral("G-new-discard: newId=%1 notA=%2 ready=%3").arg(newProjId).arg(newProjId != aId).arg(readyNew).toLocal8Bit().constData());

        // 退出保护：dirty 时 requestExit → openConfirm(action=exit)；onClosing 亦拦截。
        eng::openAndLoad(window, aPath);
        eng::invokeVoidArgs(eng::canvasItem(window), "updateWidgetPos", QVariantList() << 0 << 210 << 210);
        QTest::qWait(50);
        eng::invokeVoid0(window, "requestExit");
        QTest::qWait(50);
        const QVariantMap ec = window->property("openConfirm").toMap();
        eng::check(ec.value(QStringLiteral("active")).toBool() && ec.value(QStringLiteral("action")).toString() == QStringLiteral("exit"),
            QStringLiteral("G-exit-guard: confirmActive=%1 action=%2").arg(ec.value(QStringLiteral("active")).toBool()).arg(ec.value(QStringLiteral("action")).toString()).toLocal8Bit().constData());
        // 退出确认「放弃」→ 发起退出（_exitRequested=true；allowRealQuit=false 时测试进程不真正退出）。
        eng::invokeVoid0(window, "confirmOpenDiscard");
        QTest::qWait(50);
        const bool exitRequested = window->property("_exitRequested").toBool();
        eng::check(exitRequested,
            QStringLiteral("G-exit-discard: exitRequested=%1").arg(exitRequested).toLocal8Bit().constData());

        // 真实鼠标点击验证（不调用内部函数）：dirty 时打开确认对话框，点击「取消/放弃」完成操作。
        // 清理 G-exit 段遗留状态：exit 确认「放弃」因 allowRealQuit=false 不关闭进程、且不清除 dirty；
        // 先保存当前工程 A 清空未保存标记，使后续 openProjectAt(B) 直接进入、不被再次拦截。
        eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(120);
        eng::openAndLoad(window, bPath);
        eng::invokeVoidArgs(eng::canvasItem(window), "updateWidgetPos", QVariantList() << 0 << 220 << 220);
        QTest::qWait(50);
        eng::invokeBool(window, "openProjectAt", QVariant(aPath));  // dirty → 显示确认对话框
        QTest::qWait(250);
        auto clickButton = [&](const char* name) {
            QObject* btn = window->findChild<QObject*>(QString::fromUtf8(name));
            QQuickItem* it = qobject_cast<QQuickItem*>(btn);
            const QPointF center = it->mapToItem(it->window()->contentItem(), QPointF(it->width() / 2.0, it->height() / 2.0));
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center.toPoint());
        };
        // 对话框可见时抓取真实 QML 渲染像素（1920×1080 与 1280×720 各一），非伪造。
        window->grabWindow().save(tmp.filePath(QStringLiteral("open_confirm_1920.png")));
        window->resize(1280, 720);
        QTest::qWait(120);
        window->grabWindow().save(tmp.filePath(QStringLiteral("open_confirm_1280.png")));
        window->resize(1920, 1080);
        QTest::qWait(120);
        // 点击「取消」→ 保留 B（对话框关闭）。
        clickButton("openConfirmCancel");
        QTest::qWait(80);
        const QString curAfterCancelClick = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        const bool confirmClosedAfterClick = !window->property("openConfirm").value<QVariantMap>().value(QStringLiteral("active")).toBool();
        eng::check(curAfterCancelClick == bId && confirmClosedAfterClick,
            QStringLiteral("G-mouse-cancel: cur=%1 closed=%2").arg(curAfterCancelClick).arg(confirmClosedAfterClick).toLocal8Bit().constData());
        // 再次触发确认，点击「放弃」→ 打开 A。
        eng::invokeBool(window, "openProjectAt", QVariant(aPath));
        QTest::qWait(80);
        clickButton("openConfirmDiscard");
        QTest::qWait(200);
        eng::invokeVoid0(window, "ensureCanvasLoaded");
        QTest::qWait(150);
        const QString curAfterDiscardClick = window->property("currentProject").value<QVariantMap>().value(QStringLiteral("projectId")).toString();
        eng::check(curAfterDiscardClick == aId,
            QStringLiteral("G-mouse-discard: cur=%1").arg(curAfterDiscardClick).toLocal8Bit().constData());
    }

    // #1177 P0-B/P1：验证 C++ 边界 url→本地路径转换（codex review P1）。
    {
        const QString r1 = controller.urlToLocalFile(QStringLiteral("file:///C:/a/b.hy"));
        const QString r2 = controller.urlToLocalFile(QStringLiteral("file:///Users/me/b.hy"));
        const QString r3 = controller.urlToLocalFile(QStringLiteral("C:/a/b.hy"));
#ifdef Q_OS_WIN
        const QString driveFile = QStringLiteral("C:/a/b.hy");
#else
        const QString driveFile = QStringLiteral("/C:/a/b.hy");
#endif
        eng::check(r1 == driveFile && r2 == QStringLiteral("/Users/me/b.hy") && r3 == QStringLiteral("C:/a/b.hy"),
            QStringLiteral("P1 urlToLocalFile: r1=%1 r2=%2 r3=%3").arg(r1).arg(r2).arg(r3).toLocal8Bit().constData());
    }

    // ZT110: actual bottom status follows ownership, not the old timed
    // string. Existing project transitions and storage are used unmodified.
    window->resize(1280,720);QTest::qWait(200);
    const auto status=[&]() {
        auto *text=window->findChild<QQuickItem*>(QStringLiteral("workbenchStatusMessage"));
        return text && text->isVisible()?text->property("text").toString():QString();
    };
    const auto owner=[&]() { return window->property("projectFeedbackKey").toString(); };
    const auto pathNow=[&]() {return window->property("currentProjectFilePath").toString();};
    const auto bytes=[](const QString& path){QFile f(path);return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();};
    const auto clickControl=[&](const QString& name) {
        auto *item=window->findChild<QQuickItem*>(name);
        if(!item || !item->isVisible() || !item->isEnabled()) return false;
        const QPoint center=item->mapToItem(window->contentItem(),QPointF(item->width()/2,item->height()/2)).toPoint();
        if(!QRect(QPoint(0,0),window->size()).contains(center)) return false;
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,center);QTest::qWait(100);
        return true;
    };
    const auto snap=[&](const QString& name) {
        const QString evidence=qEnvironmentVariable("HUAYAN_PROJECT_FEEDBACK_EVIDENCE_DIR");
        if(!evidence.isEmpty()) eng::check(window->grabWindow().save(QDir(evidence).filePath(name+".png")),"ZT110 actual shell screenshot");
    };
    const auto late=[&](const QString& msg,const QString& oldKey) {
        QVariant answer;
        return QMetaObject::invokeMethod(window,"showProjectStatus",Q_RETURN_ARG(QVariant,answer),
            Q_ARG(QVariant,QVariant(msg)),Q_ARG(QVariant,QVariant(oldKey))) && !answer.toBool();
    };
    // Clear only the prior test's transient message before running the
    // reproduction. The real timer is tested independently below.
    QMetaObject::invokeMethod(window,"showStatus",Q_ARG(QVariant,QVariant(QString())));
    eng::openAndLoad(window,aPath);QTest::qWait(180);
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().contains(aPath),
        "ZT110 actual canvas save exposes the current A path in Shell");
    const QString scopeA=owner();
    snap("a-saved");
    const QByteArray aSaved=bytes(aPath), bBefore=bytes(bPath);
    QElapsedTimer switchClock;switchClock.start();
    eng::check(eng::invokeBool(window,"openProjectAt",QVariant(bPath)),"ZT110 actual A to B open command succeeds");
    QTest::qWait(200);
    const QString scopeB=owner();
    eng::check(switchClock.elapsed()<5000 && pathNow()==bPath && scopeB!=scopeA
        && status().contains(bPath) && !status().contains(aPath),
        "ZT110 within original five-second timer B status replaces A's saved path");
    eng::check(bytes(aPath)==aSaved && bytes(bPath)==bBefore && !window->property("projectDirty").toBool(),
        "ZT110 switching feedback itself never changes either file or dirty state");
    snap("b-opened-before-a-timer");
    const QString openedB=status();
    eng::check(late(QStringLiteral("已保存：")+aPath,scopeA) && status()==openedB,
        "ZT110 defensive callback with captured old A session key cannot overwrite B status (no fake async save)");
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().contains(bPath)
        && status().startsWith(QStringLiteral("已保存：")),"ZT110 overview save publishes exact current B feedback");
    snap("b-overview-saved");
    const QString copyPath=tmp.filePath(QStringLiteral("B-copy.hy"));
    if(!eng::invokeBool(window,"saveProjectToPath",QVariant(copyPath))) {
        eng::check(false,"ZT110 real Save As command");return 1;
    }
    QTest::qWait(150);
    const QString copiedScope=owner();
    eng::check(pathNow()==copyPath && copiedScope!=scopeB
        && window->property("currentProject").toMap().value("projectId").toString()==bId
        && status().contains(copyPath) && !bytes(copyPath).isEmpty() && bytes(copyPath)==bytes(bPath),
        "ZT110 Save As same project ID transfers path-scoped feedback and preserves exact exported bytes");
    eng::check(late(QStringLiteral("已保存：")+bPath,scopeB) && status().contains(copyPath),
        "ZT110 late B-original-path feedback cannot replace same-ID copy feedback");
    snap("b-copy-saved");
    eng::check(eng::invokeBool(window,"openProjectAt",QVariant(copyPath)),"ZT110 real reopen same ID and same path");
    QTest::qWait(150);
    const QString reopenedScope=owner();
    eng::check(reopenedScope!=copiedScope && late(QStringLiteral("旧会话迟到反馈"),copiedScope) && status().contains(copyPath),
        "ZT110 same-file reopen invalidates previous generation feedback");
    const auto copyAuthority=controller.editingDocument();
    const auto copyRevision=controller.editingRevision();
    const QByteArray copyBytes=bytes(copyPath);
    eng::check(!eng::invokeBool(window,"openProjectAt",QVariant(corruptPath)) && pathNow()==copyPath
        && owner()==reopenedScope && status().contains(QStringLiteral("打开失败")) && status().contains(corruptPath)
        && controller.editingDocument()==copyAuthority && controller.editingRevision()==copyRevision
        && bytes(copyPath)==copyBytes && !window->property("projectDirty").toBool(),
        "ZT110 genuine malformed open reports exact failure and preserves current B-copy authority/revision/file");
    snap("failed-open-current-copy");
    eng::activateP11(window);QTest::qWait(180);
    eng::invokeVoidArgs(eng::canvasItem(window),"updateWidgetPos",QVariantList()<<0<<246<<246);
    QTest::qWait(100);
    const auto beforeCancel=controller.editingDocument();
    const auto cancelRevision=controller.editingRevision();
    const QString beforeCancelStatus=status();
    eng::check(window->property("projectDirty").toBool()
        && !eng::invokeBool(window,"openProjectAt",QVariant(aPath))
        && window->property("openConfirm").toMap().value("active").toBool(),
        "ZT110 actual dirty project switch requires confirmation");
    QTest::qWait(150);
    eng::check(clickControl(QStringLiteral("openConfirmCancel")) && pathNow()==copyPath && owner()==reopenedScope
        && !window->property("openConfirm").toMap().value("active").toBool()
        && window->property("projectDirty").toBool() && controller.editingDocument()==beforeCancel
        && controller.editingRevision()==cancelRevision && bytes(copyPath)==copyBytes
        && status()==beforeCancelStatus && !status().contains(aPath),
        "ZT110 real pointer cancel keeps valid old feedback and unsaved authority; no false new-project success");
    snap("cancel-current-copy");
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().contains(copyPath),
        "ZT110 canvas save after cancel publishes actual B-copy result");
    // Actual existing application error path, intentionally unscoped.
    QVariant rejected;
    QMetaObject::invokeMethod(window,"navigateTo",Q_RETURN_ARG(QVariant,rejected),
        Q_ARG(QVariant,QVariant(QStringLiteral("feedback.invalid.intent"))),Q_ARG(QVariant,QVariant(QVariantMap())));
    const QString globalError=status();
    eng::check(!rejected.toBool() && globalError.contains(QStringLiteral("无法定位目标"))
        && window->property("statusFeedbackOwner").toString().isEmpty(),"ZT110 existing global error path retains unscoped feedback");
    eng::check(eng::invokeBool(window,"openProjectAt",QVariant(aPath)) && status()==globalError,
        "ZT110 successful switch does not erase important unscoped feedback");
    eng::check(clickControl(QStringLiteral("topbar-validate")) && window->property("validationRan").toBool()
        && status()==globalError,"ZT110 real validation cannot overwrite active global error with normal summary");
    snap("global-error-kept");
    QTest::qWait(5200);
    eng::check(window->property("statusMessage").toString().isEmpty()
        && window->property("statusFeedbackOwner").toString().isEmpty() && !status().isEmpty(),
        "ZT110 same five-second timer clears message and owner and reveals steady engineering status");
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().contains(aPath),
        "ZT110 next explicit save reports A after global feedback expires");
    const auto preValidateAuthority=controller.editingDocument();const auto preValidateRevision=controller.editingRevision();const auto preValidateBytes=bytes(aPath);
    eng::check(clickControl(QStringLiteral("topbar-validate")) && window->property("validationRan").toBool()
        && status().contains(QStringLiteral("校验完成"))
        && status().contains(QString::number(window->property("validationErrors").toList().size())+QStringLiteral(" 项错误"))
        && status().contains(QString::number(window->property("validationWarnings").toList().size())+QStringLiteral(" 项警告"))
        && controller.editingDocument()==preValidateAuthority && controller.editingRevision()==preValidateRevision
        && bytes(aPath)==preValidateBytes && !window->property("projectDirty").toBool(),
        "ZT110 actual validation status uses current result counts, not old save text, with no edit or file write");
    snap("a-validated");

    // ZT110: formal CI exposed routine point-success feedback being treated
    // as an unscoped protected error. Exercise the real project command and
    // confirm persistence, a protected refusal, correction, and another
    // engineering operation that saves directly from the page manager.
    const auto addTag=[&](const QString& name,const QString& type) {
        QVariant result;
        return QMetaObject::invokeMethod(window,"addProjectTag",Q_RETURN_ARG(QVariant,result),
            Q_ARG(QVariant,QVariant(QVariantMap{{"name",name},{"dataType",type}}))) && result.toBool();
    };
    const QString tagName=QStringLiteral("zt110.feedback.pressure");
    const QString beforeTagKey=owner();
    eng::check(addTag(tagName,"double") && status().contains(tagName)
        && window->property("statusFeedbackOwner").toString()==beforeTagKey
        && !window->property("statusFeedbackProtected").toBool()
        && window->property("projectDirty").toBool(),
        "ZT110 routine real point creation is current-scope feedback, not a global error");
    snap("point-added-current-a");
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().startsWith(QStringLiteral("已保存"))
        && status().contains(aPath) && !status().contains(tagName),
        "ZT110 genuine save now replaces normal point creation feedback");
    ProjectDocumentController reopenedPoint;
    const auto reopenedPointDoc=reopenedPoint.loadProject(aPath);
    bool foundPoint=false;
    for(const auto& value:reopenedPointDoc.value("project").toMap().value("tags").toList())
        if(value.toMap().value("name")==tagName) foundPoint=true;
    eng::check(foundPoint,"ZT110 actual persisted point independently reopens");

    const int beforeRefusal=controller.editingRevision();
    eng::check(!addTag("zt110.invalid.type","unsupported")
        && status().contains(QStringLiteral("不支持的点位数据类型"))
        && window->property("statusFeedbackOwner").toString()==owner()
        && window->property("statusFeedbackProtected").toBool()
        && controller.editingRevision()==beforeRefusal
        && !window->property("projectDirty").toBool(),
        "ZT110 actual project rejection is protected and scoped without mutating authority");
    const QString refused=status();
    eng::check(clickControl(QStringLiteral("topbar-save")) && status()==refused
        && controller.editingRevision()>=beforeRefusal && !window->property("projectDirty").toBool(),
        "ZT110 unrelated successful Save does not conceal a rejected point operation");
    snap("point-refusal-kept-after-save");
    // Same-session explicit correction is allowed to replace its own refusal.
    eng::check(addTag("zt110.valid.type","double")
        && status().contains(QStringLiteral("zt110.valid.type")) && !window->property("statusFeedbackProtected").toBool()
        && clickControl(QStringLiteral("topbar-save")) && status().startsWith(QStringLiteral("已保存")),
        "ZT110 actual corrected action and save replace the previous refusal");
    eng::check(!addTag("zt110.next.invalid","unsupported"),"ZT110 second genuine scoped refusal");
    eng::check(eng::invokeBool(window,"openProjectAt",QVariant(bPath)) && status().contains(bPath)
        && !status().contains(QStringLiteral("不支持的点位数据类型"))
        && !window->property("statusFeedbackProtected").toBool(),
        "ZT110 successful different-project transition clears only old protected project feedback");
    QMetaObject::invokeMethod(window,"activatePage",Q_ARG(QVariant,QVariant(QStringLiteral("pageManager"))));
    QTest::qWait(200);
    auto* pageLoader=window->findChild<QObject*>(QStringLiteral("pageHost"));
    auto* pageManager=pageLoader?pageLoader->property("item").value<QObject*>():nullptr;
    const int pagesBefore=controller.editingDocument().value("project").toMap().value("pages").toList().size();
    eng::check(pageManager && QMetaObject::invokeMethod(pageManager,"addPage")
        && controller.editingDocument().value("project").toMap().value("pages").toList().size()==pagesBefore+1
        && status().contains(QStringLiteral("已创建并保存"))
        && window->property("statusFeedbackOwner").toString()==owner()
        && !window->property("statusFeedbackProtected").toBool(),
        "ZT110 real page manager direct create/save owns current-scope routine feedback");
    snap("page-created-current-b");
    eng::check(clickControl(QStringLiteral("topbar-save")) && status().startsWith(QStringLiteral("已保存"))
        && status().contains(bPath),"ZT110 later normal project save replaces page-manager result");

    std::printf(eng::g_failures == 0
        ? "PROJECT-SESSION PASS (switch/cancel/rollback, real-edit dirty, save-success/failure/cancel/discard, two failure paths, controller-state restored, no residual, new/exit protection, mouse-operated confirm dialog, dialog screenshots)\n"
        : "PROJECT-SESSION FAIL (%d failures)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
