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

#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/engineering/LegacyProjectConverter.h>

#include <QFile>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <cstdio>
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
            check(stored->content.data == seed.content.data,
                  "e3(P0-3): data slot untouched by the ordinary save");
            check(stored->content.monitoring == seed.content.monitoring,
                  "e3(P0-3): monitoring slot untouched by the ordinary save");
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

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
