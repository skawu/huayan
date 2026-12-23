// #1177 I4/I5：同一空白非泵工程的用户任务闭环（隔离 Qt 环境执行，不抢桌面）。
// 两类对象 → 数值/整数/布尔/文本成员 → 多角色应用 → 独立连接与表现绑定 →
// 实例参数隔离 → 保存 → 全新 Controller 重开核对。不模拟现场值，不扩 Schema/Runtime。
#include "engineering_helpers.h"

#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
#include <QProcess>
#include <QJSValue>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const char* what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_failures;
}
QString idOf(const QVariantMap& m) { return m.value(QStringLiteral("id")).toString(); }
QVariantMap findById(const QVariantList& list, const QString& id)
{
    for (const QVariant& v : list)
        if (idOf(v.toMap()) == id) return v.toMap();
    return {};
}
QVariantList membersOf(const QVariantMap& m) { return m.value(QStringLiteral("members")).toList(); }
QString memberIdByName(const QVariantMap& type, const QString& name)
{
    const QVariantList ms = membersOf(type);
    for (const QVariant& v : ms) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("name")).toString() == name) return idOf(m);
    }
    return {};
}
QVariantMap paramsOf(const QVariantMap& instance)
{
    return instance.value(QStringLiteral("parameterValues")).toMap();
}
int rev(ProjectDocumentController& c) { return c.editingRevision(); }
QVariantMap qmlMap(QObject* item, const char* key) {
    const auto raw = item->property(key);
    return raw.metaType() == QMetaType::fromType<QJSValue>()
        ? raw.value<QJSValue>().toVariant().toMap() : raw.toMap();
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
    if (args.size() == 12 && args[1] == QStringLiteral("--verify-object-type")) {
        ProjectDocumentController c;
        const auto doc = c.loadProject(args[2]);
        check(!doc.isEmpty() && c.beginEditing(doc), "fresh process reopens saved real project");
        const auto tank = findById(c.editingObjectTypes(), args[3]);
        const auto member = findById(membersOf(tank), args[4]);
        check(tank.value(QStringLiteral("name")).toString() == QStringLiteral("储罐") &&
              !member.isEmpty() && member.value(QStringLiteral("defaultValue")).toDouble() == 2.5 &&
              member.value(QStringLiteral("constraints")).toMap()
                  .value(QStringLiteral("allowedValues")).toList() == QVariantList{2.5},
              "fresh process preserves exact tank type and member identity, default and constraint");
        const auto composite = findById(c.editingObjectTypes(),args[5]);
        const auto specialized = findById(c.editingObjectTypes(),args[7]);
        const auto roles = composite.value(QStringLiteral("parts")).toList();
        const auto role = findById(roles,args[6]);
        const auto effective = c.previewUpdatingObjectTypeDraft(idOf(specialized),
            specialized.value(QStringLiteral("version")).toString(), specialized, rev(c))
            .value(QStringLiteral("effectiveDefinition")).toMap();
        const auto resolved = findById(effective.value(QStringLiteral("parts")).toList(),args[6]);
        check(!role.isEmpty() && role.value(QStringLiteral("typeRef")).toMap().value(QStringLiteral("id")).toString()==args[3]
            && specialized.value(QStringLiteral("baseTypeRef")).toMap().value(QStringLiteral("id")).toString()==args[5]
            && !resolved.isEmpty() && resolved.value(QStringLiteral("min")).toInt()==2 &&
            resolved.value(QStringLiteral("max")).toInt()==2,
            "fresh process preserves composite role, exact type reference and narrowed inherited cardinality");
        const auto allInstances=c.editingObjectInstances();
        const auto rootA=findById(allInstances,args[8]);
        const auto rootB=findById(allInstances,args[9]);
        check(!rootA.isEmpty() && !rootB.isEmpty() && idOf(rootA)!=idOf(rootB) &&
            rootA.value(QStringLiteral("typeRef")).toMap().value(QStringLiteral("id")).toString()==args[7] &&
            rootB.value(QStringLiteral("typeRef")).toMap().value(QStringLiteral("id")).toString()==args[7] &&
            paramsOf(rootA).value(args[10]).toDouble()==7.0 && paramsOf(rootB).value(args[10]).toDouble()==8.5,
            "fresh process preserves same specialized definition and independent root parameters");
        QStringList childIds;
        int countA=0,countB=0;
        for (const auto &entry:allInstances) {
            const auto object=entry.toMap(); const auto owner=object.value(QStringLiteral("owner")).toMap();
            const auto parent=owner.value(QStringLiteral("parentId")).toString();
            if (parent!=args[8] && parent!=args[9])continue;
            if (parent==args[8]) ++countA;else ++countB;
            if (owner.value(QStringLiteral("partRoleId")).toString()!=args[6] ||
                object.value(QStringLiteral("typeRef")).toMap().value(QStringLiteral("id")).toString()!=args[3])
                check(false,"reopened owned child exact role and version");
            childIds.append(idOf(object));
        }
        childIds.sort();
        auto expected=args[11].split(QLatin1Char(','));expected.sort();
        check(countA==2 && countB==2 && childIds==expected,"fresh process preserves stable independent owned part IDs");
        return g_failures == 0 ? 0 : 1;
    }

    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    // Use the production repository with an isolated, writable profile.
    qputenv("HUAYAN_HOME_DIR", dir.filePath(QStringLiteral("profile")).toUtf8());
    const QString path = dir.filePath(QStringLiteral("workshop-fluent.hy"));
    std::printf("NONPUMP-JOURNEY start: %s\n", qPrintable(path));
    QString a1Id, a2Id, connLevelId, connValveId, valveOpenMemberId, valveTypeId, reusedId;
    QString tankTypeId, tankMemberId, compositeTypeId, compositeRoleId, specializedId;
    QString structuredA,structuredB,structuredMemberId;
    QStringList structuredChildIds;

    {
        ProjectDocumentController c;
        const QVariantMap project = c.createProject(QStringLiteral("车间流体监控"),
            QStringLiteral("非泵通用工程"), QStringLiteral("designer"));
        const QString projectId = project.value(QStringLiteral("projectId")).toString();
        check(!projectId.isEmpty(), "blank non-pump project gets stable identity");

        // 与生产新建路径一致：先用权威建立含一张空白页的会话，首次保存才落盘。
        const QVariantMap seedDoc{
            {QStringLiteral("project"), QVariantMap{
                {QStringLiteral("projectId"), projectId},
                {QStringLiteral("name"), QStringLiteral("车间流体监控")},
                {QStringLiteral("status"), QStringLiteral("Draft")},
                {QStringLiteral("entryPageId"), QStringLiteral("page-1")},
                {QStringLiteral("pages"), QVariantList{
                    QVariantMap{{QStringLiteral("id"), QStringLiteral("page-1")},
                        {QStringLiteral("title"), QStringLiteral("画面 1")},
                        {QStringLiteral("width"), 1920}, {QStringLiteral("height"), 1080},
                        {QStringLiteral("items"), QVariantList{}}}}}}}
        };
        check(c.beginEditing(seedDoc), "editing authority established on blank project");

        // 两类对象，各自覆盖数值/整数/布尔/文本四种成员。
        const QVariantMap valveRequest{
            {QStringLiteral("name"), QStringLiteral("调节阀")},
            {QStringLiteral("members"), QVariantList{
                QVariantMap{{QStringLiteral("name"), QStringLiteral("开度")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("number")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("%")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("行程")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("integer")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("mm")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("故障")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("boolean")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("备注")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("string")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("阀位反馈")}, {QStringLiteral("category"), QStringLiteral("measurement")}, {QStringLiteral("valueType"), QStringLiteral("number")}, {QStringLiteral("configurable"), false}, {QStringLiteral("unit"), QStringLiteral("%")}}}}
        };
        const int initialRev = rev(c);
        const QVariantMap preview = c.previewEditingObjectTypeDraft(valveRequest, initialRev);
        check(!idOf(preview).isEmpty() && c.editingObjectTypes().isEmpty() && rev(c) == initialRev,
              "preview is normalized and read-only");
        const QVariantMap valve = c.createEditingObjectTypeDraft(preview, initialRev);
        valveTypeId = idOf(valve);
        check(!idOf(valve).isEmpty() && idOf(valve) == idOf(preview) && membersOf(valve).size() == 5,
              "commit preserves the precise preview identity and four typed members");
        check(c.undoEditingObjectTypeDraft(rev(c)) && c.editingObjectTypes().isEmpty(),
              "undo of first definition restores the absent/empty model");
        check(c.redoEditingObjectTypeDraft(rev(c)) && c.editingObjectTypes().size() == 1,
              "redo restores the exact created definition");
        const int beforeDuplicate = rev(c);
        const auto beforeDuplicateTypes = c.editingObjectTypes();
        check(c.previewEditingObjectTypeDraft(valve, beforeDuplicate).isEmpty() &&
              c.lastError().contains(QStringLiteral("OBJECT_TYPE_VERSION_EXISTS")) &&
              c.createEditingObjectTypeDraft(valve, beforeDuplicate).isEmpty() &&
              c.editingObjectTypes() == beforeDuplicateTypes && rev(c) == beforeDuplicate,
              "duplicate create preview and commit both reject exact existing identity without mutation");
        QVariantMap valveEdit = valve;
        auto editedMembers = membersOf(valve);
        if (editedMembers.size() != 5) return 1;
        auto opening = editedMembers.first().toMap();
        opening.insert(QStringLiteral("constraints"), QVariantMap{
            {QStringLiteral("minimum"), 0.0}, {QStringLiteral("maximum"), 100.0}});
        opening.insert(QStringLiteral("defaultValue"), 40.0);
        editedMembers[0] = opening;
        auto fault = editedMembers[2].toMap();
        fault.insert(QStringLiteral("defaultValue"), false);
        fault.insert(QStringLiteral("constraints"), QVariantMap{
            {QStringLiteral("allowedValues"), QVariantList{false, true}}});
        editedMembers[2] = fault;
        valveEdit.insert(QStringLiteral("members"), editedMembers);
        check(c.updateEditingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"),
              valveEdit, initialRev).isEmpty(), "stale revision cannot change definition");
        const auto beforeUpdate = rev(c);
        const auto updatePreview = c.previewUpdatingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"),
            valveEdit, beforeUpdate);
        check(!updatePreview.isEmpty() && rev(c) == beforeUpdate &&
              c.editingObjectTypes() == beforeDuplicateTypes,
              "explicit existing-definition update preview uses commit validation without mutation");
        auto missingEdit = valveEdit;
        const auto missingId = QStringLiteral("deadbeef-abcd-4abc-8abc-deadbeefabcd");
        missingEdit.insert(QStringLiteral("id"), missingId);
        check(c.previewUpdatingObjectTypeDraft(missingId, QStringLiteral("1.0.0"), missingEdit,
              beforeUpdate).isEmpty() && c.lastError().contains(QStringLiteral("OBJECT_TYPE_VERSION_NOT_FOUND")) &&
              c.updateEditingObjectTypeDraft(missingId, QStringLiteral("1.0.0"), missingEdit,
              beforeUpdate).isEmpty() && rev(c) == beforeUpdate,
              "missing update target cannot be previewed as create");
        const auto edited = c.updateEditingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"),
              updatePreview, beforeUpdate);
        check(idOf(edited) == idOf(valve) && !membersOf(edited).isEmpty()
              && membersOf(edited).first().toMap().value(QStringLiteral("id"))
              == membersOf(valve).first().toMap().value(QStringLiteral("id")),
              "in-place unreferenced draft edit preserves type and member identity");
        check(c.previewUpdatingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"), valveEdit, initialRev).isEmpty(),
              "earlier edit selection cannot obtain a fresh preview after another commit");
        check(c.undoEditingObjectTypeDraft(rev(c)) &&
              c.editingObjectTypes().first().toMap() == valve, "undo restores exact definition");
        check(c.redoEditingObjectTypeDraft(rev(c)) &&
              c.editingObjectTypes().first().toMap() == edited, "redo restores exact validated edit");
        auto invalid = valveEdit;
        auto invalidMembers = membersOf(invalid);
        auto invalidOpening = invalidMembers.first().toMap();
        invalidOpening.insert(QStringLiteral("defaultValue"), 101.0);
        invalidMembers[0] = invalidOpening;
        invalid.insert(QStringLiteral("members"), invalidMembers);
        const int beforeInvalid = rev(c);
        check(c.previewUpdatingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"), invalid, beforeInvalid).isEmpty() &&
              rev(c) == beforeInvalid, "invalid default outside range rejected without mutation");
        auto invalidFault = invalidMembers[2].toMap();
        invalidFault.insert(QStringLiteral("constraints"), QVariantMap{
            {QStringLiteral("allowedValues"), QVariantList{false, QStringLiteral("true")}}});
        invalidMembers[0] = opening;
        invalidMembers[2] = invalidFault;
        invalid.insert(QStringLiteral("members"), invalidMembers);
        check(c.previewUpdatingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"), invalid, beforeInvalid).isEmpty() &&
              rev(c) == beforeInvalid, "wrong typed allowed value rejected without mutation");

        const QVariantMap levelRequest{
            {QStringLiteral("name"), QStringLiteral("液位计")},
            {QStringLiteral("members"), QVariantList{
                QVariantMap{{QStringLiteral("name"), QStringLiteral("量程")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("number")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("m")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("采样周期")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("integer")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("s")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("报警使能")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("boolean")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("安装位置")}, {QStringLiteral("category"), QStringLiteral("parameter")}, {QStringLiteral("valueType"), QStringLiteral("string")}, {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("液位")}, {QStringLiteral("category"), QStringLiteral("measurement")}, {QStringLiteral("valueType"), QStringLiteral("number")}, {QStringLiteral("configurable"), false}, {QStringLiteral("unit"), QStringLiteral("m")}},
                QVariantMap{{QStringLiteral("name"), QStringLiteral("报警状态")}, {QStringLiteral("category"), QStringLiteral("measurement")}, {QStringLiteral("valueType"), QStringLiteral("boolean")}, {QStringLiteral("configurable"), false}, {QStringLiteral("unit"), QStringLiteral("")}}}}
        };
        const QVariantMap level = c.createEditingObjectTypeDraft(levelRequest, rev(c));
        check(!idOf(level).isEmpty(), "second non-pump object type authored");

        const QString vOpen = memberIdByName(valve, QStringLiteral("开度"));
        const QString vStroke = memberIdByName(valve, QStringLiteral("行程"));
        const QString vFault = memberIdByName(valve, QStringLiteral("故障"));
        const QString vNote = memberIdByName(valve, QStringLiteral("备注"));
        const QString lLevel = memberIdByName(level, QStringLiteral("液位"));
        const QString lAlarm = memberIdByName(level, QStringLiteral("报警状态"));
        check(!vOpen.isEmpty() && !vStroke.isEmpty() && !vFault.isEmpty() && !vNote.isEmpty() && !lLevel.isEmpty(),
              "typed member identities generated for all four value types");

        QVariantMap overridesA1;
        overridesA1.insert(vOpen, 42.5);
        overridesA1.insert(vStroke, 120);
        overridesA1.insert(vFault, false);
        overridesA1.insert(vNote, QStringLiteral("主线阀"));
        const QVariantMap a1 = c.instantiateEditingObjectDraft(idOf(valve), QStringLiteral("1.0.0"),
            QStringLiteral("调节阀 A1"), overridesA1, rev(c));
        a1Id = idOf(a1); valveOpenMemberId = vOpen;
        auto referencedEdit = valveEdit;
        auto referencedMembers = membersOf(referencedEdit);
        auto referencedOpening = referencedMembers.first().toMap();
        referencedOpening.insert(QStringLiteral("name"), QStringLiteral("不同语义"));
        referencedMembers[0] = referencedOpening;
        referencedEdit.insert(QStringLiteral("members"), referencedMembers);
        const int beforeReferenced = rev(c);
        const auto beforeReferencedTypes = c.editingObjectTypes();
        check(c.previewUpdatingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"),
              referencedEdit, beforeReferenced).isEmpty() &&
              c.lastError().contains(QStringLiteral("OBJECT_TYPE_IN_USE_CREATE_NEW_VERSION")) &&
              c.updateEditingObjectTypeDraft(idOf(valve), QStringLiteral("1.0.0"),
              referencedEdit, beforeReferenced).isEmpty() && rev(c) == beforeReferenced &&
              c.editingObjectTypes() == beforeReferencedTypes,
              "referenced definition structural changes reject both preview and commit without mutation");

        QVariantMap overridesA2;
        overridesA2.insert(vOpen, 65.0);
        overridesA2.insert(vStroke, 90);
        overridesA2.insert(vFault, true);
        overridesA2.insert(vNote, QStringLiteral("备用阀"));
        const QVariantMap a2 = c.instantiateEditingObjectDraft(idOf(valve), QStringLiteral("1.0.0"),
            QStringLiteral("调节阀 A2"), overridesA2, rev(c));
        a2Id = idOf(a2);

        QVariantMap overridesB1;
        overridesB1.insert(memberIdByName(level, QStringLiteral("量程")), 3.2);
        overridesB1.insert(memberIdByName(level, QStringLiteral("采样周期")), 5);
        overridesB1.insert(memberIdByName(level, QStringLiteral("报警使能")), true);
        overridesB1.insert(memberIdByName(level, QStringLiteral("安装位置")), QStringLiteral(" Tank-1 "));
        const QVariantMap b1 = c.instantiateEditingObjectDraft(idOf(level), QStringLiteral("1.0.0"),
            QStringLiteral("液位计 B1"), overridesB1, rev(c));

        check(!idOf(a1).isEmpty() && !idOf(a2).isEmpty() && !idOf(b1).isEmpty()
              && paramsOf(a1).value(vOpen).toDouble() == 42.5
              && paramsOf(a1).value(vStroke).toInt() == 120
              && paramsOf(a1).value(vNote).toString() == QStringLiteral("主线阀"),
              "three real instances with number/integer/boolean/text values preserved by type");

        QVariantMap patchA1;
        patchA1.insert(vOpen, 77.25);
        const QVariantMap updated = c.updateEditingObjectInstanceDraft(idOf(a1), patchA1, rev(c));
        const QVariantMap a1After = findById(c.editingObjectInstances(), idOf(a1));
        const QVariantMap a2After = findById(c.editingObjectInstances(), idOf(a2));
        check(!updated.isEmpty()
              && paramsOf(a1After).value(vOpen).toDouble() == 77.25
              && paramsOf(a2After).value(vOpen).toDouble() == 65.0,
              "editing one instance parameter does not change its sibling");

        // 多角色应用：角色精确引用类型 id+version 与数量范围。
        const QString roleValve = QStringLiteral("valve-role");
        const QString roleLevel = QStringLiteral("level-role");
        const QVariantMap appRequest{
            {QStringLiteral("name"), QStringLiteral("流体监控应用")},
            {QStringLiteral("roles"), QVariantList{
                QVariantMap{{QStringLiteral("id"), roleValve}, {QStringLiteral("name"), QStringLiteral("调节角色")},
                    {QStringLiteral("typeRef"), QVariantMap{{QStringLiteral("id"), idOf(valve)}, {QStringLiteral("version"), QStringLiteral("1.0.0")}}},
                    {QStringLiteral("min"), 1}, {QStringLiteral("max"), 4}},
                QVariantMap{{QStringLiteral("id"), roleLevel}, {QStringLiteral("name"), QStringLiteral("监测角色")},
                    {QStringLiteral("typeRef"), QVariantMap{{QStringLiteral("id"), idOf(level)}, {QStringLiteral("version"), QStringLiteral("1.0.0")}}},
                    {QStringLiteral("min"), 1}, {QStringLiteral("max"), 2}}}}
        };
        const QVariantMap appDef = c.createEditingApplicationDefinitionDraft(appRequest, rev(c));
        check(!idOf(appDef).isEmpty()
              && appDef.value(QStringLiteral("roles")).toList().size() == 2,
              "application definition with two version-exact roles");

        const QVariantMap appInst = c.instantiateEditingApplicationDraft(idOf(appDef),
            appDef.value(QStringLiteral("version")).toString(), QStringLiteral("流体监控 01"), rev(c));
        check(!idOf(appInst).isEmpty(), "real application instance created from definition");

        const QVariantList authoredRoles = appDef.value(QStringLiteral("roles")).toList();
        const QString roleValveActual = authoredRoles.value(0).toMap().value(QStringLiteral("id")).toString();
        const QString roleLevelActual = authoredRoles.value(1).toMap().value(QStringLiteral("id")).toString();
        check(!roleValveActual.isEmpty() && !roleLevelActual.isEmpty()
              && !idOf(c.assignEditingObjectToApplicationRole(idOf(appInst), roleValveActual, idOf(a1), rev(c))).isEmpty()
              && !idOf(c.assignEditingObjectToApplicationRole(idOf(appInst), roleLevelActual, idOf(b1), rev(c))).isEmpty(),
              "actual objects assigned to their matching application roles");

        // 独立数据源与两条独立连接；点位名与协议路径分离。
        const QVariantMap source = c.addEditingDataSource(rev(c));
        check(!idOf(source).isEmpty()
              && c.updateEditingDataSource(idOf(source), QStringLiteral("config.host"),
                     QStringLiteral("broker.workshop"), rev(c))
              && c.updateEditingDataSource(idOf(source), QStringLiteral("enabled"), true, rev(c)),
              "design-time source configured without claiming live connection");

        const QVariantMap connValve = c.createEditingMeasurementConnectionDraft(
            idOf(appInst), idOf(a1), memberIdByName(valve, QStringLiteral("阀位反馈")),
            QStringLiteral("阀开度"), rev(c));
        const QVariantMap connLevel = c.createEditingMeasurementConnectionDraft(
            idOf(appInst), idOf(b1), lAlarm, QStringLiteral("液位报警"), rev(c));
        connLevelId = idOf(connLevel);
        connValveId = idOf(connValve);
        check(!idOf(connValve).isEmpty() && !idOf(connLevel).isEmpty()
              && c.editingMeasurementConnections().size() == 2,
              "two independent member connections created from real object members");

        const QVariantMap srcCfg1 = c.configureEditingConnectionSource(idOf(connValve), idOf(source),
            QStringLiteral("plant_valve_open"), rev(c));
        const QVariantMap srcCfg2 = c.configureEditingConnectionSource(idOf(connLevel), idOf(source),
            QStringLiteral("plant_tank_level"), rev(c));
        check(!srcCfg1.value(QStringLiteral("connectionId")).toString().isEmpty()
              && !srcCfg2.value(QStringLiteral("connectionId")).toString().isEmpty(),
              "distinct tag paths configured for the two connections");

        // 画面页 + 正式储罐/阀门资产图元 + 表现绑定：引用真实成员连接，不合成现场值。
        const QVariantMap page = c.addEditingPage(QStringLiteral("储罐阀门总览"), rev(c));
        QVariantList items;
        items.append(QVariantMap{
            {QStringLiteral("id"), QStringLiteral("obj-tank")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.tank")},
            {QStringLiteral("type"), QStringLiteral("IndustrialTank")},
            {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialTankPreview.qml")},
            {QStringLiteral("sourceVersion"), QStringLiteral("0.1.0")},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("label"), QStringLiteral("储罐 A")},
            {QStringLiteral("x"), 120}, {QStringLiteral("y"), 80},
            {QStringLiteral("width"), 180}, {QStringLiteral("height"), 140},
            {QStringLiteral("objectRef"), idOf(b1)}});
        items.append(QVariantMap{
            {QStringLiteral("id"), QStringLiteral("obj-valve")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.valve")},
            {QStringLiteral("type"), QStringLiteral("IndustrialValve")},
            {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialValvePreview.qml")},
            {QStringLiteral("sourceVersion"), QStringLiteral("0.1.0")},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("label"), QStringLiteral("调节阀 A")},
            {QStringLiteral("x"), 420}, {QStringLiteral("y"), 100},
            {QStringLiteral("width"), 160}, {QStringLiteral("height"), 120},
            {QStringLiteral("objectRef"), idOf(a1)}});
        // 设备本体与读数分离：报警读数用正式指标卡承载，不让罐/阀本体承担未知绑定槽。
        items.append(QVariantMap{
            {QStringLiteral("id"), QStringLiteral("obj-level")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.metric-card")},
            {QStringLiteral("type"), QStringLiteral("IndustrialMetricCard")},
            {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml")},
            {QStringLiteral("sourceVersion"), QStringLiteral("0.1.0")},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("label"), QStringLiteral("阀位反馈")},
            {QStringLiteral("unit"), QStringLiteral("%")},
            {QStringLiteral("x"), 720}, {QStringLiteral("y"), 80},
            {QStringLiteral("width"), 240}, {QStringLiteral("height"), 120}});
        check(!idOf(page).isEmpty() && c.syncEditingPageItems(idOf(page), items, rev(c)),
              "page with formal tank/valve assets created under the same editing authority");

        const QVariantMap bound = c.attachEditingMemberToWidgetDraft(idOf(page),
            QStringLiteral("obj-level"), QStringLiteral("value"), connValveId, rev(c));
        check(!idOf(bound).isEmpty(), "visual property bound to real member connection");

        // S3 同型复用：一次提交生成独立身份/参数/角色/连接/画面表现引用。
        const QVariantMap reuse = c.reuseObjectInstanceDraft(
            idOf(a1), idOf(appInst), roleValveActual, idOf(page),
            QStringLiteral("调节阀 A 复用"), QVariantMap{{vOpen, QVariant(88.5)}}, rev(c));
        reusedId = idOf(reuse);
        check(!reusedId.isEmpty() && reusedId != idOf(a1),
              "S3 reuse commits one independent object identity");
        const QVariantMap docBeforeReject = c.editingDocument();
        const int revisionBeforeReject = rev(c);
        check(c.reuseObjectInstanceDraft(idOf(a1), idOf(appInst), roleValveActual, idOf(page),
                  QStringLiteral("陈旧复用"), QVariantMap(), 0).isEmpty()
              && c.reuseObjectInstanceDraft(idOf(a1), idOf(appInst), roleValveActual, idOf(page),
                  QStringLiteral("调节阀 A 复用"), QVariantMap(), rev(c)).isEmpty(),
              "S3 reuse rejects stale revision and duplicate name");
        check(c.editingDocument() == docBeforeReject && rev(c) == revisionBeforeReject,
              "S3 rejection leaves the editing authority unchanged");

        check(c.saveEditingProject(path), "complete non-pump project saved");
    } // 完全退出：Controller/会话销毁，不保留进程内状态。

    {
        ProjectDocumentController reopened;
        const QVariantMap doc = reopened.loadProject(path);
        const QVariantMap project = doc.value(QStringLiteral("project")).toMap();
        check(reopened.beginEditing(doc), "independent session reopens saved project");
        check(reopened.editingObjectTypes().size() == 2
              && reopened.editingObjectInstances().size() == 4
              && reopened.editingApplicationDefinitions().size() == 1
              && reopened.editingApplicationInstances().size() == 1
              && reopened.editingMeasurementConnections().size() == 3,
              "reopen preserves two types, four instances (one reused), roles and three connections");

        const auto persistedType = findById(reopened.editingObjectTypes(), valveTypeId);
        const auto persistedMember = findById(membersOf(persistedType), valveOpenMemberId);
        const auto persistedConstraints = persistedMember.value(QStringLiteral("constraints")).toMap();
        check(persistedMember.value(QStringLiteral("defaultValue")).toDouble() == 40.0 &&
              persistedConstraints.value(QStringLiteral("minimum")).toDouble() == 0.0 &&
              persistedConstraints.value(QStringLiteral("maximum")).toDouble() == 100.0 &&
              persistedConstraints.contains(QStringLiteral("minimum")),
              "reopen preserves edited type default, constraints and member identity");
        const auto persistedMembers = membersOf(persistedType);
        const auto persistedFault = persistedMembers.value(2).toMap();
        check(persistedFault.value(QStringLiteral("defaultValue")).isValid()
              && !persistedFault.value(QStringLiteral("defaultValue")).toBool()
              && persistedFault.value(QStringLiteral("constraints")).toMap()
                    .value(QStringLiteral("allowedValues")).toList() == QVariantList{false, true},
              "reopen preserves explicit false default and typed enumerated values");

        const QVariantMap a1Re = findById(reopened.editingObjectInstances(), a1Id);
        const QVariantMap a2Re = findById(reopened.editingObjectInstances(), a2Id);
        check(paramsOf(a1Re).value(valveOpenMemberId).toDouble() == 77.25
              && paramsOf(a2Re).value(valveOpenMemberId).toDouble() == 65.0,
              "reopen keeps per-instance independent parameter values");
        const QVariantMap reusedRe = findById(reopened.editingObjectInstances(), reusedId);
        check(paramsOf(reusedRe).value(valveOpenMemberId).toDouble() == 88.5
              && paramsOf(a1Re).value(valveOpenMemberId).toDouble() == 77.25,
              "S3 reuse keeps independent parameter values after reopen");

        const QVariantList refs = reopened.editingMemberPresentationRefs();
        bool boundPreserved = false;
        for (const QVariant& v : refs) {
            if (v.toMap().value(QStringLiteral("connectionId")).toString() == connValveId)
                boundPreserved = true;
        }
        check(boundPreserved, "reopen keeps presentation binding to the real connection");

        const QString reopenedJson = QString::fromUtf8(
            QJsonDocument::fromVariant(doc).toJson(QJsonDocument::Compact));
        check(reopenedJson.contains(QStringLiteral("component.industrial.tank"))
              && reopenedJson.contains(QStringLiteral("component.industrial.valve"))
              && reopenedJson.contains(QStringLiteral("component.industrial.metric-card"))
              && !reopenedJson.contains(QStringLiteral("component.industrial.pump"))
              && !reopenedJson.contains(QStringLiteral("IndustrialPump")),
              "reopen preserves formal tank/valve/readout assets and no pump in the non-pump project");
    }

    // Load the actual Designer shell and exercise the production QML edit
    // commands against the real repository/Controller, not a mock QML store.
    {
        ProjectDocumentController c;
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &c);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) {
            check(false, "production Designer shell loads");
            return 1;
        }
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
        if (!window) return 1;
        window->setWidth(1920);
        window->setHeight(1080);
        window->show();
        QTest::qWait(200);
        eng::openAndLoad(window, path);
        check(c.editingObjectTypes().size() == 2, "QML shell opens actual non-pump project");
        check(eng::invokeVoid1s(window, "openModelCategory", QStringLiteral("industrialObjectType")),
              "real shell navigates to industrial object-type editor");
        QTest::qWait(200);
        QObject* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
        QObject* editor = host ? host->property("item").value<QObject*>() : nullptr;
        if (!editor || !QString::fromLatin1(editor->metaObject()->className()).contains(
                QStringLiteral("HyModelDefinitionEditor"))) {
            check(false, "actual industrial object-type editor instantiated");
            return 1;
        }
        check(window->activeFocusItem() &&
              window->activeFocusItem()->property("placeholderText").toString() == QStringLiteral("对象类型，如：离心泵"),
              "object type navigation focuses the actual editor input");
        check(eng::invokeVoid1s(window, "openModelCategory", QStringLiteral("industrialAppDefinition")),
              "real shell navigates to application definition section");
        QTest::qWait(100);
        check(window->activeFocusItem() &&
              window->activeFocusItem()->property("placeholderText").toString().contains(QStringLiteral("应用")),
              "application definition navigation focuses its real editor input");
        check(eng::invokeVoid1s(window, "openModelCategory", QStringLiteral("industrialObjectType")),
              "real shell returns to object type section");
        QTest::qWait(100);
        host = window->findChild<QObject*>(QStringLiteral("pageHost"));
        editor = host ? host->property("item").value<QObject*>() : nullptr;
        if (!editor) return 1;
        const auto referencedType = findById(c.editingObjectTypes(), valveTypeId);
        const auto beforeQmlRejected = rev(c);
        check(eng::invokeVoidArgs(editor, "editIndustrialType", {referencedType}) &&
              eng::invokeVoidArgs(editor, "updateMember", {0, QStringLiteral("name"), QStringLiteral("不兼容编辑")}) &&
              eng::invokeVoid0(editor, "previewIndustrialType") &&
              editor->property("objectTypePreviewRevision").toInt() == -1 &&
              c.lastError().contains(QStringLiteral("OBJECT_TYPE_IN_USE_CREATE_NEW_VERSION")) &&
              rev(c) == beforeQmlRejected && findById(c.editingObjectTypes(), valveTypeId) == referencedType,
              "real editor refuses invalid referenced-draft preview rather than displaying validated status");
        check(eng::invokeVoid0(editor, "resetIndustrialTypeEditor"), "reset editor after rejected update");
        check(editor->setProperty("objectTypeName", QStringLiteral("储罐"))
              && eng::invokeVoid0(editor, "addMember")
              && eng::invokeVoidArgs(editor, "updateMember", {0, QStringLiteral("name"), QStringLiteral("量程")})
              && eng::invokeVoidArgs(editor, "setMemberDefault", {0, QStringLiteral("2.5")})
              && eng::invokeVoidArgs(editor, "setMemberBound", {0, QStringLiteral("minimum"), QStringLiteral("0")})
              && eng::invokeVoidArgs(editor, "changeAllowedValue", {0, -1, QStringLiteral("2.5"), QStringLiteral("add")}),
              "production editor accepts entered type, default, range and allowed value");
        const int beforePreview = rev(c);
        check(eng::invokeVoid0(editor, "previewIndustrialType") &&
              editor->property("objectTypePreviewRevision").toInt() == beforePreview &&
              c.editingObjectTypes().size() == 2 && rev(c) == beforePreview,
              "actual QML preview validates through Controller without mutation");
        check(eng::invokeVoid0(editor, "createIndustrialType") &&
              c.editingObjectTypes().size() == 3 && rev(c) > beforePreview,
              "actual QML editor commits validated type to real Controller");
        const auto saved = c.editingObjectTypes().value(2).toMap();
        const auto savedMember = membersOf(saved).value(0).toMap();
        tankTypeId = idOf(saved);
        tankMemberId = idOf(savedMember);
        check(savedMember.value(QStringLiteral("defaultValue")).toDouble() == 2.5 &&
              savedMember.value(QStringLiteral("constraints")).toMap()
                  .value(QStringLiteral("allowedValues")).toList() == QVariantList{2.5},
              "QML input becomes precise typed constraint in canonical authority");
        check(eng::invokeVoidArgs(editor, "editIndustrialType", {saved}),
              "actual QML editor selects committed draft");
        const int selectionRev = rev(c);
        check(!c.createEditingObjectTypeDraft(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("隔离编辑")},
            {QStringLiteral("members"), QVariantList{QVariantMap{
                {QStringLiteral("name"), QStringLiteral("量程")},
                {QStringLiteral("category"), QStringLiteral("parameter")},
                {QStringLiteral("valueType"), QStringLiteral("number")},
                {QStringLiteral("configurable"), true}}}}}, selectionRev).isEmpty(),
              "intervening authority edit changes revision");
        check(eng::invokeVoid0(editor, "previewIndustrialType") &&
              editor->property("objectTypePreviewRevision").toInt() == -1 &&
              c.editingObjectTypes().size() == 4,
              "actual QML editor rejects stale selection rather than overwriting new revision");
        check(eng::invokeVoid0(editor,"resetIndustrialTypeEditor") &&
              editor->setProperty("objectTypeName",QStringLiteral("储罐监控组合")) &&
              editor->setProperty("objectTypeKind",QStringLiteral("composite")) &&
              eng::invokeVoid0(editor,"addPartRole") &&
              eng::invokeVoidArgs(editor,"updatePartRole",{0,QVariantMap{
                  {QStringLiteral("name"),QStringLiteral("储罐部件")},
                  {QStringLiteral("typeRef"),QVariantMap{
                      {QStringLiteral("id"),tankTypeId},{QStringLiteral("version"),QStringLiteral("1.0.0")}}},
                  {QStringLiteral("min"),1},{QStringLiteral("max"),2}}}) &&
              eng::invokeVoid0(editor,"addMember") &&
              eng::invokeVoidArgs(editor,"updateMember",{0,QStringLiteral("name"),QStringLiteral("设计压力")}) &&
              eng::invokeVoidArgs(editor,"setMemberDefault",{0,QStringLiteral("5")}) &&
              eng::invokeVoidArgs(editor,"setMemberBound",{0,QStringLiteral("maximum"),QStringLiteral("100")}),
              "real QML composite editor authors exact part ref, cardinality and own member");
        const int compositeBefore = rev(c);
        check(eng::invokeVoid0(editor,"previewIndustrialType") &&
              editor->property("objectTypePreviewRevision").toInt()==compositeBefore &&
              c.editingObjectTypes().size()==4,
              "composite graph preview is read-only and valid");
        const auto compositePreview = qmlMap(editor,"objectTypePreview");
        const auto compositeProjection = compositePreview.value(QStringLiteral("effectiveDefinition")).toMap();
        check(compositeProjection.value(QStringLiteral("parts")).toList().size()==1 &&
              compositeProjection.value(QStringLiteral("members")).toList().size()==1,
              "effective composite projection does not automatically expose part members");
        check(eng::invokeVoid0(editor,"createIndustrialType") &&
              c.editingObjectTypes().size()==5,"composite graph committed");
        const auto composite = c.editingObjectTypes().value(4).toMap();
        const auto role = composite.value(QStringLiteral("parts")).toList().value(0).toMap();
        const auto own = membersOf(composite).value(0).toMap();
        compositeTypeId=idOf(composite); compositeRoleId=idOf(role);
        check(!compositeRoleId.isEmpty() && !composite.contains(QStringLiteral("effectiveDefinition")),
              "stable part role stored but effective projection not serialized");
        check(eng::invokeVoid0(editor,"resetIndustrialTypeEditor") &&
              editor->setProperty("objectTypeName",QStringLiteral("高压储罐监控组合")) &&
              editor->setProperty("objectTypeKind",QStringLiteral("composite")) &&
              editor->setProperty("objectBaseTypeRef",QVariantMap{
                  {QStringLiteral("id"),compositeTypeId},{QStringLiteral("version"),QStringLiteral("1.0.0")}}) &&
              eng::invokeVoidArgs(editor,"addInheritedPart",{0}) &&
              eng::invokeVoidArgs(editor,"updatePartRole",{0,QVariantMap{{QStringLiteral("min"),2},{QStringLiteral("max"),2}}}) &&
              eng::invokeVoidArgs(editor,"addInheritedMember",{0}) &&
              eng::invokeVoidArgs(editor,"setMemberBound",{0,QStringLiteral("maximum"),QStringLiteral("10")}),
              "real QML specialized definition narrows inherited stable role and member");
        const int specializedBefore=rev(c);
        check(eng::invokeVoid0(editor,"previewIndustrialType") &&
              editor->property("objectTypePreviewRevision").toInt()==specializedBefore,
              "specialization preview validates through the same graph authority");
        const auto specializedPreview=qmlMap(editor,"objectTypePreview").value(QStringLiteral("effectiveDefinition")).toMap();
        const auto specializedRole=findById(specializedPreview.value(QStringLiteral("parts")).toList(),compositeRoleId);
        const auto specializedMember=findById(specializedPreview.value(QStringLiteral("members")).toList(),idOf(own));
        check(!specializedRole.isEmpty() && specializedRole.value(QStringLiteral("min")).toInt()==2 &&
              specializedRole.value(QStringLiteral("max")).toInt()==2 && !specializedMember.isEmpty() &&
              specializedMember.value(QStringLiteral("constraints")).toMap().value(QStringLiteral("maximum")).toDouble()==10.0,
              "real preview retains inherited IDs and narrowed constraints");
        check(eng::invokeVoid0(editor,"createIndustrialType") && c.editingObjectTypes().size()==6,
              "specialized graph committed");
        const auto specialized=c.editingObjectTypes().value(5).toMap();
        specializedId=idOf(specialized);
        const int stableRevision=rev(c);
        auto invalid=composite;
        auto badRoles=invalid.value(QStringLiteral("parts")).toList();
        auto badRole=badRoles.value(0).toMap();
        badRole.insert(QStringLiteral("max"),4);
        badRoles[0]=badRole;invalid.insert(QStringLiteral("parts"),badRoles);
        const auto stableTypes=c.editingObjectTypes();
        check(c.previewUpdatingObjectTypeDraft(compositeTypeId,QStringLiteral("1.0.0"),invalid,stableRevision).isEmpty()
              && c.lastError().contains(QStringLiteral("OBJECT_TYPE_IN_USE_CREATE_NEW_VERSION"))
              && c.updateEditingObjectTypeDraft(compositeTypeId,QStringLiteral("1.0.0"),invalid,stableRevision).isEmpty()
              && rev(c)==stableRevision && c.editingObjectTypes()==stableTypes,
              "referenced base structure cannot preview or mutate in place");
        check(c.previewEditingObjectTypeDraft(composite,stableRevision).isEmpty() &&
              c.lastError().contains(QStringLiteral("OBJECT_TYPE_VERSION_EXISTS")) &&
              c.previewUpdatingObjectTypeDraft(compositeTypeId,QStringLiteral("1.0.0"),composite,stableRevision)
                  .value(QStringLiteral("effectiveDefinition")).toMap().value(QStringLiteral("parts")).toList().size()==1 &&
              rev(c)==stableRevision && c.editingObjectTypes()==stableTypes,
              "duplicate composite create is not silently reinterpreted as a read-only effective update");
        auto missing=specialized;
        missing.remove(QStringLiteral("id"));
        missing.insert(QStringLiteral("baseTypeRef"),QVariantMap{{QStringLiteral("id"),compositeTypeId},
            {QStringLiteral("version"),QStringLiteral("9.0.0")}});
        check(c.previewEditingObjectTypeDraft(missing,stableRevision).isEmpty() &&
              c.createEditingObjectTypeDraft(missing,stableRevision).isEmpty() &&
              rev(c)==stableRevision && c.editingObjectTypes()==stableTypes,
              "unresolved base version fails both preview and commit without persistent mutation");
        check(c.undoEditingObjectTypeDraft(rev(c)) && c.editingObjectTypes().size()==5 &&
              c.redoEditingObjectTypeDraft(rev(c)) && c.editingObjectTypes().size()==6,
              "structure undo/redo restores entire validated graph");
        check(eng::invokeVoid1s(window,"openModelCategory",QStringLiteral("industrialObject")),
            "actual shell opens model instance Explorer");
        QTest::qWait(200);
        host=window->findChild<QObject*>(QStringLiteral("pageHost"));
        QObject* instanceEditor=host ? host->property("item").value<QObject*>() : nullptr;
        if (!instanceEditor || !QString::fromLatin1(instanceEditor->metaObject()->className())
                .contains(QStringLiteral("HyModelInstanceExplorer"))) return 1;
        const auto allTypes=c.editingEffectiveObjectTypes();
        int selected=-1;
        for (int i=0;i<allTypes.size();++i)
            if (idOf(allTypes[i].toMap())==specializedId) selected=i;
        structuredMemberId=idOf(own);
        const int countBefore=c.editingObjectInstances().size();
        check(selected>=0 && eng::invokeVoidArgs(instanceEditor,"selectTypeAtIndex",{selected}) &&
            instanceEditor->setProperty("newObjectName",QStringLiteral("储罐监控 A")) &&
            eng::invokeVoidArgs(instanceEditor,"setParameterInput",{structuredMemberId,QStringLiteral("6.5"),true}) &&
            eng::invokeVoidArgs(instanceEditor,"setNewPartCount",{compositeRoleId,QStringLiteral("2")}) &&
            eng::invokeVoid0(instanceEditor,"createIndustrialObject") &&
            c.editingObjectInstances().size()==countBefore+3,
            "real QML creates first specialized root with two required owned parts");
        structuredA=idOf(c.editingObjectInstances().value(countBefore).toMap());
        check(eng::invokeVoidArgs(instanceEditor,"selectTypeAtIndex",{selected}) &&
            instanceEditor->setProperty("newObjectName",QStringLiteral("储罐监控 B")) &&
            eng::invokeVoidArgs(instanceEditor,"setParameterInput",{structuredMemberId,QStringLiteral("8.5"),true}) &&
            eng::invokeVoid0(instanceEditor,"createIndustrialObject") &&
            c.editingObjectInstances().size()==countBefore+6,
            "real QML creates second distinct specialized root and independent required parts");
        structuredB=idOf(c.editingObjectInstances().value(countBefore+3).toMap());
        check(!structuredA.isEmpty() && !structuredB.isEmpty() && structuredA!=structuredB,
              "both root instances have stable separate identity");
        int firstIndex=-1;
        const auto list=c.editingObjectInstances();
        for (int i=0;i<list.size();++i) {
            const auto object=list[i].toMap();
            if (idOf(object)==structuredA)firstIndex=i;
            const auto owner=object.value(QStringLiteral("owner")).toMap();
            const auto parent=owner.value(QStringLiteral("parentId")).toString();
            if (parent==structuredA || parent==structuredB)
                structuredChildIds.append(idOf(object));
        }
        check(structuredChildIds.size()==4 &&
              firstIndex>=0 && eng::invokeVoidArgs(instanceEditor,"selectObjectAtIndex",{firstIndex}) &&
              eng::invokeVoidArgs(instanceEditor,"setParameterInput",{structuredMemberId,QStringLiteral("7.0"),false}) &&
              eng::invokeVoid0(instanceEditor,"updateSelectedObjectParams") &&
              paramsOf(findById(c.editingObjectInstances(),structuredA)).value(structuredMemberId).toDouble()==7.0 &&
              paramsOf(findById(c.editingObjectInstances(),structuredB)).value(structuredMemberId).toDouble()==8.5,
              "real QML updates only selected root inherited parameter; sibling untouched");
        const int badRev=rev(c);
        const auto beforeBad=c.editingDocument();
        check(c.updateEditingObjectInstanceDraft(structuredA,{{structuredMemberId,101.0}},badRev).isEmpty()
            && c.editingDocument()==beforeBad && rev(c)==badRev,
            "out-of-effective-domain update rejected atomically");
        check(c.instantiateEditingObjectTreeDraft(specializedId,QStringLiteral("1.0.0"),QStringLiteral("非法基数"),
            {},{{compositeRoleId,1}},badRev).isEmpty() && c.editingDocument()==beforeBad && rev(c)==badRev,
            "invalid role cardinality leaves entire authority unchanged");
        check(c.saveEditingProject(path), "actual QML-authored definitions and two structured roots saved through project authority");
    }
    // The writer session and QML engine are gone. A new OS process loads only
    // the actual project file, not an in-memory Controller projection.
    {
        QProcess child;
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {
            QStringLiteral("--verify-object-type"), path, tankTypeId, tankMemberId,
            compositeTypeId,compositeRoleId,specializedId,structuredA,structuredB,structuredMemberId,structuredChildIds.join(QLatin1Char(','))});
        const bool completed = child.waitForStarted(5000) && child.waitForFinished(20000);
        check(completed && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
              "independent process verifies saved tank type");
    }

    std::printf(g_failures == 0 ? "NONPUMP-JOURNEY PASS\n" : "NONPUMP-JOURNEY FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
