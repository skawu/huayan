// 双泵出口压力分别配置真实 MQTT 数据来源与点位路径（负责人 7133288260）：
// 来源身份独立、点位名≠来源、非法/复用路径拒绝、不改 resolution、共享点位保护、
// 保存退出重开完整保留。不重复 MQTT 采集测试。
#include "engineering_helpers.h"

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

    // 两个独立 MQTT 数据源（Designer 只建定义，不连 broker、不宣称已连接）。
    const QVariantMap ds1 = controller.addEditingDataSource(controller.editingRevision());
    const QString ds1id = ds1.value(QStringLiteral("id")).toString();
    eng::check(!ds1id.isEmpty(), "first MQTT data source created as design-time definition");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("label"),
        QStringLiteral("1#泵 MQTT 源"), controller.editingRevision()), "label first source");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision()), "host first source");
    eng::check(controller.updateEditingDataSource(ds1id, QStringLiteral("enabled"),
        true, controller.editingRevision()), "enable first source");
    const QVariantMap ds2 = controller.addEditingDataSource(controller.editingRevision());
    const QString ds2id = ds2.value(QStringLiteral("id")).toString();
    eng::check(!ds2id.isEmpty() && ds2id != ds1id, "second MQTT source has distinct id");
    eng::check(controller.updateEditingDataSource(ds2id, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision()), "host second source");
    eng::check(controller.updateEditingDataSource(ds2id, QStringLiteral("enabled"),
        true, controller.editingRevision()), "enable second source");

    // 分别配置两台泵：来源身份独立、点位路径独立。
    eng::check(configure(controller, c1, ds1id, QStringLiteral("pump1.outlet_pressure")),
        "pump 1 MQTT source configured");
    eng::check(configure(controller, c2, ds2id, QStringLiteral("pump2.outlet_pressure")),
        "pump 2 MQTT source configured");
    const QVariantMap r1 = findConn(callList(&controller, "editingMeasurementConnections"), c1);
    const QVariantMap r2 = findConn(callList(&controller, "editingMeasurementConnections"), c2);
    const QVariantMap s1 = r1.value(QStringLiteral("source")).toMap();
    const QVariantMap s2 = r2.value(QStringLiteral("source")).toMap();
    eng::check(s1.value(QStringLiteral("dataSourceId")).toString() == ds1id
        && s1.value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump1.outlet_pressure")
        && s2.value(QStringLiteral("dataSourceId")).toString() == ds2id
        && s2.value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump2.outlet_pressure"),
        "two pumps carry independent MQTT source identity + tag path");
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
    eng::check(!configure(controller, c2, ds2id, QStringLiteral("huayan/v1/tags/x")),
        "topic prefix / slash rejected as tag path");
    eng::check(!configure(controller, c2, ds1id, QStringLiteral("pump1.outlet_pressure")),
        "same source+path cannot be reused by the other pump");
    eng::check(!configure(controller, c2, QStringLiteral("ds-missing"), QStringLiteral("x")),
        "missing data source rejected");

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
    eng::check(controller.removeEditingMeasurementConnectionDraft(c1, controller.editingRevision()),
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
    eng::invokeBool(window, "openProjectAt", QVariant(srcFile));
    QTest::qWait(100);
    QFile::remove(work); QFile::copy(srcFile, work);
    eng::openAndLoad(window, work);
    const QVariantMap dsA = controller.addEditingDataSource(controller.editingRevision());
    const QString dsAid = dsA.value(QStringLiteral("id")).toString();
    controller.updateEditingDataSource(dsAid, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision());
    controller.updateEditingDataSource(dsAid, QStringLiteral("enabled"), true, controller.editingRevision());
    const QVariantMap dsB = controller.addEditingDataSource(controller.editingRevision());
    const QString dsBid = dsB.value(QStringLiteral("id")).toString();
    controller.updateEditingDataSource(dsBid, QStringLiteral("config.host"),
        QStringLiteral("127.0.0.1"), controller.editingRevision());
    controller.updateEditingDataSource(dsBid, QStringLiteral("enabled"), true, controller.editingRevision());
    const QVariantList fresh = callList(&controller, "editingMeasurementConnections");
    const QString fc1 = fresh.value(0).toMap().value(QStringLiteral("id")).toString();
    const QString fc2 = fresh.value(1).toMap().value(QStringLiteral("id")).toString();
    eng::check(configure(controller, fc1, dsAid, QStringLiteral("pump1.outlet_pressure"))
        && configure(controller, fc2, dsBid, QStringLiteral("pump2.outlet_pressure")),
        "clean project: both pumps configured before save");
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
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
                   .value(QStringLiteral("dataSourceId")).toString() == dsBid
        && rr2.value(QStringLiteral("source")).toMap()
                   .value(QStringLiteral("tagPath")).toString() == QStringLiteral("pump2.outlet_pressure"),
        "independent MQTT sources + tag paths preserved after save/reopen");

    std::printf("MEMBER-MQTT-SOURCE-FLOW %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
