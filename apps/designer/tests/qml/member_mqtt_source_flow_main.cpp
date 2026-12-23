// 双泵出口压力分别配置真实 MQTT 数据来源与点位路径（负责人 7133288260）：
// 来源身份独立、点位名≠来源、非法/复用路径拒绝、不改 resolution、共享点位保护、
// 保存退出重开完整保留。不重复 MQTT 采集测试。
#include "engineering_helpers.h"
#include <QQuickItem>
#include <QPointF>
#include <QKeyEvent>
#include <QTimer>
#include <QElapsedTimer>
#include "MqttRepository.h"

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
// Optional real-broker fixture, run only with two isolated loopback Mosquitto
// processes. Uses the production Designer shell, QML command and authority.
int realDiagnosis(int portA, int portB)
{
    using huayan::domain::adapter::ConnectionState;
    using huayan::domain::adapter::MqttBroker;
    using huayan::domain::adapter::MqttMessage;
    using huayan::domain::adapter::MqttTopic;
    using huayan::infrastructure::adapter::MqttRepository;
    QTemporaryDir tmp;
    if (!tmp.isValid() || portA <= 0 || portB <= 0 || portA == portB) return 2;
    qputenv("HUAYAN_HOME_DIR", tmp.filePath(QStringLiteral("profile")).toUtf8());
    const auto file = tmp.filePath(QStringLiteral("diagnosis.hy"));
    const QString original = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    if (!QFile::copy(original, file)) return 1;
    ProjectDocumentController c;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &c);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) return 1;
    auto *window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (!window) return 1;
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(200);
    eng::openAndLoad(window, file);
    const auto connections = c.editingMeasurementConnections();
    if (connections.size() != 2) return 1;
    const QString ca = connections[0].toMap().value(QStringLiteral("id")).toString();
    const QString cb = connections[1].toMap().value(QStringLiteral("id")).toString();
    auto addSource = [&](int port, const QString& name) {
        auto id = c.addEditingDataSource(c.editingRevision()).value(QStringLiteral("id")).toString();
        if (id.isEmpty() ||
            !c.updateEditingDataSource(id, QStringLiteral("label"), name, c.editingRevision()) ||
            !c.updateEditingDataSource(id, QStringLiteral("config.host"), QStringLiteral("127.0.0.1"), c.editingRevision()) ||
            !c.updateEditingDataSource(id, QStringLiteral("config.port"), port, c.editingRevision()) ||
            !c.updateEditingDataSource(id, QStringLiteral("enabled"), true, c.editingRevision())) return QString();
        return id;
    };
    const auto sa = addSource(portA, QStringLiteral("测试源 A"));
    const auto sb = addSource(portB, QStringLiteral("测试源 B"));
    const QString samePath = QStringLiteral("pressure");
    eng::check(!sa.isEmpty() && !sb.isEmpty() && sa != sb &&
        configure(c, ca, sa, samePath) && configure(c, cb, sb, samePath),
        "same wire path is configured in two separate named sources");
    if (eng::g_failures) return 1;
    const auto pointId = [&](const QString& id) {
        return findConn(c.editingMeasurementConnections(), id).value(QStringLiteral("source"))
            .toMap().value(QStringLiteral("pointId")).toString();
    };
    const auto pa = pointId(ca), pb = pointId(cb);
    eng::check(!pa.isEmpty() && !pb.isEmpty() && pa != pb, "point identities differ");

    MqttRepository writer(1);
    auto setupPublisher = [&](const char* id, int port) {
        MqttBroker b; b.brokerId = id; b.host = "127.0.0.1"; b.port = port;
        writer.addBroker(b);
        MqttTopic t; t.topicId = id; t.brokerId = id; t.direction = "pub";
        t.topic = "huayan/v1/tags/pressure";
        if (writer.addTopic(t).topicId.empty()) return false;
        return writer.connect(id).state == ConnectionState::connected;
    };
    eng::check(setupPublisher("diagnosis-writer-A",portA) &&
        setupPublisher("diagnosis-writer-B",portB), "independent real publishers connect");
    if (eng::g_failures) return 1;
    std::string valueA = "11.25", valueB = "29.75";
    QTimer feed;
    QObject::connect(&feed,&QTimer::timeout,[&](){
        MqttMessage a; a.topicId="diagnosis-writer-A"; a.payload=valueA;
        MqttMessage b; b.topicId="diagnosis-writer-B"; b.payload=valueB;
        writer.publish(a); writer.publish(b);
    });
    feed.start(75);
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("dataSources")));
    QTest::qWait(200);
    auto* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
    auto* page = host ? host->property("item").value<QObject*>() : nullptr;
    if (!page) return 1;
    page->setProperty("dataSection",QStringLiteral("sources"));
    page->setProperty("selectedId",sa);
    QTest::qWait(100);
    eng::check(eng::invokeVoid0(page,"startSourceDiagnosis"),"real data source page starts handshake diagnosis A");
    page->setProperty("selectedId",sb);
    eng::check(eng::invokeVoid0(page,"startSourceDiagnosis"),"real data source page starts handshake diagnosis B");
    QElapsedTimer sourceWait; sourceWait.start();
    while (sourceWait.elapsed()<11000 &&
        (c.mqttDiagnosisResults().value(QStringLiteral("source:")+sa).toMap().value(QStringLiteral("status")).toString()!=QStringLiteral("connection_verified") ||
         c.mqttDiagnosisResults().value(QStringLiteral("source:")+sb).toMap().value(QStringLiteral("status")).toString()!=QStringLiteral("connection_verified")))
        QTest::qWait(30);
    const auto handshakeA=c.mqttDiagnosisResults().value(QStringLiteral("source:")+sa).toMap();
    const auto handshakeB=c.mqttDiagnosisResults().value(QStringLiteral("source:")+sb).toMap();
    eng::check(handshakeA.value(QStringLiteral("status")).toString()==QStringLiteral("connection_verified") &&
        handshakeB.value(QStringLiteral("status")).toString()==QStringLiteral("connection_verified") &&
        handshakeA.value(QStringLiteral("dataSourceId")).toString()==sa &&
        handshakeB.value(QStringLiteral("dataSourceId")).toString()==sb &&
        !handshakeA.contains(QStringLiteral("value")) && !handshakeB.contains(QStringLiteral("value")),
        "source-only handshake verified for both real brokers without claiming point value");
    page->setProperty("dataSection",QStringLiteral("connections"));
    QTest::qWait(100);
    auto* editor = window->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
    if (!editor) return 1;
    QVariant rows;
    QMetaObject::invokeMethod(editor, "connectionRows", Qt::DirectConnection, Q_RETURN_ARG(QVariant, rows));
    auto rowA = findConn(rows.toList(),ca), rowB = findConn(rows.toList(),cb);
    const auto result = [&](const QString& id) { return c.mqttDiagnosisResults().value(id).toMap(); };
    const auto waitResult = [&](const QString& id, int ms = 11000) {
        QElapsedTimer elapsed; elapsed.start();
        do {
            const auto status = result(id).value(QStringLiteral("status")).toString();
            if (!status.isEmpty() && status != QStringLiteral("testing")) return true;
            QTest::qWait(30);
        } while (elapsed.elapsed() < ms);
        return false;
    };
    const auto before = c.editingDocument();
    const int revision = c.editingRevision();
    eng::check(!rowA.isEmpty() && !rowB.isEmpty() &&
        eng::invokeVoidArgs(editor,"startMqttDiagnosis",{rowA}) &&
        eng::invokeVoidArgs(editor,"startMqttDiagnosis",{rowB}), "actual QML diagnostic commands launched");
    eng::check(waitResult(ca) && waitResult(cb), "both asynchronous diagnostics return");
    const auto a = result(ca), b = result(cb);
    auto good = [&](const QVariantMap& observation, const QString& sourceId,
                    const QString& point, double value) {
        return observation.value(QStringLiteral("status")).toString() == QStringLiteral("observed") &&
            observation.value(QStringLiteral("origin")).toString() == QStringLiteral("broker") &&
            observation.value(QStringLiteral("dataSourceId")).toString() == sourceId &&
            observation.value(QStringLiteral("pointId")).toString() == point &&
            observation.value(QStringLiteral("tagPath")).toString() == samePath &&
            observation.value(QStringLiteral("value")).toDouble() == value &&
            observation.value(QStringLiteral("quality")).toString() == QStringLiteral("unverified") &&
            observation.value(QStringLiteral("observedAt")).toLongLong() > 0;
    };
    eng::check(good(a,sa,pa,11.25) && good(b,sb,pb,29.75), "same-path real samples never cross source or point identity");
    eng::check(c.editingDocument() == before && c.editingRevision() == revision,
        "read-only diagnosis does not mutate project or revision");
    if (eng::g_failures) return 1;

    valueA = "not-a-number";
    eng::check(c.startEditingMqttDiagnosis(ca,c.editingRevision()) && waitResult(ca),
        "invalid-type real source returns diagnostic");
    eng::check(result(ca).value(QStringLiteral("status")).toString() == QStringLiteral("invalid_payload")
        && !result(ca).contains(QStringLiteral("value")), "wrong type is not a valid sample");
    eng::check(!c.startEditingMqttDiagnosis(QStringLiteral("unknown"),c.editingRevision()),
        "unknown connection fails before networking");
    eng::check(configure(c,ca,sa,QStringLiteral("unpublished")) &&
        c.startEditingMqttDiagnosis(ca,c.editingRevision()) && waitResult(ca),
        "bounded observation on a valid but unpublished path returns");
    eng::check(result(ca).value(QStringLiteral("status")).toString() == QStringLiteral("no_sample") &&
        !result(ca).contains(QStringLiteral("value")), "connected broker without sample is not a valid value");
    eng::check(configure(c,ca,sa,samePath),"restore source identity before staleness and save checks");


    // Editing during an in-flight request invalidates both in-flight and
    // earlier results. A later arrival cannot restore the discarded result.
    valueA = "18.0";
    eng::check(c.startEditingMqttDiagnosis(ca,c.editingRevision()) &&
        c.updateEditingDataSource(sa,QStringLiteral("label"),QStringLiteral("测试源 A 已编辑"),c.editingRevision()),
        "editing during current request changes the authority revision");
    QTest::qWait(2500);
    eng::check(c.mqttDiagnosisResults().isEmpty(),"old request and prior samples are discarded after edit");

    eng::check(c.saveEditingProject(file),"save source/point bindings");
    ProjectDocumentController reopened;
    const auto reopenedDoc = reopened.loadProject(file);
    eng::check(reopened.beginEditing(reopenedDoc) && reopened.mqttDiagnosisResults().isEmpty()
        && findConn(reopened.editingMeasurementConnections(),ca).value(QStringLiteral("source")).toMap()
              .value(QStringLiteral("dataSourceId")).toString()==sa
        && findConn(reopened.editingMeasurementConnections(),cb).value(QStringLiteral("source")).toMap()
              .value(QStringLiteral("dataSourceId")).toString()==sb,
        "reopen retains separate references, not diagnosis values or transient samples");

    std::printf("READY_FOR_BROKER_LOSS\n"); std::fflush(stdout);
    // Test launcher stops broker A only; B must still observe its own values.
    QTest::qWait(400);
    valueB="44.0";
    eng::check(c.startEditingMqttDiagnosis(ca,c.editingRevision()) &&
        c.startEditingMqttDiagnosis(cb,c.editingRevision()) &&
        waitResult(ca) && waitResult(cb), "diagnose both independent sources after broker A stops");
    eng::check(result(ca).value(QStringLiteral("status")).toString() == QStringLiteral("connect_failed")
        && !result(ca).contains(QStringLiteral("value")) &&
        good(result(cb),sb,pb,44.0), "refused source is not success and does not poison B");
    feed.stop();
    std::printf("DESIGNER-MQTT-DIAGNOSIS %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures ? 1 : 0;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() == 5 && args[1] == QStringLiteral("--two-brokers") &&
        args[4] == QStringLiteral("--broker-loss"))
        return realDiagnosis(args[2].toInt(), args[3].toInt());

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
    QObject* dataPage = editorObj ? editorObj->parent() : nullptr;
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
