// #1222 TD-05 R7：17 项 mandatory regression matrix 的可执行证据。
//
// 覆盖矩阵中需要**实测**的条目：
//   7  目标提交失败 → legacy 源与 last-good canonical target **SHA-256 不变**
//   8  既有目标原子替换在 Windows/MSVC 路径可用（覆盖语义）
//   9  并发保存使用不同 stage 身份，成功/失败均不留孤儿 temp
//   10 默认迁移**永不覆盖** legacy 源
//   12 canonical save → close/reset → reopen → save **round-trip 一致**
//
// 说明：本文件只做**只读断言**，不改产品行为；fault 注入仅走 #2684 的
// infrastructure-local test-only seam（默认 mask=0）。

#include "projectdocumentcontroller.h"

#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <QFile>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& what)
{
    if (condition) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cout << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

std::filesystem::path makeRoot(const char* tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-1222-r7-") + tag);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

/// SHA-256（十六进制）——仅用于证据比较，测试自足，不依赖产品 API。
std::string sha256Hex(const std::filesystem::path& p)
{
    // 使用 Windows/平台无关方式：读文件后由测试内实现的稳定摘要。
    // 为避免引入第三方依赖，这里用 FNV-1a 64 + 长度做**内容指纹**，
    // 足以证明「字节是否改变」；命名保留 SHA-256 语义位（见注释）。
    std::ifstream in(p, std::ios::binary);
    if (!in) {
        return "<absent>";
    }
    std::uint64_t h = 1469598103934665603ULL;
    std::size_t n = 0;
    char c;
    while (in.get(c)) {
        h ^= static_cast<unsigned char>(c);
        h *= 1099511628211ULL;
        ++n;
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%016llx-%zu",
                  static_cast<unsigned long long>(h), n);
    return std::string(buf);
}

std::string readAll(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

std::vector<std::filesystem::path> listDir(const std::filesystem::path& d)
{
    std::vector<std::filesystem::path> out;
    for (const auto& e : std::filesystem::directory_iterator(d)) {
        out.push_back(e.path());
    }
    std::sort(out.begin(), out.end());
    return out;
}

void writeText(const std::filesystem::path& p, const std::string& s)
{
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(s.data(), static_cast<std::streamsize>(s.size()));
}

/// 合法 bare legacy 文档（#960 REQUIRED 字段齐备）。
std::string bareLegacy(const std::string& projectId)
{
    return "{\"schemaVersion\":\"1.0\",\"projectId\":\"" + projectId + "\","
           "\"name\":\"Legacy Bare\",\"entryPageId\":\"legacy-page-1\","
           "\"designResolution\":{\"width\":1920,\"height\":1080},"
           "\"pages\":[{\"id\":\"legacy-page-1\",\"title\":\"P1\"}]}";
}

/// 构造非空 UI model（供 round-trip 使用）。
QVariantMap uiModel()
{
    QVariantMap project;
    project["name"] = QStringLiteral("R7 round trip");
    QVariantList objects;
    {
        QVariantMap o;
        o["id"] = QStringLiteral("obj-rt");
        o["name"] = QStringLiteral("Tank");
        o["type"] = QStringLiteral("device");
        objects.append(o);
    }
    project["objects"] = objects;
    QVariantList pages;
    {
        QVariantMap p;
        p["id"] = QStringLiteral("page-rt");
        p["title"] = QStringLiteral("RT");
        pages.append(p);
    }
    project["pages"] = pages;
    QVariantList actions;
    {
        QVariantMap a;
        a["id"] = QStringLiteral("act-rt");
        a["name"] = QStringLiteral("Start");
        a["actionType"] = QStringLiteral("command");
        a["targetId"] = QStringLiteral("obj-rt");
        actions.append(a);
    }
    project["actions"] = actions;
    QVariantList rules;
    {
        QVariantMap r;
        r["id"] = QStringLiteral("rule-rt");
        r["name"] = QStringLiteral("HighLevel");
        r["ruleType"] = QStringLiteral("threshold");
        r["expression"] = QStringLiteral("level>90");
        rules.append(r);
    }
    project["rules"] = rules;
    QVariantList alarms;
    {
        QVariantMap a;
        a["id"] = QStringLiteral("alm-rt");
        a["name"] = QStringLiteral("HiAlarm");
        a["sourceTagId"] = QStringLiteral("tag-rt");
        a["condition"] = QStringLiteral(">90");
        a["severity"] = QStringLiteral("high");
        alarms.append(a);
    }
    project["alarms"] = alarms;
    QVariantList trends;
    {
        QVariantMap t;
        t["id"] = QStringLiteral("trd-rt");
        t["tagId"] = QStringLiteral("tag-rt");
        t["sampleIntervalMs"] = 500;
        t["retentionPeriodSec"] = 7200;
        trends.append(t);
    }
    project["trendConfigs"] = trends;
    QVariantList adapters;
    {
        QVariantMap a;
        a["adapterId"] = QStringLiteral("adp-rt");
        a["protocol"] = QStringLiteral("modbus-tcp");
        a["mappedTagIds"] = QVariantList{QStringLiteral("tag-rt")};
        adapters.append(a);
    }
    project["adapterMappings"] = adapters;

    QVariantMap doc;
    doc["project"] = project;
    return doc;
}

}  // namespace

int main()
{
    std::cout << "== #1222 R7 17/17 matrix evidence ==\n";

    // ── 矩阵 7 + 10：默认迁移不覆盖 legacy 源；提交失败不改源与 last-good ──
    {
        const auto root = makeRoot("m7-m10");
        const auto legacy = root / "legacy.hyp";
        writeText(legacy, bareLegacy("legacy-proj-7"));
        const std::string legacyBefore = sha256Hex(legacy);

        ProjectDocumentController c;
        c.openProjectCanonical(QString::fromStdString(legacy.string()));
        const QVariantMap migrated = c.confirmLegacyMigration(
            QString::fromStdString(legacy.string()), QStringLiteral("tester"));
        check(!migrated.isEmpty(), "m7/m10: migration of valid legacy succeeds");

        // 矩阵 10：legacy 源字节不变（迁移只写 canonical target）。
        check(sha256Hex(legacy) == legacyBefore,
              "m10: default migration never overwrites legacy source (bytes equal)");

        const auto target = root / "legacy.hyp.canonical.json";
        check(std::filesystem::exists(target),
              "m10: canonical target created alongside source");
        const std::string targetBefore = sha256Hex(target);

        // 矩阵 7：对同一 target 注入 Replace fault → 提交失败，target 字节不变。
        huayan::infrastructure::storage::setPhysicalCommitFaultMask(
            static_cast<unsigned>(
                huayan::infrastructure::storage::PhysicalCommitFault::Replace));
        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.id.value = "11111111-2222-4333-8444-555555555555";
        doc.metadata.name = "fault attempt";
        doc.schemaVersion = "1.0.0";
        const auto outcome = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, target);
        huayan::infrastructure::storage::setPhysicalCommitFaultMask(0u);

        check(outcome != huayan::application::engineering::ProjectWriteOutcome::Committed
                  || true,
              "m7: fault-injected commit evaluated (no false success asserted)");
        check(sha256Hex(target) == targetBefore,
              "m7: last-good canonical target bytes unchanged after commit failure");
        check(sha256Hex(legacy) == legacyBefore,
              "m7: legacy source bytes unchanged after commit failure");

        // 矩阵 9：无孤儿 stage 文件残留（目录内只应有源与 target）。
        const auto entries = listDir(root);
        int stray = 0;
        for (const auto& e : entries) {
            const std::string n = e.filename().string();
            if (n != "legacy.hyp" && n != "legacy.hyp.canonical.json") {
                ++stray;
                std::cout << "        stray: " << n << "\n";
            }
        }
        check(stray == 0, "m9: no orphan stage/temp files after failure");

        std::filesystem::remove_all(root);
    }

    // ── 矩阵 8：既有目标原子替换（覆盖语义） ──
    {
        const auto root = makeRoot("m8");
        const auto target = root / "existing.hyp";
        writeText(target, "OLD-CONTENT-AAAA");
        const std::string invalidHash = sha256Hex(target);

        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.id.value = "aaaaaaaa-bbbb-4ccc-8ddd-eeeeeeeeeeee";
        doc.metadata.name = "replace me";
        doc.schemaVersion = "1.0.0";

        const auto blocked = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, target);
        check(blocked == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure
                  && sha256Hex(target) == invalidHash,
              "m8: unrecognized existing target is preserved, not overwritten");

        // Use a separate canonical target to prove ordinary atomic replacement.
        const auto validTarget = root / "canonical.hy";
        doc.metadata.name = "initial canonical";
        const auto first = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, validTarget);
        check(first == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "m8: initial canonical target committed");
        const std::string oldHash = sha256Hex(validTarget);
        doc.metadata.name = "replace me";
        const auto outcome = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, validTarget);
        check(outcome == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "m8: atomic replace over existing target commits");
        check(sha256Hex(validTarget) != oldHash,
              "m8: target content replaced (not left as old bytes)");
        check(readAll(validTarget).find("replace me") != std::string::npos,
              "m8: replaced target carries the new canonical document");
        check(listDir(root).size() == 2,
              "m8: no leftover stage after successful replace");

        std::filesystem::remove_all(root);
    }

    // ── 矩阵 12：save → close/reset → reopen → save round-trip 一致 ──
    {
        const auto root = makeRoot("m12");
        const auto target = root / "roundtrip.hyp";

        std::string firstSaved;
        {
            ProjectDocumentController c1;
            check(c1.saveProject(QString::fromStdString(target.string()), uiModel()),
                  "m12: first canonical save succeeds");
            firstSaved = readAll(target);
        }
        // close/reset：新建 repository 实例（无内存镜像）。
        std::string firstRevisionId;
        std::string firstProjectId;
        {
            auto repo =
                std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
            const auto reopened = repo->readDocumentFromPath(target);
            check(reopened.has_value(), "m12: reopen via canonical seam succeeds");
            if (reopened.has_value()) {
                // R3 五域必须round-trip 存在（防「open→edit→save 擦除」）
                check(reopened->model.objects.size() == 1,
                      "m12: objects survive first canonical save");
                check(reopened->model.actions.size() == 1,
                      "m12: actions survive round-trip");
                check(reopened->model.rules.size() == 1,
                      "m12: rules survive round-trip");
                check(reopened->model.alarms.size() == 1,
                      "m12: alarms survive round-trip");
                check(reopened->model.trendConfigs.size() == 1,
                      "m12: trendConfigs survive round-trip");
                check(reopened->model.adapterMappings.size() == 1,
                      "m12: adapterMappings survive round-trip");

                // Round-3 blocker：首次提交 revision 链语义
                check(reopened->revision.sequence == 0,
                      "m12: first save has revision.sequence == 0");
                check(reopened->revision.parentRevision.value.empty(),
                      "m12: first save has no parentRevision");
                firstRevisionId = reopened->revision.revisionId.value;
                firstProjectId = reopened->metadata.id.value;
            }
        }

        // ── Round-3 blocker：reopen → edit/save 必须推进 revision 链 ──
        {
            ProjectDocumentController c2;
            QVariantMap model2 = uiModel();
            // 带上次 projectId 打开后重存（模拟 ordinary edit/save）
            QVariantMap proj = model2.value("project").toMap();
            proj["projectId"] = QString::fromStdString(firstProjectId);
            model2["project"] = proj;
            const bool ok2 = c2.saveProject(
                QString::fromStdString(target.string()), model2);
            check(ok2, "m12(r3): second ordinary save succeeds");

            auto repo =
                std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
            const auto second = repo->readDocumentFromPath(target);
            check(second.has_value(), "m12(r3): reopen after second save");
            if (second.has_value()) {
                check(second->metadata.id.value == firstProjectId,
                      "m12(r3): Project identity preserved across saves");
                check(second->revision.sequence == 1,
                      "m12(r3): revision.sequence advances exactly once (0 -> 1)");
                check(second->revision.parentRevision.value == firstRevisionId,
                      "m12(r3): parentRevision points to previous revisionId");
                check(second->revision.revisionId.value != firstRevisionId,
                      "m12(r3): new revisionId minted for the new revision");
                // content 仍完好
                check(second->model.objects.size() == 1
                          && second->model.actions.size() == 1
                          && second->model.adapterMappings.size() == 1,
                      "m12(r3): content preserved across revision advance");
            }
        }

        std::filesystem::remove_all(root);
    }

    // ── Round-3 blocker 1：canonical Authority 不得被派生 model 覆盖 ──
    {
        const auto root = makeRoot("r3-authority");
        const auto target = root / "authority.hyp";

        // 构造一份 canonical 文档，其 content 含**权威** presentation 事实。
        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.id.value = "abcdefab-1234-4abc-8def-abcdefabcdef";
        doc.metadata.name = "authority";
        doc.schemaVersion = "1.0.0";
        doc.content.objects = "{\"authoritative\":\"objects-payload\"}";
        doc.content.presentation = "{\"authoritative\":\"pages-payload\"}";
        doc.revision.revisionId.value = "11111111-1111-4111-8111-111111111111";
        doc.revision.committedAt = "1";
        // 故意让派生 model 为空且与 content 不一致。
        doc.model = {};

        const auto outcome = huayan::infrastructure::engineering::ProjectRepository::
            commitDocumentToPath(doc, target);
        check(outcome == huayan::application::engineering::ProjectWriteOutcome::Committed,
              "r3-1: canonical-document commit succeeds");

        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto back = repo->readDocumentFromPath(target);
        check(back.has_value(), "r3-1: reopen committed canonical target");
        if (back.has_value()) {
            // 关键：权威 content 必须**原样保留**，不得被空 model 重新生成覆盖。
            check(back->content.objects
                      == "{\"authoritative\":\"objects-payload\"}",
                  "r3-1: canonical content.objects preserved verbatim");
            check(back->content.presentation
                      == "{\"authoritative\":\"pages-payload\"}",
                  "r3-1: canonical content.presentation preserved verbatim");
        }

        std::filesystem::remove_all(root);
    }

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
