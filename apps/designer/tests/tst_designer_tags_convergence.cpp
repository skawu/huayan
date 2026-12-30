// #1177 点位定义单一权威回归（D1 修复后契约）。
//
// 背景：tags 是 Designer-owned 工程事实（canonical content.data.tags）。QML 的
// projectTags 只是只读投影，唯一写入口是 ProjectDocumentController::addEditingTag；
// applyUiProjectionPatch 明确拒绝 tags 整表回写，避免 QML 缓存分叉静默抹平 canonical。
//
// 本测试为纯 C++ 单元（QCoreApplication），断言：
//   1. addEditingTag 写入后 tags 收敛到编辑权威；
//   2. 保存补丁携带伪造 tags 时权威不被覆盖（缓存分叉不污染工程事实）；
//   3. 保存补丁省略 tags 时权威原值保持；
//   4. saveEditingProject → saveProject → loadProject 往返后 tags 收敛到 canonical。
#include <QCoreApplication>
#include <QVariantMap>
#include <QVariantList>
#include <QDir>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cstdio>
#include "projectdocumentcontroller.h"

static int g_failures = 0;
static void check(bool ok, const QString& what) {
    if (ok) std::printf("PASS: %s\n", qPrintable(what));
    else { std::printf("FAIL: %s\n", qPrintable(what)); ++g_failures; }
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    ProjectDocumentController controller;

    QVariantMap page;
    page.insert(QStringLiteral("id"), QStringLiteral("canvas"));
    page.insert(QStringLiteral("items"), QVariantList() << QVariantMap{{QStringLiteral("id"), QStringLiteral("w1")}});
    QVariantMap project;
    project.insert(QStringLiteral("pages"), QVariantList() << page);
    QVariantMap meta;
    meta.insert(QStringLiteral("name"), QStringLiteral("roundtrip-probe"));
    QVariantMap doc;
    doc.insert(QStringLiteral("project"), project);
    doc.insert(QStringLiteral("metadata"), meta);
    check(controller.beginEditing(doc), "beginEditing establishes editing session");

    // 分支一：唯一写入口 addEditingTag 必须把点位收敛到编辑权威。
    const QVariantMap created = controller.addEditingTag(
        QVariantMap{{QStringLiteral("name"), QStringLiteral("pressure")},
                    {QStringLiteral("dataType"), QStringLiteral("double")}},
        controller.editingRevision());
    check(created.value(QStringLiteral("name")).toString() == QStringLiteral("pressure"),
          "addEditingTag returns the created tag");
    controller.addEditingTag(
        QVariantMap{{QStringLiteral("name"), QStringLiteral("motor_status")},
                    {QStringLiteral("dataType"), QStringLiteral("int")}},
        controller.editingRevision());

    QVariantList gotTags = controller.editingDocument().value(QStringLiteral("project")).toMap()
                               .value(QStringLiteral("tags")).toList();
    check(gotTags.size() == 2
          && gotTags.at(0).toMap().value(QStringLiteral("name")).toString() == QStringLiteral("pressure")
          && gotTags.at(1).toMap().value(QStringLiteral("name")).toString() == QStringLiteral("motor_status"),
          "tags converged into editing document via authoritative write API");

    // 反例：重名与非法类型必须拒绝（权威 fail-closed，QML 缓存不得绕过）。
    const int revBefore = controller.editingRevision();
    check(controller.addEditingTag(
              QVariantMap{{QStringLiteral("name"), QStringLiteral("pressure")},
                          {QStringLiteral("dataType"), QStringLiteral("double")}},
              revBefore).isEmpty(),
          "duplicate tag name rejected by authority");
    check(controller.addEditingTag(
              QVariantMap{{QStringLiteral("name"), QStringLiteral("bad")},
                          {QStringLiteral("dataType"), QStringLiteral("unknown")}},
              controller.editingRevision()).isEmpty(),
          "unsupported tag dataType rejected by authority");

    // 分支二：保存补丁携带伪造 tags 时不得覆盖权威（QML 缓存分叉不污染工程事实）。
    QVariantList forgedTags;
    forgedTags << QVariantMap{{QStringLiteral("name"), QStringLiteral("ghost")},
                              {QStringLiteral("dataType"), QStringLiteral("double")}};
    QVariantMap uiDoc;
    uiDoc.insert(QStringLiteral("project"),
                 QVariantMap{{QStringLiteral("tags"), forgedTags}});
    check(controller.applyUiProjectionPatch(uiDoc, controller.editingRevision()),
          "applyUiProjectionPatch with tags returns true (controlled patch ignores tags)");
    gotTags = controller.editingDocument().value(QStringLiteral("project")).toMap()
                  .value(QStringLiteral("tags")).toList();
    check(gotTags.size() == 2
          && !controller.editingDocument().value(QStringLiteral("project")).toMap()
                  .value(QStringLiteral("tags")).toList().at(0).toMap()
                  .value(QStringLiteral("name")).toString().contains(QStringLiteral("ghost")),
          "forged QML tags projection does NOT overwrite authoritative tags");

    // 分支三：保存补丁省略 tags 时权威原值保持。
    QVariantMap uiDoc2;
    uiDoc2.insert(QStringLiteral("project"), QVariantMap());
    check(controller.applyUiProjectionPatch(uiDoc2, controller.editingRevision()),
          "applyUiProjectionPatch without tags key returns true");
    gotTags = controller.editingDocument().value(QStringLiteral("project")).toMap()
                  .value(QStringLiteral("tags")).toList();
    check(gotTags.size() == 2,
          "tags preserved when UI omits tags key (authority not overwritten by stale projection)");

    // 完整往返：saveEditingProject → saveProject → loadProject 收敛到 canonical content.data.tags。
    const QString tmp = QDir::tempPath() + QStringLiteral("/huayan_tags_roundtrip.hy");
    QFile::remove(tmp);
    check(controller.saveEditingProject(tmp),
          "saveEditingProject persists editing document (with tags) to canonical file");
    const QVariantMap reloaded = controller.loadProject(tmp);
    const QString dataJson = reloaded.value(QStringLiteral("canonicalContent")).toMap()
                                 .value(QStringLiteral("data")).toString();
    const QJsonObject dataObj = QJsonDocument::fromJson(dataJson.toUtf8()).object();
    const QJsonArray rtTags = dataObj.value(QStringLiteral("tags")).toArray();
    check(rtTags.size() == 2
          && rtTags.at(0).toObject().value(QStringLiteral("name")).toString() == QStringLiteral("pressure")
          && rtTags.at(1).toObject().value(QStringLiteral("name")).toString() == QStringLiteral("motor_status"),
          "tags converged into canonical content.data.tags after save+reload (single authority)");
    QFile::remove(tmp);

    // Real isolated project + two independent Controllers (no QML or live source connection).
    {
        QTemporaryDir dir;
        const auto path = dir.filePath(QStringLiteral("canonical-tags.hy"));
        const QString sample = QStringLiteral(HUAYAN_SOURCE_ROOT)
            + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
        const auto bytes = [](const QString &file) {
            QFile f(file);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{};
        };
        const auto dataOf = [](const QVariantMap &d) {
            return QJsonDocument::fromJson(d.value(QStringLiteral("canonicalContent")).toMap()
                .value(QStringLiteral("data")).toString().toUtf8()).object();
        };
        const auto tagsOf = [](const QVariantMap &d) {
            return QJsonArray::fromVariantList(d.value(QStringLiteral("project")).toMap()
                .value(QStringLiteral("tags")).toList());
        };
        const auto hasTag = [](const QJsonArray &tags, const QString &name) {
            for (const auto &tag : tags)
                if (tag.toObject().value(QStringLiteral("name")).toString() == name) return true;
            return false;
        };
        const QString opaqueKey = QStringLiteral("futureOpaqueData");
        const QJsonObject opaque{{QStringLiteral("version"), 5},
                                  {QStringLiteral("items"), QJsonArray{true, 17}}};
        bool prepared = dir.isValid() && QFile::copy(sample, path);
        if (prepared) {
            auto root = QJsonDocument::fromJson(bytes(path)).object();
            auto content = root.value(QStringLiteral("content")).toObject();
            auto data = content.value(QStringLiteral("data")).toObject();
            prepared = !data.isEmpty();
            data.insert(opaqueKey, opaque);
            content.insert(QStringLiteral("data"), data);
            root.insert(QStringLiteral("content"), content);
            QFile f(path);
            const auto encoded = QJsonDocument(root).toJson(QJsonDocument::Compact);
            prepared = prepared && f.open(QIODevice::WriteOnly | QIODevice::Truncate)
                && f.write(encoded) == encoded.size() && f.flush();
        }
        check(prepared, "isolated real dual-pump canonical copy with opaque sibling");
        ProjectDocumentController first;
        const bool opened = prepared && first.beginEditing(first.loadProject(path));
        const auto source = opened ? first.addEditingDataSource(first.editingRevision()) : QVariantMap{};
        const auto sourceId = source.value(QStringLiteral("id")).toString();
        const auto connections = first.editingMeasurementConnections();
        const QString memberId = connections.isEmpty() ? QString{} :
            connections.first().toMap().value(QStringLiteral("id")).toString();
        const bool ready = opened && !sourceId.isEmpty() && !memberId.isEmpty()
            && first.updateEditingDataSource(sourceId, QStringLiteral("config.host"),
                QStringLiteral("pump.example.invalid"), first.editingRevision())
            && first.updateEditingDataSource(sourceId, QStringLiteral("enabled"), true, first.editingRevision());
        const auto previous = dataOf(first.editingDocument());
        const auto rev = first.editingRevision();
        const auto tag = ready ? first.addEditingTagDraft(QStringLiteral("zt126.design.point"),
            QStringLiteral("bool"), QString{}, QStringLiteral("design-only"), rev) : QVariantMap{};
        const auto staged = dataOf(first.editingDocument());
        check(ready && !tag.isEmpty() && first.editingRevision() == rev + 1
            && staged.value(QStringLiteral("tags")).toArray() == tagsOf(first.editingDocument())
            && hasTag(staged.value(QStringLiteral("tags")).toArray(), QStringLiteral("zt126.design.point"))
            && staged.value(opaqueKey) == opaque && previous.value(opaqueKey) == opaque,
            "add point updates both projections atomically and preserves opaque data sibling");
        const auto configure = [&](ProjectDocumentController &c, const QString &tagPath) {
            return !c.configureEditingConnectionSource(memberId, sourceId, tagPath,
                c.editingRevision()).isEmpty();
        };
        const bool firstSaved = !tag.isEmpty() && configure(first, QStringLiteral("pump.zt126.first"))
            && first.saveEditingProject(path);
        const bool nextSaved = firstSaved && configure(first, QStringLiteral("pump.zt126.next"))
            && first.saveEditingProject(path);
        check(nextSaved, "subsequent same-session member save retains refreshed disk tag baseline");
        ProjectDocumentController oldWriter, external;
        const bool oldReady = nextSaved && oldWriter.beginEditing(oldWriter.loadProject(path))
            && configure(oldWriter, QStringLiteral("pump.zt126.stale"));
        const bool externalSaved = nextSaved && external.beginEditing(external.loadProject(path))
            && !external.addEditingTagDraft(QStringLiteral("zt126.external.point"), QStringLiteral("bool"),
                QString{}, QStringLiteral("external writer"), external.editingRevision()).isEmpty()
            && external.saveEditingProject(path);
        const auto savedBytes = bytes(path);
        const auto beforeRejectedDoc = oldWriter.editingDocument();
        const auto beforeRejectedRev = oldWriter.editingRevision();
        check(oldReady && externalSaved && !savedBytes.isEmpty()
            && !oldWriter.saveEditingProject(path)
            && oldWriter.lastError() == QStringLiteral("MEMBER_CONNECTION_TAGS_CONCURRENT_CHANGE")
            && bytes(path) == savedBytes && oldWriter.editingDocument() == beforeRejectedDoc
            && oldWriter.editingRevision() == beforeRejectedRev,
            "independent writer changes real disk tags; stale member save refuses with zero mutation");
        const bool recovered = externalSaved && oldWriter.beginEditing(oldWriter.loadProject(path))
            && configure(oldWriter, QStringLiteral("pump.zt126.recovered")) && oldWriter.saveEditingProject(path);
        const auto stored = recovered ? dataOf(oldWriter.loadProject(path)) : QJsonObject{};
        bool storedMember = false;
        for (const auto &member : stored.value(QStringLiteral("objectMemberConnections")).toArray()) {
            const auto item = member.toObject();
            if (item.value(QStringLiteral("id")).toString() == memberId
                && item.value(QStringLiteral("source")).toObject().value(QStringLiteral("tagPath")).toString()
                    == QStringLiteral("pump.zt126.recovered")) storedMember = true;
        }
        check(recovered && storedMember && stored.value(opaqueKey) == opaque
            && hasTag(stored.value(QStringLiteral("tags")).toArray(), QStringLiteral("zt126.external.point"))
            && hasTag(stored.value(QStringLiteral("tags")).toArray(), QStringLiteral("zt126.design.point")),
            "explicit reopen saves new member edit without losing either point or opaque data");
        auto malformed = oldWriter.loadProject(path);
        auto malformedSlots = malformed.value(QStringLiteral("canonicalContent")).toMap();
        malformedSlots.insert(QStringLiteral("data"), QStringLiteral("[not-an-object]"));
        malformed.insert(QStringLiteral("canonicalContent"), malformedSlots);
        ProjectDocumentController invalid;
        const bool invalidOpen = invalid.beginEditing(malformed);
        const auto invalidBefore = invalid.editingDocument();
        const auto invalidRev = invalid.editingRevision();
        check(invalidOpen && invalid.addEditingTagDraft(QStringLiteral("zt126.invalid.point"),
            QStringLiteral("bool"), QString{}, QString{}, invalidRev).isEmpty()
            && invalid.lastError() == QStringLiteral("TAG_DATA_SLOT_INVALID")
            && invalid.editingRevision() == invalidRev && invalid.editingDocument() == invalidBefore,
            "malformed canonical data authority refuses tag mutation without revision or document change");
    }

    std::printf("\nTAGS-CONVERGENCE: %s\n", g_failures == 0 ? "ALL PASS" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}
