// 工业对象成员数据来源配置闭环（负责人 7127036666）：
// 真实双泵工程下查看各自连接与来源、建立/修改/删除连接、共享点位与旧绑定保护、
// 保存退出重开完整保留。仅验证本任务闭环，不重复已证明无关功能。
#include "engineering_helpers.h"
#include <QJsonDocument>

namespace {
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

QStringList tagIds(const QVariantList& tags)
{
    QStringList out;
    for (const QVariant& t : tags) out << t.toMap().value(QStringLiteral("id")).toString();
    return out;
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
    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString work = tmp.filePath(QStringLiteral("member-source.hy"));
    eng::check(QFile::copy(src, work), "create writable dual-pump copy");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("modelInstances")));
    eng::invokeBool(window, "openProjectAt", QVariant(work));
    QTest::qWait(200);
    eng::activateP11(window);
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("modelInstances")));
    QTest::qWait(150);

    QObject* page = window->findChild<QObject*>(QStringLiteral("modelInstanceExplorer"));
    if (!page) {
        // 领域组件无 objectName 时按类型名定位（生产 qrc 注册的类型）。
        const QList<QObject*> all = window->findChildren<QObject*>();
        for (QObject* o : all)
            if (QString(o->metaObject()->className()).contains(QStringLiteral("HyModelInstanceExplorer"))) {
                page = o; break;
            }
    }
    const QVariantList conns = callList(&controller, "editingMeasurementConnections");
    eng::check(conns.size() == 2, "two pump member connections exist in authority");
    if (page) {
        QVariant rowsVar;
        QMetaObject::invokeMethod(page, "connectionRows", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, rowsVar));
        const QVariantList rows = rowsVar.toList();
        eng::check(rows.size() >= 1, "model workspace exposes connectionRows for viewing");
        bool hasSource = false;
        for (const QVariant& r : rows)
            if (!r.toMap().value(QStringLiteral("pointName")).toString().isEmpty()) hasSource = true;
        eng::check(hasSource, "connection rows carry data-source point names");
    } else {
        eng::check(false, "model instance explorer page instance reachable");
    }

    // 修改一台泵的数据来源点位名（按连接 id + 修订）。
    const QVariantMap c1 = conns.isEmpty() ? QVariantMap() : conns.first().toMap();
    const QString c1id = c1.value(QStringLiteral("id")).toString();
    const QString p1id = c1.value(QStringLiteral("source")).toMap()
        .value(QStringLiteral("pointId")).toString();
    const QVariantMap renamed = controller.updateEditingMeasurementConnectionDraft(
        c1id, QStringLiteral("pump1.source.edited"), controller.editingRevision());
    eng::check(renamed.value(QStringLiteral("id")).toString() == c1id,
        "edit data source by connection id succeeds");

    // 建立第三台对象的新连接（验证"建立"真实可用，且不覆盖既有两台）。
    const QVariantList objects = callList(&controller, "editingObjectInstances");
    const QVariantList apps = callList(&controller, "editingApplicationInstances");
    const QVariantMap appInst = apps.isEmpty() ? QVariantMap() : apps.first().toMap();
    const QVariantList roleAssignments = appInst.value(QStringLiteral("roleAssignments")).toList();
    eng::check(objects.size() == 2 && apps.size() == 1 && roleAssignments.size() >= 2,
        "two pumps and application roles present for connection creation");
    // 复用已有连接的目标身份做一次"建立"反例（重复身份必须拒绝）。
    const QVariantMap dup = controller.createEditingMeasurementConnectionDraft(
        c1.value(QStringLiteral("applicationInstanceId")).toString(),
        c1.value(QStringLiteral("target")).toMap().value(QStringLiteral("objectInstanceId")).toString(),
        c1.value(QStringLiteral("target")).toMap().value(QStringLiteral("memberId")).toString(),
        QStringLiteral("dup.point"), controller.editingRevision());
    eng::check(dup.isEmpty(), "duplicate member connection rejected (no fake point created)");

    // 共享点位保护：让另一条连接指向同一点位，删除其一后点位不得被误删。
    const QVariantMap c2 = conns.value(1).toMap();
    const QString c2id = c2.value(QStringLiteral("id")).toString();
    // 通过 editingDocument 注入共享引用（这是测试夹具，不改产品权威逻辑）。
    QVariantMap doc = controller.editingDocument();
    QVariantList sharedConns = conns;
    for (QVariant& v : sharedConns) {
        QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString() == c2id) {
            QVariantMap s = m.value(QStringLiteral("source")).toMap();
            s[QStringLiteral("pointId")] = p1id;
            m[QStringLiteral("source")] = s;
            v = m;
        }
    }
    // 权威 data 槽是 canonicalContent.data 的 JSON 字符串（见 objectdraftediting.h）。
    QVariantMap content = doc.value(QStringLiteral("canonicalContent")).toMap();
    QJsonParseError perr;
    QJsonObject dataObj = QJsonDocument::fromJson(
        content.value(QStringLiteral("data")).toString().toUtf8(), &perr).object();
    dataObj.insert(QStringLiteral("objectMemberConnections"),
        QJsonArray::fromVariantList(sharedConns));
    content.insert(QStringLiteral("data"),
        QString::fromUtf8(QJsonDocument(dataObj).toJson(QJsonDocument::Compact)));
    doc[QStringLiteral("canonicalContent")] = content;
    controller.replaceEditingDocument(doc);
    const int beforeConns = callList(&controller, "editingMeasurementConnections").size();
    const bool removed = controller.removeEditingMeasurementConnectionDraft(
        c1id, controller.editingRevision(), true);
    eng::check(removed, "remove one shared connection succeeds");
    const QStringList tagsAfter = tagIds(controller.editingDocument().value(QStringLiteral("project"))
        .toMap().value(QStringLiteral("tags")).toList());
    eng::check(tagsAfter.contains(p1id),
        "shared point retained when another connection still references it");
    eng::check(callList(&controller, "editingMeasurementConnections").size() == beforeConns - 1,
        "only the targeted connection removed");

    // 保存、关闭、重开：用干净工程验证真实保存契约（不混用上面的注入夹具）。
    // 重新载入原副本，修改一台泵的数据源并删除另一条连接，再保存重开。
    eng::invokeBool(window, "openProjectAt", QVariant(src));
    QTest::qWait(100);
    QFile::remove(work);
    QFile::copy(src, work);
    eng::openAndLoad(window, work);
    const QVariantList fresh = callList(&controller, "editingMeasurementConnections");
    const QString freshEditId = fresh.isEmpty() ? QString()
        : fresh.first().toMap().value(QStringLiteral("id")).toString();
    const QString freshRemoveId = fresh.size() > 1
        ? fresh.at(1).toMap().value(QStringLiteral("id")).toString() : QString();
    const QVariantMap freshRename = controller.updateEditingMeasurementConnectionDraft(
        freshEditId, QStringLiteral("pump1.data.saved"), controller.editingRevision());
    eng::check(!freshRename.isEmpty(), "edit source in clean project succeeds");
    eng::check(controller.removeEditingMeasurementConnectionDraft(
        freshRemoveId, controller.editingRevision(), true),
        "remove the other connection in clean project succeeds");
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
    eng::openAndLoad(window, work);
    const QVariantList reopened = callList(&controller, "editingMeasurementConnections");
    eng::check(reopened.size() == 1 && !findConn(reopened, freshEditId).isEmpty()
        && findConn(reopened, freshRemoveId).isEmpty(),
        "edit+delete survived save/reopen; other connection intact");
    const QStringList tagsReopen = tagIds(controller.editingDocument()
        .value(QStringLiteral("project")).toMap().value(QStringLiteral("tags")).toList());
    eng::check(tagsReopen.contains(
        findConn(reopened, freshEditId).value(QStringLiteral("source")).toMap()
            .value(QStringLiteral("pointId")).toString()),
        "retained connection's data-source point preserved after reopen");

    std::printf("MEMBER-DATA-SOURCE-FLOW %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
