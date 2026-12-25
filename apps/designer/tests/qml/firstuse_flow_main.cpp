// 首次使用闭环（任务 A-D）offscreen 驱动验证：
// 打开工程落 projectOverview + 概览真实事实 → 打开默认画面 → 校验结果随事实失效 → 复制画面 → 保存 → 重开 .hy 保真。
// 证据边界：offscreen、真实生产壳 + 真实 ProjectDocumentController；非人工可见 GUI。
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTest>
#include <QStringList>
#include <QSGRendererInterface>
#include <QTimer>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <iostream>

#include "projectdocumentcontroller.h"

namespace {
void spin(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

bool invoke1(QObject *t, const char *m, const QVariant &a)
{
    return QMetaObject::invokeMethod(t, m, Q_ARG(QVariant, a));
}

QQuickItem* visibleItemNamed(QQuickItem* root, const QString& name)
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = visibleItemNamed(child, name)) return found;
    }
    return nullptr;
}

bool okStep(bool cond, const QString &name, const QString &detail)
{
    std::printf("%s %s :: %s\n", cond ? "[PASS]" : "[FAIL]",
                name.toUtf8().constData(), detail.toUtf8().constData());
    return cond;
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell did not load\n");
        return 1;
    }
    QObject *root = engine.rootObjects().constFirst();
    if (!root || root->objectName() != QStringLiteral("HyDesignerShell")) {
        std::printf("FAIL: root not HyDesignerShell\n");
        return 1;
    }

    bool all = true;
    const QString src = QStringLiteral(PUMP_SAMPLE_PATH);
    const QString work = QDir::tempPath() + QStringLiteral("/firstuse-copy.hy");
    QFile::remove(work);
    if (!QFile::copy(src, work)) {
        std::printf("FAIL: cannot copy sample project\n");
        return 1;
    }

    // A/B：打开工程落 projectOverview，会话就绪，概览统计来自权威。
    const bool opened = invoke1(root, "openProjectAt", QVariant(work));
    spin(200);
    all &= okStep(opened && root->property("activePageId").toString() == QStringLiteral("projectOverview")
                      && root->property("projectReady").toBool(),
                  "A: open lands on projectOverview and project ready without canvas",
                  QString("opened=%1 page=%2 ready=%3").arg(opened)
                      .arg(root->property("activePageId").toString())
                      .arg(root->property("projectReady").toBool()));
    const int pages = root->property("overviewPageCount").toInt();
    const int elements = root->property("overviewElementCount").toInt();
    const int tags = root->property("overviewTagCount").toInt();
    const QString entry = root->property("overviewEntryPageId").toString();
    all &= okStep(pages == 1 && elements == 6 && tags == 3 && !entry.isEmpty(),
                  "B: overview facts from ProjectDocument",
                  QString("pages=%1 elements=%2 tags=%3 entry=%4").arg(pages).arg(elements).arg(tags).arg(entry));

    // A.3：从概览打开默认画面 → canvas 且默认页。
    invoke1(root, "openCanvasScreen", QVariant(entry));
    spin(300);
    QObject *canvas = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *canvasItem = canvas ? canvas->property("item").value<QObject *>() : nullptr;
    const QString loadedPage = canvasItem
        ? canvasItem->property("pageModel").value<QVariantList>().value(0).toMap()
              .value(QStringLiteral("templateName")).toString()
        : QString();
    all &= okStep(root->property("activePageId").toString() == QStringLiteral("canvas")
                      && loadedPage == entry,
                  "A3: open default screen enters canvas on entry page",
                  QString("page=%1 loaded=%2 entry=%3")
                      .arg(root->property("activePageId").toString()).arg(loadedPage).arg(entry));

    // C：校验后结果有效；修改工程事实后自动过期；保存不等于重新验证。
    QMetaObject::invokeMethod(root, "runValidation");
    spin(120);
    const bool ranOk = root->property("validationRan").toBool()
        && !root->property("validationStale").toBool()
        && !root->property("validationTime").toString().isEmpty();
    all &= okStep(ranOk, "C1: validation records fact key and time",
                  QString("ran=%1 stale=%2 time=%3").arg(root->property("validationRan").toBool())
                      .arg(root->property("validationStale").toBool())
                      .arg(root->property("validationTime").toString()));
    QVariantMap tagDef;
    tagDef[QStringLiteral("name")] = QStringLiteral("firstuse.newtag");
    tagDef[QStringLiteral("dataType")] = QStringLiteral("double");
    invoke1(root, "addProjectTag", QVariant(tagDef));
    spin(80);
    all &= okStep(root->property("validationStale").toBool(),
                  "C2: fact edit invalidates validation",
                  QString("stale=%1 dirty=%2").arg(root->property("validationStale").toBool())
                      .arg(root->property("projectDirty").toBool()));
    const bool savedAfterEdit = controller.saveEditingProject(work);
    spin(80);
    all &= okStep(savedAfterEdit && root->property("validationStale").toBool()
                      && root->property("validationRan").toBool(),
                  "C3: save does not re-validate, result stays stale",
                  QString("saved=%1 stale=%2 ran=%3").arg(savedAfterEdit)
                      .arg(root->property("validationStale").toBool())
                      .arg(root->property("validationRan").toBool()));

    // D：复制画面——新 id、图元重分配身份、entry 不变、Binding 来源保留。
    const int revBefore = controller.property("editingRevision").toInt();
    QVariantMap dupPage;
    const bool dupInvoked = QMetaObject::invokeMethod(
        &controller, "duplicateEditingPage", Q_RETURN_ARG(QVariantMap, dupPage),
        Q_ARG(QString, entry), Q_ARG(int, revBefore));
    const QString dupId = dupPage.value(QStringLiteral("id")).toString();
    const QVariantList dupItems = dupPage.value(QStringLiteral("items")).toList();
    all &= okStep(dupInvoked && !dupId.isEmpty() && dupId != entry && dupItems.size() == 6,
                  "D1: duplicate page returns new id with items",
                  QString("invoked=%1 dupId=%2 items=%3").arg(dupInvoked).arg(dupId).arg(dupItems.size()));
    const QVariantMap projectAfter = controller.editingDocument().value(QStringLiteral("project")).toMap();
    all &= okStep(projectAfter.value(QStringLiteral("entryPageId")).toString() == entry
                      && projectAfter.value(QStringLiteral("pages")).toList().size() == 2,
                  "D2: duplicate does not change entry page",
                  QString("entry=%1 pages=%2").arg(projectAfter.value(QStringLiteral("entryPageId")).toString())
                      .arg(projectAfter.value(QStringLiteral("pages")).toList().size()));
    // 绑定来源保留（复制页至少一条 bindingModel 指向参考泵点位）。
    bool bindingKept = false;
    for (const QVariant &iv : dupItems) {
        for (const QVariant &bv : iv.toMap().value(QStringLiteral("bindingModels")).toList()) {
            if (!bv.toMap().value(QStringLiteral("sourceRef")).toString().isEmpty())
                bindingKept = true;
        }
    }
    all &= okStep(bindingKept, "D3: binding sources preserved on duplicated items",
                  QString("bindingKept=%1").arg(bindingKept));
    // 图元身份不与源页冲突。
    const QVariantList srcPages = projectAfter.value(QStringLiteral("pages")).toList();
    QString srcIds, dupIds;
    for (const QVariant &pv : srcPages) {
        const QVariantMap pm = pv.toMap();
        const bool isDup = pm.value(QStringLiteral("id")).toString() == dupId;
        for (const QVariant &iv : pm.value(QStringLiteral("items")).toList()) {
            const QString iid = iv.toMap().value(QStringLiteral("id")).toString();
            if (isDup) dupIds += iid + ","; else srcIds += iid + ",";
        }
    }
    bool idsDistinct = !dupIds.isEmpty();
    for (const QString &sid : srcIds.split(',', Qt::SkipEmptyParts))
        if (dupIds.contains(sid + QLatin1Char(','))) idsDistinct = false;
    all &= okStep(idsDistinct, "D4: duplicated item ids are freshly assigned",
                  QString("distinct=%1").arg(idsDistinct));

    // 保存 → 重开：.hy 保真。
    const bool saved = controller.saveEditingProject(work);
    spin(100);
    QFile f(work);
    bool fileOk = f.open(QIODevice::ReadOnly);
    QJsonObject doc = fileOk ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
    if (fileOk) f.close();
    const QJsonObject content = doc.value(QStringLiteral("content")).toObject();
    const QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
    const int reopenedPages = static_cast<int>(pres.value(QStringLiteral("pages")).toArray().size());
    // 真实 UI 保存按钮会清 dirty；本测试直接调 C++ saveEditingProject，故手动对齐会话状态。
    root->setProperty("projectDirty", false);
    const bool reopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(250);
    all &= okStep(saved && reopenedPages == 2 && reopened
                      && root->property("overviewPageCount").toInt() == 2
                      && root->property("activePageId").toString() == QStringLiteral("projectOverview"),
                  "D5: saved .hy keeps duplicated page across reopen",
                  QString("saved=%1 hyPages=%2 reopened=%3 overviewPages=%4 page=%5 err=%6")
                      .arg(saved).arg(reopenedPages).arg(reopened)
                      .arg(root->property("overviewPageCount").toInt())
                      .arg(root->property("activePageId").toString())
                      .arg(root->property("lastOpenError").toString()));

    // Story31: existing duplicate page carries the same configured status mapping.
    // Inspect rendered production component text, never just a route or color.
    root->setProperty("simulationPreviewEnabled", true);
    auto presentationOn = [&](const QString& screen) -> QStringList {
        invoke1(root, "openCanvasScreen", QVariant(screen));
        QStringList texts;
        QString diagnostic;
        const bool ready = QTest::qWaitFor([&]() {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            diagnostic = QStringLiteral("active page=%1 screen=%2 expected=%3")
                .arg(root->property("activePageId").toString(), root->property("activeScreenId").toString(), screen);
            if (root->property("activePageId").toString() != QStringLiteral("canvas")
                || root->property("activeScreenId").toString() != screen) return false;
            QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
            QObject* item = loader ? loader->property("item").value<QObject*>() : nullptr;
            if (!item) return false;
            const int index = item->property("currentPageIndex").toInt();
            const QVariantList pageModel = item->property("pageModel").toList();
            if (index < 0 || index >= pageModel.size()
                || pageModel[index].toMap().value(QStringLiteral("templateName")).toString() != screen) return false;
            // QML Repeater/Loader visual delegates may not be QObject children
            // of this page. Traverse the actual visual tree, as GUI journey tests do.
            auto* scene = qobject_cast<QQuickItem*>(item);
            auto* lamp = visibleItemNamed(scene, QStringLiteral("statusLightStateText"));
            auto* pump = visibleItemNamed(scene, QStringLiteral("pumpStatusText"));
            diagnostic += QStringLiteral(" index=%1 lamp=%2 pump=%3")
                .arg(index).arg(lamp != nullptr).arg(pump != nullptr);
            if (!lamp || !pump) return false;
            texts = {lamp->property("text").toString(),pump->property("text").toString()};
            return !texts[0].isEmpty() && !texts[1].isEmpty();
        }, 5000);
        if (!ready) std::printf("D6/D10 presentation probe timeout: %s\n", diagnostic.toUtf8().constData());
        return ready ? texts : QStringList{};
    };
    const QStringList originalStatus = presentationOn(entry);
    const QStringList copiedStatus = presentationOn(dupId);
    all &= okStep(originalStatus == QStringList{QStringLiteral("正常"), QStringLiteral("运行")} && originalStatus == copiedStatus,
        "D6: same source state has the same visible text on two actual pages", originalStatus.join(" | "));
    const int currentTheme = root->property("projectThemeIndex").toInt();
    const int changedTheme = (currentTheme + 1) % 3;
    all &= okStep(root->property("projectThemeEditable").toBool(), "D7: theme setting is editable", QString::number(currentTheme));
    root->setProperty("projectThemeIndex", changedTheme);
    root->setProperty("projectThemeEdited", true);
    root->setProperty("projectDirty", true);
    // Formal shell save path is the same command as the toolbar.
    QVariant themeSave;
    const bool themeInvoked = QMetaObject::invokeMethod(root, "saveActivePage", Q_RETURN_ARG(QVariant, themeSave));
    all &= okStep(themeInvoked && themeSave.toBool() && !root->property("projectDirty").toBool(),
        "D8: selected theme saved via real shell command", QString::number(changedTheme));
    invoke1(root, "openProjectAt", QVariant(work));
    spin(250);
    all &= okStep(root->property("projectThemeIndex").toInt() == changedTheme,
        "D9: reopened project preserves chosen theme", QString::number(root->property("projectThemeIndex").toInt()));
    const QStringList reopenedOriginal = presentationOn(entry);
    const QStringList reopenedCopy = presentationOn(dupId);
    all &= okStep(originalStatus.size() == 2 && originalStatus == reopenedOriginal && originalStatus == reopenedCopy,
        "D10: source state and text unchanged on actual pages after theme change/save/reopen", reopenedCopy.join(" | "));
    invoke1(root, "activatePage", QVariant(QStringLiteral("projectOverview")));
    spin(100);

    // Industrial-object draft vertical slice. The old sample's widgets stay
    // presentation-only; none are silently promoted to industrial instances.
    const int originalVisualCount = root->property("overviewElementCount").toInt();
    all &= okStep(originalVisualCount > 0
                      && controller.editingObjectTypes().isEmpty()
                      && controller.editingObjectInstances().isEmpty(),
                  "E0: legacy visual widgets are not automatically promoted to industrial objects",
                  QString("visuals=%1 industrialObjects=%2")
                      .arg(originalVisualCount).arg(controller.editingObjectInstances().size()));
    const QVariantMap pumpTypeRequest{
        {QStringLiteral("name"), QStringLiteral("离心泵")},
        {QStringLiteral("members"), QVariantList{
            QVariantMap{{QStringLiteral("name"), QStringLiteral("额定压力")},
                        {QStringLiteral("category"), QStringLiteral("parameter")},
                        {QStringLiteral("valueType"), QStringLiteral("number")},
                        {QStringLiteral("configurable"), true},
                        {QStringLiteral("unit"), QStringLiteral("MPa")}},
            QVariantMap{{QStringLiteral("name"), QStringLiteral("出口压力")},
                        {QStringLiteral("category"), QStringLiteral("measurement")},
                        {QStringLiteral("valueType"), QStringLiteral("number")},
                        {QStringLiteral("configurable"), false},
                        {QStringLiteral("unit"), QStringLiteral("MPa")}}}
        }
    };
    const int typeRevision = controller.editingRevision();
    const QVariantMap type = controller.createEditingObjectTypeDraft(pumpTypeRequest, typeRevision);
    const QVariantList typeMembers = type.value(QStringLiteral("members")).toList();
    const QString pressureMemberId = typeMembers.value(0).toMap().value(QStringLiteral("id")).toString();
    const QString measuredMemberId = typeMembers.value(1).toMap().value(QStringLiteral("id")).toString();
    all &= okStep(!type.value(QStringLiteral("id")).toString().isEmpty()
                  && typeMembers.size() == 2 && controller.editingRevision() == typeRevision + 1,
                  "E1: object type draft gets stable type and member identities",
                  QString("id=%1 members=%2").arg(type.value(QStringLiteral("id")).toString())
                                                .arg(typeMembers.size()));

    const int beforeStale = controller.editingRevision();
    const QVariantMap stale = controller.instantiateEditingObjectDraft(
        type.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
        QStringLiteral("2# 泵"), QVariantMap{{pressureMemberId, 1.6}}, typeRevision);
    all &= okStep(stale.isEmpty() && controller.editingRevision() == beforeStale,
                  "E2: stale revision cannot create an object instance",
                  QString("revision=%1").arg(beforeStale));

    const QVariantMap badMeasurement = controller.instantiateEditingObjectDraft(
        type.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
        QStringLiteral("2# 泵"), QVariantMap{{measuredMemberId, 86.5}},
        controller.editingRevision());
    all &= okStep(badMeasurement.isEmpty() && controller.editingRevision() == beforeStale,
                  "E3: measurement cannot be overridden by instance configuration", {});

    const QVariantMap secondPump = controller.instantiateEditingObjectDraft(
        type.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
        QStringLiteral("2# 泵"), QVariantMap{{pressureMemberId, 1.6}},
        controller.editingRevision());
    all &= okStep(!secondPump.value(QStringLiteral("id")).toString().isEmpty()
                  && secondPump.value(QStringLiteral("status")).toString() == QStringLiteral("draft")
                  && controller.editingObjectInstances().size() == 1,
                  "E4: second pump is a genuine draft ObjectInstance, not a copied widget",
                  QString("instance=%1").arg(secondPump.value(QStringLiteral("id")).toString()));

    // A component-asset edit and an industrial type edit share definitions,
    // but MUST NOT overwrite each other's subkeys.
    const bool componentSaved = controller.saveUserComponentType(
        QVariantMap{{QStringLiteral("id"), QStringLiteral("test.component.keep")},
                    {QStringLiteral("name"), QStringLiteral("Retained component")}});
    const QVariantMap modelValidation =
        controller.validateDesignerDocument(controller.editingDocument());
    bool unresolvedWarning = false;
    for (const QVariant &warning : modelValidation.value(QStringLiteral("warnings")).toList()) {
        if (warning.toMap().value(QStringLiteral("code")).toString()
                == QStringLiteral("OBJECT_MODEL_DRAFT_UNPUBLISHABLE"))
            unresolvedWarning = true;
    }
    all &= okStep(unresolvedWarning, "E4b: validation exposes unpublished industrial-object drafts",
                  QString("warn=%1").arg(unresolvedWarning));

    const bool objectSaved = controller.saveEditingProject(work);
    QFile objectFile(work);
    const bool objectFileOpen = objectFile.open(QIODevice::ReadOnly);
    const QJsonObject objectRoot = objectFileOpen
        ? QJsonDocument::fromJson(objectFile.readAll()).object() : QJsonObject();
    if (objectFileOpen) objectFile.close();
    const QJsonObject objectContent = objectRoot.value(QStringLiteral("content")).toObject();
    const QJsonObject definitions = objectContent.value(QStringLiteral("definitions")).toObject();
    const QJsonObject objects = objectContent.value(QStringLiteral("objects")).toObject();
    const QJsonArray diskTypes = definitions.value(QStringLiteral("objectTypes")).toArray();
    const QJsonArray diskInstances = objects.value(QStringLiteral("instances")).toArray();
    const QJsonObject recordedInstance = diskInstances.isEmpty() ? QJsonObject() : diskInstances.first().toObject();
    const QJsonObject typeRef = recordedInstance.value(QStringLiteral("typeRef")).toObject();
    bool componentKept = false;
    for (const QJsonValue &cv : definitions.value(QStringLiteral("componentTypes")).toArray()) {
        if (cv.toObject().value(QStringLiteral("id")).toString()
                == QStringLiteral("test.component.keep")) componentKept = true;
    }
    all &= okStep(componentSaved && objectSaved && objectFileOpen
                      && componentKept && diskTypes.size() == 1
                      && diskInstances.size() == 1
                      && typeRef.value(QStringLiteral("id")).toString()
                          == type.value(QStringLiteral("id")).toString()
                      && typeRef.value(QStringLiteral("version")).toString() == QStringLiteral("1.0.0")
                      && recordedInstance.value(QStringLiteral("parameterValues")).toObject()
                          .value(pressureMemberId).toDouble() == 1.6,
                  "E5: canonical .hy persists type/version/member overrides without tagMap",
                  QString("saved=%1 types=%2 instances=%3")
                      .arg(objectSaved).arg(diskTypes.size()).arg(diskInstances.size()));

    const QVariantMap deniedPackage = controller.exportRuntimePackage(
        work, QDir::tempPath() + QStringLiteral("/draft-object-must-not-publish.hyr"));
    all &= okStep(!deniedPackage.value(QStringLiteral("ok")).toBool()
                      && deniedPackage.value(QStringLiteral("errorCode")).toString()
                          == QStringLiteral("OBJECT_MODEL_DRAFT_UNPUBLISHABLE"),
                  "E5b: draft industrial objects cannot masquerade as executable runtime package",
                  deniedPackage.value(QStringLiteral("errorCode")).toString());

    root->setProperty("projectDirty", false);
    const bool objectReopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(200);
    all &= okStep(objectReopened && controller.editingObjectTypes().size() == 1
                      && controller.editingObjectInstances().size() == 1
                      && root->property("overviewElementCount").toInt() == originalVisualCount,
                  "E6: reopen preserves objects and old sample graphics independently",
                  QString("reopened=%1 types=%2 instances=%3 visuals=%4")
                      .arg(objectReopened).arg(controller.editingObjectTypes().size())
                      .arg(controller.editingObjectInstances().size())
                      .arg(root->property("overviewElementCount").toInt()));

    // Application-domain vertical: distinct definition and engineering instance
    // with stable object-role assignments. No tag/address is embedded in objects.
    const QVariantList reopenedTypes = controller.editingObjectTypes();
    const QVariantList reopenedObjects = controller.editingObjectInstances();
    const QVariantMap retainedType = reopenedTypes.isEmpty()
        ? QVariantMap{} : reopenedTypes.constFirst().toMap();
    const QVariantMap retainedPump = reopenedObjects.isEmpty()
        ? QVariantMap{} : reopenedObjects.constFirst().toMap();
    const int appStartRevision = controller.editingRevision();
    const QVariantMap appDraft = controller.createEditingMonitoringApplicationDraft(
        QStringLiteral("泵站监控"), retainedPump.value(QStringLiteral("id")).toString(),
        2, appStartRevision);
    const QString appId = appDraft.value(QStringLiteral("id")).toString();
    const QString roleId = appDraft.value(QStringLiteral("roleId")).toString();
    const QVariantList firstAssignments = appDraft.value(QStringLiteral("roleAssignments")).toList();
    all &= okStep(!appId.isEmpty() && !roleId.isEmpty()
                      && firstAssignments.size() == 1
                      && controller.editingRevision() == appStartRevision + 1,
                  "F1: app definition + instance + first pump role are a single revision",
                  QString("app=%1 role=%2 assigned=%3").arg(appId).arg(roleId)
                      .arg(firstAssignments.size()));

    const QVariantMap thirdPump = controller.instantiateEditingObjectDraft(
        retainedType.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
        QStringLiteral("1# 泵"), QVariantMap{}, controller.editingRevision());
    const QString thirdId = thirdPump.value(QStringLiteral("id")).toString();
    const int assignmentRevision = controller.editingRevision();
    const QVariantMap assigned = controller.assignEditingObjectToApplicationRole(
        appId, roleId, thirdId, assignmentRevision);
    const QVariantMap refusedDuplicate = controller.assignEditingObjectToApplicationRole(
        appId, roleId, thirdId, controller.editingRevision());
    const bool duplicateUnchanged = controller.editingRevision() == assignmentRevision + 1;
    all &= okStep(!assigned.value(QStringLiteral("id")).toString().isEmpty()
                      && refusedDuplicate.isEmpty() && duplicateUnchanged,
                  "F2: second pump role assignment succeeds; duplicate fails without mutation",
                  QString("assigned=%1 duplicate=%2").arg(!assigned.isEmpty())
                      .arg(!refusedDuplicate.isEmpty()));

    // Over-capacity assignment is not allowed, even for a valid same-type object.
    const QVariantMap fourthPump = controller.instantiateEditingObjectDraft(
        retainedType.value(QStringLiteral("id")).toString(), QStringLiteral("1.0.0"),
        QStringLiteral("3# 泵"), QVariantMap{}, controller.editingRevision());
    const int fullRevision = controller.editingRevision();
    const QVariantMap refusedFull = controller.assignEditingObjectToApplicationRole(
        appId, roleId, fourthPump.value(QStringLiteral("id")).toString(), fullRevision);
    all &= okStep(refusedFull.isEmpty() && controller.editingRevision() == fullRevision,
                  "F3: full application role rejects extra pump without changing revision", {});

    const QVariantMap appValidation =
        controller.validateDesignerDocument(controller.editingDocument());
    bool appDraftWarning = false;
    bool roleUnresolvedError = false;
    for (const QVariant &v : appValidation.value(QStringLiteral("warnings")).toList()) {
        if (v.toMap().value(QStringLiteral("code")).toString()
                == QStringLiteral("APPLICATION_DRAFT_UNPUBLISHABLE")) appDraftWarning = true;
    }
    for (const QVariant &v : appValidation.value(QStringLiteral("errors")).toList()) {
        if (v.toMap().value(QStringLiteral("code")).toString()
                == QStringLiteral("APPLICATION_ROLE_TARGET_UNRESOLVED")) roleUnresolvedError = true;
    }
    all &= okStep(appDraftWarning && !roleUnresolvedError,
                  "F3b: actual two-pump role references resolve, but remain unpublished",
                  QString("warning=%1 unresolved=%2").arg(appDraftWarning).arg(roleUnresolvedError));

    const bool applicationSaved = controller.saveEditingProject(work);
    QFile appFile(work);
    const bool appFileOpen = appFile.open(QIODevice::ReadOnly);
    const QJsonObject appJson = appFileOpen
        ? QJsonDocument::fromJson(appFile.readAll()).object() : QJsonObject();
    if (appFileOpen) appFile.close();
    const QJsonObject appContent = appJson.value(QStringLiteral("content")).toObject();
    const QJsonObject definitionsAfter = appContent.value(QStringLiteral("definitions")).toObject();
    const QJsonObject applicationsAfter = appContent.value(QStringLiteral("applications")).toObject();
    const QJsonArray persistedDefs = definitionsAfter.value(QStringLiteral("applicationDefinitions")).toArray();
    const QJsonArray persistedApps = applicationsAfter.value(QStringLiteral("applicationInstances")).toArray();
    const QJsonObject storedApp = persistedApps.isEmpty() ? QJsonObject() : persistedApps.first().toObject();
    const QJsonArray storedAssignments = storedApp.value(QStringLiteral("roleAssignments")).toArray();
    all &= okStep(applicationSaved && appFileOpen && persistedDefs.size() == 1
                      && persistedApps.size() == 1 && storedAssignments.size() == 2
                      && definitionsAfter.value(QStringLiteral("objectTypes")).toArray().size() == 1
                      && appContent.value(QStringLiteral("presentation")).toObject()
                          .value(QStringLiteral("pages")).toArray().size() == 2,
                  "F4: save preserves application and object definitions and original pages",
                  QString("saved=%1 appdefs=%2 apps=%3 assigned=%4")
                      .arg(applicationSaved).arg(persistedDefs.size())
                      .arg(persistedApps.size()).arg(storedAssignments.size()));

    root->setProperty("projectDirty", false);
    const bool appReopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(200);
    const QVariantList reopenedAppModels = controller.editingApplicationInstances();
    const QVariantMap reopenedApp = reopenedAppModels.isEmpty()
        ? QVariantMap{} : reopenedAppModels.constFirst().toMap();
    const QVariantList reopenedAssignments = reopenedApp.value(QStringLiteral("roleAssignments")).toList();
    QStringList assignedObjectIds;
    for (const QVariant &av : reopenedAssignments)
        assignedObjectIds.append(av.toMap().value(QStringLiteral("objectInstanceId")).toString());
    all &= okStep(appReopened && controller.editingApplicationDefinitions().size() == 1
                      && reopenedAppModels.size() == 1
                      && reopenedApp.value(QStringLiteral("id")).toString() == appId
                      && reopenedApp.value(QStringLiteral("definitionRef")).toMap()
                          .value(QStringLiteral("id")).toString()
                              == appDraft.value(QStringLiteral("applicationDefinitionId")).toString()
                      && reopenedAssignments.size() == 2
                      && assignedObjectIds.contains(retainedPump.value(QStringLiteral("id")).toString())
                      && assignedObjectIds.contains(thirdId),
                  "F5: application and two real object references survive reopen",
                  QString("reopened=%1 applications=%2").arg(appReopened)
                      .arg(controller.editingApplicationInstances().size()));

    // Design-time measurement connection is explicitly owned by the
    // engineering application. It references the stable object/member IDs and
    // creates a separate point identity; it is NOT a runtime sample.
    const int beforeWrongMember = controller.editingRevision();
    const QVariantMap wrongMember = controller.createEditingMeasurementConnectionDraft(
        appId, thirdId, pressureMemberId, QStringLiteral("pump2.bad-map"), beforeWrongMember);
    all &= okStep(wrongMember.isEmpty() &&
                      controller.editingRevision() == beforeWrongMember,
                  "G1: configurable parameter cannot be disguised as a live measurement", {});

    const QVariantMap connection = controller.createEditingMeasurementConnectionDraft(
        appId, thirdId, measuredMemberId,
        QStringLiteral("pump2.outlet_pressure"), controller.editingRevision());
    const QVariantMap createdPoint = connection.value(QStringLiteral("point")).toMap();
    const QString connectionId = connection.value(QStringLiteral("id")).toString();
    const QString createdPointId = createdPoint.value(QStringLiteral("id")).toString();
    all &= okStep(!connectionId.isEmpty() && !createdPointId.isEmpty() &&
                  connection.value(QStringLiteral("resolution")).toString()
                      == QStringLiteral("Unresolved") &&
                  !createdPoint.contains(QStringLiteral("value")) &&
                  connection.value(QStringLiteral("target")).toMap()
                      .value(QStringLiteral("memberId")).toString() == measuredMemberId,
                  "G2: stable measurement point and unresolved member connection have no fake value",
                  QString("connection=%1 point=%2").arg(connectionId, createdPointId));

    const int beforeDuplicateConnection = controller.editingRevision();
    const QVariantMap duplicateConnection = controller.createEditingMeasurementConnectionDraft(
        appId, thirdId, measuredMemberId,
        QStringLiteral("pump2.outlet_pressure.duplicate"), beforeDuplicateConnection);
    all &= okStep(duplicateConnection.isEmpty() &&
                  controller.editingRevision() == beforeDuplicateConnection,
                  "G3: one object member cannot silently bind to two different points", {});

    const QVariantMap linkedValidation =
        controller.validateDesignerDocument(controller.editingDocument());
    bool unresolvedConnection = false, invalidConnection = false;
    for (const QVariant &v : linkedValidation.value(QStringLiteral("warnings")).toList()) {
        if (v.toMap().value(QStringLiteral("code")).toString()
                == QStringLiteral("MEMBER_CONNECTION_UNRESOLVED")) unresolvedConnection = true;
    }
    for (const QVariant &v : linkedValidation.value(QStringLiteral("errors")).toList()) {
        if (v.toMap().value(QStringLiteral("code")).toString()
                == QStringLiteral("MEMBER_CONNECTION_REFERENCE_INVALID")) invalidConnection = true;
    }
    all &= okStep(unresolvedConnection && !invalidConnection,
                  "G4: point-to-object reference resolves without claiming live readiness",
                  QString("unresolvedWarning=%1 invalid=%2")
                      .arg(unresolvedConnection).arg(invalidConnection));

    const bool linkedSaved = controller.saveEditingProject(work);
    QFile linkedFile(work);
    const bool linkedFileOpen = linkedFile.open(QIODevice::ReadOnly);
    const QJsonObject linkedRoot = linkedFileOpen
        ? QJsonDocument::fromJson(linkedFile.readAll()).object() : QJsonObject();
    if (linkedFileOpen) linkedFile.close();
    const QJsonObject linkedContent = linkedRoot.value(QStringLiteral("content")).toObject();
    const QJsonObject linkedData = linkedContent.value(QStringLiteral("data")).toObject();
    const QJsonArray persistedConnections = linkedData.value(QStringLiteral("objectMemberConnections")).toArray();
    const QJsonArray persistedPoints = linkedData.value(QStringLiteral("tags")).toArray();
    bool pointPersisted = false;
    for (const QJsonValue &v : persistedPoints) {
        const QJsonObject point = v.toObject();
        if (point.value(QStringLiteral("id")).toString() == createdPointId &&
            point.value(QStringLiteral("name")).toString() ==
                QStringLiteral("pump2.outlet_pressure") &&
            !point.contains(QStringLiteral("value")))
            pointPersisted = true;
    }
    all &= okStep(linkedSaved && linkedFileOpen && pointPersisted &&
                      persistedConnections.size() == 1 &&
                      persistedConnections.first().toObject()
                          .value(QStringLiteral("id")).toString() == connectionId &&
                      linkedContent.value(QStringLiteral("presentation")).toObject() ==
                          appContent.value(QStringLiteral("presentation")).toObject(),
                  "G5: canonical save preserves measurement connection, point and older pages",
                  QString("saved=%1 point=%2 links=%3")
                      .arg(linkedSaved).arg(pointPersisted).arg(persistedConnections.size()));

    // Repeat in the SAME editing session after a successful save. The session
    // baseline must advance with tags; otherwise this second real pump mapping
    // would be falsely rejected as an external concurrent edit.
    const QVariantMap firstPumpConnection = controller.createEditingMeasurementConnectionDraft(
        appId, retainedPump.value(QStringLiteral("id")).toString(), measuredMemberId,
        QStringLiteral("pump1.outlet_pressure"), controller.editingRevision());
    const QString otherPointId = firstPumpConnection.value(QStringLiteral("point")).toMap()
                                     .value(QStringLiteral("id")).toString();
    const bool secondSaved = controller.saveEditingProject(work);
    all &= okStep(!otherPointId.isEmpty() && otherPointId != createdPointId &&
                      secondSaved && controller.editingMeasurementConnections().size() == 2,
                  "G5b: second pump has an independent point and second consecutive save works",
                  QString("secondPoint=%1 save=%2 links=%3").arg(otherPointId)
                      .arg(secondSaved).arg(controller.editingMeasurementConnections().size()));

    root->setProperty("projectDirty", false);
    const bool linkedReopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(200);
    all &= okStep(linkedReopened &&
                      controller.editingMeasurementConnections().size() == 2 &&
                      controller.editingMeasurementConnections().first().toMap()
                          .value(QStringLiteral("id")).toString() == connectionId &&
                      controller.editingApplicationInstances().size() == 1,
                  "G6: stable measurement relation survives full project reopen",
                  QString("reopened=%1 links=%2").arg(linkedReopened)
                      .arg(controller.editingMeasurementConnections().size()));

    // A presentation binding is not a protocol binding or a copy of the
    // industrial object: it refers to the precise engineering connection.
    const QVariantList displayedPages = controller.editingDocument()
        .value(QStringLiteral("project")).toMap()
        .value(QStringLiteral("pages")).toList();
    const QVariantMap firstPage = displayedPages.value(0).toMap();
    QVariantList pageItems = firstPage.value(QStringLiteral("items")).toList();
    const QVariantMap occupiedWidget = pageItems.value(0).toMap();
    const QString screenId = firstPage.value(QStringLiteral("id")).toString();
    const QString occupiedId = occupiedWidget.value(QStringLiteral("id")).toString();
    const int occupiedRevision = controller.editingRevision();
    const QVariantMap occupiedBefore = controller.editingDocument();
    const QVariantMap conflict = controller.attachEditingMemberToWidgetDraft(
        screenId, occupiedId, QStringLiteral("value"), connectionId, occupiedRevision);
    const bool conflictRejected = conflict.isEmpty()
        && controller.lastError() == QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")
        && controller.editingRevision() == occupiedRevision
        && controller.editingDocument() == occupiedBefore;
    all &= okStep(conflictRejected, "H0: existing pressure tag binding rejects a second source", {});
    if (!conflictRejected) return 1;

    // Use an additional unbound metric card in the temporary project only.
    // Do not remove the real pressure tag from the original sample.
    QVariantMap fixture = occupiedWidget;
    const QString widgetId = QStringLiteral("firstuse-member-pressure");
    fixture.insert(QStringLiteral("id"), widgetId);
    fixture.insert(QStringLiteral("label"), QStringLiteral("成员出口压力"));
    fixture.insert(QStringLiteral("bindingModels"), QVariantList());
    fixture.insert(QStringLiteral("bindings"), QVariantList());
    fixture.remove(QStringLiteral("memberPresentationRefs"));
    fixture.insert(QStringLiteral("inherit"), false);
    pageItems.append(fixture);
    const QVariantMap inserted = controller.commitEditingCanvasItems(
        screenId, pageItems, controller.editingRevision());
    const QVariantMap firstWidget = controller.editingItem(widgetId);
    const bool fixtureReady = !inserted.isEmpty() && !firstWidget.isEmpty()
        && firstWidget.value(QStringLiteral("bindingModels")).toList().isEmpty()
        && firstWidget.value(QStringLiteral("bindings")).toList().isEmpty()
        && controller.editingItem(occupiedId) == occupiedWidget;
    all &= okStep(fixtureReady, "H0b: independent unbound pressure display created; original retained", {});
    if (!fixtureReady) return 1;
    // 目标属性按组件权威 schema 选择真实可绑定属性（不再硬编码虚构的 displayValue）。
    const QVariantMap widgetSchema = controller.componentSchemaFor(
        firstWidget.value(QStringLiteral("type")).toString());
    QString targetProperty;
    for (const QVariant &sv : widgetSchema.value(QStringLiteral("properties")).toList()) {
        const QVariantMap sp = sv.toMap();
        if (sp.value(QStringLiteral("kind")).toString() == QLatin1String("bindable")
                && sp.value(QStringLiteral("id")).toString() == QLatin1String("value")
                && sp.value(QStringLiteral("valueType")).toString() == QLatin1String("double")) {
            targetProperty = sp.value(QStringLiteral("id")).toString();
            break;
        }
    }
    all &= okStep(!targetProperty.isEmpty(),
                  "H2-pre: independent pressure display has a real numeric value property", {});
    if (targetProperty.isEmpty()) return 1;
    const int beforePresentation = controller.editingRevision();
    const QVariantMap stalePresentation = controller.attachEditingMemberToWidgetDraft(
        screenId, widgetId, targetProperty, connectionId,
        beforePresentation - 1);
    all &= okStep(stalePresentation.isEmpty() &&
                      controller.editingRevision() == beforePresentation,
                  "H1: stale presentation reference rejected without editing", {});
    const QVariantMap boundPresentation = controller.attachEditingMemberToWidgetDraft(
        screenId, widgetId, targetProperty, connectionId,
        controller.editingRevision());
    const QVariantMap duplicatePresentation = controller.attachEditingMemberToWidgetDraft(
        screenId, widgetId, targetProperty, connectionId,
        controller.editingRevision());
    all &= okStep(!boundPresentation.value(QStringLiteral("id")).toString().isEmpty() &&
                      boundPresentation.value(QStringLiteral("connectionId")).toString()
                          == connectionId &&
                      duplicatePresentation.isEmpty(),
                  "H2: one visual property resolves to one stable draft member connection", {});

    const bool presentationSaved = controller.saveEditingProject(work);
    QFile presentationFile(work);
    const bool presentationOpened = presentationFile.open(QIODevice::ReadOnly);
    const QJsonObject presentationJson = presentationOpened
        ? QJsonDocument::fromJson(presentationFile.readAll()).object() : QJsonObject();
    if (presentationOpened) presentationFile.close();
    const QJsonArray savedScreens = presentationJson.value(QStringLiteral("content"))
        .toObject().value(QStringLiteral("presentation")).toObject()
        .value(QStringLiteral("pages")).toArray();
    QJsonObject savedWidget;
    QJsonObject savedOccupiedWidget;
    for (const QJsonValue &pv : savedScreens) {
        if (pv.toObject().value(QStringLiteral("id")).toString() != screenId) continue;
        for (const QJsonValue &wv : pv.toObject().value(QStringLiteral("items")).toArray()) {
            if (wv.toObject().value(QStringLiteral("id")).toString() == widgetId)
                savedWidget = wv.toObject();
            if (wv.toObject().value(QStringLiteral("id")).toString() == occupiedId)
                savedOccupiedWidget = wv.toObject();
        }
    }
    const QJsonArray refs = savedWidget.value(QStringLiteral("memberPresentationRefs")).toArray();
    const bool originalBindingsRetained = savedWidget.value(QStringLiteral("bindingModels")).toArray()
        == QJsonArray::fromVariantList(firstWidget.value(QStringLiteral("bindingModels")).toList())
        && !savedOccupiedWidget.isEmpty()
        && savedOccupiedWidget.value(QStringLiteral("bindingModels")).toArray()
            == QJsonArray::fromVariantList(occupiedWidget.value(QStringLiteral("bindingModels")).toList());
    all &= okStep(presentationSaved && presentationOpened && refs.size() == 1
                      && refs.first().toObject().value(QStringLiteral("connectionId")).toString()
                          == connectionId && originalBindingsRetained,
                  "H3: .hy preserves new member reference without rewriting existing tag bindings",
                  QString("saved=%1 refs=%2 bindingsRetained=%3")
                      .arg(presentationSaved).arg(refs.size()).arg(originalBindingsRetained));

    root->setProperty("projectDirty", false);
    const bool presentationReopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(150);
    const QVariantMap reopenedWidget = controller.editingItem(widgetId);
    all &= okStep(presentationReopened &&
                      reopenedWidget.value(QStringLiteral("memberPresentationRefs")).toList().size() == 1 &&
                      reopenedWidget.value(QStringLiteral("memberPresentationRefs")).toList().first()
                          .toMap().value(QStringLiteral("connectionId")).toString() == connectionId,
                  "H4: restart retains semantic reference separately from live data", {});

    std::printf("%s FIRSTUSE-FLOW\n", all ? "PASS" : "FAIL");
    return all ? 0 : 1;
}
