// ZT-122: application identity and member references using the actual editing
// and canonical persistence authority. No UI, device, transport or Runtime.
#include "projectdocumentcontroller.h"
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cstdio>

namespace {
int failures = 0;
void check(bool condition, const char *description)
{
    std::printf("%s: %s\n", condition ? "PASS" : "FAIL", description);
    if (!condition) ++failures;
}
QString id(const QVariantMap &m) { return m.value(QStringLiteral("id")).toString(); }
QString version(const QVariantMap &m) { return m.value(QStringLiteral("version")).toString(); }
QVariantMap byId(const QVariantList &list, const QString &wanted)
{
    for (const auto &value : list)
        if (id(value.toMap()) == wanted) return value.toMap();
    return {};
}
QByteArray bytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}
QVariantMap type(ProjectDocumentController &c, const QString &name, const QString &valueType)
{
    return c.createEditingObjectTypeDraft({
        {QStringLiteral("name"), name},
        {QStringLiteral("members"), QVariantList{
            QVariantMap{{QStringLiteral("name"), QStringLiteral("反馈")},
                        {QStringLiteral("category"), QStringLiteral("measurement")},
                        {QStringLiteral("valueType"), valueType},
                        {QStringLiteral("configurable"), false},
                        {QStringLiteral("unit"), QString()}}}}
    }, c.editingRevision());
}
QVariantMap role(const QVariantMap &type, const QString &name, QVariant min, QVariant max)
{
    return {{QStringLiteral("name"), name},
        {QStringLiteral("typeRef"), QVariantMap{{QStringLiteral("id"), id(type)},
                                               {QStringLiteral("version"), version(type)}}},
        {QStringLiteral("min"), min}, {QStringLiteral("max"), max}};
}
QString member(const QVariantMap &type) {
    return id(type.value(QStringLiteral("members")).toList().value(0).toMap());
}
QJsonObject slot(const QVariantMap &document, const QString &key)
{
    return QJsonDocument::fromJson(document.value(QStringLiteral("canonicalContent")).toMap()
        .value(key).toString().toUtf8()).object();
}
void setSlot(QVariantMap &document, const QString &key, const QJsonObject &value)
{
    auto content = document.value(QStringLiteral("canonicalContent")).toMap();
    content.insert(key, QString::fromUtf8(QJsonDocument(value).toJson(QJsonDocument::Compact)));
    document.insert(QStringLiteral("canonicalContent"), content);
}
template<class Call>
void reject(ProjectDocumentController &controller, const QString &path, Call &&call, const char *description)
{
    const auto document = controller.editingDocument();
    const auto revision = controller.editingRevision();
    const auto before = bytes(path);
    check(call().isEmpty() && controller.editingDocument() == document &&
          controller.editingRevision() == revision && bytes(path) == before, description);
}
}
int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid()) return 1;
    qputenv("HUAYAN_HOME_DIR", directory.path().toUtf8());
    const auto path = directory.filePath(QStringLiteral("application-identity.hy"));
    ProjectDocumentController c;
    const auto project = c.createProject(QStringLiteral("异质工业应用"), QString(), QStringLiteral("designer"));
    const QVariantMap seed{
        {QStringLiteral("project"), QVariantMap{
            {QStringLiteral("projectId"), project.value(QStringLiteral("projectId"))},
            {QStringLiteral("name"), QStringLiteral("异质工业应用")},
            {QStringLiteral("status"), QStringLiteral("Draft")},
            {QStringLiteral("pages"), QVariantList{}}}}};
    check(directory.isValid() && c.beginEditing(seed), "actual editing authority for new project");
    const auto tank = type(c, QStringLiteral("储罐"), QStringLiteral("number"));
    const auto conveyor = type(c, QStringLiteral("输送机"), QStringLiteral("boolean"));
    check(!id(tank).isEmpty() && !id(conveyor).isEmpty() && id(tank) != id(conveyor) &&
          !member(tank).isEmpty() && !member(conveyor).isEmpty() && member(tank) != member(conveyor),
          "heterogeneous types with matching member names have distinct identities");
    auto object = [&](const QVariantMap &t, const QString &name) {
        return c.instantiateEditingObjectDraft(id(t), version(t), name, {}, c.editingRevision());
    };
    const auto tank1 = object(tank, QStringLiteral("罐1"));
    const auto tank2 = object(tank, QStringLiteral("罐2"));
    const auto conveyor1 = object(conveyor, QStringLiteral("送1"));
    const auto conveyor2 = object(conveyor, QStringLiteral("送2"));
    const auto conveyor3 = object(conveyor, QStringLiteral("送3"));
    check(!id(tank1).isEmpty() && !id(tank2).isEmpty() && !id(conveyor1).isEmpty() &&
          !id(conveyor2).isEmpty() && !id(conveyor3).isEmpty() &&
          id(tank1) != id(tank2) && id(conveyor1) != id(conveyor2) && id(conveyor2) != id(conveyor3),
          "independent object identities");
    auto makeDef = [&](const QVariantList &roles) {
        return c.createEditingApplicationDefinitionDraft({
            {QStringLiteral("name"), QStringLiteral("储运")},
            {QStringLiteral("roles"), roles}}, c.editingRevision());
    };
    reject(c, path, [&] { return makeDef({role(tank, QStringLiteral("储存"), 2, 1)}); },
        "invalid min greater than max cannot write");
    reject(c, path, [&] { return makeDef({role(tank, QStringLiteral("储存"), 0.5, 1)}); },
        "fractional cardinality cannot write");
    reject(c, path, [&] { return makeDef({role(tank, QStringLiteral("储存"), 1, 100001)}); },
        "cardinality above bounded contract cannot write");
    auto staleRole = role(tank, QStringLiteral("储存"), 1, 1);
    staleRole.insert(QStringLiteral("typeRef"), QVariantMap{
        {QStringLiteral("id"), id(tank)}, {QStringLiteral("version"), QStringLiteral("2.0.0")}});
    reject(c, path, [&] { return makeDef({staleRole}); }, "unknown exact type version cannot write");
    auto extraRef = role(tank, QStringLiteral("储存"), 1, 1);
    auto ref = extraRef.value(QStringLiteral("typeRef")).toMap();
    ref.insert(QStringLiteral("alias"), QStringLiteral("not-authority"));
    extraRef.insert(QStringLiteral("typeRef"), ref);
    reject(c, path, [&] { return makeDef({extraRef}); }, "noncanonical reference cannot write");
    const auto definition = makeDef({role(tank, QStringLiteral("储存"), 1, 1),
                                      role(conveyor, QStringLiteral("输送"), 0, 2)});
    const auto roles = definition.value(QStringLiteral("roles")).toList();
    const auto tankRole = id(roles.value(0).toMap());
    const auto conveyorRole = id(roles.value(1).toMap());
    check(!id(definition).isEmpty() && !tankRole.isEmpty() && !conveyorRole.isEmpty() &&
          tankRole != conveyorRole, "versioned application definition and stable role identities");
    reject(c, path, [&] {
        return c.instantiateEditingApplicationDraft(id(definition), QStringLiteral("2.0.0"),
            QStringLiteral("错误版本"), c.editingRevision());
    }, "unknown application definition version cannot write");
    const auto app1 = c.instantiateEditingApplicationDraft(id(definition), version(definition),
        QStringLiteral("储运 A"), c.editingRevision());
    const auto app2 = c.instantiateEditingApplicationDraft(id(definition), version(definition),
        QStringLiteral("储运 B"), c.editingRevision());
    check(!id(app1).isEmpty() && !id(app2).isEmpty() && id(app1) != id(app2),
          "two instances from same definition independent");
    auto assign = [&](const QVariantMap &a, const QString &r, const QVariantMap &obj) {
        return c.assignEditingObjectToApplicationRole(id(a), r, id(obj), c.editingRevision());
    };
    reject(c, path, [&] { return assign(app1, tankRole, conveyor1); }, "wrong role type cannot write");
    const int stale = c.editingRevision();
    const auto aTank = assign(app1, tankRole, tank1);
    reject(c, path, [&] {
        return c.assignEditingObjectToApplicationRole(id(app1), conveyorRole, id(conveyor1), stale);
    }, "stale revision cannot write");
    reject(c, path, [&] { return assign(app1, tankRole, tank1); }, "duplicate role member cannot write");
    reject(c, path, [&] { return assign(app1, tankRole, tank2); }, "role capacity cannot be exceeded");
    const auto aConveyor = assign(app1, conveyorRole, conveyor1);
    const auto bTank = assign(app2, tankRole, tank2);
    const auto bConveyor = assign(app2, conveyorRole, conveyor2);
    check(!id(aTank).isEmpty() && !id(aConveyor).isEmpty() && !id(bTank).isEmpty() &&
          !id(bConveyor).isEmpty() && id(aTank) != id(bTank) && id(aConveyor) != id(bConveyor),
          "stable role assignment identities remain scoped to each application");
    auto connect = [&](const QVariantMap &a, const QVariantMap &o, const QString &m, const QString &name) {
        return c.createEditingMeasurementConnectionDraft(id(a), id(o), m, name, c.editingRevision());
    };
    reject(c, path, [&] { return connect(app1, tank2, member(tank), QStringLiteral("外部对象")); },
        "a member from another application instance cannot write");
    reject(c, path, [&] { return connect(app1, tank1, member(conveyor), QStringLiteral("错成员")); },
        "same display name on a different object type cannot resolve member");
    const auto first = connect(app1, tank1, member(tank), QStringLiteral("A_tank"));
    const auto second = connect(app2, conveyor2, member(conveyor), QStringLiteral("B_conveyor"));
    check(!id(first).isEmpty() && !id(second).isEmpty() && id(first) != id(second) &&
          first.value(QStringLiteral("roleAssignmentId")).toString() == id(aTank) &&
          second.value(QStringLiteral("roleAssignmentId")).toString() == id(bConveyor) &&
          first.value(QStringLiteral("source")).toMap() != second.value(QStringLiteral("source")).toMap(),
          "connections own independent point and precise application/assignment/member references");
    reject(c, path, [&] { return connect(app1, tank1, member(tank), QStringLiteral("重复成员")); },
        "duplicate member connection cannot write");

    const auto defsBefore = c.editingApplicationDefinitions();
    const auto appsBefore = c.editingApplicationInstances();
    const auto connsBefore = c.editingMeasurementConnections();
    check(c.saveEditingProject(path) && !bytes(path).isEmpty(), "save via original canonical authority");
    ProjectDocumentController reopened;
    const auto loaded = reopened.loadProject(path);
    check(reopened.beginEditing(loaded) &&
          reopened.editingApplicationDefinitions() == defsBefore &&
          reopened.editingApplicationInstances() == appsBefore &&
          reopened.editingMeasurementConnections() == connsBefore,
          "fresh controller reopens exact definition/role/instance/version/member facts");

    // Real imported malformed assignment: the current editing authority must
    // refuse to extend it even though the requested new assignment is legal.
    auto malformed = loaded;
    auto applications = slot(malformed, QStringLiteral("applications"));
    auto appArray = applications.value(QStringLiteral("applicationInstances")).toArray();
    auto firstApp = appArray.at(0).toObject();
    auto assignmentArray = firstApp.value(QStringLiteral("roleAssignments")).toArray();
    auto invalid = assignmentArray.at(0).toObject();
    invalid.insert(QStringLiteral("roleId"), QStringLiteral("ffffffff-ffff-4fff-8fff-ffffffffffff"));
    assignmentArray.replace(0, invalid);
    firstApp.insert(QStringLiteral("roleAssignments"), assignmentArray);
    appArray.replace(0, firstApp);
    applications.insert(QStringLiteral("applicationInstances"), appArray);
    setSlot(malformed, QStringLiteral("applications"), applications);
    ProjectDocumentController corrupt;
    check(corrupt.beginEditing(malformed), "malformed imported draft remains readable for correction");
    reject(corrupt, path, [&] {
        return corrupt.assignEditingObjectToApplicationRole(id(app1), conveyorRole,
            id(conveyor3), corrupt.editingRevision());
    }, "existing orphan role assignment cannot be extended");

    // An imported duplicate stable member identity cannot be accepted through
    // an application definition reference, even though the JSON shape is valid.
    auto duplicateMember = loaded;
    auto duplicateDefs = slot(duplicateMember, QStringLiteral("definitions"));
    auto duplicateTypes = duplicateDefs.value(QStringLiteral("objectTypes")).toArray();
    for (int i = 0; i < duplicateTypes.size(); ++i) {
        auto candidate = duplicateTypes.at(i).toObject();
        if (candidate.value(QStringLiteral("id")).toString() == id(conveyor)) {
            auto members = candidate.value(QStringLiteral("members")).toArray();
            members.append(members.at(0));
            candidate.insert(QStringLiteral("members"), members);
            duplicateTypes.replace(i, candidate);
        }
    }
    duplicateDefs.insert(QStringLiteral("objectTypes"), duplicateTypes);
    setSlot(duplicateMember, QStringLiteral("definitions"), duplicateDefs);
    ProjectDocumentController duplicateWriter;
    check(duplicateWriter.beginEditing(duplicateMember), "duplicate member imported as readable draft");
    reject(duplicateWriter, path, [&] {
        return duplicateWriter.instantiateEditingApplicationDraft(id(definition), version(definition),
            QStringLiteral("非法成员引用"), duplicateWriter.editingRevision());
    }, "duplicate definition member identity cannot authorize application creation");

    // External canonical editor changes a type after a legitimate local
    // application mutation. Old snapshot cannot commit dangling references.
    ProjectDocumentController staleWriter;
    check(staleWriter.beginEditing(loaded) &&
          !staleWriter.assignEditingObjectToApplicationRole(id(app1), conveyorRole,
                   id(conveyor3), staleWriter.editingRevision()).isEmpty(),
          "stale writer has a legitimate pending role assignment");
    // The pending object-only change deliberately touches no application or
    // measurement-owned subkey. It must obey the same canonical graph contract.
    ProjectDocumentController objectOnlyWriter;
    check(objectOnlyWriter.beginEditing(loaded) &&
          !objectOnlyWriter.instantiateEditingObjectDraft(id(tank), version(tank),
              QStringLiteral("独立新增储罐"), {}, objectOnlyWriter.editingRevision()).isEmpty(),
          "another stale writer has only a legitimate pending object-instance change");
    using Repo = huayan::infrastructure::engineering::ProjectRepository;
    using Outcome = huayan::application::engineering::ProjectWriteOutcome;
#ifdef _WIN32
    const auto fsPath = std::filesystem::path(path.toStdWString());
#else
    const auto fsPath = std::filesystem::path(path.toStdString());
#endif
    const auto typeOnlyPath = directory.filePath(QStringLiteral("type-only.hy"));
    check(QFile::copy(path, typeOnlyPath), "independent file for type-only stale-save scenario");
    ProjectDocumentController typeOnlyWriter;
    check(typeOnlyWriter.beginEditing(typeOnlyWriter.loadProject(typeOnlyPath)) &&
          !id(type(typeOnlyWriter, QStringLiteral("独立新类型"), QStringLiteral("number"))).isEmpty(),
          "third stale writer has only a legitimate pending object-type change");
#ifdef _WIN32
    const auto typeOnlyFsPath = std::filesystem::path(typeOnlyPath.toStdWString());
#else
    const auto typeOnlyFsPath = std::filesystem::path(typeOnlyPath.toStdString());
#endif
    auto externalObject = Repo::readDocumentFromPath(typeOnlyFsPath);
    check(externalObject.has_value(), "external canonical object writer reads other file");
    if (externalObject) {
        auto objects = QJsonDocument::fromJson(QByteArray::fromStdString(externalObject->content.objects)).object();
        auto instances = objects.value(QStringLiteral("instances")).toArray();
        for (int i = 0; i < instances.size(); ++i) {
            auto instance = instances.at(i).toObject();
            if (instance.value(QStringLiteral("id")).toString() == id(tank1)) {
                auto ref = instance.value(QStringLiteral("typeRef")).toObject();
                ref.insert(QStringLiteral("version"), QStringLiteral("2.0.0"));
                instance.insert(QStringLiteral("typeRef"), ref);
                instances.replace(i, instance);
            }
        }
        objects.insert(QStringLiteral("instances"), instances);
        externalObject->content.objects = QJsonDocument(objects).toJson(QJsonDocument::Compact).toStdString();
        check(Repo::commitDocumentToPath(*externalObject, typeOnlyFsPath) == Outcome::Committed,
              "external writer invalidates referenced object's type version");
        const auto beforeBytes = bytes(typeOnlyPath);
        const auto beforeEdit = typeOnlyWriter.editingDocument();
        const auto beforeRevision = typeOnlyWriter.editingRevision();
        check(!typeOnlyWriter.saveEditingProject(typeOnlyPath) &&
              typeOnlyWriter.lastError() == QStringLiteral("APPLICATION_MODEL_REFERENCE_INVALID") &&
              bytes(typeOnlyPath) == beforeBytes && typeOnlyWriter.editingDocument() == beforeEdit &&
              typeOnlyWriter.editingRevision() == beforeRevision,
              "stale type-only save refuses dangling application object and preserves external bytes");
    }

    auto external = Repo::readDocumentFromPath(fsPath);
    check(external.has_value(), "canonical external editor reads committed document");
    if (external) {
        auto definitions = QJsonDocument::fromJson(QByteArray::fromStdString(external->content.definitions)).object();
        auto objectTypes = definitions.value(QStringLiteral("objectTypes")).toArray();
        for (int index = 0; index < objectTypes.size(); ++index) {
            auto t = objectTypes.at(index).toObject();
            if (t.value(QStringLiteral("id")).toString() == id(conveyor)) {
                t.insert(QStringLiteral("version"), QStringLiteral("2.0.0"));
                objectTypes.replace(index, t);
            }
        }
        definitions.insert(QStringLiteral("objectTypes"), objectTypes);
        external->content.definitions = QJsonDocument(definitions).toJson(QJsonDocument::Compact).toStdString();
        check(Repo::commitDocumentToPath(*external, fsPath) == Outcome::Committed,
              "independent canonical writer changes exact referenced type");
        const auto externalBytes = bytes(path);
        const auto editingBefore = staleWriter.editingDocument();
        const auto revisionBefore = staleWriter.editingRevision();
        check(!staleWriter.saveEditingProject(path) &&
              staleWriter.lastError() == QStringLiteral("APPLICATION_MODEL_REFERENCE_INVALID") &&
              bytes(path) == externalBytes && staleWriter.editingDocument() == editingBefore &&
              staleWriter.editingRevision() == revisionBefore,
              "stale application save refuses dangling version and preserves external bytes");
        const auto objectEditingBefore = objectOnlyWriter.editingDocument();
        const auto objectRevisionBefore = objectOnlyWriter.editingRevision();
        check(!objectOnlyWriter.saveEditingProject(path) &&
              objectOnlyWriter.lastError() == QStringLiteral("APPLICATION_MODEL_REFERENCE_INVALID") &&
              bytes(path) == externalBytes && objectOnlyWriter.editingDocument() == objectEditingBefore &&
              objectOnlyWriter.editingRevision() == objectRevisionBefore,
              "stale object-only save refuses dangling application version and preserves external bytes");
    }
    // Object-only projects do not acquire application semantics just because
    // another canonical slot contains an opaque, unrelated owner-defined key.
    ProjectDocumentController opaqueWriter;
    auto opaqueSeed = seed;
    const auto opaqueProject = opaqueWriter.createProject(QStringLiteral("纯对象工程"), QString(), QStringLiteral("designer"));
    auto opaqueProjectMap = opaqueSeed.value(QStringLiteral("project")).toMap();
    opaqueProjectMap.insert(QStringLiteral("projectId"), opaqueProject.value(QStringLiteral("projectId")));
    opaqueProjectMap.insert(QStringLiteral("name"), QStringLiteral("纯对象工程"));
    opaqueSeed.insert(QStringLiteral("project"), opaqueProjectMap);
    const QJsonValue unrelated{QJsonArray{QStringLiteral("unrelated"), 7}};
    for (const auto &key : {QStringLiteral("definitions"), QStringLiteral("applications"), QStringLiteral("data")})
        setSlot(opaqueSeed, key, QJsonObject{{QStringLiteral("ownerOpaque"), unrelated}});
    const auto opaquePath = directory.filePath(QStringLiteral("object-only-no-application.hy"));
    check(opaqueWriter.beginEditing(opaqueSeed), "object-only project with unrelated opaque siblings");
    const auto opaqueType = type(opaqueWriter, QStringLiteral("储罐"), QStringLiteral("number"));
    const auto opaqueInstance = opaqueWriter.instantiateEditingObjectDraft(id(opaqueType), version(opaqueType),
        QStringLiteral("储罐1"), {}, opaqueWriter.editingRevision());
    check(!id(opaqueInstance).isEmpty() && opaqueWriter.saveEditingProject(opaquePath),
          "legal object-only edits are not blocked by unrelated opaque siblings");
    ProjectDocumentController opaqueReader;
    const auto opaqueLoaded = opaqueReader.loadProject(opaquePath);
    check(opaqueReader.beginEditing(opaqueLoaded) &&
          opaqueReader.editingApplicationDefinitions().isEmpty() && opaqueReader.editingApplicationInstances().isEmpty() &&
          opaqueReader.editingMeasurementConnections().isEmpty() &&
          slot(opaqueLoaded, QStringLiteral("definitions")).value(QStringLiteral("ownerOpaque")) == unrelated &&
          slot(opaqueLoaded, QStringLiteral("applications")).value(QStringLiteral("ownerOpaque")) == unrelated &&
          slot(opaqueLoaded, QStringLiteral("data")).value(QStringLiteral("ownerOpaque")) == unrelated,
          "object-only canonical reopen preserves unrelated opaque siblings and invents no application facts");
    return failures ? 1 : 0;
}
