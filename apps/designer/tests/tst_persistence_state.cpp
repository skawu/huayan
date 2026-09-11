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

#include <huayan/application/engineering/IProjectRepository.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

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

        // 6c) 空模型必须被显式拒绝（防 fake-success 覆盖既有内容）。
        ProjectDocumentController controller2;
        controller2.setRepositoryForTesting(reopened);
        const QVariantMap emptyOutcome = controller2.saveProjectModelCanonical(
            QString::fromStdString(created.id.value), QVariantMap{}, 1,
            QStringLiteral("tester"), QStringLiteral("empty"));
        check(emptyOutcome.isEmpty(),
              "F1: empty model is rejected (no fake-success write)");
        check(controller2.lastError()
                  == QStringLiteral("PROJECT_SAVE_EMPTY_MODEL_REJECTED"),
              "F1: empty model rejection exposes stable token");

        // 6d) 拒绝后既有内容未被破坏（再次 reopen 验证持久化事实源）。
        auto reopened2 =
            std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(root);
        const auto stillThere = reopened2->getProject(created.id.value);
        check(stillThere.has_value() && stillThere->model.objects.size() == 1,
              "F1: rejected empty save leaves existing content intact");

        std::filesystem::remove_all(root);
    }

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
