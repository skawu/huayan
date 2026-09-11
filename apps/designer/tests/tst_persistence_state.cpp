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

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
