// #1222 Round-3 production-flow 证据（Owner review `5185695230` 强制要求）。
//
// 与合成 seam 测试不同，本文件走**真实生产流**：
//   1. #960 rich canonical doc（含全部 content slot + 迁移 revision）→ 首次目标
//      提交 → reopen：语义等值，**含 revision/provenance**（P0-2）；
//   2. 既有目标 + **不同但有效**的 Project id → fail closed，目标字节不变（P0-1）；
//   3. 真实 Designer 配置 widget → open/edit/save/reset/reopen：编辑后的
//      geometry/properties/binding/action 在权威 presentation 中存活，且
//      无关 canonical slot 保持语义保留（P0-3）；
//   4. entryPageId/designResolution/theme/full pages/items 驱动真实 QML canvas
//      （P0-4）。
//
// 只读断言，不改产品行为。

#include "projectdocumentcontroller.h"
#include "hydesignerassetpackagecatalog.h"
#include "ReleaseAuthority.h"

#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/engineering/LegacyProjectConverter.h>
#include "runtime_native/RuntimePackageAdmission.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    if (cond) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cout << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

std::filesystem::path makeRoot(const char* tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-1222-pf-") + tag);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

std::string readAll(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

void writeText(const std::filesystem::path& p, const std::string& s)
{
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(s.data(), static_cast<std::streamsize>(s.size()));
}

}  // namespace

int main()
{
    std::cout << "== #1222 Round-3 production-flow evidence ==\n";

    // ── 证据 1（P0-2）：#960 rich canonical + 迁移 revision 首次提交须保留 ──
    {
        const auto root = makeRoot("e1");
        const auto target = root / "migrated.hyp";

        huayan::domain::engineering::ProjectDocument migrated;
        migrated.metadata.id.value = "aaaaaaaa-1111-4111-8111-111111111111";
        migrated.metadata.name = "migrated-rich";
        migrated.schemaVersion = "1.0.0";
        // #960 已建立的迁移 revision/provenance 事实
        migrated.revision.revisionId.value = "bbbbbbbb-2222-4222-8222-222222222222";
        migrated.revision.sequence = 3;
        migrated.revision.committedAt = "1700000000";
        migrated.revision.committedBy = "td04-migration";
        migrated.revision.changeSummary = "legacy->canonical migration";
        // rich canonical content slots（权威真值）
        migrated.content.objects = "{\"objects\":\"payload\"}";
        migrated.content.presentation = "{\"pages\":[{\"id\":\"p1\",\"items\":[{\"id\":\"w1\"}]}],\"entryPageId\":\"p1\"}";
        migrated.content.data = "{\"dataSources\":\"payload\"}";
        migrated.content.monitoring = "{\"alarmRules\":\"payload\"}";

        const auto oc = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(migrated, target);
        check(oc == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "e1: #960-migrated canonical document commits to target");

        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto back = repo->readDocumentFromPath(target);
        check(back.has_value(), "e1: reopen migrated target");
        if (back.has_value()) {
            check(back->revision.revisionId.value
                      == "bbbbbbbb-2222-4222-8222-222222222222",
                  "e1(P0-2): established migration revisionId preserved");
            check(back->revision.sequence == 3,
                  "e1(P0-2): established migration sequence preserved");
            check(back->revision.committedBy == "td04-migration",
                  "e1(P0-2): established migration provenance preserved");
            check(back->content.presentation
                      == migrated.content.presentation,
                  "e1: rich canonical presentation survives path commit");
            check(back->content.data == migrated.content.data,
                  "e1: canonical data slot survives verbatim");
            check(back->content.monitoring == migrated.content.monitoring,
                  "e1: canonical monitoring slot survives verbatim");
        }
        std::filesystem::remove_all(root);
    }

    // ── 证据 2（P0-1）：既有目标 + 不同 valid Project id ⇒ fail closed ──
    {
        const auto root = makeRoot("e2");
        const auto target = root / "existing.hyp";

        huayan::domain::engineering::ProjectDocument first;
        first.metadata.id.value = "11111111-1111-4111-8111-111111111111";
        first.metadata.name = "identity-holder";
        first.schemaVersion = "1.0.0";
        first.content.objects = "{\"objects\":\"first\"}";
        const auto oc0 = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(first, target);
        check(oc0 == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "e2: baseline target committed");
        const std::string before = readAll(target);

        huayan::domain::engineering::ProjectDocument other;
        other.metadata.id.value = "99999999-9999-4999-8999-999999999999";  // 不同但有效
        other.metadata.name = "intruder";
        other.schemaVersion = "1.0.0";
        other.content.objects = "{\"objects\":\"intruder\"}";
        const auto oc1 = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(other, target);

        check(oc1 == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure,
              "e2(P0-1): different valid canonical id fails closed");
        check(readAll(target) == before,
              "e2(P0-1): target bytes unchanged after rejected identity change");
        std::filesystem::remove_all(root);
    }

    // ── 证据 3（P0-3）：真实 Designer widget open → edit → save → reset/reopen ──
    //
    //  证明：编辑后的 geometry/properties/binding/action 在**权威 presentation**
    //  中存活，同时无关 canonical 内容（data/monitoring/objects、opaque/未知 key、
    //  未被编辑的 page）逐字保留——既不丢编辑，也不用 lossy 派生 model 覆盖权威。
    {
        const auto root = makeRoot("e3");
        const auto target = root / "designer-roundtrip.hyp";

        huayan::domain::engineering::ProjectDocument seed;
        seed.metadata.id.value = "dddddddd-4444-4444-8444-444444444444";
        seed.metadata.name = "designer-roundtrip";
        seed.schemaVersion = "1.0.0";
        seed.content.presentation = std::string(R"JSON({
            "pages":[
              {"id":"page-A","title":"Overview","layoutPath":"qrc:/pA.qml",
               "opaquePageKey":"must-survive-A",
               "items":[{"id":"w1","type":"button","x":1,"y":2,"width":3,"height":4,
                         "properties":{"text":"keep"},"bindings":{},"actions":{}}]},
              {"id":"page-B","title":"Untouched","opaquePageKey":"must-survive-B",
               "items":[{"id":"w9","type":"chart"}]}
            ],
            "entryPageId":"page-A",
            "designResolution":{"width":1920,"height":1080},
            "theme":"dark",
            "opaqueTopLevel":"must-survive-T"
        })JSON");
        seed.content.objects = R"({"objects":[{"id":"o1"}],"opaque":"keep-objects"})";
        seed.content.data = R"({"dataSources":[{"id":"ds1"}],"opaque":"keep-data"})";
        seed.content.monitoring = R"({"alarmRules":[{"id":"a1"}],"opaque":"keep-monitoring"})";

        const auto ocSeed = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(seed, target);
        check(ocSeed == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "e3: canonical target with rich presentation committed");

        ProjectDocumentController controller;
        QVariantMap opened =
            controller.openProjectCanonical(QString::fromStdString(target.string()));
        check(controller.persistenceState() == QStringLiteral("canonical-opened"),
              "e3: ordinary canonical open reaches canonical-opened");
        QVariantMap project = opened.value("project").toMap();
        QVariantList pages = project.value("pages").toList();
        check(pages.size() == 2, "e3: both canonical pages open in the canvas model");

        // ── 真实 Designer 编辑：拖动 widget + 改属性 + 加 binding/action ──
        QVariantMap pageA = pages.at(0).toMap();
        QVariantList items = pageA.value("items").toList();
        QVariantMap item = items.at(0).toMap();
        item["x"] = 111;
        item["y"] = 222;
        item["width"] = 333;
        item["height"] = 444;
        QVariantMap props = item.value("properties").toMap();
        props["text"] = QStringLiteral("edited-label");
        item["properties"] = props;
        item["bindings"] = QVariantMap{{QStringLiteral("color"),
                                        QStringLiteral("tag(dev).color")}};
        item["actions"] = QVariantMap{{QStringLiteral("onClick"),
                                       QStringLiteral("navigate(page-B)")}};
        items[0] = item;
        pageA["items"] = items;
        pageA["title"] = QStringLiteral("Overview edited");
        pages[0] = pageA;
        project["pages"] = pages;
        opened["project"] = project;

        check(controller.saveProject(QString::fromStdString(target.string()), opened),
              "e3: ordinary Designer save commits through canonical seam");

        // ── reset + reopen（新实例 = reset 后重新打开）──
        ProjectDocumentController reopened;
        const QVariantMap back =
            reopened.openProjectCanonical(QString::fromStdString(target.string()));
        check(reopened.persistenceState() == QStringLiteral("canonical-opened"),
              "e3: reopen after save stays canonical");
        const QVariantMap backProject = back.value("project").toMap();
        const QVariantList backPages = backProject.value("pages").toList();
        check(backPages.size() == 2, "e3: both pages survive the ordinary save");
        if (backPages.size() == 2) {
            const QVariantMap backA = backPages.at(0).toMap();
            const QVariantList backItems = backA.value("items").toList();
            check(backA.value("title").toString() == QStringLiteral("Overview edited"),
                  "e3(P0-3): page-level Designer edit survives in authority");
            check(backItems.size() == 1,
                  "e3(P0-3): edited page keeps its widget");
            if (backItems.size() == 1) {
                const QVariantMap w = backItems.at(0).toMap();
                check(w.value("x").toInt() == 111 && w.value("y").toInt() == 222
                          && w.value("width").toInt() == 333
                          && w.value("height").toInt() == 444,
                      "e3(P0-3): edited geometry survives in canonical presentation");
                const QVariantMap wProps = w.value("properties").toMap();
                check(wProps.value("text").toString() == QStringLiteral("edited-label"),
                      "e3(P0-3): edited properties survive in canonical presentation");
                check(w.value("bindings").toMap().value(QStringLiteral("color")).toString()
                          == QStringLiteral("tag(dev).color"),
                      "e3(P0-3): edited binding survives in canonical presentation");
                check(w.value("actions").toMap().value(QStringLiteral("onClick")).toString()
                          == QStringLiteral("navigate(page-B)"),
                      "e3(P0-3): edited action survives in canonical presentation");
            }
            const QVariantMap backB = backPages.at(1).toMap();
            check(backB.value("id").toString() == QStringLiteral("page-B")
                      && backB.value("items").toList().size() == 1,
                  "e3(P0-3): unedited canonical page preserved");
        }
        const QVariantMap backRes = backProject.value("designResolution").toMap();
        check(backRes.value("width").toInt() == 1920
                  && backRes.value("height").toInt() == 1080,
              "e3(P0-3): canonical designResolution preserved (not invented)");

        // ── 无关 canonical slot / opaque key 必须逐字保留 ──
        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto stored = repo->readDocumentFromPath(target);
        check(stored.has_value(), "e3: saved target rereads as canonical");
        if (stored.has_value()) {
            const std::string& pres = stored->content.presentation;
            check(pres.find("opaqueTopLevel") != std::string::npos
                      && pres.find("must-survive-T") != std::string::npos,
                  "e3(P0-3): opaque top-level canonical key preserved");
            check(pres.find("opaquePageKey") != std::string::npos
                      && pres.find("must-survive-B") != std::string::npos,
                  "e3(P0-3): opaque page-level canonical key preserved");
            check(pres.find("w9") != std::string::npos,
                  "e3(P0-3): unrepresented page items preserved verbatim");
            check(pres.find("edited-label") != std::string::npos
                      && pres.find("navigate(page-B)") != std::string::npos,
                  "e3(P0-3): edits landed in the authoritative presentation");
            check(stored->content.data.find("keep-data") != std::string::npos,
                  "e3(P0-3): data slot unknown keys preserved by the ordinary save");
            check(stored->content.monitoring.find("keep-monitoring") != std::string::npos
                      && stored->content.monitoring.find("a1") != std::string::npos,
                  "e3(P0-3): monitoring slot unknown keys and existing rules preserved");
            check(stored->content.objects == seed.content.objects,
                  "e3(P0-3): objects slot untouched by the ordinary save");
            check(stored->metadata.name == seed.metadata.name
                      && stored->metadata.id.value == seed.metadata.id.value,
                  "e3(P0-3): identity/metadata preserved across ordinary save");
            check(stored->revision.sequence == seed.revision.sequence + 1,
                  "e3: ordinary save advanced the canonical revision chain");
        }
        std::filesystem::remove_all(root);
    }

    // ── 证据 4（P0-4）：真实 content.presentation 驱动实际 QML pages/items ──
    {
        const auto root = makeRoot("e4");
        const auto target = root / "presentation.hyp";

        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.id.value = "cccccccc-3333-4333-8333-333333333333";
        doc.metadata.name = "presentation-rich";
        doc.schemaVersion = "1.0.0";
        // 权威 presentation：含完整 items、entryPageId、designResolution、theme
        doc.content.presentation = QString::fromUtf8(
            R"({"pages":[{"id":"page-A","title":"Overview","layoutPath":"qrc:/pA.qml","items":[{"id":"w1","type":"button","geometry":{"x":10,"y":20,"w":80,"h":30}}]},{"id":"page-B","title":"Detail","items":[{"id":"w2","type":"chart"}]}],"entryPageId":"page-B","designResolution":{"width":1600,"height":900},"theme":"dark"})")
            .toStdString();
        doc.content.objects = "{\"objects\":[]}";

        const auto oc = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, target);
        check(oc == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "e4: presentation-rich canonical commits");

        ProjectDocumentController controller;
        const QVariantMap loaded = controller.openProjectCanonical(
            QString::fromStdString(target.string()));
        check(!loaded.isEmpty(), "e4: canonical open returns a document");
        const QVariantMap proj = loaded.value("project").toMap();

        const QVariantList pages = proj.value("pages").toList();
        check(pages.size() == 2,
              "e4(P0-4): authoritative pages drive QML (2 pages, not lossy model)");
        if (pages.size() == 2) {
            const QVariantMap pA = pages.at(0).toMap();
            const QVariantMap pB = pages.at(1).toMap();
            check(pA.value("id").toString() == QStringLiteral("page-A")
                      && pB.value("id").toString() == QStringLiteral("page-B"),
                  "e4(P0-4): page ids preserved from presentation");
            // 完整 items 必须以**结构化**列表抵达（真实 canvas 以
            // `loadComponents(page.items)` 逐项读取 widget 事实；JSON 文本会让
            // canvas 拿不到任何 item），且派生 model 只有 componentIds、无 items。
            const QVariantList itemsA = pA.value("items").toList();
            check(itemsA.size() == 1,
                  "e4(P0-4): structured items list reaches QML canvas");
            if (itemsA.size() == 1) {
                const QVariantMap item = itemsA.at(0).toMap();
                check(item.value("id").toString() == QStringLiteral("w1"),
                      "e4(P0-4): widget identity reaches QML canvas");
                const QVariantMap geometry = item.value("geometry").toMap();
                check(geometry.value("x").toInt() == 10
                          && geometry.value("h").toInt() == 30,
                      "e4(P0-4): widget geometry reaches QML canvas");
            }
        }
        check(proj.value("entryPageId").toString() == QStringLiteral("page-B"),
              "e4(P0-4): entryPageId honored (not defaulted to first page)");
        const QVariantMap res = proj.value("designResolution").toMap();
        check(res.value("width").toInt() == 1600
                  && res.value("height").toInt() == 900,
              "e4(P0-4): designResolution reaches QML");
        const QVariant theme = proj.value("theme");
        check(!theme.toString().isEmpty() || !theme.toMap().isEmpty(),
              "e4(P0-4): theme reaches QML");

        std::filesystem::remove_all(root);
    }

    // ── 证据 5（P0-5）：确定性 unsupported vs invalid UX，绝不 legacy fallback ──
    {
        const auto root = makeRoot("e5");

        // (a) 未来/不支持 schemaVersion ⇒ `unsupported-version`（非损坏、非 legacy）
        const auto future = root / "future.hyp";
        writeText(future, std::string(R"JSON({
            "schemaVersion":"2.0.0",
            "metadata":{"id":"eeeeeeee-5555-4555-8555-555555555555","name":"future"},
            "revision":{"revisionId":"eeeeeeee-6666-4666-8666-666666666666","sequence":0,
                        "committedAt":"1700000000","committedBy":"x",
                        "changeSummary":"future"},
            "content":{"objects":"{}","presentation":"{}","data":"{}","monitoring":"{}"}
        })JSON"));
        ProjectDocumentController c1;
        const QVariantMap r1 =
            c1.loadProject(QString::fromStdString(future.string()));
        check(r1.isEmpty()
                  && c1.persistenceState() == QStringLiteral("unsupported-version"),
              "e5(P0-5): future schemaVersion => unsupported-version");
        check(c1.lastError() == QStringLiteral("PROJECT_CANONICAL_UNSUPPORTED_VERSION"),
              "e5(P0-5): stable machine error for unsupported version");
        check(!r1.contains(QStringLiteral("migrationPending")),
              "e5(P0-5): unsupported version never falls back to legacy migration");

        // (b) canonical-shaped 但缺 revision envelope ⇒ `invalid-or-corrupt-project`
        const auto broken = root / "broken.hyp";
        writeText(broken, std::string(R"JSON({
            "schemaVersion":"1.0.0",
            "metadata":{"id":"eeeeeeee-7777-4777-8777-777777777777","name":"broken"},
            "content":{"objects":"{}","presentation":"{}","data":"{}","monitoring":"{}"}
        })JSON"));
        ProjectDocumentController c2;
        const QVariantMap r2 =
            c2.loadProject(QString::fromStdString(broken.string()));
        check(r2.isEmpty()
                  && c2.persistenceState() == QStringLiteral("invalid-or-corrupt-project"),
              "e5(P0-5): missing canonical envelope => invalid-or-corrupt-project");

        // (c) 字段类型错误（content 非对象）⇒ `invalid-or-corrupt-project`
        const auto wrongType = root / "wrong-type.hyp";
        writeText(wrongType, std::string(R"JSON({
            "schemaVersion":"1.0.0",
            "metadata":{"id":"eeeeeeee-8888-4888-8888-888888888888","name":"wrong"},
            "revision":{"revisionId":"eeeeeeee-9999-4999-8999-999999999999","sequence":0,
                        "committedAt":"1","committedBy":"x","changeSummary":"y"},
            "content":"not-an-object"
        })JSON"));
        ProjectDocumentController c3;
        const QVariantMap r3 =
            c3.loadProject(QString::fromStdString(wrongType.string()));
        check(r3.isEmpty()
                  && c3.persistenceState() == QStringLiteral("invalid-or-corrupt-project"),
              "e5(P0-5): wrong-type canonical field => invalid-or-corrupt-project");

        // (d) 损坏 JSON（截断）⇒ 同样是 canonical 错误态，不得回落 legacy
        const auto truncated = root / "truncated.hyp";
        writeText(truncated, std::string(
            "{\"schemaVersion\":\"1.0.0\",\"metadata\":{\"id\":\""));
        ProjectDocumentController c4;
        const QVariantMap r4 =
            c4.loadProject(QString::fromStdString(truncated.string()));
        check(r4.isEmpty()
                  && c4.persistenceState() == QStringLiteral("invalid-or-corrupt-project"),
              "e5(P0-5): malformed canonical JSON => invalid-or-corrupt-project");

        // (e) openProjectCanonical 与 loadProject 同判定（同源单点分类）
        ProjectDocumentController c5;
        const QVariantMap r5 =
            c5.openProjectCanonical(QString::fromStdString(future.string()));
        check(r5.isEmpty()
                  && c5.persistenceState() == QStringLiteral("unsupported-version"),
              "e5(P0-5): openProjectCanonical agrees on unsupported-version");

        std::filesystem::remove_all(root);
    }

    // ── 证据 6（Convergence F1/F2/F3）：既有目标 = 全量 canonical 基线 + owning-domain
    //    key-level 合并；canonical owning domain 驱动真实 UI ──
    {
        const auto root = makeRoot("e6");
        const auto target = root / "baseline.hyp";
        writeText(target, std::string(R"JSON({
            "schemaVersion":"1.0.0",
            "metadata":{"id":"11112222-3333-4444-8555-666677778888","name":"baseline"},
            "revision":{"revisionId":"22223333-4444-4555-8666-777788889999","sequence":2,
                        "committedAt":"1700000000","committedBy":"seed","changeSummary":"seed"},
            "content":{
              "settings":{"opaque":"keep-settings"},
              "definitions":{"opaque":"keep-definitions"},
              "objects":{"opaque":"keep-objects"},
              "applications":{"opaque":"keep-applications"},
              "presentation":{"pages":[{"id":"page-A","title":"A","items":[{"id":"w1","type":"button","x":1,"y":1,"width":2,"height":2}]}],"entryPageId":"page-A","theme":"dark","opaqueTop":"keep-presentation"},
              "data":{"tags":[{"id":"t-old"}],"dataSources":[{"id":"ds-old"}],"opaque":"keep-data"},
              "behavior":{"opaque":"keep-behavior"},
              "monitoring":{"alarmRules":[{"id":"a-old"}],"trendConfigs":[{"id":"tc-old"}],"opaque":"keep-monitoring"},
              "semantics":{"opaque":"keep-semantics"},
              "resources":{"opaque":"keep-resources"},
              "releaseConfig":{"opaque":"keep-release"},
              "provenance":{"origin":"keep-provenance"}
            },
            "references":[{"scope":"EXTERNAL","requirement":"REQUIRED","targetKind":"asset-package",
                           "targetIdentity":"33334444-5555-4666-8777-888899990000",
                           "versionRequirement":{"kind":"EXACT","exactVersion":"1.0.0"},
                           "integrity":"keep-references"}],
            "extensions":{"huayan.test":"{\"marker\":\"keep-extensions\"}"}
        })JSON"));

        ProjectDocumentController controller;
        QVariantMap opened =
            controller.openProjectCanonical(QString::fromStdString(target.string()));
        check(!opened.isEmpty(), "e6: existing canonical target opens");
        QVariantMap project = opened.value("project").toMap();

        // e7（F3）：canonical owning domain 必须驱动真实 UI 状态（非兼容镜像）
        check(project.value("tags").toList().size() == 1
                  && project.value("tags").toList().at(0).toMap().value("id").toString()
                         == QStringLiteral("t-old"),
              "e7(F3): data.tags projected from canonical owning slot into UI");
        check(project.value("dataSources").toList().size() == 1,
              "e7(F3): data.dataSources projected from canonical owning slot into UI");
        check(project.value("alarmRules").toList().size() == 1,
              "e7(F3): monitoring.alarmRules projected from canonical owning slot into UI");
        check(project.value("trendConfigs").toList().size() == 1,
              "e7(F3): monitoring.trendConfigs projected from canonical owning slot into UI");

        // Designer 编辑：presentation + data/monitoring owning keys
        QVariantList pages = project.value("pages").toList();
        QVariantMap pageA = pages.at(0).toMap();
        QVariantList items = pageA.value("items").toList();
        QVariantMap w = items.at(0).toMap();
        w["x"] = 500;
        w["properties"] = QVariantMap{{QStringLiteral("text"), QStringLiteral("edited")}};
        items[0] = w;
        pageA["items"] = items;
        pages[0] = pageA;
        project["pages"] = pages;
        project["tags"] = QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("t-new")}}};
        project["dataSources"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("ds-new")}}};
        project["alarmRules"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("a-new")}}};
        project["trendConfigs"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("tc-new")}}};
        opened["project"] = project;

        check(controller.saveProject(QString::fromStdString(target.string()), opened),
              "e6: ordinary save on an existing target commits");

        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto stored = repo->readDocumentFromPath(target);
        check(stored.has_value(), "e6: target rereads as canonical after ordinary save");
        if (stored.has_value()) {
            const auto& c = stored->content;
            check(c.settings.find("keep-settings") != std::string::npos
                      && c.definitions.find("keep-definitions") != std::string::npos
                      && c.objects.find("keep-objects") != std::string::npos
                      && c.applications.find("keep-applications") != std::string::npos
                      && c.behavior.find("keep-behavior") != std::string::npos
                      && c.semantics.find("keep-semantics") != std::string::npos
                      && c.resources.find("keep-resources") != std::string::npos
                      && c.releaseConfig.find("keep-release") != std::string::npos
                      && c.provenance.find("keep-provenance") != std::string::npos,
                  "e6(F1): every non-owned canonical slot preserved by ordinary save");
            check(c.presentation.find("500") != std::string::npos
                      && c.presentation.find("keep-presentation") != std::string::npos,
                  "e6(F1/F2): presentation edits merged while opaque presentation key preserved");
            check(c.data.find("t-new") != std::string::npos
                      && c.data.find("ds-new") != std::string::npos,
                  "e6(F2): Designer data.{tags,dataSources} committed into canonical authority");
            check(c.monitoring.find("a-new") != std::string::npos
                      && c.monitoring.find("tc-new") != std::string::npos,
                  "e6(F2): Designer monitoring.{alarmRules,trendConfigs} committed");
            check(c.data.find("keep-data") != std::string::npos
                      && c.monitoring.find("keep-monitoring") != std::string::npos,
                  "e6(F2): unknown keys inside data/monitoring slots preserved");
            const std::string raw = readAll(target);
            check(raw.find("keep-extensions") != std::string::npos
                      && raw.find("keep-references") != std::string::npos,
                  "e6(F1): root references/extensions survive ordinary save");
            check(stored->revision.sequence == 3,
                  "e6: ordinary save advances the canonical revision chain");
        }
        std::filesystem::remove_all(root);
    }

    // ── 证据 8（Convergence F4）：新工程首次保存保留富 Designer-owned 事实 ──
    {
        const auto root = makeRoot("e8");
        const auto target = root / "new-project.hyp";

        QVariantMap w;
        w["id"] = QStringLiteral("w1");
        w["type"] = QStringLiteral("gauge");
        w["x"] = 7; w["y"] = 8; w["width"] = 9; w["height"] = 10;
        w["properties"] = QVariantMap{{QStringLiteral("unit"), QStringLiteral("kPa")}};
        w["bindings"] = QVariantMap{{QStringLiteral("value"), QStringLiteral("tag(p).v")}};
        w["actions"] = QVariantMap{{QStringLiteral("onClick"), QStringLiteral("open(page-2)")}};
        QVariantMap page;
        page["id"] = QStringLiteral("page-1");
        page["title"] = QStringLiteral("Overview");
        page["items"] = QVariantList{w};
        QVariantMap project;
        project["name"] = QStringLiteral("brand-new");
        project["pages"] = QVariantList{page};
        project["entryPageId"] = QStringLiteral("page-1");
        project["designResolution"] =
            QVariantMap{{QStringLiteral("width"), 1280}, {QStringLiteral("height"), 720}};
        project["theme"] = QStringLiteral("light");
        project["tags"] = QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("t0")}}};
        project["dataSources"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("ds0")}}};
        project["alarmRules"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("a0")}}};
        project["trendConfigs"] =
            QVariantList{QVariantMap{{QStringLiteral("id"), QStringLiteral("tc0")}}};
        QVariantMap doc;
        doc["project"] = project;
        doc["metadata"] = QVariantMap{{QStringLiteral("name"), QStringLiteral("brand-new")}};

        ProjectDocumentController controller;
        check(controller.saveProject(QString::fromStdString(target.string()), doc),
              "e8(F4): first save of a brand-new project commits through the canonical seam");

        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto stored = repo->readDocumentFromPath(target);
        check(stored.has_value(), "e8(F4): new project rereads as canonical");
        if (stored.has_value()) {
            const auto& p = stored->content.presentation;
            check(p.find("gauge") != std::string::npos
                      && p.find("kPa") != std::string::npos
                      && p.find("tag(p).v") != std::string::npos
                      && p.find("open(page-2)") != std::string::npos,
                  "e8(F4): first save keeps widget type/geometry/properties/bindings/actions");
            check(p.find("1280") != std::string::npos && p.find("light") != std::string::npos,
                  "e8(F4): first save keeps designResolution/theme");
            check(stored->content.data.find("ds0") != std::string::npos
                      && stored->content.monitoring.find("a0") != std::string::npos
                      && stored->content.monitoring.find("tc0") != std::string::npos,
                  "e8(F4): first save keeps data/monitoring owning facts");
        }
        std::filesystem::remove_all(root);
    }

    // ── 证据 9（Review 5192911897 F1）：open 路径与 load 共享同一 fail-closed 分类 ──
    {
        const auto root = makeRoot("e9");

        const auto truncated = root / "truncated.hyp";
        writeText(truncated, std::string("{\"schemaVersion\":\"1.0.0\",\"metadata\":{\"id\":\""));
        ProjectDocumentController c1;
        const QVariantMap r1 =
            c1.openProjectCanonical(QString::fromStdString(truncated.string()));
        check(r1.isEmpty()
                  && c1.persistenceState() == QStringLiteral("invalid-or-corrupt-project"),
              "e9(F1): openProjectCanonical(truncated canonical) => invalid-or-corrupt-project");
        check(!r1.contains(QStringLiteral("migrationPending")),
              "e9(F1): truncated canonical never enters legacy migration");

        const auto missing = root / "missing-envelope.hyp";
        writeText(missing, std::string(R"JSON({"schemaVersion":"1.0.0",
            "metadata":{"id":"44445555-6666-4777-8888-999900001111","name":"x"},
            "content":{"presentation":"{}"}})JSON"));
        ProjectDocumentController c2;
        const QVariantMap r2 =
            c2.openProjectCanonical(QString::fromStdString(missing.string()));
        check(r2.isEmpty()
                  && c2.persistenceState() == QStringLiteral("invalid-or-corrupt-project")
                  && !r2.contains(QStringLiteral("migrationPending")),
              "e9(F1): missing canonical envelope on open => invalid-or-corrupt-project");

        const auto wrongType = root / "wrong-type.hyp";
        writeText(wrongType, std::string(R"JSON({"schemaVersion":"1.0.0",
            "metadata":{"id":"55556666-7777-4888-8999-000011112222","name":"y"},
            "revision":{"revisionId":"66667777-8888-4999-8000-111122223333","sequence":0,
                        "committedAt":"1","committedBy":"x","changeSummary":"y"},
            "content":"not-an-object"})JSON"));
        ProjectDocumentController c3;
        const QVariantMap r3 =
            c3.openProjectCanonical(QString::fromStdString(wrongType.string()));
        check(r3.isEmpty()
                  && c3.persistenceState() == QStringLiteral("invalid-or-corrupt-project"),
              "e9(F1): wrong-type canonical content on open => invalid-or-corrupt-project");

        // 合法 legacy 形状必须仍进入迁移待办（不得过度阻塞）
        const auto legacy = root / "legacy.hyp";
        writeText(legacy, std::string(R"JSON({"projectId":"p","pages":[]})JSON"));
        ProjectDocumentController c4;
        const QVariantMap r4 =
            c4.openProjectCanonical(QString::fromStdString(legacy.string()));
        check(c4.persistenceState() == QStringLiteral("legacy-migration-required")
                  && r4.value(QStringLiteral("migrationPending")).toBool(),
              "e9(F1): genuine legacy shape still enters migration pending");

        std::filesystem::remove_all(root);
    }

    // ── 证据 10（#1177 闭环）：画布实际写出的 item.bindings 数组形态经 ordinary
    //   save/load 往返存活——画布 saveCanvasLayout 把 objectBindings[w.id]（数组：
    //   [{sourceRef, targetProperty, sourcePath, fallbackValue}]）随 items 写入，
    //   重开核对必须保留该数组形态，否则 bindings 绑定在「保存→退出→重开」后丢失。
    {
        const auto root = makeRoot("e10");
        const auto target = root / "canvas-bindings.hyp";

        QVariantMap bind;
        bind[QStringLiteral("sourceRef")] = QStringLiteral("pump.current");
        bind[QStringLiteral("targetProperty")] = QStringLiteral("value");
        bind[QStringLiteral("sourcePath")] = QStringLiteral("tag(pump).current");
        bind[QStringLiteral("fallbackValue")] = QStringLiteral("0");
        QVariantMap w;
        w[QStringLiteral("id")] = QStringLiteral("obj-1");
        w[QStringLiteral("type")] = QStringLiteral("gauge");
        w[QStringLiteral("x")] = 10; w[QStringLiteral("y")] = 20;
        w[QStringLiteral("width")] = 120; w[QStringLiteral("height")] = 80;
        w[QStringLiteral("bindings")] = QVariantList{bind};
        QVariantMap page;
        page[QStringLiteral("id")] = QStringLiteral("canvas");
        page[QStringLiteral("title")] = QStringLiteral("画面编辑器");
        page[QStringLiteral("items")] = QVariantList{w};
        QVariantMap project;
        project[QStringLiteral("name")] = QStringLiteral("ref-pump-loop");
        project[QStringLiteral("pages")] = QVariantList{page};
        QVariantMap doc;
        doc[QStringLiteral("project")] = project;
        doc[QStringLiteral("metadata")] =
            QVariantMap{{QStringLiteral("name"), QStringLiteral("ref-pump-loop")}};

        ProjectDocumentController controller;
        check(controller.saveProject(QString::fromStdString(target.string()), doc),
              "e10(#1177 闭环): canvas-shaped project with array bindings first-saves");

        ProjectDocumentController reopened;
        const QVariantMap back =
            reopened.openProjectCanonical(QString::fromStdString(target.string()));
        check(reopened.persistenceState() == QStringLiteral("canonical-opened"),
              "e10: reopen after canvas-shaped save stays canonical");
        const QVariantMap backProject = back.value("project").toMap();
        const QVariantList backPages = backProject.value("pages").toList();
        check(backPages.size() == 1, "e10: canvas page survives reopen");
        if (backPages.size() == 1) {
            const QVariantMap backPage = backPages.at(0).toMap();
            const QVariantList backItems = backPage.value("items").toList();
            check(backItems.size() == 1, "e10: canvas widget survives reopen");
            if (backItems.size() == 1) {
                const QVariantMap bw = backItems.at(0).toMap();
                const QVariantList backBinds = bw.value("bindings").toList();
                check(backBinds.size() == 1,
                      "e10(#1177 闭环): canvas item.bindings ARRAY survives reopen");
                if (backBinds.size() == 1) {
                    const QVariantMap b0 = backBinds.at(0).toMap();
                    check(b0.value("sourceRef").toString() == QStringLiteral("pump.current")
                              && b0.value("targetProperty").toString()
                                     == QStringLiteral("value"),
                          "e10(#1177 闭环): binding semantic survives reopen");
                }
            }
        }
        std::filesystem::remove_all(root);
    }

    // ── 证据 11（#1177 ENG-P0 绑定编辑落盘）：画布 item 的「简单绑定 bindings」
    //   （bindings 绑定面板经 objectBindings 写入的 objectId→Tag 数组）在 ordinary save 时须
    //   合并进正式 bindingModels（运行时消费的权威绑定集合），使 bindings 创建的 Tag 绑定经保存/
    //   重开后被运行时加载驱动——而非仅停留在 Designer 内部简单 bindings。
    {
        const auto root = makeRoot("e11");
        const auto target = root / "binding-fold.hyp";

        QVariantMap bind;
        bind[QStringLiteral("sourceRef")] = QStringLiteral("pump.current");
        bind[QStringLiteral("targetProperty")] = QStringLiteral("value");
        bind[QStringLiteral("sourcePath")] = QStringLiteral("tag(pump).current");
        bind[QStringLiteral("fallbackValue")] = QStringLiteral("0");
        QVariantMap w;
        w[QStringLiteral("id")] = QStringLiteral("obj-1");
        w[QStringLiteral("type")] = QStringLiteral("gauge");
        w[QStringLiteral("x")] = 10; w[QStringLiteral("y")] = 20;
        w[QStringLiteral("width")] = 120; w[QStringLiteral("height")] = 80;
        w[QStringLiteral("bindings")] = QVariantList{bind};   // 仅简单绑定，无 bindingModels
        QVariantMap page;
        page[QStringLiteral("id")] = QStringLiteral("canvas");
        page[QStringLiteral("title")] = QStringLiteral("画面编辑器");
        page[QStringLiteral("items")] = QVariantList{w};
        QVariantMap project;
        project[QStringLiteral("name")] = QStringLiteral("binding-fold");
        project[QStringLiteral("pages")] = QVariantList{page};
        QVariantMap doc;
        doc[QStringLiteral("project")] = project;
        doc[QStringLiteral("metadata")] =
            QVariantMap{{QStringLiteral("name"), QStringLiteral("binding-fold")}};

        ProjectDocumentController controller;
        check(controller.saveProject(QString::fromStdString(target.string()), doc),
              "e11(#1177 ENG-P0): item with simple bindings first-saves");

        ProjectDocumentController reopened;
        const QVariantMap back =
            reopened.loadProject(QString::fromStdString(target.string()));   // 真实读路径
        check(reopened.persistenceState() == QStringLiteral("canonical-opened"),
              "e11: reopen after save stays canonical");
        const QVariantMap backProject = back.value("project").toMap();
        const QVariantList backPages = backProject.value("pages").toList();
        bool foundFolded = false, foundSimple = false;
        for (const QVariant& pv : backPages) {
            const QVariantMap pm = pv.toMap();
            for (const QVariant& iv : pm.value("items").toList()) {
                const QVariantMap im = iv.toMap();
                if (im.value("id").toString() != QStringLiteral("obj-1"))
                    continue;
                if (!im.value("bindings").toList().isEmpty())
                    foundSimple = true;   // 简单 bindings 向后兼容保留
                for (const QVariant& bm : im.value("bindingModels").toList()) {
                    const QVariantMap bmm = bm.toMap();
                    if (bmm.value("sourceRef").toString() == QStringLiteral("pump.current")
                        && bmm.value("targetProperty").toString() == QStringLiteral("value")
                        && bmm.value("sourceType").toString() == QStringLiteral("tag")) {
                        foundFolded = true;
                    }
                }
            }
        }
        check(foundSimple,
              "e11(#1177 ENG-P0): 简单 bindings 字段向后兼容保留");
        check(foundFolded,
              "e11(#1177 ENG-P0): 简单绑定已合并为正式 bindingModels（运行时可驱动）");

        std::filesystem::remove_all(root);
    }

    // ── #1177 / PR #3097 B3: publish 正式发布的 verify-only 正向链路 ──
    // 用 DEV 私钥模拟「受控签名器」产出 bundle，Designer 控制器只用公钥验签 +
    // Producer 冻结 + 原生 admit 独立接纳；Designer 不加载任何签名私钥。
    {
        const auto root = makeRoot("p23-signed-publish");
        const std::filesystem::path example =
            std::filesystem::path(HUAYAN_SOURCE_ROOT)
            / "examples/projects/pump-station-monitoring-canonical.hy";
        std::string source = readAll(example);
        check(!source.empty(), "B3: 可读取 canonical pump 示例");
        const std::string needle = "\"sequence\": 0";
        const auto seqPos = source.find(needle);
        if (seqPos != std::string::npos)
            source.replace(seqPos, needle.size(), "\"sequence\": 1");
        const auto hyPath = root / "committed.hy";
        {
            std::ofstream out(hyPath, std::ios::binary | std::ios::trunc);
            out << source;
        }
        // freeze() 需要 canonical schema；与产品目标一致地指向仓库 schemas。
        const std::string schemaDir =
            (std::filesystem::path(HUAYAN_SOURCE_ROOT) / "schemas").string();
#ifdef _WIN32
        _putenv_s("HUAYAN_SCHEMA_DIR", schemaDir.c_str());
#else
        setenv("HUAYAN_SCHEMA_DIR", schemaDir.c_str(), 1);
#endif

        static const char* kDevReleaseSigningKeyPem = R"KEY(
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEIOquYhAzGHxKKrbHO7ecpij7qBuOpCnbJWDmy0UzmOaNoAoGCCqGSM49
AwEHoUQDQgAEgDM4a5eflLGql83eTeQgOtT73+vnxUBwLlYbulsYhi5RPMJ6dmPx
OTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==
-----END EC PRIVATE KEY-----
)KEY";
        using huayan::service::engineeringpackage::ReleaseAuthority;
        ReleaseAuthority::loadSigningKey(kDevReleaseSigningKeyPem);
        huayan::service::engineeringpackage::ReleaseApprovalRecord approval;
        approval.approver = "release-manager";
        approval.decision = "approved";
        approval.policyId = "manual-release";
        approval.decidedAt = "2026-11-14T00:00:00Z";
        approval.authorityId = ReleaseAuthority::authorityId();
        const auto bundle = ReleaseAuthority::signReleaseAuthority(source, approval);
        check(!bundle.revisionSignature.empty() && !bundle.approvalSignature.empty(),
              "B3: 受控签名器产出完整签名 bundle");

        QJsonObject rev;
        rev.insert(QStringLiteral("projectId"), QString::fromStdString(bundle.revision.projectId));
        rev.insert(QStringLiteral("revisionId"), QString::fromStdString(bundle.revision.revisionId));
        rev.insert(QStringLiteral("sequence"), static_cast<qint64>(bundle.revision.sequence));
        rev.insert(QStringLiteral("committedAt"), QString::fromStdString(bundle.revision.committedAt));
        rev.insert(QStringLiteral("committedBy"), QString::fromStdString(bundle.revision.committedBy));
        rev.insert(QStringLiteral("sourceDigest"), QString::fromStdString(bundle.revision.sourceDigest));
        QJsonObject app;
        app.insert(QStringLiteral("projectId"), QString::fromStdString(bundle.approval.projectId));
        app.insert(QStringLiteral("revisionId"), QString::fromStdString(bundle.approval.revisionId));
        app.insert(QStringLiteral("sourceDigest"), QString::fromStdString(bundle.approval.sourceDigest));
        app.insert(QStringLiteral("approver"), QString::fromStdString(bundle.approval.approver));
        app.insert(QStringLiteral("decision"), QString::fromStdString(bundle.approval.decision));
        app.insert(QStringLiteral("authorityId"), QString::fromStdString(bundle.approval.authorityId));
        QJsonObject bundleJson;
        bundleJson.insert(QStringLiteral("revision"), rev);
        bundleJson.insert(QStringLiteral("revisionSignature"),
                          QString::fromStdString(bundle.revisionSignature));
        bundleJson.insert(QStringLiteral("approval"), app);
        bundleJson.insert(QStringLiteral("approvalSignature"),
                          QString::fromStdString(bundle.approvalSignature));
        const auto bundlePath = root / "bundle.json";
        {
            std::ofstream out(bundlePath, std::ios::binary | std::ios::trunc);
            out << QJsonDocument(bundleJson).toJson(QJsonDocument::Compact).toStdString();
        }

        ProjectDocumentController controller;
        // 负向：手工操作者标签仍恒拒绝（B1 门禁不被 publish 接线绕过）。
        const auto labelResult = controller.publishFormalPackage(
            QString::fromStdString(hyPath.string()),
            QString::fromStdString((root / "label-pkg").string()),
            QStringLiteral("designer-local-unverified"));
        check(!labelResult.value(QStringLiteral("ok")).toBool()
                  && labelResult.value(QStringLiteral("errorCode")).toString()
                         == QStringLiteral("RELEASE_APPROVAL_REQUIRED"),
              "B3: 手工 approval 标签仍被拒绝 (RELEASE_APPROVAL_REQUIRED)");

        // 正向：已签名 bundle → 验签发布 → 目录包 → 原生 admit 独立接纳。
        const auto outDir = root / "published";
        const auto published = controller.publishSignedRuntimePackage(
            QString::fromStdString(hyPath.string()),
            QString::fromStdString(outDir.string()),
            QString::fromStdString(bundlePath.string()));
        check(published.value(QStringLiteral("ok")).toBool(),
              "B3: publish 已签名 bundle 正式发布成功 ("
                  + published.value(QStringLiteral("error")).toString().toStdString() + ")");
        check(!published.value(QStringLiteral("packageId")).toString().isEmpty()
                  && published.value(QStringLiteral("packageDigest")).toString().size() == 64,
              "B3: 返回真实 packageId 与 64 字符 packageDigest");
        const auto admitted = huayan::infrastructure::runtime::RuntimePackageAdmission().admit(outDir);
        check(admitted.admitted, "B3: 独立原生 admit 接纳 publish 产出的目录包");

        // 精确签发向量：source 与 bundle 同带 2^53+1 的 int64 序号，Designer 必须
        // 原字节读取并通过验签，不能因 double 舍入到 2^53 而失败。
        std::string hugeSource = readAll(example);
        const std::string hugeNeedle = "\"sequence\": 0";
        const auto hugeSourceSeq = hugeSource.find(hugeNeedle);
        if (hugeSourceSeq != std::string::npos)
            hugeSource.replace(hugeSourceSeq, hugeNeedle.size(), "\"sequence\": 9007199254740993");
        const auto hugeHyPath = root / "huge-sequence.hy";
        {
            std::ofstream out(hugeHyPath, std::ios::binary | std::ios::trunc);
            out << hugeSource;
        }
        const auto hugeSigned = ReleaseAuthority::signReleaseAuthority(hugeSource, approval);
        QJsonObject hugeRev;
        hugeRev.insert(QStringLiteral("projectId"), QString::fromStdString(hugeSigned.revision.projectId));
        hugeRev.insert(QStringLiteral("revisionId"), QString::fromStdString(hugeSigned.revision.revisionId));
        hugeRev.insert(QStringLiteral("sequence"),
                       QString::number(static_cast<qint64>(hugeSigned.revision.sequence)));
        hugeRev.insert(QStringLiteral("committedAt"), QString::fromStdString(hugeSigned.revision.committedAt));
        hugeRev.insert(QStringLiteral("committedBy"), QString::fromStdString(hugeSigned.revision.committedBy));
        hugeRev.insert(QStringLiteral("sourceDigest"), QString::fromStdString(hugeSigned.revision.sourceDigest));
        QJsonObject hugeApp;
        hugeApp.insert(QStringLiteral("projectId"), QString::fromStdString(hugeSigned.approval.projectId));
        hugeApp.insert(QStringLiteral("revisionId"), QString::fromStdString(hugeSigned.approval.revisionId));
        hugeApp.insert(QStringLiteral("sourceDigest"), QString::fromStdString(hugeSigned.approval.sourceDigest));
        hugeApp.insert(QStringLiteral("approver"), QString::fromStdString(hugeSigned.approval.approver));
        hugeApp.insert(QStringLiteral("decision"), QString::fromStdString(hugeSigned.approval.decision));
        hugeApp.insert(QStringLiteral("authorityId"), QString::fromStdString(hugeSigned.approval.authorityId));
        QJsonObject hugeBundleJson;
        hugeBundleJson.insert(QStringLiteral("revision"), hugeRev);
        hugeBundleJson.insert(QStringLiteral("revisionSignature"), QString::fromStdString(hugeSigned.revisionSignature));
        hugeBundleJson.insert(QStringLiteral("approval"), hugeApp);
        hugeBundleJson.insert(QStringLiteral("approvalSignature"), QString::fromStdString(hugeSigned.approvalSignature));
        const auto hugeSignedBundlePath = root / "huge-signed-bundle.json";
        // QJsonValue 会把 qint64 当 double 序列化；在 bundle 文本上写入原始整数，
        // 使签名器与 Designer 读取的是同一 2^53+1 精确值。
        QByteArray hugeBundleRaw = QJsonDocument(hugeBundleJson).toJson(QJsonDocument::Compact);
        const QByteArray key = "\"sequence\":\"";
        const int pos = hugeBundleRaw.indexOf(key);
        const int end = hugeBundleRaw.indexOf('"', pos + key.size());
        if (pos >= 0 && end > pos + key.size())
            hugeBundleRaw.replace(pos, end - pos + 1, "\"sequence\":9007199254740993");
        {
            std::ofstream out(hugeSignedBundlePath, std::ios::binary | std::ios::trunc);
            out.write(hugeBundleRaw.constData(), hugeBundleRaw.size());
        }
        const auto exactPublished = controller.publishSignedRuntimePackage(
            QString::fromStdString(hugeHyPath.string()),
            QString::fromStdString((root / "huge-signed-pkg").string()),
            QString::fromStdString(hugeSignedBundlePath.string()));
        check(exactPublished.value(QStringLiteral("ok")).toBool(),
              "B3: exact 2^53+1 revision survives parse and signature verification");

        // 负向：伪造 bundle（改签名末位）必须被拒绝。
        auto forged = bundleJson;
        QString sig = QString::fromStdString(bundle.approvalSignature);
        sig[sig.size() - 1] = (sig.at(sig.size() - 1) == QChar('0')) ? QChar('1') : QChar('0');
        forged.insert(QStringLiteral("approvalSignature"), sig);
        const auto forgedPath = root / "forged-bundle.json";
        {
            std::ofstream out(forgedPath, std::ios::binary | std::ios::trunc);
            out << QJsonDocument(forged).toJson(QJsonDocument::Compact).toStdString();
        }
        const auto forgedResult = controller.publishSignedRuntimePackage(
            QString::fromStdString(hyPath.string()),
            QString::fromStdString((root / "forged-pkg").string()),
            QString::fromStdString(forgedPath.string()));
        check(!forgedResult.value(QStringLiteral("ok")).toBool()
                  && forgedResult.value(QStringLiteral("errorCode")).toString()
                         == QStringLiteral("RELEASE_AUTHORITY_UNVERIFIED"),
              "B3: 伪造签名 bundle 被拒绝 (RELEASE_AUTHORITY_UNVERIFIED)");

        // 修订序号超过 2^53 时必须按原始 JSON 整数读取，不能经 double 丢精度；
        // 当前有效修订契约是非负 int64，本向量验证拒绝且不进入验签/发布。
        QByteArray hugeRaw = QJsonDocument(bundleJson).toJson(QJsonDocument::Compact);
        const QByteArray seqKey = "\"sequence\":";
        const int hugeSeqPos = hugeRaw.indexOf(seqKey);
        int seqEnd = hugeSeqPos + seqKey.size();
        while (seqEnd < hugeRaw.size() && hugeRaw.at(seqEnd) >= '0' && hugeRaw.at(seqEnd) <= '9')
            ++seqEnd;
        if (hugeSeqPos >= 0 && seqEnd > hugeSeqPos + seqKey.size()) {
            hugeRaw.replace(hugeSeqPos + seqKey.size(), seqEnd - (hugeSeqPos + seqKey.size()),
                            "9007199254740993");
            const auto hugePath = root / "huge-sequence-bundle.json";
            {
                std::ofstream out(hugePath, std::ios::binary | std::ios::trunc);
                out.write(hugeRaw.constData(), hugeRaw.size());
            }
            const auto hugeResult = controller.publishSignedRuntimePackage(
                QString::fromStdString(hyPath.string()),
                QString::fromStdString((root / "huge-pkg").string()),
                QString::fromStdString(hugePath.string()));
            // 精确整数解析通过后仍会因签名覆盖旧 sequence 而验签失败；
            // 这里验证 2^53+1 不再被当作 malformed/double 截断路径。
            check(!hugeResult.value(QStringLiteral("ok")).toBool()
                      && hugeResult.value(QStringLiteral("errorCode")).toString()
                             == QStringLiteral("RELEASE_AUTHORITY_UNVERIFIED"),
                  "B3: sequence above 2^53 reaches signature verification as exact integer");
        }

        std::filesystem::remove_all(root);
    }

    // All installed built-in assets must survive the strict Schema and
    // projection contract, including optional explicit template selectors.
    {
        const auto source = std::filesystem::path(HUAYAN_SOURCE_ROOT);
        const auto package = source / "assets/primitives/industrial-assets";
        const auto catalog = QJsonDocument::fromJson(
            QByteArray::fromStdString(readAll(package / "catalog.json"))).object();
        const auto snapshot = huayan::designer::assets::makeDesignerAssetCatalogSnapshotFromPackage(
            QString::fromStdString(package.string()));
        check(snapshot && snapshot->components.size() == size_t(catalog.value(QStringLiteral("components")).toArray().size())
              && snapshot->kits.size() == size_t(catalog.value(QStringLiteral("kits")).toArray().size())
              && snapshot->templates.size() == size_t(catalog.value(QStringLiteral("templates")).toArray().size()),
              "asset package: all registered components/kits/templates project with strict Schema");
        if (snapshot) {
            const auto item = std::find_if(snapshot->templates.begin(), snapshot->templates.end(),
                [](const auto& t) { return t.id == "template.industrial.overview-p0"; });
            check(item != snapshot->templates.end() && item->key == "overview-p0",
                  "asset package: explicit template selector key projects unchanged");
        }
        auto templateJson = QJsonDocument::fromJson(QByteArray::fromStdString(
            readAll(package / "templates/template.industrial.overview-p0.json"))).object();
        const auto schema = source / "schemas/assets/template.schema.json";
        templateJson.insert(QStringLiteral("key"), 123);
        const auto invalidKey = QJsonDocument(templateJson).toJson().toStdString();
        check(!huayan::foundation::schema::validateJsonAgainstSchema(schema, invalidKey).first,
              "asset package: selector rejects non-string values");
        templateJson.insert(QStringLiteral("key"), QStringLiteral("overview-p0"));
        templateJson.insert(QStringLiteral("unregisteredField"), true);
        const auto invalidField = QJsonDocument(templateJson).toJson().toStdString();
        check(!huayan::foundation::schema::validateJsonAgainstSchema(schema, invalidField).first,
              "asset package: unknown template fields remain rejected");
    }

    // AssetPackage adapter: real definition and schema; reject missing manifest identity.
    {
        const auto root = makeRoot("asset-package");
        const auto source = std::filesystem::path(HUAYAN_SOURCE_ROOT);
        const auto package = source / "assets/primitives/industrial-assets";
        const std::string relative = "components/component.industrial-metric-card.json";
        std::filesystem::create_directories(root / "components");
        std::filesystem::create_directories(root / "schemas/assets");
        std::filesystem::copy_file(package / relative, root / relative);
        std::filesystem::copy_file(source / "schemas/assets/component.schema.json",
                                   root / "schemas/assets/component.schema.json");
        const QString rootPath = QString::fromStdString(root.string());
        QJsonObject catalog = QJsonDocument::fromJson(
            QByteArray::fromStdString(readAll(package / "catalog.json"))).object();
        QJsonObject entry;
        for (const auto& value : catalog.value(QStringLiteral("resources")).toArray()) {
            const QJsonObject resource = value.toObject();
            if (resource.value(QStringLiteral("path")).toString() == QString::fromStdString(relative))
                entry = resource;
        }
        catalog.insert(QStringLiteral("components"), QJsonArray{QString::fromStdString(relative)});
        catalog.insert(QStringLiteral("kits"), QJsonArray{});
        catalog.insert(QStringLiteral("templates"), QJsonArray{});
        auto load = [&](const QJsonArray& resources) {
            catalog.insert(QStringLiteral("resources"), resources);
            writeText(root / "catalog.json", QJsonDocument(catalog).toJson().toStdString());
            return huayan::designer::assets::makeDesignerAssetCatalogSnapshotFromPackage(rootPath);
        };
        const auto valid = load(QJsonArray{entry});
        check(valid && valid->components.size() == 1,
              "asset package: registered exact definition remains available");
        if (valid && valid->components.size() == 1) {
            const auto projected = QJsonDocument::fromJson(QByteArray::fromStdString(
                valid->components.front().verifiedDefinitionJson));
            const auto original = QJsonDocument::fromJson(
                QByteArray::fromStdString(readAll(package / relative)));
            check(projected.isObject() && projected == original,
                  "asset package: metadata projection comes from the exact verified definition");
        }
        const auto missing = load(QJsonArray{});
        check(!missing || missing->components.empty(),
              "asset package: missing resource registration rejected");
        QJsonObject wrong = entry;
        wrong.insert(QStringLiteral("bytes"), entry.value(QStringLiteral("bytes")).toInteger() + 1);
        const auto wrongLength = load(QJsonArray{wrong});
        check(!wrongLength || wrongLength->components.empty(),
              "asset package: wrong resource length rejected");
        const auto duplicate = load(QJsonArray{entry, entry});
        check(!duplicate, "asset package: duplicate registration rejected");
        if (valid && valid->components.size() == 1) {
            using huayan::application::assets::collapseVerifiedCatalogEntries;
            const auto original = valid->components.front();
            auto copies = valid->components;
            copies.push_back(original);
            check(collapseVerifiedCatalogEntries(copies).empty() && copies.size() == 1,
                  "asset catalog: byte-identical installed copies resolve uniquely");
            auto differentVersion = original;
            differentVersion.version += "-candidate";
            auto conflict = original;
            conflict.contentSha256 = std::string(64, 'f');
            copies = {original, conflict, original, differentVersion};
            const auto rejected = collapseVerifiedCatalogEntries(copies);
            check(rejected.size() == 1 && rejected.front().first == original.id
                      && rejected.front().second == original.version
                      && copies.size() == 1 && copies.front().version == differentVersion.version,
                  "asset catalog: conflicting exact version rejected; distinct version preserved");
        }
        std::filesystem::remove_all(root);
    }

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
