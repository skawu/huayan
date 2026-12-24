// 真实模板实例化与实例身份契约（#1177 负责人复核 7124043607）：
//  - 工程身份/文件独立，源工程字节不变；
//  - HY-ARCH-MODEL-DESIGN-001 §22.2：实例身份显式重铸，引用闭包重连，
//    定义身份（objectTypes/members/applicationDefinitions/roles/typeRef/memberId）保持稳定，
//    表现页面/图元 id 保留；禁止全局 UUID 替换；
//  - sourceRevision 指向源修订而不是源工程 id；
//  - 两次实例化不得共享实例身份，也不得出现悬空引用。
#include "engineering_helpers.h"
#include <QJsonDocument>
#include <QSet>

namespace {
QStringList collectStrings(const QJsonValue& v)
{
    QStringList out;
    if (v.isObject()) {
        const QJsonObject o = v.toObject();
        for (auto it = o.constBegin(); it != o.constEnd(); ++it)
            out << collectStrings(it.value());
    } else if (v.isArray()) {
        for (const QJsonValue& e : v.toArray()) out << collectStrings(e);
    } else if (v.isString()) {
        out << v.toString();
    }
    return out;
}

struct ModelView {
    QVariantMap raw;
    QVariantList instances;
    QVariantList appInstances;
    QVariantList connections;
    QVariantList refs;
    QVariantList objectTypes;
    QVariantList appDefinitions;
    QStringList allStrings;
};

ModelView viewOf(const QString& path)
{
    ModelView v;
    v.raw = eng::readRaw(path);
    const QVariantMap content = v.raw.value(QStringLiteral("content")).toMap();
    v.objectTypes = content.value(QStringLiteral("definitions")).toMap()
        .value(QStringLiteral("objectTypes")).toList();
    v.appDefinitions = content.value(QStringLiteral("definitions")).toMap()
        .value(QStringLiteral("applicationDefinitions")).toList();
    v.instances = content.value(QStringLiteral("objects")).toMap()
        .value(QStringLiteral("instances")).toList();
    v.appInstances = content.value(QStringLiteral("applications")).toMap()
        .value(QStringLiteral("applicationInstances")).toList();
    v.connections = content.value(QStringLiteral("data")).toMap()
        .value(QStringLiteral("objectMemberConnections")).toList();
    const QVariantList pages = content.value(QStringLiteral("presentation")).toMap()
        .value(QStringLiteral("pages")).toList();
    for (const QVariant& p : pages) {
        const QVariantList items = p.toMap().value(QStringLiteral("items")).toList();
        for (const QVariant& it : items)
            v.refs << it.toMap().value(QStringLiteral("memberPresentationRefs")).toList();
    }
    QJsonParseError err;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument d = QJsonDocument::fromJson(f.readAll(), &err);
        if (err.error == QJsonParseError::NoError) v.allStrings = collectStrings(d.object());
        f.close();
    }
    return v;
}

QStringList idsOf(const QVariantList& list)
{
    QStringList out;
    for (const QVariant& v : list) out << v.toMap().value(QStringLiteral("id")).toString();
    return out;
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QTemporaryDir tmp;
    if (!tmp.isValid()) { std::printf("FAIL: temp dir\n"); return 1; }
    qputenv("APPDATA", tmp.path().toUtf8());
    qputenv("XDG_DATA_HOME", tmp.path().toUtf8());
    QCoreApplication app(argc, argv);

    ProjectDocumentController controller;
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    QFile sf(source);
    const bool sourceOpen = sf.open(QIODevice::ReadOnly);
    const QByteArray before = sourceOpen ? sf.readAll() : QByteArray();
    if (sourceOpen) sf.close();
    eng::check(!before.isEmpty(), "template source .hy exists and readable");
    if (before.isEmpty()) return 1;
    const ModelView src = viewOf(source);
    const QStringList srcInstanceIds = idsOf(src.instances);
    const QStringList srcConnIds = idsOf(src.connections);
    eng::check(srcInstanceIds.size() >= 2 && srcConnIds.size() >= 2,
        "source template has real industrial instances and member connections");

    const QVariantMap m1 = controller.createProjectFromTemplate(
        source, QStringLiteral("模板实例一"), QStringLiteral("designer"));
    const QVariantMap m2 = controller.createProjectFromTemplate(
        source, QStringLiteral("模板实例二"), QStringLiteral("designer"));
    const QString id1 = m1.value(QStringLiteral("projectId")).toString();
    const QString id2 = m2.value(QStringLiteral("projectId")).toString();
    const QString path1 = m1.value(QStringLiteral("path")).toString();
    const QString path2 = m2.value(QStringLiteral("path")).toString();
    eng::check(!id1.isEmpty() && !id2.isEmpty() && id1 != id2,
        "two instantiations mint distinct project identities");
    eng::check(!path1.isEmpty() && !path2.isEmpty() && path1 != path2
        && QFile::exists(path1) && QFile::exists(path2),
        "two instantiations write distinct independent .hy files");

    QFile sf2(source);
    const QByteArray after = sf2.open(QIODevice::ReadOnly) ? sf2.readAll() : QByteArray();
    if (sf2.isOpen()) sf2.close();
    eng::check(before == after, "source template bytes unchanged");

    const ModelView a = viewOf(path1);
    const ModelView b = viewOf(path2);
    eng::check(a.raw.value(QStringLiteral("metadata")).toMap()
        .value(QStringLiteral("id")).toString() == id1,
        "instantiated .hy metadata.id equals returned identity");
    eng::check(a.raw.value(QStringLiteral("metadata")).toMap()
        .value(QStringLiteral("name")).toString() == QStringLiteral("模板实例一"),
        "instantiated .hy carries requested name");

    // sourceRevision 必须是源修订，不是源工程 id。
    const QString srcRevision = src.raw.value(QStringLiteral("revision")).toMap()
        .value(QStringLiteral("revisionId")).toString();
    const QString aSourceRev = a.raw.value(QStringLiteral("revision")).toMap()
        .value(QStringLiteral("sourceRevision")).toString();
    eng::check(!srcRevision.isEmpty() && aSourceRev == srcRevision
        && aSourceRev != src.raw.value(QStringLiteral("metadata")).toMap()
            .value(QStringLiteral("id")).toString(),
        "sourceRevision points to source revision, not source project id");

    // 实例身份重铸：两次实例化不得复用源/彼此的实例 id。
    const QStringList aInst = idsOf(a.instances);
    const QStringList bInst = idsOf(b.instances);
    QSet<QString> aInstSet(aInst.begin(), aInst.end());
    QSet<QString> bInstSet(bInst.begin(), bInst.end());
    bool instanceIdsFresh = a.instances.size() == src.instances.size();
    for (const QString& oldId : srcInstanceIds)
        if (aInstSet.contains(oldId)) instanceIdsFresh = false;
    for (const QString& aid : aInst)
        if (bInstSet.contains(aid)) instanceIdsFresh = false;
    eng::check(instanceIdsFresh,
        "industrial instance ids re-cast, distinct from source and between instances");

    // 定义身份保留：objectTypes / applicationDefinitions / roles / member id 不被替换。
    eng::check(idsOf(a.objectTypes) == idsOf(src.objectTypes),
        "object type definition ids preserved (definition identity stable)");
    eng::check(idsOf(a.appDefinitions) == idsOf(src.appDefinitions),
        "application definition ids preserved (definition identity stable)");
    bool membersKept = !a.objectTypes.isEmpty();
    for (int i = 0; i < a.objectTypes.size() && i < src.objectTypes.size(); ++i)
        if (idsOf(a.objectTypes.at(i).toMap().value(QStringLiteral("members")).toList())
            != idsOf(src.objectTypes.at(i).toMap().value(QStringLiteral("members")).toList()))
            membersKept = false;
    eng::check(membersKept, "object member definition ids preserved");

    // 引用闭包：新工程内不得残留源实例/连接身份（所有内部引用已重连）。
    bool closureOk = true;
    for (const QString& oldId : srcInstanceIds)
        if (a.allStrings.contains(oldId)) closureOk = false;
    for (const QString& oldId : srcConnIds)
        if (a.allStrings.contains(oldId)) closureOk = false;
    eng::check(closureOk, "reference closure rewired: no stale source instance/connection id");

    // 新工程必须保留真实 content（画面/图元），不是空壳。
    const QVariantList pages = a.raw.value(QStringLiteral("content")).toMap()
        .value(QStringLiteral("presentation")).toMap().value(QStringLiteral("pages")).toList();
    int itemCount = 0;
    for (const QVariant& p : pages)
        itemCount += p.toMap().value(QStringLiteral("items")).toList().size();
    eng::check(pages.size() >= 1 && itemCount >= 6,
        "instantiated .hy preserves source screens/widgets (real content copied)");

    std::printf("TEMPLATE-INSTANTIATION %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
