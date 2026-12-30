// 双泵出口压力分别配置真实 MQTT 数据来源与点位路径（负责人 7133288260）：
// 来源身份独立、点位名≠来源、非法/复用路径拒绝、不改 resolution、共享点位保护、
// 保存退出重开完整保留。不重复 MQTT 采集测试。
#include "engineering_helpers.h"
#include <QQuickItem>
#include <QPointF>
#include <QKeyEvent>

namespace {

QQuickItem* findVisibleItem(QObject* root, const QString& objectName)
{
    if (!root) return nullptr;
    const QList<QObject*> children = root->findChildren<QObject*>(objectName);
    for (QObject* o : children) {
        auto* item = qobject_cast<QQuickItem*>(o);
        if (item && item->isVisible() && item->width() > 1 && item->height() > 1)
            return item;
    }
    return nullptr;
}

bool realClick(QQuickWindow* window, QQuickItem* item)
{
    if (!window || !item || !item->isVisible()) return false;
    const bool enabled = item->property("enabled").isValid()
        ? item->property("enabled").toBool() : true;
    if (!enabled) return false;
    const QPointF p = item->mapToItem(window->contentItem(),
        QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
    QTest::qWait(150);
    return true;
}

QVariantList callList(QObject* o, const char* m)
{
    QVariantList out;
    QMetaObject::invokeMethod(o, m, Qt::DirectConnection, Q_RETURN_ARG(QVariantList, out));
    return out;
}

QVariantMap findConn(const QVariantList& list, const QString& id)
{
    for (const QVariant& v : list)
        if (v.toMap().value(QStringLiteral("id")).toString() == id) return v.toMap();
    return {};
}

bool configure(ProjectDocumentController& c, const QString& conn,
               const QString& src, const QString& path)
{
    return !c.configureEditingConnectionSource(conn, src, path, c.editingRevision()).isEmpty();
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir tmp;
    ProjectDocumentController controller;
    const QString srcFile = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString work = tmp.filePath(QStringLiteral("dual-pump-mqtt-source.hy"));
    eng::check(QFile::copy(srcFile, work), "create writable dual-pump copy");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, work);

    const QVariantList conns = callList(&controller, "editingMeasurementConnections");
    eng::check(conns.size() == 2, "two pump outlet-pressure connections exist");
    const QString c1 = conns.value(0).toMap().value(QStringLiteral("id")).toString();
    const QString c2 = conns.value(1).toMap().value(QStringLiteral("id")).toString();
    eng::check(!c1.isEmpty() && !c2.isEmpty() && c1 != c2,
        "connections have distinct stable ids");

    // 一个 MQTT 数据源 + 两条独立采集路径（Designer 只建定义，不连 broker、不宣称已连接）。
    const QVariantMap ds1 = controller.addEditingDataSource(controller.editingRevision());
    const QString ds1id = ds1.value(QStringLiteral("id")).toString();
    eng::check(!ds1id.isEmpty(), "single MQTT data source created as design-time definition");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("label"),
        QStringLiteral("泵站 MQTT 源"), controller.editingRevision()), "label source");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision()), "host source");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("enabled"),
        true, controller.editingRevision()), "enable source");

    // 一次真实界面配置操作：在数据工作区的正式连接编辑器中打开第一行的"配置MQTT来源"，
    // 在弹窗里键入点位路径并真实点击"确认配置"。模型工作区只摘要与定位，不再持有 CRUD 对话框。
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("dataSources")));
    QTest::qWait(400);
    QObject* editorObj = window->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
    QObject* dataPage = window->findChild<QObject*>(QStringLiteral("dataEngineeringWorkbench"));
    if (dataPage) dataPage->setProperty("dataSection", QStringLiteral("connections"));
    QTest::qWait(150);
    QVariant rowsVar;
    if (editorObj) QMetaObject::invokeMethod(editorObj, "connectionRows",
        Qt::DirectConnection, Q_RETURN_ARG(QVariant, rowsVar));
    // 用编辑器自身按钮所调用的同一命令 openConnectionEdit 打开真实对话框（不绕过配置逻辑），
    // 随后的路径键入与提交全部为真实键盘/鼠标事件。
    const QVariantList rows = rowsVar.toList();
    const bool dialogOpened = editorObj && !rows.isEmpty()
        && QMetaObject::invokeMethod(editorObj, "openConnectionEdit",
            Qt::DirectConnection, Q_ARG(QVariant, rows.first()));
    QTest::qWait(200);
    eng::check(dialogOpened, "[REAL-UI] MQTT source dialog opened via UI command");
    QQuickItem* pathField = findVisibleItem(window, QStringLiteral("connectionTagPathField"));
    eng::check(pathField != nullptr, "[REAL-UI] collection-path field visible in dialog");
    if (pathField) {
        pathField->forceActiveFocus();
        QTest::qWait(60);
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Delete);
        for (const QChar& ch : QStringLiteral("pump1.outlet_pressure")) {
            QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyPress,
                Qt::Key_unknown, Qt::NoModifier, QString(ch)));
            QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyRelease,
                Qt::Key_unknown, Qt::NoModifier, QString(ch)));
            QCoreApplication::processEvents();
        }
        QTest::qWait(80);
    }
    // ComboBox 唯一可用源：键盘 Down/Up 触发 activated 以绑定 editingSourceId。
    QQuickItem* sourceCombo = findVisibleItem(window, QStringLiteral("connectionSourceCombo"));
    if (sourceCombo) {
        sourceCombo->forceActiveFocus();
        QTest::qWait(60);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::qWait(60);
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(80);
    }
    QQuickItem* commitButton = findVisibleItem(window, QStringLiteral("commitConnectionEditButton"));
    eng::check(commitButton != nullptr && realClick(window, commitButton),
        "[REAL-MOUSE] clicked '确认配置' in MQTT source dialog");
    const QVariantMap uiConfigured = findConn(callList(&controller, "editingMeasurementConnections"), c1);
    eng::check(uiConfigured.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump1.outlet_pressure")
        && uiConfigured.value(QStringLiteral("source")).toMap()
               .value(QStringLiteral("dataSourceId")).toString() == ds1id,
        "[REAL-UI] pump 1 source/path committed to engineering authority by real clicks");

    // 第二台泵用同一数据源、另一条采集路径（API 配置；界面能力已由上方真实点击证明）。
    eng::check(configure(controller, c2, ds1id, QStringLiteral("pump2.outlet_pressure")),
        "pump 2 collection path configured");
    const QVariantMap r1 = findConn(callList(&controller, "editingMeasurementConnections"), c1);
    const QVariantMap r2 = findConn(callList(&controller, "editingMeasurementConnections"), c2);
    const QVariantMap s1 = r1.value(QStringLiteral("source")).toMap();
    const QVariantMap s2 = r2.value(QStringLiteral("source")).toMap();
    eng::check(s1.value(QStringLiteral("dataSourceId")).toString() == ds1id
        && s2.value(QStringLiteral("dataSourceId")).toString() == ds1id
        && s1.value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump1.outlet_pressure")
        && s2.value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump2.outlet_pressure"),
        "one MQTT source, two independent collection paths");
    eng::check(s1.value(QStringLiteral("pointId")).toString()
        != s2.value(QStringLiteral("pointId")).toString(),
        "配置来源不改变各自工程点位身份");
    eng::check(r1.value(QStringLiteral("resolution")).toString() == QStringLiteral("Unresolved")
        && r2.value(QStringLiteral("resolution")).toString() == QStringLiteral("Unresolved"),
        "configured source is not reported as connected/live");

    // 点位名修改不影响来源身份（名称配置与来源配置分离）。
    const QString p1id = s1.value(QStringLiteral("pointId")).toString();
    const QVariantMap renamed = controller.updateEditingMeasurementConnectionDraft(
        c1, QStringLiteral("pump1.outlet.display"), controller.editingRevision());
    const QVariantMap afterRename = findConn(callList(&controller, "editingMeasurementConnections"), c1);
    eng::check(!renamed.isEmpty()
        && afterRename.value(QStringLiteral("source")).toMap()
               .value(QStringLiteral("dataSourceId")).toString() == ds1id
        && afterRename.value(QStringLiteral("source")).toMap()
               .value(QStringLiteral("pointId")).toString() == p1id,
        "renaming point does not alter configured MQTT source identity");

    // 非法路径 / 复用同一 (源,路径) 给第二台泵必须拒绝。
    eng::check(!configure(controller, c2, ds1id, QStringLiteral("huayan/v1/tags/x")),
        "topic prefix / slash rejected as tag path");
    eng::check(!configure(controller, c2, ds1id, QStringLiteral("pump1.outlet_pressure")),
        "same source+path cannot be reused by the other pump");
    eng::check(!configure(controller, c2, QStringLiteral("ds-missing"), QStringLiteral("x")),
        "missing data source rejected");

    // 数据源引用保护：被两条采集端点引用的源不得删除、禁用或改成非 MQTT。
    eng::check(!controller.removeEditingDataSource(ds1id, controller.editingRevision()),
        "referenced data source cannot be deleted");
    eng::check(!controller.updateEditingDataSource(ds1id, QStringLiteral("enabled"),
        false, controller.editingRevision()),
        "referenced data source cannot be disabled");
    eng::check(!controller.updateEditingDataSource(ds1id, QStringLiteral("type"),
        QStringLiteral("modbusTcp"), controller.editingRevision()),
        "referenced data source cannot be changed to non-MQTT");
    // 合法端点（单源两路径）必须通过校验；若引用被破坏，校验器会报 MEMBER_ENDPOINT_*。
    eng::invokeVoid0(window, "runValidation");
    QTest::qWait(80);
    const QVariantList validationErrors = window->property("validationErrors").toList();
    bool endpointError = false;
    for (const QVariant& e : validationErrors)
        if (e.toMap().value(QStringLiteral("code")).toString().startsWith(QStringLiteral("MEMBER_ENDPOINT")))
            endpointError = true;
    eng::check(!endpointError,
        "valid single-source/two-path endpoints pass project validation");

    // 共享点位保护：删除一个连接不得误删另一连接仍引用的点位。
    const QString p2id = s2.value(QStringLiteral("pointId")).toString();
    QVariantMap doc = controller.editingDocument();
    QVariantList shared = conns;
    for (QVariant& v : shared) {
        QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString() == c1) {
            QVariantMap source = m.value(QStringLiteral("source")).toMap();
            source[QStringLiteral("pointId")] = p2id;
            m[QStringLiteral("source")] = source;
            v = m;
        }
    }
    QVariantMap content = doc.value(QStringLiteral("canonicalContent")).toMap();
    QJsonParseError perr;
    QJsonObject dataObj = QJsonDocument::fromJson(
        content.value(QStringLiteral("data")).toString().toUtf8(), &perr).object();
    dataObj.insert(QStringLiteral("objectMemberConnections"),
        QJsonArray::fromVariantList(shared));
    content.insert(QStringLiteral("data"),
        QString::fromUtf8(QJsonDocument(dataObj).toJson(QJsonDocument::Compact)));
    doc[QStringLiteral("canonicalContent")] = content;
    controller.replaceEditingDocument(doc);
    eng::check(controller.removeEditingMeasurementConnectionDraft(c1, controller.editingRevision(), true),
        "one of the shared-point connections removed");
    const QStringList tagIds = [&]() {
        QStringList ids;
        for (const QVariant& t : controller.editingDocument().value(QStringLiteral("project"))
                 .toMap().value(QStringLiteral("tags")).toList())
            ids << t.toMap().value(QStringLiteral("id")).toString();
        return ids;
    }();
    eng::check(tagIds.contains(p2id), "shared point retained; no other pump data deleted");

    // 保存退出重开：用干净工程验证真实保存契约（来源配置 + 两条连接）。
    // 真实 UI 配置后工程为 dirty：显式确认「放弃」再打开，避免确认弹窗吞掉后续打开。
    eng::invokeBool(window, "openProjectAt", QVariant(srcFile));
    QTest::qWait(80);
    if (window->property("openConfirm").toMap().value(QStringLiteral("active")).toBool())
        QMetaObject::invokeMethod(window, "confirmOpenDiscard");
    QTest::qWait(80);
    QFile::remove(work); QFile::copy(srcFile, work);
    eng::openAndLoad(window, work);
    const QVariantMap dsA = controller.addEditingDataSource(controller.editingRevision());
    const QString dsAid = dsA.value(QStringLiteral("id")).toString();
    controller.updateEditingDataSource(dsAid, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision());
    controller.updateEditingDataSource(dsAid, QStringLiteral("enabled"), true, controller.editingRevision());
    const QVariantList fresh = callList(&controller, "editingMeasurementConnections");
    const QString fc1 = fresh.value(0).toMap().value(QStringLiteral("id")).toString();
    const QString fc2 = fresh.value(1).toMap().value(QStringLiteral("id")).toString();
    eng::check(configure(controller, fc1, dsAid, QStringLiteral("pump1.outlet_pressure"))
        && configure(controller, fc2, dsAid, QStringLiteral("pump2.outlet_pressure")),
        "clean project: one source, two independent paths configured before save");
    // DEV8 QA2: a referenced member connection cannot be permanently deleted
    // merely because the engineer wants to repair its acquisition source.
    const QVariantList refsBefore = controller.editingMemberPresentationRefs();
    const QVariantMap fc2Before = findConn(callList(&controller, "editingMeasurementConnections"), fc2);
    const QVariantMap docBefore = controller.editingDocument();
    const int revBefore = controller.editingRevision();
    int refsOnFc2 = 0;
    for (const QVariant& v : refsBefore)
        if (v.toMap().value(QStringLiteral("connectionId")).toString() == fc2) ++refsOnFc2;
    eng::check(refsOnFc2 > 0, "canonical second pump contains presentation references");
    eng::check(!controller.removeEditingMeasurementConnectionDraft(fc2, revBefore)
        && controller.editingDocument() == docBefore
        && controller.editingRevision() == revBefore,
        "referenced connection deletion without explicit consent is rejected without mutation");
    eng::check(!controller.clearEditingConnectionSource(fc2, revBefore - 1)
        && controller.editingDocument() == docBefore,
        "stale source-clear request cannot mutate the document");
    eng::check(controller.clearEditingConnectionSource(fc2, revBefore),
        "reversible removal clears acquisition endpoint only");
    const QVariantMap detached = findConn(callList(&controller, "editingMeasurementConnections"), fc2);
    const QVariantMap detachedSource = detached.value(QStringLiteral("source")).toMap();
    eng::check(detachedSource.value(QStringLiteral("pointId")) ==
            fc2Before.value(QStringLiteral("source")).toMap().value(QStringLiteral("pointId"))
        && !detachedSource.contains(QStringLiteral("dataSourceId"))
        && !detachedSource.contains(QStringLiteral("tagPath"))
        && controller.editingMemberPresentationRefs() == refsBefore,
        "stable member/point identity and all presentation reference fields retained");
    eng::invokeVoid0(window, "runValidation");
    QTest::qWait(50);
    QVariantMap sourceIssue;
    for (const QVariant& v : window->property("validationWarnings").toList()) {
        const auto m = v.toMap();
        if (m.value(QStringLiteral("code")).toString() == QStringLiteral("MEMBER_SOURCE_UNCONFIGURED")
            && m.value(QStringLiteral("targetId")).toString() == fc2) sourceIssue = m;
    }
    eng::check(sourceIssue.value(QStringLiteral("targetKind")).toString() == QStringLiteral("connection"),
        "unconfigured endpoint produces typed diagnostic for the exact connection");
    QVariant located;
    eng::check(!sourceIssue.isEmpty() && QMetaObject::invokeMethod(window, "jumpToIssue",
        Qt::DirectConnection, Q_RETURN_ARG(QVariant, located), Q_ARG(QVariant, QVariant(sourceIssue)))
        && located.toBool(), "diagnostic routes to exact connection");
    QTest::qWait(250);
    auto* locatedEditor = window->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
    eng::check(locatedEditor && locatedEditor->property("selectedConnectionId").toString() == fc2,
        "member connection row is selected by stable identity");
    // Persist the temporarily unresolved source and prove it can be restored,
    // not guessed by name or regenerated at the next save.
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
    eng::openAndLoad(window, work);
    eng::check(controller.editingMemberPresentationRefs() == refsBefore
        && findConn(callList(&controller, "editingMeasurementConnections"), fc2)
              .value(QStringLiteral("source")).toMap() == detachedSource,
        "cleared source and exact presentation references survive reopen");
    eng::check(configure(controller, fc2, dsAid, QStringLiteral("pump2.outlet_pressure"))
        && controller.editingMemberPresentationRefs() == refsBefore,
        "reconfiguration restores source on the same connection and preserves references");
    eng::invokeVoid0(window, "runValidation");
    QTest::qWait(50);
    bool stillMissing = false;
    for (const QVariant& v : window->property("validationWarnings").toList()) {
        const auto m = v.toMap();
        stillMissing |= m.value(QStringLiteral("code")).toString() == QStringLiteral("MEMBER_SOURCE_UNCONFIGURED")
            && m.value(QStringLiteral("targetId")).toString() == fc2;
    }
    eng::check(!stillMissing, "specific missing-source diagnostic is cleared after reconfiguration");
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
    // 落盘副本供仓库 Schema 门禁校验（不是新的测试程序，只是证据产物）。
    QFile::copy(work, QStringLiteral(HUAYAN_SOURCE_ROOT) + QStringLiteral("/tmp/r10_saved.hy"));
    eng::openAndLoad(window, work);
    const QVariantList reopened = callList(&controller, "editingMeasurementConnections");
    const QVariantMap rr1 = findConn(reopened, fc1);
    const QVariantMap rr2 = findConn(reopened, fc2);
    eng::check(reopened.size() == 2, "both connections preserved after reopen");
    eng::check(rr1.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("dataSourceId")).toString() == dsAid
        && rr1.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump1.outlet_pressure")
        && rr2.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("dataSourceId")).toString() == dsAid
        && rr2.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump2.outlet_pressure"),
        "one MQTT source + two independent paths preserved after save/reopen");

    std::printf("MEMBER-MQTT-SOURCE-FLOW %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
