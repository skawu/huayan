// canvas_fidelity_main.cpp — #1177 P0-B 任务三：画布→canonical 完整数据保真
//
// 必须经由 HyCanvasPanel 的真实 loadCanvasLayout/saveCanvasLayout（而非仅 C++ Controller）。
// 验证：projectId 正式 UUID 身份、对象 ID/未编辑对象不丢、width/height/properties/bindingModels
// 往返正确、未修改的 item/page 扩展字段保留、revision sequence 符合契约、写入失败不显示成功。
// 夹具含多页面与未知字段（合法测试工程）。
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
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUuid>
#include <QRegularExpression>
#include <cstdio>

#include "engineering_helpers.h"

namespace {
// 多页面 + 未知字段合法测试工程（page-1 含 3 对象，其一带 item 级未知字段；page-2 含 1 对象与 page 级未知字段）。
// 注意：合法扩展仅限 item/page 级 opaque slot（如 z_custom_ext / x_page_ext）；metadata 等核心字段
// 不允许未知字段（遵循现有 ProjectDocument Schema，不修改契约）。
QString fidelityFixture(const QString& id)
{
    return QStringLiteral(
        "{\n"
        "  \"schemaVersion\": \"1.0.0\",\n"
        "  \"metadata\": { \"id\": \"%1\", \"name\": \"session-fidelity\" },\n"
        "  \"revision\": { \"revisionId\": \"%2\", \"sequence\": 0, \"parentRevision\": null,\n"
        "    \"committedAt\": \"2026-12-22T00:00:00Z\", \"committedBy\": \"canvas-fidelity-test\",\n"
        "    \"changeSummary\": \"Canvas fidelity fixture\" },\n"
        "  \"content\": {\n"
        "    \"presentation\": {\n"
        "      \"entryPageId\": \"page-1\",\n"
        "      \"pages\": [\n"
        "        { \"id\": \"page-1\", \"title\": \"主画面\", \"items\": [\n"
        "          { \"id\": \"m-0\", \"type\": \"IndustrialMetricCard\", \"x\": 96, \"y\": 90,\n"
        "            \"width\": 240, \"height\": 120, \"properties\": { \"title\": \"压力\" },\n"
        "            \"sourceVersion\": \"2.4.1\", \"inherit\": true,\n"
        "            \"bindingModels\": [ { \"id\": \"bm.m-0\", \"sourceType\": \"tag\", \"sourceRef\": \"pressure\", \"targetProperty\": \"value\" } ] },\n"
        "          { \"id\": \"m-1\", \"type\": \"IndustrialMetricCard\", \"x\": 360, \"y\": 90,\n"
        "            \"width\": 240, \"height\": 120, \"properties\": { \"title\": \"流量\" },\n"
        "            \"bindingModels\": [ { \"id\": \"bm.m-1\", \"sourceType\": \"tag\", \"sourceRef\": \"flow\", \"targetProperty\": \"value\" } ] },\n"
        "          { \"id\": \"m-2\", \"type\": \"IndustrialMetricCard\", \"x\": 96, \"y\": 240,\n"
        "            \"width\": 240, \"height\": 120, \"properties\": { \"title\": \"液位\" },\n"
        "            \"bindingModels\": [ { \"id\": \"bm.m-2\", \"sourceType\": \"tag\", \"sourceRef\": \"level\", \"targetProperty\": \"value\" } ],\n"
        "            \"z_custom_ext\": \"keep-me\" }\n"
        "        ], \"x_page_ext\": 17 },\n"
        "        { \"id\": \"page-2\", \"title\": \"趋势\", \"x_page_ext\": 42, \"items\": [\n"
        "          { \"id\": \"t-0\", \"type\": \"TrendChart\", \"x\": 96, \"y\": 90,\n"
        "            \"width\": 480, \"height\": 240, \"properties\": { \"title\": \"趋势图\" }, \"bindingModels\": [] }\n"
        "        ] }\n"
        "      ]\n"
        "    }\n"
        "  }\n"
        "}\n").arg(id).arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    ProjectDocumentController controller;
    QObject::connect(&app, &QGuiApplication::aboutToQuit, &controller, &QObject::deleteLater);
    QTemporaryDir tmp;
    const QString path = tmp.filePath(QStringLiteral("fidelity.hy"));
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    {
        QFile f(path);
        const QByteArray fixture = fidelityFixture(id).toUtf8();
        if (!f.open(QIODevice::WriteOnly) || f.write(fixture) != fixture.size()) {
            std::printf("FAIL: fixture creation\n"); return 1;
        }
        f.close();
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(300);
    eng::activateP11(window);

    // ── 经画布真实 loadCanvasLayout 打开（非仅 C++ Controller） ──
    eng::openAndLoad(window, path);
    {
        const QVariantMap p = window->property("currentProject").toMap();
        const QString curId = p.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        // pageModel 是画布（HyCanvasPanel）的属性，不是 Shell/Window 的属性。
        QObject* p11 = eng::canvasItem(window);
        const QVariantList pm = p11 ? p11->property("pageModel").toList() : QVariantList();
        // projectId 必须为正式 UUID 身份，且与夹具一致；当前页对象数 = 3。
        QRegularExpression uuidRe(QStringLiteral("^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$"));
        eng::check(curId == id && uuidRe.match(curId).hasMatch() && n == 3,
            QStringLiteral("load via canvas: projectId=%1 isUUID=%2 widgets=%3").arg(curId).arg(uuidRe.match(curId).hasMatch()).arg(n).toLocal8Bit().constData());
        eng::check(pm.size() == 2, QStringLiteral("multi-page: pageModel size=%1").arg(pm.size()).toLocal8Bit().constData());
        // Never index an empty model after failed admission. Report the real
        // failure and let CTest fail rather than aborting on QList::at().
        if (curId != id || n != 3 || pm.size() != 2) return 1;
    }

    // ── 编辑一个对象几何（画布内部模型用 w/h 键：w 240 → 320），保留其余对象 ──
    {
        QObject* p11 = eng::canvasItem(window);
        QVariantList ws = p11->property("canvasWidgets").value<QVariantList>();
        QVariantMap w0 = ws.at(0).toMap();
        w0[QStringLiteral("w")] = 320.0;
        // Change both fields from the original disk baseline before saving.
        // Otherwise a no-op baseline copy could falsely pass this regression.
        w0[QStringLiteral("sourceVersion")] = QStringLiteral("2.5.0");
        w0[QStringLiteral("inherit")] = false;
        ws[0] = w0;
        p11->setProperty("canvasWidgets", ws);
        QTest::qWait(50);
    }

    // ── 经画布真实 saveCanvasLayout 保存 ──
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(200);

    // ── 文件级保真校验（item/page 级 opaque slot + 多页面 + 几何/Binding + revision） ──
    {
        const QVariantMap raw = eng::readRaw(path);
        const QVariantMap meta = raw.value(QStringLiteral("metadata")).toMap();
        const QVariantMap rev = raw.value(QStringLiteral("revision")).toMap();
        const QVariantList pages = raw.value(QStringLiteral("content")).toMap()
            .value(QStringLiteral("presentation")).toMap()
            .value(QStringLiteral("pages")).toList();
        // 多页面保留。
        const bool twoPages = (pages.size() == 2);
        // 各页面对象总数（page-1:3 + page-2:1 = 4）。
        int totalItems = 0; for (const QVariant& pg : pages) totalItems += pg.toMap().value(QStringLiteral("items")).toList().size();
        // 编辑几何与 bindingModels 保留；未编辑对象不丢；item 级未知字段保留。
        bool geomOk = false, bindingsOk = false, unknownItemOk = false, uneditedOk = true;
        bool versionPinOk = false;
        for (const QVariant& pg : pages) {
            for (const QVariant& it : pg.toMap().value(QStringLiteral("items")).toList()) {
                const QVariantMap m = it.toMap();
                if (m.value(QStringLiteral("id")).toString() == QStringLiteral("m-0")) {
                    geomOk = (m.value(QStringLiteral("width")).toDouble() == 320.0);
                    bindingsOk = !m.value(QStringLiteral("bindingModels")).toList().isEmpty();
                    versionPinOk = m.value(QStringLiteral("sourceVersion")).toString()
                        == QStringLiteral("2.5.0")
                        && m.contains(QStringLiteral("inherit"))
                        && !m.value(QStringLiteral("inherit")).toBool();
                }
                if (m.value(QStringLiteral("id")).toString() == QStringLiteral("m-2"))
                    unknownItemOk = m.value(QStringLiteral("z_custom_ext")).toString() == QStringLiteral("keep-me");
                if (m.value(QStringLiteral("id")).toString() == QStringLiteral("m-1")
                        && (m.value(QStringLiteral("width")).toDouble() != 240.0))
                    uneditedOk = false;
            }
        }
        // page 级未知字段保留。
        bool unknownPageOk = false, unknownEditedPageOk = false;
        for (const QVariant& pg : pages) {
            const QVariantMap page = pg.toMap();
            if (page.value(QStringLiteral("id")).toString() == QStringLiteral("page-2")
                    && page.value(QStringLiteral("x_page_ext")).toDouble() == 42.0)
                unknownPageOk = true;
            if (page.value(QStringLiteral("id")).toString() == QStringLiteral("page-1")
                    && page.value(QStringLiteral("x_page_ext")).toDouble() == 17.0)
                unknownEditedPageOk = true;
        }
        // revision sequence 推进（0 → 1）。
        const int seq = rev.value(QStringLiteral("sequence")).toInt();
        // 合法扩展保真：item/page 级未知字段（z_custom_ext / x_page_ext）保留；metadata 等核心字段
        // 不允许未知字段（遵循现有 ProjectDocument Schema）。
        (void)meta;
        eng::check(twoPages && totalItems == 4 && geomOk && bindingsOk && unknownItemOk && uneditedOk
                && unknownPageOk && unknownEditedPageOk && versionPinOk && seq == 1,
            QStringLiteral("file fidelity: twoPages=%1 items=%2 geom=%3 binds=%4 unknownItem=%5 unedited=%6 unknownPage=%7 editedPage=%8 versionPin=%9 sequence=%10")
                .arg(twoPages).arg(totalItems).arg(geomOk).arg(bindingsOk).arg(unknownItemOk)
                .arg(uneditedOk).arg(unknownPageOk).arg(unknownEditedPageOk).arg(versionPinOk).arg(seq).toLocal8Bit().constData());
    }

    // ── 重开（模拟退出后新进程打开）验证可恢复 ──
    eng::openAndLoad(window, path);
    {
        const int n = eng::canvasWidgets(window).size();
        const QVariantList ws = eng::canvasWidgets(window);
        double w0 = -1; bool bm0 = false, pinRestored = false;
        for (const QVariant& w : ws) {
            const QVariantMap m = w.toMap();
            if (m.value(QStringLiteral("id")).toString() == QStringLiteral("m-0")) {
                w0 = m.value(QStringLiteral("w")).toDouble();
                bm0 = !m.value(QStringLiteral("bindingModels")).toList().isEmpty();
                pinRestored = m.value(QStringLiteral("sourceVersion")).toString()
                    == QStringLiteral("2.5.0")
                    && m.contains(QStringLiteral("inherit"))
                    && !m.value(QStringLiteral("inherit")).toBool();
            }
        }
        eng::check(n == 3 && w0 == 320.0 && bm0 && pinRestored,
            QStringLiteral("reopen recoverable: widgets=%1 w0=%2 bindings=%3 versionPin=%4")
                .arg(n).arg(w0).arg(bm0).arg(pinRestored).toLocal8Bit().constData());
    }

    // ── 写入失败不得显示成功 ──
    {
        QObject* p11 = eng::canvasItem(window);
        p11->setProperty("projectSourcePath", tmp.filePath(QStringLiteral("__no_such_dir__/x.hy")));
        QVariant saveOk;
        QMetaObject::invokeMethod(p11, "saveCanvasLayout", Q_RETURN_ARG(QVariant, saveOk));
        const int seqBefore = eng::readRaw(path).value(QStringLiteral("revision")).toMap().value(QStringLiteral("sequence")).toInt();
        eng::check(!saveOk.toBool() && seqBefore == 1,
            QStringLiteral("write-failure not success: saveOk=%1 sequenceUnchanged=%2").arg(!saveOk.toBool()).arg(seqBefore == 1).toLocal8Bit().constData());
    }

    // #1177 UX-P0: actual page lifecycle against the ONE editing authority.
    // Former canvas buttons modified only pageModel; such fake tabs were lost
    // by every save because canonical _loadedPages never changed.
    {
        QObject* p11 = eng::canvasItem(window);
        if (!p11) {
            eng::check(false, "canvas available for page lifecycle");
        } else {
            p11->setProperty("projectSourcePath", path);
            const int baselineRevision = controller.editingRevision();
            const QVariantMap stalePage = controller.addEditingPage(
                QStringLiteral("不应出现"), baselineRevision - 1);
            eng::check(stalePage.isEmpty()
                    && controller.editingRevision() == baselineRevision
                    && controller.editingDocument().value(QStringLiteral("project"))
                       .toMap().value(QStringLiteral("pages")).toList().size() == 2,
                "stale revision cannot create a phantom canonical page");
            QVariant created;
            const bool invoked = QMetaObject::invokeMethod(
                p11, "createCanvasPage", Q_RETURN_ARG(QVariant, created));
            const QVariantList tabs = p11->property("pageModel").toList();
            const QVariantList authorityPages = controller.editingDocument()
                .value(QStringLiteral("project")).toMap()
                .value(QStringLiteral("pages")).toList();
            eng::check(invoked && created.toBool() && tabs.size() == 3
                    && authorityPages.size() == 3,
                "new canvas page exists in tabs AND authoritative editing document");
            if (created.toBool()) {
                QVariant inserted;
                const QVariantMap component{
                    {QStringLiteral("type"), QStringLiteral("Text")},
                    {QStringLiteral("displayName"), QStringLiteral("新页面说明")}};
                const bool dispatched = QMetaObject::invokeMethod(p11, "insertCanvasComponent",
                    Q_RETURN_ARG(QVariant, inserted),
                    Q_ARG(QVariant, QVariant(component)),
                    Q_ARG(QVariant, QVariant(40)),
                    Q_ARG(QVariant, QVariant(60)));
                eng::check(dispatched && inserted.toBool()
                        && p11->property("canvasWidgets").toList().size() == 1,
                    "new canonical page accepts a real canvas component");
                // Clicking an already selected tab must be a no-op, especially
                // for Undo/Redo. Previously applyPageIndex unconditionally
                // reset history, losing the user's last editing action.
                const bool undoBefore = p11->property("canUndo").toBool();
                const bool samePageInvoked = QMetaObject::invokeMethod(
                    p11, "applyPageIndex", Q_ARG(QVariant, QVariant(2)));
                eng::check(samePageInvoked && undoBefore
                        && p11->property("canUndo").toBool(),
                    "reselecting the active page preserves Undo history");
                eng::invokeVoid0(window, "saveActivePage");
                QTest::qWait(150);
                QVariantList saved = eng::readRaw(path)
                    .value(QStringLiteral("content")).toMap()
                    .value(QStringLiteral("presentation")).toMap()
                    .value(QStringLiteral("pages")).toList();
                bool savedPage = false;
                if (saved.size() == 3) {
                    const QVariantMap last = saved.last().toMap();
                    const QVariantList items = last.value(QStringLiteral("items")).toList();
                    savedPage = !last.value(QStringLiteral("id")).toString().isEmpty()
                        && items.size() == 1
                        && items.first().toMap().value(QStringLiteral("type")).toString()
                            == QStringLiteral("Text");
                }
                eng::check(savedPage, "new page and its widget persist in canonical .hy");

                eng::openAndLoad(window, path);
                p11 = eng::canvasItem(window);
                QVariant selected;
                if (p11) QMetaObject::invokeMethod(p11, "applyPageIndex",
                    Q_ARG(QVariant, QVariant(2)));
                const QVariantList restored = p11
                    ? p11->property("canvasWidgets").toList() : QVariantList{};
                eng::check(restored.size() == 1
                        && restored.first().toMap().value(QStringLiteral("type")).toString()
                            == QStringLiteral("Text"),
                    "canvas reload and tab switch restore added page's actual widget");

                // 真实删除入口携带「工程身份 + 目标画面 id + 预期修订」。
                const QString delProjectId = window->property("currentProject").toMap()
                    .value(QStringLiteral("projectId")).toString();
                const QVariantList delPages = p11 ? p11->property("_loadedPages").toList() : QVariantList();
                const int delIdx = p11 ? p11->property("currentPageIndex").toInt() : -1;
                const QString delPageId = (delIdx >= 0 && delIdx < delPages.size())
                    ? delPages.at(delIdx).toMap().value(QStringLiteral("id")).toString() : QString();
                const int delRevision = controller.editingRevision();
                const auto authorityPageCount = [&controller]() {
                    return controller.editingDocument().value(QStringLiteral("project"))
                        .toMap().value(QStringLiteral("pages")).toList().size();
                };
                const auto tryDelete = [p11](const QVariantMap& req) {
                    if (p11) p11->setProperty("pendingDeleteRequest", QVariant(req));
                    QVariant ok;
                    const bool invoked = p11 && QMetaObject::invokeMethod(
                        p11, "deleteCanvasPage", Q_RETURN_ARG(QVariant, ok));
                    return invoked && ok.toBool();
                };
                // 反例：错误工程身份 / 失效画面 id / 过期 revision / 非当前页签，均须拒绝且不改权威。
                const QVariantMap wrongProject{{QStringLiteral("projectId"), QStringLiteral("other")},
                    {QStringLiteral("pageId"), delPageId}, {QStringLiteral("revision"), delRevision}};
                eng::check(!tryDelete(wrongProject) && authorityPageCount() == 3
                        && controller.editingRevision() == delRevision,
                    "delete rejects mismatched project identity");
                const QVariantMap staleId{{QStringLiteral("projectId"), delProjectId},
                    {QStringLiteral("pageId"), QStringLiteral("page-NOPE")}, {QStringLiteral("revision"), delRevision}};
                eng::check(!tryDelete(staleId) && authorityPageCount() == 3
                        && controller.editingRevision() == delRevision,
                    "delete rejects stale/nonexistent target page id");
                const QVariantMap staleRev{{QStringLiteral("projectId"), delProjectId},
                    {QStringLiteral("pageId"), delPageId}, {QStringLiteral("revision"), delRevision - 1}};
                eng::check(!tryDelete(staleRev) && authorityPageCount() == 3
                        && controller.editingRevision() == delRevision,
                    "delete rejects stale editing revision");
                const QString otherPageId = delPages.size() >= 2
                    ? delPages.at(delIdx == 0 ? 1 : 0).toMap().value(QStringLiteral("id")).toString() : QString();
                const QVariantMap nonActive{{QStringLiteral("projectId"), delProjectId},
                    {QStringLiteral("pageId"), otherPageId}, {QStringLiteral("revision"), delRevision}};
                eng::check(!tryDelete(nonActive) && authorityPageCount() == 3
                        && controller.editingRevision() == delRevision,
                    "delete rejects target that is not the active page tab");
                // 正例：与当前画面身份一致的请求才真正删除。
                const QVariantMap validReq{{QStringLiteral("projectId"), delProjectId},
                    {QStringLiteral("pageId"), delPageId}, {QStringLiteral("label"), QStringLiteral("新增画面")},
                    {QStringLiteral("revision"), controller.editingRevision()}};
                const bool deleted = tryDelete(validReq);
                eng::check(deleted && authorityPageCount() == 2,
                    "identified delete changes canonical page list, not only visible tabs");
                eng::invokeVoid0(window, "saveActivePage");
                QTest::qWait(150);
                saved = eng::readRaw(path)
                    .value(QStringLiteral("content")).toMap()
                    .value(QStringLiteral("presentation")).toMap()
                    .value(QStringLiteral("pages")).toList();
                bool removedIdAbsent = saved.size() == 2;
                bool originalPagesIntact = saved.size() == 2;
                for (const QVariant &pv : saved) {
                    const QVariantMap page = pv.toMap();
                    const QString id = page.value(QStringLiteral("id")).toString();
                    if (id != QStringLiteral("page-1") && id != QStringLiteral("page-2"))
                        removedIdAbsent = false;
                    if (id == QStringLiteral("page-1") &&
                            page.value(QStringLiteral("x_page_ext")).toInt() != 17)
                        originalPagesIntact = false;
                    if (id == QStringLiteral("page-2") &&
                            page.value(QStringLiteral("x_page_ext")).toInt() != 42)
                        originalPagesIntact = false;
                }
                eng::check(removedIdAbsent && originalPagesIntact,
                    "explicitly removed page stays deleted, untouched canonical pages remain intact");
                eng::openAndLoad(window, path);
                QObject* reopenedCanvas = eng::canvasItem(window);
                const QVariantList reloadedPages = reopenedCanvas
                    ? reopenedCanvas->property("pageModel").toList() : QVariantList{};
                const QStringList expectedIds{QStringLiteral("page-1"),
                                              QStringLiteral("page-2")};
                QStringList actualIds;
                for (const QVariant &tab : reloadedPages)
                    actualIds.append(tab.toMap().value(QStringLiteral("templateName")).toString());
                eng::check(actualIds == expectedIds,
                    "freshly reloaded canvas tabs match the two surviving canonical page IDs");
            }
        }
    }

    // Page deletion must update the entry reference and cannot delete the
    // final remaining screen. These are controller-owned structural facts,
    // never inferred from the visible tab count.
    {
        const QVariantMap before = controller.editingDocument()
            .value(QStringLiteral("project")).toMap();
        const QVariantList pages = before.value(QStringLiteral("pages")).toList();
        eng::check(pages.size() == 2, "page deletion guard fixture has two canonical pages");
        if (pages.size() == 2) {
            const QString firstId = pages.first().toMap().value(QStringLiteral("id")).toString();
            const QString secondId = pages.last().toMap().value(QStringLiteral("id")).toString();
            const int revision = controller.editingRevision();
            eng::check(!controller.removeEditingPage(firstId, revision - 1),
                "stale page deletion rejected before authority mutation");
            eng::check(controller.editingRevision() == revision,
                "rejected stale deletion leaves revision unchanged");
            eng::check(controller.removeEditingPage(firstId, revision),
                "current entry page removed by canonical authority");
            const QVariantMap after = controller.editingDocument()
                .value(QStringLiteral("project")).toMap();
            eng::check(after.value(QStringLiteral("pages")).toList().size() == 1
                    && after.value(QStringLiteral("entryPageId")).toString() == secondId,
                "entryPageId reassigns to surviving canonical page");
            const int finalRevision = controller.editingRevision();
            eng::check(!controller.removeEditingPage(secondId, finalRevision)
                    && controller.editingRevision() == finalRevision
                    && controller.editingDocument().value(QStringLiteral("project"))
                        .toMap().value(QStringLiteral("pages")).toList().size() == 1,
                "last remaining engineering page cannot be deleted");
        }
    }

    std::printf(eng::g_failures == 0
        ? "CANVAS-FIDELITY PASS (load/save via panel, multi-page+unknown fields, UUID, revision, no false-success)\n"
        : "CANVAS-FIDELITY FAIL (%d failures)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
