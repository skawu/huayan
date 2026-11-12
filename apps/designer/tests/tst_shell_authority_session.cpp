// TD-05 / #2717：Designer 单一生产壳 Authority + 文档会话/仓库生命周期回归。
//
// 本文件对应 #2717 的验收条款（只读断言，不改产品行为）：
//   1. **一个可发现的生产 Designer QML Authority**：生产入口只加载 HyDesignerApp.qml，
//      且 HyDesignerApp.qml 直接实例化 DesignerShell.HyDesignerShell；
//   2. **原型/参考面被显式分类、不可被误认为生产**：HyDesignerWindow.qml
//      （legacy-reference）与 HyPrototypeReviewApp.qml / prototype_review_main.cpp
//      （prototype-review）必须携带分类标记，且不得被生产入口加载；
//   3. **文档会话/仓库生命周期稳定**：注入 repository 后，反复执行 ordinary controller
//      调用不得重建/替换会话仓库（`ensureService()` 幂等）；
//   4. **baseRevision / 乐观锁 / 会话所有权不被 ordinary 调用重置**：陈旧 base revision
//      在普通调用之后仍必须被拒（PROJECT_VERSION_CONFLICT），且当前 revision 仍可提交。
//
// 说明：#2717 已澄清"ProjectDocumentController 每次调用都重建 repository"的旧说法
// 在当前 main 上不成立（`ensureService()` 在 `m_repository` 已存在时直接返回），
// 因此这里**不做**任何虚构的"重建修复"，只把既有事实固化为可执行证据。

#include "projectdocumentcontroller.h"

#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

#ifndef HUAYAN_REPO_ROOT
#error "HUAYAN_REPO_ROOT must be defined to the repository root (see apps/designer/tests/CMakeLists.txt)"
#endif

namespace {

int g_failures = 0;

void check(bool cond, const std::string &what)
{
    if (cond) {
        std::cout << "  [PASS] " << what << std::endl;
    } else {
        std::cout << "  [FAIL] " << what << std::endl;
        ++g_failures;
    }
}

std::filesystem::path repoFile(const char *relative)
{
    return std::filesystem::path(HUAYAN_REPO_ROOT) / relative;
}

std::string readAll(const std::filesystem::path &p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) {
        std::cout << "  [FAIL] cannot read " << p.string() << "\n";
        ++g_failures;
        return std::string();
    }
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

bool contains(const std::string &haystack, const char *needle)
{
    return haystack.find(needle) != std::string::npos;
}

std::filesystem::path makeRoot(const char *tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-2717-") + tag);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

}  // namespace

int main()
{
    std::cout << "== #2717 Designer shell authority + document session lifetime =="
              << std::endl;

    // ── 第 1 部分：单一生产 QML Authority（机械可复现） ────────────────────────
    // #2293 把 Designer 入口由 `src/designer_entry.cpp` 改名为 `src/main.cpp`。
    // 为避免"改名即弄坏契约"，入口源文件按**构建真值**解析：在 Designer 产品目标
    // 声明所在的 CMakeLists 里取 `qt_add_executable(HuayanDesigner …)` 源列表的首个
    // `.cpp` ⇒ 断言永远针对**构建实际编译的那个入口文件**（而非硬编码路径）。
    //
    // 解析位置按当前 CMake 分层顺序探测：产品目标已下沉到 apps/designer/src/，
    // 顶层 CMakeLists 只做编排；两处都查，源路径相对"声明它的那个目录"解析。
    std::string entryFullPath;
    {
        const std::string marker = "qt_add_executable(HuayanDesigner";
        const std::pair<const char *, const char *> candidates[] = {
            {"apps/designer/CMakeLists.txt", "apps/designer/"},
            {"apps/designer/src/CMakeLists.txt", "apps/designer/src/"},
        };
        for (const auto &candidate : candidates) {
            const std::string designerCMake = readAll(repoFile(candidate.first));
            const std::size_t targetPos = designerCMake.find(marker);
            if (targetPos == std::string::npos) {
                continue;
            }
            const std::size_t listEnd = designerCMake.find(')', targetPos);
            const std::string sourceList = designerCMake.substr(
                targetPos, listEnd == std::string::npos ? std::string::npos
                                                        : listEnd - targetPos);
            const std::size_t cppPos = sourceList.find(".cpp");
            if (cppPos == std::string::npos) {
                continue;
            }
            const std::size_t lineStart = sourceList.rfind('\n', cppPos);
            const std::size_t begin = (lineStart == std::string::npos) ? 0 : lineStart + 1;
            std::string entryPath = sourceList.substr(begin, cppPos + 4 - begin);
            while (!entryPath.empty()
                   && (entryPath.front() == ' ' || entryPath.front() == '\r')) {
                entryPath.erase(entryPath.begin());
            }
            while (!entryPath.empty()
                   && (entryPath.back() == ' ' || entryPath.back() == '\r')) {
                entryPath.pop_back();
            }
            if (!entryPath.empty()) {
                entryFullPath = std::string(candidate.second) + entryPath;
                break;
            }
        }
    }
    check(!entryFullPath.empty(), "the Designer entry source is declared by the build");
    const std::string entry =
        entryFullPath.empty() ? std::string() : readAll(repoFile(entryFullPath.c_str()));
    check(contains(entry, "qrc:/apps/designer/qml/app/HyDesignerApp.qml"),
          "production entry loads HyDesignerApp.qml");
    check(contains(entry, "PRODUCTION QML AUTHORITY"),
          "production entry declares its single PRODUCTION QML AUTHORITY");
    check(!contains(entry, "qrc:/apps/designer/qml/app/HyDesignerWindow.qml"),
          "legacy HyDesignerWindow.qml is not a production entry target");
    check(!contains(entry, "qrc:/apps/designer/qml/app/HyPrototypeReviewApp.qml"),
          "prototype review app is not a production entry target");

    const std::string appShell =
        readAll(repoFile("apps/designer/qml/app/HyDesignerApp.qml"));
    check(contains(appShell, "DesignerShell.HyDesignerShell"),
          "HyDesignerApp instantiates the canonical DesignerShell.HyDesignerShell");
    check(!contains(appShell, "HyDesignerWindow"),
          "canonical shell does not fall back to the legacy window");

    // ── 第 2 部分：原型/参考面显式分类（不可被误认为生产） ────────────────────
    check(contains(readAll(repoFile("apps/designer/qml/app/HyDesignerWindow.qml")),
                   "CLASSIFICATION: legacy-reference / non-production"),
          "HyDesignerWindow.qml carries explicit legacy-reference classification");
    check(contains(readAll(repoFile("apps/designer/qml/app/HyPrototypeReviewApp.qml")),
                   "CLASSIFICATION: prototype-review / non-production"),
          "HyPrototypeReviewApp.qml carries explicit prototype-review classification");
    check(contains(readAll(repoFile("apps/designer/src/prototype_review_main.cpp")),
                   "CLASSIFICATION: prototype-review / non-production"),
          "prototype_review_main.cpp carries explicit prototype-review classification");

    // ── 第 3/4 部分：文档会话/仓库生命周期 + 乐观锁不被 ordinary 调用重置 ─────
    const auto root = makeRoot("session-lifetime");
    auto repository = std::make_shared<
        huayan::infrastructure::engineering::ProjectRepository>(root);

    ProjectDocumentController controller;
    controller.setRepositoryForTesting(repository);

    const QVariantMap created = controller.createProject(
        QStringLiteral("SessionProbe"),
        QStringLiteral("document session lifetime probe"),
        QStringLiteral("hr03-regression"));
    check(!created.isEmpty(), "createProject commits through the injected repository");
    const QString projectId = created.value(QStringLiteral("projectId")).toString();
    check(!projectId.isEmpty(), "created project exposes a non-empty projectId");

    if (!projectId.isEmpty()) {
        const std::string key = projectId.toStdString();

        // 会话权威的乐观锁起点（直接向注入仓库读回，不依赖 UI 侧缓存）。
        const auto doc0 = repository->getProject(key);
        check(doc0.has_value(), "injected repository resolves the session project");
        const int64_t base0 = doc0.has_value() ? doc0->revision.sequence : 0;

        const QVariantMap first = controller.updateProjectModel(
            projectId, QVariantMap{}, static_cast<int>(base0),
            QStringLiteral("hr03-regression"), QStringLiteral("first commit"));
        check(!first.isEmpty(), "first optimistic update commits on the session authority");
        check(first.value(QStringLiteral("revision")).toInt()
                  == static_cast<int>(base0) + 1,
              "committed revision advances by exactly one");

        // ordinary controller 调用反复执行（每次内部都会走 ensureService()）。
        for (int round = 0; round < 5; ++round) {
            controller.listProjects();
            controller.getProject(projectId);
            controller.validateProject(projectId);
            controller.componentMetadataCatalog();
            controller.listAssets();
        }

        // ③ 会话/仓库身份未被重置：注入的 repository 仍是会话权威。
        check(repository->listProjects().size() == 1,
              "injected repository instance remains the session authority");
        check(controller.listProjects().size() == 1,
              "document session survives repeated ordinary calls");
        check(!controller.getProject(projectId).isEmpty(),
              "session project is still resolvable after repeated ordinary calls");

        // ⑤ 乐观锁未被重置/消费：陈旧 base revision 仍必须被拒。
        const QVariantMap stale = controller.updateProjectModel(
            projectId, QVariantMap{}, static_cast<int>(base0),
            QStringLiteral("hr03-regression"),
            QStringLiteral("stale base revision after ordinary calls"));
        check(stale.isEmpty(),
              "stale base revision is still rejected after ordinary calls");
        check(controller.lastError().contains(
                  QStringLiteral("PROJECT_VERSION_CONFLICT")),
              "rejection surfaces the canonical optimistic-lock error");

        // 且当前 revision 仍可提交 ⇒ 会话所有权/修订序列未被重置。
        const auto docNow = repository->getProject(key);
        const int64_t current = docNow.has_value() ? docNow->revision.sequence : 0;
        const QVariantMap second = controller.updateProjectModel(
            projectId, QVariantMap{}, static_cast<int>(current),
            QStringLiteral("hr03-regression"), QStringLiteral("second commit"));
        check(!second.isEmpty(), "current base revision is still accepted");
        check(second.value(QStringLiteral("revision")).toInt()
                  == static_cast<int>(current) + 1,
              "session-owned revision sequence continues without reset");
    }

    // ── 第 5 部分：#1177 基础组态缺陷回归：新建空白工程 + 首放图元 经权威 保存→重开 ──
    // 直接证明：新建空白工程后首个放入的图元必须进入工程权威、可保存、并在独立进程重开后恢复；
    // 且陈旧修订投影被拒（fail-closed），不会静默丢数据。
    {
        const auto nfRoot = makeRoot("newblank-first-widget");

        // 场景一：无编辑会话（新建工程默认路径）——整份文档保存→重开。
        const QVariantMap created2 = controller.createProject(
            QStringLiteral("NF1"), QStringLiteral("new blank first widget"),
            QStringLiteral("hr03-regression"));
        const QString pid1 = created2.value(QStringLiteral("projectId")).toString();
        check(!pid1.isEmpty(), "NF1: createProject yields a projectId");

        QVariantMap doc1;
        QVariantMap proj1;
        proj1.insert(QStringLiteral("projectId"), pid1);
        proj1.insert(QStringLiteral("name"), QStringLiteral("NF1"));
        QVariantList pages1;
        QVariantMap page1;
        page1.insert(QStringLiteral("id"), QStringLiteral("page-1"));
        page1.insert(QStringLiteral("title"), QStringLiteral("Overview"));
        QVariantList items1;
        QVariantMap w1;
        w1.insert(QStringLiteral("id"), QStringLiteral("w1"));
        w1.insert(QStringLiteral("type"), QStringLiteral("button"));
        QVariantMap w1p;
        w1p.insert(QStringLiteral("text"), QStringLiteral("first widget"));
        w1.insert(QStringLiteral("properties"), w1p);
        items1.append(w1);
        page1.insert(QStringLiteral("items"), items1);
        pages1.append(page1);
        proj1.insert(QStringLiteral("pages"), pages1);
        doc1.insert(QStringLiteral("project"), proj1);

        const QString nfPath = QString::fromStdString((nfRoot / "nf1.hy").string());
        check(controller.saveProject(nfPath, doc1),
              "NF1: first widget on a brand-new page saves through canonical seam");
        ProjectDocumentController reopened1;
        const QVariantMap back1 = reopened1.openProjectCanonical(nfPath);
        check(reopened1.persistenceState() == QStringLiteral("canonical-opened"),
              "NF1: reopen after save stays canonical");
        const QVariantList backPages1 =
            back1.value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList();
        check(backPages1.size() == 1, "NF1: exactly one page restored");
        if (backPages1.size() == 1) {
            const QVariantList backItems1 =
                backPages1.at(0).toMap().value(QStringLiteral("items")).toList();
            check(backItems1.size() == 1
                      && backItems1.at(0).toMap().value(QStringLiteral("id")).toString()
                         == QStringLiteral("w1"),
                  "NF1: first widget survives roundtrip (no silent loss)");
        }

        // 场景二：编辑会话路径——首放图元经 syncEditingPageItems 进入已播种的 page-1。
        const QVariantMap created3 = controller.createProject(
            QStringLiteral("NF2"), QStringLiteral("editing session first insert"),
            QStringLiteral("hr03-regression"));
        const QString pid2 = created3.value(QStringLiteral("projectId")).toString();
        QVariantMap seedDoc;
        QVariantMap seedProj;
        seedProj.insert(QStringLiteral("projectId"), pid2);
        seedProj.insert(QStringLiteral("name"), QStringLiteral("NF2"));
        QVariantList seedPages;
        QVariantMap seedPage;
        seedPage.insert(QStringLiteral("id"), QStringLiteral("page-1"));
        seedPage.insert(QStringLiteral("title"), QStringLiteral("Overview"));
        seedPage.insert(QStringLiteral("items"), QVariantList());
        seedPages.append(seedPage);
        seedProj.insert(QStringLiteral("pages"), seedPages);
        seedDoc.insert(QStringLiteral("project"), seedProj);
        check(controller.beginEditing(seedDoc),
              "NF2: beginEditing seeds empty page-1 in authority");
        QVariantList insertItems;
        QVariantMap w2;
        w2.insert(QStringLiteral("id"), QStringLiteral("w2"));
        w2.insert(QStringLiteral("type"), QStringLiteral("chart"));
        insertItems.append(w2);
        const int rev2 = controller.editingRevision();
        check(controller.syncEditingPageItems(QStringLiteral("page-1"), insertItems, rev2),
              "NF2: first widget sync into seeded page-1 is accepted (no silent drop)");
        const QString nfPath2 = QString::fromStdString((nfRoot / "nf2.hy").string());
        check(controller.saveEditingProject(nfPath2), "NF2: editing-project save commits");
        ProjectDocumentController reopened2;
        const QVariantMap back2 = reopened2.openProjectCanonical(nfPath2);
        const QVariantList backPages2 =
            back2.value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList();
        check(backPages2.size() == 1, "NF2: page-1 restored");
        if (backPages2.size() == 1) {
            const QVariantList backItems2 =
                backPages2.at(0).toMap().value(QStringLiteral("items")).toList();
            check(backItems2.size() == 1
                      && backItems2.at(0).toMap().value(QStringLiteral("id")).toString()
                         == QStringLiteral("w2"),
                  "NF2: first inserted widget survives roundtrip");
        }

        // 场景三：陈旧修订投影被拒（不得用旧画布覆盖权威），且不会静默丢数据。
        const int staleRev = controller.editingRevision() - 1;
        check(!controller.syncEditingPageItems(
                  QStringLiteral("page-1"), insertItems, staleRev),
              "NF3: stale-revision projection is rejected (fail-closed)");
        check(!controller.lastError().isEmpty(),
              "NF3: stale rejection surfaces an error (no silent success)");

        std::filesystem::remove_all(nfRoot);
    }

    std::cout << (g_failures == 0 ? "== ALL PASS ==\n"
                                  : "== FAILURES: " + std::to_string(g_failures)
                                        + " ==\n");
    return g_failures == 0 ? 0 : 1;
}
