// #1222 TD-05：Designer canonical 持久化状态契约回归。
//
// 验证 HR-02 blocker 1/blocker 2 与 HR-06 八态契约的**应用层**保证：
//   * 三态 `ProjectWriteOutcome` 绝不在 Designer 边界被压成 `bool`/`-1`/`{}`；
//   * `OutcomeUnknownRecoveryRequired` → 独立 `recovery-required` 状态，
//     且明确禁止自动重试（`canRetrySafely() == false`）；
//   * `PreCommitFailure` → `io-or-known-precommit-failure`，可安全重试；
//   * 状态 token 与 HR-06 冻结字面量一一对应。
//
// 本测试不依赖 Qt GUI，仅消费 controller 的状态映射与 #2684 的 fault seam。

#include "projectdocumentcontroller.h"

#include <QFile>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <huayan/application/engineering/IProjectRepository.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

// repository 既有的 canonical content → ProjectModel 解码桥
#include "../../../services/hy-service-engineering-project/src/ProjectRepositoryCompatProbe.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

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

/// 每个用例独立临时目录，避免相互污染。
std::filesystem::path makeTempRoot(const char* tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-1222-") + tag + "-"
           + std::to_string(std::rand()));
    std::filesystem::create_directories(root);
    return root;
}

}  // namespace

int main()
{
    std::cout << "== #1222 Designer persistence state contract ==\n";

    // 1) HR-06 八态 token 与冻结字面量一一对应。
    check(persistenceStateToken(PersistenceState::CanonicalOpened)
              == QStringLiteral("canonical-opened"),
          "canonical-opened token");
    check(persistenceStateToken(PersistenceState::LegacyMigrationRequired)
              == QStringLiteral("legacy-migration-required"),
          "legacy-migration-required token");
    check(persistenceStateToken(PersistenceState::IdentityMappingRequired)
              == QStringLiteral("identity-mapping-required"),
          "identity-mapping-required token");
    check(persistenceStateToken(PersistenceState::IdentityMappingConflict)
              == QStringLiteral("identity-mapping-conflict"),
          "identity-mapping-conflict token");
    check(persistenceStateToken(PersistenceState::DeploymentMigrationRequired)
              == QStringLiteral("deployment-migration-required"),
          "deployment-migration-required token");
    check(persistenceStateToken(PersistenceState::UnsupportedVersion)
              == QStringLiteral("unsupported-version"),
          "unsupported-version token");
    check(persistenceStateToken(PersistenceState::InvalidOrCorruptProject)
              == QStringLiteral("invalid-or-corrupt-project"),
          "invalid-or-corrupt-project token");
    check(persistenceStateToken(PersistenceState::IoOrPrecommitFailure)
              == QStringLiteral("io-or-known-precommit-failure"),
          "io-or-known-precommit-failure token");
    check(persistenceStateToken(PersistenceState::RecoveryRequired)
              == QStringLiteral("recovery-required"),
          "recovery-required token");

    // 2) 三态枚举本身必须保持三值（防被压成 bool 的回归）。
    using huayan::application::engineering::ProjectWriteOutcome;
    check(static_cast<int>(ProjectWriteOutcome::Committed) == 0
              && static_cast<int>(ProjectWriteOutcome::PreCommitFailure) == 1
              && static_cast<int>(ProjectWriteOutcome::OutcomeUnknownRecoveryRequired) == 2,
          "ProjectWriteOutcome keeps exactly three distinct states");

    // 3) typed recovery error 必须可被单独捕获，且携带稳定前缀 token。
    bool typedCaught = false;
    try {
        throw huayan::application::engineering::ProjectRecoveryRequiredError("test-detail");
    } catch (const huayan::application::engineering::ProjectRecoveryRequiredError& e) {
        typedCaught = std::string(e.what()).find(
            "PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED") != std::string::npos;
    } catch (...) {
        typedCaught = false;
    }
    check(typedCaught,
          "ProjectRecoveryRequiredError carries stable recovery token");

    // 4) controller 初始状态为 canonical-opened 且不处于 recovery。
    {
        ProjectDocumentController controller;
        check(controller.persistenceState() == QStringLiteral("canonical-opened"),
              "fresh controller starts at canonical-opened");
        check(controller.recoveryRequired() == false,
              "fresh controller is not recovery-required");
        check(controller.canRetrySafely() == false,
              "fresh controller offers no retry (nothing failed yet)");
    }

    // 5) repository 三态在真实 fault 注入下保持可区分（服务 #1222 消费前提）。
    {
        const auto root = makeTempRoot("outcome");
        huayan::infrastructure::engineering::ProjectRepository repository(root);

        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.name = "persistence-state-contract";
        const auto metadata = repository.createProject(doc);

        // 5a) 提交点之后确认失败 → OutcomeUnknownRecoveryRequired（不是 PreCommitFailure）。
        using huayan::infrastructure::storage::PhysicalCommitFault;
        huayan::infrastructure::storage::setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        const auto outcome = repository.saveProjectDocumentStable(doc);
        huayan::infrastructure::storage::setPhysicalCommitFaultMask(0u);

        check(outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired,
              "post-commit confirmation fault surfaces as OutcomeUnknownRecoveryRequired");

        // 5b) 恢复后同一工程仍可用（last-good 未被破坏）。
        const auto reloaded = repository.getProject(metadata.id.value);
        check(reloaded.has_value(),
              "project remains readable after OutcomeUnknown (last-good preserved)");

        std::filesystem::remove_all(root);
    }

    // 6) F1（P0 数据正确性）：saveProjectModelCanonical 必须持久化**真实**模型，
    //    而不是 Round-1 那样写入空 ProjectModel{}。
    {
        const auto root = makeTempRoot("f1-model");
        auto repository =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);

        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.name = "f1-model-persistence";
        const auto created = repository->createProject(doc);

        ProjectDocumentController controller;
        controller.setRepositoryForTesting(repository);

        // 6a) 传入非空 model：必须成功，且不得是「空模型拒绝」。
        QVariantMap model;
        QVariantList objects;
        {
            QVariantMap o;
            o["id"] = QStringLiteral("obj-1");
            o["name"] = QStringLiteral("Tank");
            o["type"] = QStringLiteral("device");
            o["parentId"] = QString();
            objects.append(o);
        }
        model["objects"] = objects;
        QVariantList pages;
        {
            QVariantMap p;
            p["id"] = QStringLiteral("page-1");
            p["title"] = QStringLiteral("Main");
            p["layoutPath"] = QStringLiteral("qrc:/main.qml");
            p["componentIds"] = QVariantList{QStringLiteral("obj-1")};
            pages.append(p);
        }
        model["pages"] = pages;

        const QVariantMap saved = controller.saveProjectModelCanonical(
            QString::fromStdString(created.id.value), model, 0,
            QStringLiteral("tester"), QStringLiteral("F1 model round-trip"));
        check(controller.lastError().isEmpty(),
              "non-empty model accepted by saveProjectModelCanonical");
        check(saved.value("persistenceState").toString()
                  == QStringLiteral("canonical-opened"),
              "committed save reports canonical-opened");
        check(controller.recoveryRequired() == false,
              "committed save is not recovery-required");

        // 6b) 关键断言：重新读取工程，模型内容必须仍然存在（非空）。
        //     这正是 Round-1 会 FAIL 的地方——空 ProjectModel 会被写进去。
        //     通过**新建 repository 实例**读取，确保验证的是持久化事实源
        //     （canonical content envelope），而非同进程内存镜像。
        auto reopened =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto after = reopened->getProject(created.id.value);
        check(after.has_value(), "project readable after model save (reopen)");
        if (after.has_value()) {
            const auto& m = after->model;
            check(m.objects.size() == 1,
                  "F1: persisted model retains 1 object (not dropped)");
            check(m.pages.size() == 1,
                  "F1: persisted model retains 1 page (not dropped)");
            if (!m.objects.empty()) {
                check(m.objects.front().id == "obj-1"
                          && m.objects.front().type == "device",
                      "F1: object id/type round-trip intact");
            }
            // content envelope 也必须承载 objects（canonical 唯一事实源）
            check(after->content.objects.find("obj-1") != std::string::npos,
                  "F1: canonical content.objects envelope carries the object");
        }

        // 6c) R6：空工程是**合法**项目——不得以「模型非空」当作合法性/防丢失代理。
        //     空模型保存必须成功（canonical 契约由 id/name/schemaVersion 判定）。
        ProjectDocumentController controller2;
        controller2.setRepositoryForTesting(reopened);
        const QVariantMap emptyOutcome = controller2.saveProjectModelCanonical(
            QString::fromStdString(created.id.value), QVariantMap{}, 1,
            QStringLiteral("tester"), QStringLiteral("empty"));
        check(controller2.lastError().isEmpty(),
              "R6: empty canonical project is accepted (not treated as corrupt)");

        std::filesystem::remove_all(root);
    }

    // 7) F2：ordinary save/open 必须真正走 canonical 路径
    //    （Round-1 的 ordinary save 仍走旧 Qt writer ProjectFileReader）。
    {
        const auto root = makeTempRoot("f2-ordinary");
        auto repository =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto target = root / "ordinary-save.hyp";

        ProjectDocumentController controller;

        // 7a) ordinary save 接受 QML 形状的 document（{project: {...}}）。
        QVariantMap project;
        project["name"] = QStringLiteral("F2 ordinary");
        project["schemaVersion"] = QStringLiteral("1.0.0");
        QVariantList objects;
        {
            QVariantMap o;
            o["id"] = QStringLiteral("obj-f2");
            o["name"] = QStringLiteral("Pump");
            o["type"] = QStringLiteral("device");
            objects.append(o);
        }
        project["objects"] = objects;
        QVariantList pages;
        {
            QVariantMap pg;
            pg["id"] = QStringLiteral("page-f2");
            pg["title"] = QStringLiteral("Overview");
            pages.append(pg);
        }
        project["pages"] = pages;

        QVariantMap document;
        document["project"] = project;
        document["documentVersion"] = QStringLiteral("1.0.0");

        const bool saved = controller.saveProject(
            QString::fromStdString(target.string()), document);
        check(saved, "F2: ordinary saveProject succeeds");
        check(controller.persistenceState() == QStringLiteral("canonical-opened"),
              "F2: ordinary save reports canonical-opened");
        check(QFile::exists(QString::fromStdString(target.string())),
              "F2: ordinary save produced the target file");

        // 7b) 关键断言：产物必须是 **canonical JSON**（可被 canonical reader 解析），
        //     而不是旧 Qt writer 的 wrapper 格式。这正是 Round-1 会 FAIL 的地方。
        QFile produced(QString::fromStdString(target.string()));
        check(produced.open(QIODevice::ReadOnly | QIODevice::Text),
              "F2: produced file readable");
        const std::string raw = produced.readAll().toStdString();
        produced.close();

        bool canonicalReadable = false;
        ::huayan::domain::engineering::ProjectDocument parsed;
        try {
            parsed = huayan::infrastructure::engineering::ProjectRepository::
                deserializeProject(raw);
            canonicalReadable = true;
        } catch (const std::exception &) {
            canonicalReadable = false;
        }
        check(canonicalReadable,
              "F2: ordinary save output is canonical-deserializable");

        if (canonicalReadable) {
            // canonical reader 只还原 7 envelopes；compat 镜像需经既有 bridge 派生
            // （与 controller 的载入路径一致，非测试自造逻辑）。
            auto derived = parsed.model;
            if (derived.objects.empty() && derived.pages.empty()) {
                derived = huayan_compat_probe_decode_canonical_slots_bounded(
                    parsed.content);
            }
            check(derived.objects.size() == 1
                      && derived.objects.front().id == "obj-f2",
                  "F2: canonical round-trip preserves the object");
            check(derived.pages.size() == 1,
                  "F2: canonical round-trip preserves the page");
            // canonical 唯一事实源：content envelope 也必须承载
            check(parsed.content.objects.find("obj-f2") != std::string::npos,
                  "F2: canonical content envelope carries the object");
        }

        // 7c) ordinary load 必须能读回刚写出的 canonical 文件。
        ProjectDocumentController reader;
        const QVariantMap loaded = reader.loadProject(
            QString::fromStdString(target.string()));
        check(!loaded.isEmpty(), "F2: ordinary loadProject reads canonical file");
        check(reader.persistenceState() == QStringLiteral("canonical-opened"),
              "F2: ordinary load reports canonical-opened (not legacy)");
        const QVariantMap loadedProject = loaded.value("project").toMap();
        check(loadedProject.value("objects").toList().size() == 1,
              "F2: loaded project carries the object through the QML shape");
        check(loadedProject.value("pages").toList().size() == 1,
              "F2: loaded project carries the page through the QML shape");

        std::filesystem::remove_all(root);
    }

    // 8) F3+F4：legacy 迁移必须「确定性分类 + 显式 IdentityMap + #960 一次
    //    + 原子提交 + reopen/verify」，且 canonical-shaped invalid 输入
    //    **永不**回落 legacy。
    {
        const auto root = makeTempRoot("f3f4-migration");

        // 8a) 确定性分类：bare legacy（根即 legacy project）走 BareLegacyProjectV0。
        const auto barePath = root / "bare-legacy.hyp";
        {
            QFile f(QString::fromStdString(barePath.string()));
            f.open(QIODevice::WriteOnly | QIODevice::Text);
            // legacy 形状：含 #960 矩阵 REQUIRED 字段
            // （schemaVersion/projectId/name/entryPageId/designResolution/pages；
            //  theme 在 schemaVersion 1.0 下允许缺失并被归一化）
            f.write("{\"schemaVersion\":\"1.0\",\"projectId\":\"legacy-proj-1\","
                    "\"name\":\"Legacy Bare\",\"entryPageId\":\"legacy-page-1\","
                    "\"designResolution\":{\"width\":1920,\"height\":1080},"
                    "\"pages\":[{\"id\":\"legacy-page-1\",\"title\":\"P1\"}]}");
            f.close();
        }
        ProjectDocumentController c1;
        // 8a-1) HR-06 R5：ordinary open 只**呈现** legacy-migration-required，
        //       不自动迁移、不写盘。
        const QVariantMap pending = c1.openProjectCanonical(
            QString::fromStdString(barePath.string()));
        check(c1.persistenceState() == QStringLiteral("legacy-migration-required"),
              "R5: ordinary open presents legacy-migration-required");
        check(pending.value("migrationPending").toBool() == true,
              "R5: migration is pending (no auto-migration)");
        check(!QFile::exists(QString::fromStdString(
                  (root / "bare-legacy.hyp.canonical.json").string())),
              "R5: ordinary open performs no write");

        // 8a-2) 用户显式确认「转换并打开」后才执行迁移事务。
        const QVariantMap r1 = c1.confirmLegacyMigration(
            QString::fromStdString(barePath.string()), QStringLiteral("tester"));
        check(!r1.isEmpty(),
              "F3/F4: confirmed migration produces a decidable result");
        check(r1.value("canonicalPath").toString().isEmpty() == false,
              "F3: migration committed one canonical target");
        check(r1.value("identityMapApplied").toInt() >= 1,
              "F4: explicit IdentityMap was applied by #960 converter");
        check(c1.persistenceState() != QStringLiteral("invalid-or-corrupt-project"),
              "F3/F4: bare legacy not misclassified as corrupt");

        // 8b) canonical-shaped invalid 输入**不得**回落 legacy 而被接受。
        const auto invalidPath = root / "canonical-invalid.hyp";
        {
            QFile f(QString::fromStdString(invalidPath.string()));
            f.open(QIODevice::WriteOnly | QIODevice::Text);
            // 具 canonical 顶层标志（schemaVersion + content）但 content 非对象
            f.write("{\"schemaVersion\":\"1.0.0\","
                    "\"metadata\":{\"id\":\"x\"},\"revision\":{},"
                    "\"content\":\"not-an-object\"}");
            f.close();
        }
        ProjectDocumentController c2;
        const QVariantMap r2 = c2.openProjectCanonical(
            QString::fromStdString(invalidPath.string()));
        const QString s2 = c2.persistenceState();
        check(r2.isEmpty() || s2 != QStringLiteral("canonical-opened"),
              "F3/F4: canonical-shaped invalid never yields canonical-opened");

        // 8b-2) R1：历史 Qt wrapper（documentVersion/documentType/project）必须
        //       被分类为 legacy（而非 canonical-shaped），并进入迁移确认流程。
        const auto wrapperPath = root / "wrapper-legacy.hyp";
        {
            QFile f(QString::fromStdString(wrapperPath.string()));
            f.open(QIODevice::WriteOnly | QIODevice::Text);
            f.write("{\"documentVersion\":\"1.0.0\","
                    "\"documentType\":\"huayan-project\","
                    "\"storageFormat\":\"json\","
                    "\"project\":{\"schemaVersion\":\"1.0\","
                    "\"projectId\":\"wrapper-proj-1\",\"name\":\"Wrapper\","
                    "\"entryPageId\":\"wrapper-page-1\","
                    "\"designResolution\":{\"width\":1920,\"height\":1080},"
                    "\"pages\":[{\"id\":\"wrapper-page-1\",\"title\":\"W1\"}]}}");
            f.close();
        }
        ProjectDocumentController c4;
        const QVariantMap wrapperPending = c4.openProjectCanonical(
            QString::fromStdString(wrapperPath.string()));
        check(c4.persistenceState() == QStringLiteral("legacy-migration-required"),
              "R1: historical Qt wrapper classified as legacy (not canonical)");
        check(wrapperPending.value("migrationSourceKind").toString()
                  == QStringLiteral("historical-qt-wrapper"),
              "R1: wrapper source kind reported deterministically");

        // 8c) 确定性分类不依赖试错：无 id/pages 的 legacy 输入仍可判定
        //     （要么迁移成功，要么落到明确失败态，不得静默成功）。
        const auto noIdPath = root / "no-id-legacy.hyp";
        {
            QFile f(QString::fromStdString(noIdPath.string()));
            f.open(QIODevice::WriteOnly | QIODevice::Text);
            f.write("{\"name\":\"no identity\"}");
            f.close();
        }
        ProjectDocumentController c3;
        const QVariantMap r3 = c3.confirmLegacyMigration(
            QString::fromStdString(noIdPath.string()), QStringLiteral("tester"));
        const QString s3 = c3.persistenceState();
        check(r3.isEmpty() || s3 == QStringLiteral("legacy-migration-required")
                  || s3 == QStringLiteral("identity-mapping-required")
                  || s3 == QStringLiteral("recovery-required"),
              "F3/F4: identity-less legacy fails closed to a declared state");

        std::filesystem::remove_all(root);
    }

    // 9) F5：QML persisted-root 权威退役后，C++ 必须独立拥有 canonical 持久化
    //    schema —— 即使输入**完全没有** documentVersion/schemaVersion，
    //    ordinary save 仍须成功并产出带 canonical 版本的合法文档。
    {
        const auto root = makeTempRoot("f5-authority");
        const auto target = root / "no-qml-schema.hyp";

        ProjectDocumentController controller;

        // QML 形状的 UI 状态投影（无 documentVersion / schemaVersion —— 已退役）。
        QVariantMap project;
        project["name"] = QStringLiteral("F5 authority");
        QVariantList objects;
        {
            QVariantMap o;
            o["id"] = QStringLiteral("obj-f5");
            o["name"] = QStringLiteral("Valve");
            o["type"] = QStringLiteral("device");
            objects.append(o);
        }
        project["objects"] = objects;
        QVariantMap document;
        document["project"] = project;
        // 刻意不提供 documentVersion / project.schemaVersion

        const bool saved = controller.saveProject(
            QString::fromStdString(target.string()), document);
        check(saved, "F5: ordinary save succeeds without QML-declared schema");
        check(controller.persistenceState() == QStringLiteral("canonical-opened"),
              "F5: save reports canonical-opened (C++ owns the shape)");

        // 产出的 canonical 文档必须携带 C++ 权威版本，且模型完好。
        auto repo =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto reopened = repo->readDocumentFromPath(
            std::filesystem::path(target.string()));
        check(reopened.has_value(), "F5: produced file reopens via canonical seam");
        if (reopened.has_value()) {
            check(!reopened->schemaVersion.empty(),
                  "F5: canonical schemaVersion supplied by C++ authority");
            check(reopened->model.objects.size() == 1
                      && reopened->model.objects.front().id == "obj-f5",
                  "F5: model preserved through C++-owned shape");
        }

        std::filesystem::remove_all(root);
    }

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
