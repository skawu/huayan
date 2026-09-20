// #983：canonical 加载链在真实 Qt 6.8 Kit 上的启动投影回归。
//
// 分工：
//   * `tst_canonical_load.cpp` 证明**加载分类**的机械契约（无 Qt）；
//   * 本测试证明 canonical 文档 → **Runtime Qt 派生视图**（QML/服务消费面）的投影
//     契约，并在应用壳可构造成立时校验启动状态（Running/Error/Welcome）。
//
// 应用壳（`HyRuntimeApp.qml`）在当前仓库 main 上存在**既存**的 QML 相对导入缺陷：
// `apps/runtime/qml/components/common/HyPageHeader.qml:4`
//   `import "../../../../common/qml/components/display"` → 解析为
//   `qrc:/common/qml/components/display`，而 `resources.qrc` 的别名是
//   `apps/common/qml/components/display`。该缺陷与 #983 无关（claim-time main 即存在），
// 因此本测试**不**静默跳过：它机械断言「壳加载失败只能由该既存原因导致」，并在
// 结论中显式输出 `SHELL-NOT-RUN(pre-existing)`；一旦出现其它原因即失败。

#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectview.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QSGRendererInterface>

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifndef HUAYAN_RUNTIME_FIXTURE_DIR
#error "HUAYAN_RUNTIME_FIXTURE_DIR must be defined by the build"
#endif

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const std::string& description)
{
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cout << "FAIL: " << description << "\n";
    } else {
        std::cout << "ok  : " << description << "\n";
    }
}

std::filesystem::path fixture(const std::string& name)
{
    return std::filesystem::path(HUAYAN_RUNTIME_FIXTURE_DIR) / name;
}

/// 既存在（#983 之前）的 qrc 相对导入缺陷指纹。
const char* kKnownPreExistingShellBlocker = "../../../../common/qml/components/display";

struct ShellAttempt {
    bool created = false;
    int appState = -1;
    QString errorMessage;
    std::vector<QString> warnings;
};

/// 与 production main.cpp 相同方式装配启动上下文并加载真实应用壳。
ShellAttempt startRuntimeApp(const huayan::runtime::RuntimeProjectLoadResult* load)
{
    ShellAttempt attempt;
    QQmlApplicationEngine engine;
    // 与 production 一致：QML 由编译进二进制的 qrc 资源提供。
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &engine,
                     [&attempt](const QList<QQmlError>& warnings) {
                         for (const QQmlError& warning : warnings) {
                             attempt.warnings.push_back(warning.toString());
                         }
                     });

    QVariantMap view;
    QString state = QStringLiteral("no-project-requested");
    QString message;
    QString detail;
    if (load != nullptr) {
        state = QString::fromUtf8(huayan::runtime::runtimeProjectLoadStateToken(load->state));
        message = QString::fromUtf8(huayan::runtime::runtimeProjectPrimaryMessage(load->state));
        detail = QString::fromStdString(load->detail);
        if (load->ok()) {
            view = huayan::runtime::runtimeProjectView(load->document);
        }
    }
    engine.rootContext()->setContextProperty("projectDocument", view);
    engine.rootContext()->setContextProperty("runtimeProjectDocument", view);
    engine.rootContext()->setContextProperty("runtimeProjectLoadState", state);
    engine.rootContext()->setContextProperty("runtimeProjectLoadMessage", message);
    engine.rootContext()->setContextProperty("runtimeProjectLoadDetail", detail);

    engine.load(QUrl(QStringLiteral("qrc:/apps/runtime/qml/app/HyRuntimeApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        return attempt;
    }
    attempt.created = true;
    QObject* root = engine.rootObjects().constFirst();
    attempt.appState = root->property("appState").toInt();
    attempt.errorMessage = root->property("errorMessage").toString();
    return attempt;
}

/// 壳加载失败时的机械归因：只允许由既存 qrc 相对导入缺陷导致。
void checkShellBlockerIsPreExistingOnly(const ShellAttempt& attempt, const std::string& caseName)
{
    bool knownBlockerSeen = false;
    bool unknownBlockerSeen = false;
    for (const QString& warning : attempt.warnings) {
        if (warning.contains(QString::fromUtf8(kKnownPreExistingShellBlocker))) {
            knownBlockerSeen = true;
            continue;   // 该行即既存根因（其后的 “Type ... unavailable” 只是级联）
        }
        // 级联消息（“Type X unavailable”）不算独立阻断；只有新的解析/语法根因才失败。
        if (warning.contains(QStringLiteral("no such directory"))
            || warning.contains(QStringLiteral("Syntax error"))
            || warning.contains(QStringLiteral("is not a type"))) {
            unknownBlockerSeen = true;
        }
    }
    check(knownBlockerSeen, caseName + ": known pre-existing qrc import defect reproduced");
    check(!unknownBlockerSeen, caseName + ": no other QML blocker introduced by #983");
}

void canonicalViewCase(const huayan::runtime::RuntimeProjectLoadResult& load)
{
    const QVariantMap view = huayan::runtime::runtimeProjectView(load.document);
    check(view.value(QStringLiteral("viewAuthority")).toString()
              == QString::fromUtf8(huayan::runtime::runtimeProjectViewAuthorityToken()),
          "view/canonical: derived view declares canonical authority");
    check(view.value(QStringLiteral("projectId")).toString()
              == QStringLiteral("5f0f2b1e-0f6a-4a3f-9f18-8a5c1b2d3e4f"),
          "view/canonical: projectId from canonical metadata.id");
    check(view.value(QStringLiteral("name")).toString()
              == QStringLiteral("Fictional Runtime Fixture Project"),
          "view/canonical: name from canonical metadata.name");
    check(view.value(QStringLiteral("entryPageId")).toString()
              == QStringLiteral("page-fictional-overview"),
          "view/canonical: entryPageId from content.presentation");
    check(view.value(QStringLiteral("designResolution")).toMap()
              .value(QStringLiteral("width")).toInt() == 1280,
          "view/canonical: designResolution from content.presentation");
    const QVariantList pages = view.value(QStringLiteral("pages")).toList();
    check(pages.size() == 1, "view/canonical: canonical pages projected");
    if (!pages.isEmpty()) {
        const QVariantMap page = pages.first().toMap();
        check(page.value(QStringLiteral("id")).toString() == QStringLiteral("page-fictional-overview"),
              "view/canonical: page id projected");
        check(page.value(QStringLiteral("items")).toList().size() == 1,
              "view/canonical: page items (geometry/properties) preserved from canonical slot");
    }
    check(view.value(QStringLiteral("tags")).toList().size() == 1,
          "view/canonical: tags projected from content.data");
    check(view.value(QStringLiteral("alarmRules")).toList().size() == 1,
          "view/canonical: alarm rules projected from content.monitoring");
}

void legacyRefusalCase(const huayan::runtime::RuntimeProjectLoadResult& load)
{
    // 即便有人强行投影，legacy 输入也不会产出任何可运行工程事实。
    const QVariantMap view = huayan::runtime::runtimeProjectView(load.document);
    check(view.value(QStringLiteral("pages")).toList().isEmpty(),
          "view/legacy: no pages materialise from legacy input");
    check(view.value(QStringLiteral("tags")).toList().isEmpty(),
          "view/legacy: no tags materialise from legacy input");
    check(view.value(QStringLiteral("alarmRules")).toList().isEmpty(),
          "view/legacy: no alarm rules materialise from legacy input");
    check(load.document.metadata.id.value.empty(),
          "view/legacy: no canonical identity materialised");
}

}  // namespace

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);

    std::cout << "== #983 Runtime canonical startup projection (Qt 6.8 shell) ==\n";

    const auto canonical = huayan::runtime::loadRuntimeProjectFromCanonicalPath(
        fixture("canonical-valid.json"));
    check(canonical.ok(), "load/canonical: production loader accepts canonical fixture");
    canonicalViewCase(canonical);

    const auto legacy = huayan::runtime::loadRuntimeProjectFromCanonicalPath(
        fixture("legacy-bare.json"));
    check(!legacy.ok(), "load/legacy: production loader refuses legacy input");
    legacyRefusalCase(legacy);

    const auto unsupported = huayan::runtime::loadRuntimeProjectFromCanonicalPath(
        fixture("canonical-unsupported-version.json"));
    check(!unsupported.ok(), "load/unsupported: production loader refuses unsupported version");

    // ── 应用壳启动状态（若壳可构造）────────────────────────────────────────
    const ShellAttempt canonicalShell = startRuntimeApp(&canonical);
    if (canonicalShell.created) {
        check(canonicalShell.appState == 2, "shell/canonical: app shell enters Running (state=2)");
        check(canonicalShell.errorMessage.isEmpty(),
              "shell/canonical: no error message in Running state");
    } else {
        checkShellBlockerIsPreExistingOnly(canonicalShell, "shell/canonical");
        std::cout << "SHELL-NOT-RUN(pre-existing): canonical startup-state assertion blocked by "
                  << kKnownPreExistingShellBlocker << "\n";
    }

    const ShellAttempt legacyShell = startRuntimeApp(&legacy);
    if (legacyShell.created) {
        check(legacyShell.appState == 3, "shell/legacy: app shell enters Error (state=3)");
        check(!legacyShell.errorMessage.isEmpty(), "shell/legacy: error UI message present");
    } else {
        checkShellBlockerIsPreExistingOnly(legacyShell, "shell/legacy");
        std::cout << "SHELL-NOT-RUN(pre-existing): legacy startup-state assertion blocked\n";
    }

    const ShellAttempt welcomeShell = startRuntimeApp(nullptr);
    if (welcomeShell.created) {
        check(welcomeShell.appState == 0, "shell/no-project: app shell keeps Welcome (state=0)");
    } else {
        checkShellBlockerIsPreExistingOnly(welcomeShell, "shell/no-project");
    }

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    if (g_failures != 0) {
        std::cout << "RESULT: FAILED\n";
        return 1;
    }
    std::cout << "RESULT: PASSED\n";
    return 0;
}
