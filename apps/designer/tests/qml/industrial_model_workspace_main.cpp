// 工业模型工作区真实能力（#1177 负责人复核 7124043607）：
// 双泵工程的对象定义/实例/应用定义/实例/角色/测量连接全部来自真实 canonical；
// 独立参数按稳定 id+version+预期修订更新；保存退出重开保真；陈旧/未知上下文拒绝；
// 测量成员不得当工程参数写；画面组件模型不冒充工业对象模型。
#include "engineering_helpers.h"

namespace {
QVariantList items(QObject* controller, const char* method)
{
    QVariantList out;
    QMetaObject::invokeMethod(controller, method, Qt::DirectConnection,
        Q_RETURN_ARG(QVariantList, out));
    return out;
}

QVariantMap findById(const QVariantList& list, const QString& id)
{
    for (const QVariant& v : list)
        if (v.toMap().value(QStringLiteral("id")).toString() == id) return v.toMap();
    return {};
}

QVariantMap updateInstanceParams(QObject* obj, const QString& instanceId,
    const QVariantMap& overrides, int revision)
{
    QVariantMap result;
    QMetaObject::invokeMethod(obj, "updateEditingObjectInstanceDraft", Qt::DirectConnection,
        Q_RETURN_ARG(QVariantMap, result),
        Q_ARG(QString, instanceId), Q_ARG(QVariantMap, overrides), Q_ARG(int, revision));
    return result;
}

QVariantMap reuseObject(QObject* ctl, const QString& sourceId, const QString& appId,
    const QString& roleId, const QString& pageId, const QString& newName,
    const QVariantMap& overrides, int revision)
{
    QVariantMap result;
    QMetaObject::invokeMethod(ctl, "reuseObjectInstanceDraft", Qt::DirectConnection,
        Q_RETURN_ARG(QVariantMap, result),
        Q_ARG(QString, sourceId), Q_ARG(QString, appId), Q_ARG(QString, roleId),
        Q_ARG(QString, pageId), Q_ARG(QString, newName), Q_ARG(QVariantMap, overrides),
        Q_ARG(int, revision));
    return result;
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
    QObject* ctl = &controller;
    QObject::connect(&app, &QGuiApplication::aboutToQuit, &controller, &QObject::deleteLater);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString userCopy = tmp.filePath(QStringLiteral("dual-pump-work.hy"));
    eng::check(QFile::copy(src, userCopy), "create writable dual-pump user copy");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, userCopy);

    // 1) 真实工业模型事实来自 canonical，不是画面图元。
    const QVariantList types = items(ctl, "editingObjectTypes");
    const QVariantList objects = items(ctl, "editingObjectInstances");
    const QVariantList appDefs = items(ctl, "editingApplicationDefinitions");
    const QVariantList appInstances = items(ctl, "editingApplicationInstances");
    const QVariantList connections = items(ctl, "editingMeasurementConnections");
    eng::check(types.size() == 1 && objects.size() == 2
        && appDefs.size() == 1 && appInstances.size() == 1 && connections.size() == 2,
        "dual-pump canonical exposes real type/2 instances/app def+instance/2 connections");

    const QVariantMap type = types.isEmpty() ? QVariantMap() : types.first().toMap();
    const QString typeId = type.value(QStringLiteral("id")).toString();
    const QString typeVersion = type.value(QStringLiteral("version")).toString();
    eng::check(!typeId.isEmpty() && typeVersion == QStringLiteral("1.0.0"),
        "object type has stable id and concrete version");
    const QVariantList members = type.value(QStringLiteral("members")).toList();
    bool hasParam = false, hasMeasure = false;
    for (const QVariant& m : members) {
        const QVariantMap mm = m.toMap();
        if (mm.value(QStringLiteral("category")).toString() == QStringLiteral("parameter")
            && mm.value(QStringLiteral("configurable")).toBool()) hasParam = true;
        if (mm.value(QStringLiteral("category")).toString() == QStringLiteral("measurement")
            && !mm.value(QStringLiteral("configurable")).toBool()) hasMeasure = true;
    }
    eng::check(hasParam && hasMeasure,
        "type has real configurable parameter and non-configurable measurement member");

    QString pump2Id, pump1Id, ratedMemberId, measureMemberId;
    for (const QVariant& o : objects) {
        const QVariantMap om = o.toMap();
        if (om.value(QStringLiteral("name")).toString() == QStringLiteral("2# 泵")) pump2Id = om.value(QStringLiteral("id")).toString();
        if (om.value(QStringLiteral("name")).toString() == QStringLiteral("1# 泵")) pump1Id = om.value(QStringLiteral("id")).toString();
        const QVariantMap tr = om.value(QStringLiteral("typeRef")).toMap();
        eng::check(tr.value(QStringLiteral("id")).toString() == typeId
            && tr.value(QStringLiteral("version")).toString() == typeVersion,
            "instance references exact type id and version");
    }
    for (const QVariant& m : members) {
        const QVariantMap mm = m.toMap();
        if (mm.value(QStringLiteral("category")).toString() == QStringLiteral("parameter")
            && mm.value(QStringLiteral("configurable")).toBool()) ratedMemberId = mm.value(QStringLiteral("id")).toString();
        if (mm.value(QStringLiteral("category")).toString() == QStringLiteral("measurement")) measureMemberId = mm.value(QStringLiteral("id")).toString();
    }
    eng::check(!pump1Id.isEmpty() && !pump2Id.isEmpty() && pump1Id != pump2Id,
        "two pumps are distinct industrial instances by stable id");
    const QVariantMap pump2 = findById(objects, pump2Id);
    const QVariantMap pump1 = findById(objects, pump1Id);
    const bool p2Has = pump2.value(QStringLiteral("parameterValues")).toMap().contains(ratedMemberId);
    const bool p1Has = pump1.value(QStringLiteral("parameterValues")).toMap().contains(ratedMemberId);
    eng::check(p2Has && !p1Has, "independent parameter override only on 2# pump");

    // 2) 应用实例按定义 id+version 引用，角色分配指向两个不同对象。
    const QVariantMap appInst = appInstances.isEmpty() ? QVariantMap() : appInstances.first().toMap();
    const QVariantMap defRef = appInst.value(QStringLiteral("definitionRef")).toMap();
    eng::check(!findById(appDefs, defRef.value(QStringLiteral("id")).toString()).isEmpty()
        && defRef.value(QStringLiteral("version")).toString() == QStringLiteral("1.0.0"),
        "application instance resolves definition by id and concrete version");
    const QVariantList roles = appInst.value(QStringLiteral("roleAssignments")).toList();
    QString rObj1, rObj2;
    for (const QVariant& r : roles) {
        const QVariantMap rm = r.toMap();
        if (rm.value(QStringLiteral("objectInstanceId")).toString() == pump1Id) rObj1 = pump1Id;
        if (rm.value(QStringLiteral("objectInstanceId")).toString() == pump2Id) rObj2 = pump2Id;
    }
    eng::check(!rObj1.isEmpty() && !rObj2.isEmpty(),
        "application has explicit role assignments for both pumps");

    // 3) 独立参数更新：稳定 id + 预期修订，测量成员拒绝写。
    const int rev = controller.editingRevision();
    const QVariantMap updated = updateInstanceParams(ctl, pump1Id,
        QVariantMap{{ratedMemberId, QVariant(20.0)}}, rev);
    eng::check(updated.value(QStringLiteral("id")).toString() == pump1Id,
        "update parameter by stable id succeeds with current revision");
    const QVariantMap stale = updateInstanceParams(ctl, pump1Id,
        QVariantMap{{ratedMemberId, QVariant(99.0)}}, 0);
    eng::check(stale.isEmpty(), "stale revision rejected (no silent overwrite)");
    const QVariantMap measureWrite = updateInstanceParams(ctl, pump1Id,
        QVariantMap{{measureMemberId, QVariant(9.9)}}, controller.editingRevision());
    eng::check(measureWrite.isEmpty(), "measurement member rejected as engineering parameter");
    const QVariantMap afterUpdate = findById(items(ctl, "editingObjectInstances"), pump1Id);
    eng::check(afterUpdate.value(QStringLiteral("parameterValues")).toMap()
        .value(ratedMemberId).toDouble() == 20.0,
        "independent parameter value persisted in editing authority");

    // 4) 保存 → 重开 → 工业模型事实保真。
    // 4) S3 拒绝反例：双泵角色容量已满，整份拒绝且不改变权威。
    {
        const QVariantList appInstances = items(ctl, "editingApplicationInstances");
        const QVariantMap appInst = appInstances.isEmpty() ? QVariantMap() : appInstances.first().toMap();
        const QString appId = appInst.value(QStringLiteral("id")).toString();
        QString roleId;
        for (const QVariant& av : appInst.value(QStringLiteral("roleAssignments")).toList()) {
            if (av.toMap().value(QStringLiteral("objectInstanceId")).toString() == pump1Id) {
                roleId = av.toMap().value(QStringLiteral("roleId")).toString();
                break;
            }
        }
        const QVariantMap before = controller.editingDocument();
        const int revisionBefore = controller.editingRevision();
        const QVariantMap full = reuseObject(ctl, pump1Id, appId, roleId, QString(),
            QStringLiteral("容量满复用"), QVariantMap(), revisionBefore);
        eng::check(full.isEmpty() && controller.lastError() == QStringLiteral("REUSE_ROLE_CAPACITY"),
            "S3 reuse rejects a full role capacity without mutation");
        eng::check(controller.editingDocument() == before
            && controller.editingRevision() == revisionBefore,
            "S3 rejection leaves the editing authority unchanged");
    }

    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(200);
    eng::openAndLoad(window, userCopy);
    const QVariantList reopened = items(ctl, "editingObjectInstances");
    const QVariantMap pump1Re = findById(reopened, pump1Id);
    const QVariantMap pump2Re = findById(reopened, pump2Id);
    eng::check(!pump1Re.isEmpty() && !pump2Re.isEmpty(),
        "both object instances restored after save + reopen");
    eng::check(pump1Re.value(QStringLiteral("parameterValues")).toMap()
        .value(ratedMemberId).toDouble() == 20.0
        && pump2Re.value(QStringLiteral("parameterValues")).toMap()
            .value(ratedMemberId).toDouble() == 16.0,
        "independent parameter values preserved after reopen (20 vs 16)");
    eng::check(items(ctl, "editingObjectInstances").size() == 2
        && items(ctl, "editingMeasurementConnections").size() == 2
        && items(ctl, "editingApplicationInstances").size() == 1,
        "member connections and application instance preserved after reopen");

    std::printf("INDUSTRIAL-MODEL-WORKSPACE %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
