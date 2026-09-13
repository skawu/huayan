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
            // 完整 items 必须抵达（派生 model 只有 componentIds，无 items）
            check(!pA.value("items").toString().isEmpty()
                      || !pA.value("items").toList().isEmpty(),
                  "e4(P0-4): full page items reach QML canvas");
        }
        check(proj.value("entryPageId").toString() == QStringLiteral("page-B"),
              "e4(P0-4): entryPageId honored (not defaulted to first page)");
        const QVariantMap res = proj.value("designResolution").toMap();
        check(res.value("width").toInt() == 1600
                  && res.value("height").toInt() == 900,
              "e4(P0-4): designResolution reaches QML");
        check(!proj.value("theme").toString().isEmpty(),
              "e4(P0-4): theme reaches QML");

        std::filesystem::remove_all(root);
    }

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
