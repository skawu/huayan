// #1222 Round-5 生产级回归（Owner review 5193175002 强制要求）。
//
// 这些不变量此前只被 Controller 级 e7/e8 覆盖，而真实缺陷发生在
// **JS/QML 会话路径**上。本文件加载真实 `HyDesignerWindow.qml`（经
// HySessionContaminationDriver.qml），经真实 QML 函数驱动
// open / New Project / build，因此能捕获 P0-A / P0-B / P0-C 三类状态污染。
//
// 断言（对应 review 第 37-40 行）：
//   1. open A -> New B -> build B：A 的 id/content/data/monitoring 不存活；
//   2. open A -> open B -> build B：B 的 owning-domain 事实存活且 A 不出现；
//   3. ordinary canonical open 安装 theme 与完整会话投影，且不弹 New Project 对话框。

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QString>
#include <QVariant>
#include <QVariantMap>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

#include "projectdocumentcontroller.h"

#ifndef DS_DESIGNER_TESTS_DIR
#error "DS_DESIGNER_TESTS_DIR must be defined"
#endif

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    std::cout << (cond ? "  [PASS] " : "  [FAIL] ") << what << "\n";
    std::cout.flush();
    if (!cond) ++g_failures;
}

void note(const std::string& what)
{
    std::cout << "== " << what << "\n";
    std::cout.flush();
}

std::filesystem::path makeRoot(const char* tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-1222-session-") + tag);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

void writeText(const std::filesystem::path& p, const std::string& s)
{
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(s.data(), static_cast<std::streamsize>(s.size()));
}

/// 构造一个身份与 owning-domain 事实都唯一的 canonical 工程文件。
void writeCanonicalProject(const std::filesystem::path& target,
                           const std::string& id,
                           const std::string& name,
                           const std::string& marker,
                           int themeIndex)
{
    const std::string json =
        "{\"schemaVersion\":\"1.0.0\","
        "\"metadata\":{\"id\":\"" + id + "\",\"name\":\"" + name + "\"},"
        "\"revision\":{\"revisionId\":\"aaaaaaaa-0000-4000-8000-000000000001\","
        "\"sequence\":0,\"committedAt\":\"2023-11-14T22:13:20Z\","
        "\"committedBy\":\"test\",\"changeSummary\":\"session fixture\"},"
        "\"content\":{"
        "\"objects\":{\"objects\":[]},"
        "\"data\":{\"dataSources\":[{\"id\":\"" + marker + "-ds\"}]},"
        "\"presentation\":{\"pages\":[{\"id\":\"page-A\",\"title\":\"" + name
        + "\",\"items\":[{\"id\":\"w1\",\"type\":\"Indicator\","
        "\"geometry\":{\"x\":1,\"y\":2,\"w\":30,\"h\":20}}]}],"
        "\"entryPageId\":\"page-A\","
        "\"designResolution\":{\"width\":1920,\"height\":1080},"
        "\"theme\":{\"designerThemeIndex\":" + std::to_string(themeIndex) + "}},"
        "\"monitoring\":{\"alarmRules\":[{\"id\":\"" + marker + "-alarm\"}]}"
        "}}";
    writeText(target, json);
}

}  // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << "== #1222 Round-5 production session-contamination regressions ==\n";

    const auto root = makeRoot("main");
    const auto pathA = root / "projectA.json";
    const auto pathB = root / "projectB.json";
    writeCanonicalProject(pathA,
                          "11111111-1111-4111-8111-111111111111",
                          "AlphaProject", "AAA", 3);
    writeCanonicalProject(pathB,
                          "22222222-2222-4222-8222-222222222222",
                          "BetaProject", "BBB", 5);

    QQmlEngine engine;
    QQmlComponent component(
        &engine,
        QUrl::fromLocalFile(QStringLiteral(DS_DESIGNER_TESTS_DIR
                                          "/HySessionContaminationDriver.qml")));
    std::unique_ptr<QObject> driver(component.create());
    if (!driver) {
        std::cout << "  [FAIL] unable to instantiate HySessionContaminationDriver.qml\n";
        for (const auto& e : component.errors())
            std::cout << "    " << e.toString().toStdString() << "\n";
        std::cout << "FAILURES: 1\n";
        return 1;
    }
    // 真实契约断言（TD-16 / #2719）：旧实现为恒真占位断言 —— 即使 QML 侧产生
    // 加载/绑定错误也恒 PASS（假绿）。这里断言真实装配结果：组件无 QML 错误。
    check(component.errors().isEmpty(),
          "real HyDesignerWindow.qml instantiates via driver without QML errors");

    auto strProp = [&](const char* n) { return driver->property(n).toString(); };
    auto jsError = [&]() { return driver->property("obsError").toString(); };
    auto intProp = [&](const char* n) { return driver->property(n).toInt(); };
    auto boolProp = [&](const char* n) { return driver->property(n).toBool(); };

    // 用**真实** Controller 的 canonical gate 产出的文档投影（含 project wrapper、
    // canonicalContent、pages、theme），再交给 QML 生产安装器 —— 这与真实
    // ordinary open 的输入完全同源。
    ProjectDocumentController controller;
    auto loadCanonical = [&](const std::filesystem::path& p) -> QVariantMap {
        const QVariantMap doc = controller.openProjectCanonical(
            QString::fromStdString(p.string()));
        return doc;
    };

    /// 走真实生产安装器安装一个 canonical 会话。
    auto openPath = [&](const std::filesystem::path& p) {
        const QVariantMap doc = loadCanonical(p);
        const bool opened = !doc.isEmpty() && doc.value(QStringLiteral("persistenceState")).toString()
            == QStringLiteral("canonical-opened");
        check(opened, "fixture opens through strict canonical authority: " + p.filename().string());
        if (!opened) return;
        QMetaObject::invokeMethod(
            driver.get(), "installCanonical", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant(QString::fromStdString(p.string()))),
            Q_ARG(QVariant, QVariant(doc)));
    };
    auto newProject = [&](const QString& name) {
        QMetaObject::invokeMethod(
            driver.get(), "newProject", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant(name)));
    };
    auto buildDocument = [&]() {
        QMetaObject::invokeMethod(driver.get(), "buildDocument", Qt::DirectConnection);
        return strProp("obsBuiltDocJson");
    };
    auto clearSession = [&]() {
        QMetaObject::invokeMethod(driver.get(), "clearSession", Qt::DirectConnection);
    };
    auto projectModelJson = [&]() {
        QMetaObject::invokeMethod(driver.get(), "projectModel", Qt::DirectConnection);
        return strProp("obsProjectModelJson");
    };

    // ── 场景 1：open A -> New B -> build B ──
    note("scenario 1: open A -> New Project B -> build B");
    openPath(pathA);
    check(strProp("obsProjectId") == QStringLiteral("11111111-1111-4111-8111-111111111111"),
          "s1: A opened, A identity installed");
    check(!boolProp("obsCanonicalCacheEmpty"),
          "s1: A canonicalContentCache installed");

    newProject(QStringLiteral("BetaProject"));
    check(strProp("obsProjectId").isEmpty(),
          "s1(P0-A): New Project cleared currentProjectId (no A identity)");
    check(boolProp("obsCanonicalCacheEmpty"),
          "s1(P0-A): New Project cleared canonicalContentCache (no A content)");
    check(boolProp("obsDocumentEmpty"),
          "s1(P0-A): New Project cleared currentProjectDocument (no A facts)");
    check(!projectModelJson().contains(QStringLiteral("AAA")),
          "s1(P0-A): UI projection after New carries no A owning-domain facts");

    const QString docB = buildDocument();
    check(!docB.contains(QStringLiteral("AAA")),
          "s1(P0-A): built B doc carries no A owning-domain facts");
    check(!docB.contains(QStringLiteral("11111111-1111-4111-8111-111111111111")),
          "s1(P0-A): built B doc carries no A project id");

    // ── 场景 2：open A -> open B -> build B ──
    note("scenario 2: open A -> open B -> build B");
    const auto pathC = root / "gamma.json";
    const auto pathD = root / "delta.json";
    writeCanonicalProject(pathC,
                          "33333333-3333-4333-8333-333333333333",
                          "GammaProject", "CCC", 3);
    writeCanonicalProject(pathD,
                          "44444444-4444-4444-8444-444444444444",
                          "DeltaProject", "DDD", 5);

    openPath(pathC);
    check(strProp("obsProjectId") == QStringLiteral("33333333-3333-4333-8333-333333333333"),
          "s2: A(Gamma) opened");
    check(projectModelJson().contains(QStringLiteral("CCC")),
          "s2: A owning-domain facts present in UI projection while A is current");

    openPath(pathD);
    check(strProp("obsProjectId") == QStringLiteral("44444444-4444-4444-8444-444444444444"),
          "s2: B(Delta) identity installed");
    check(projectModelJson().contains(QStringLiteral("DDD")),
          "s2(P0-B): B owning-domain facts survive switch in UI projection");
    check(!projectModelJson().contains(QStringLiteral("CCC")),
          "s2(P0-B): A owning-domain facts do not leak into B projection");
    const QString docD = buildDocument();
    check(!docD.contains(QStringLiteral("CCC")),
          "s2(P0-B): A owning-domain facts do not leak into B document");

    // ── 场景 3：ordinary canonical open 会话投影完整（含 theme）──
    note("scenario 3: ordinary open installs full canonical session (incl. theme)");
    const auto pathE = root / "epsilon.json";
    writeCanonicalProject(pathE,
                          "55555555-5555-4555-8555-555555555555",
                          "EpsilonProject", "EEE", 6);

    openPath(pathE);
    check(strProp("obsProjectId") == QStringLiteral("55555555-5555-4555-8555-555555555555"),
          "s3: ordinary open installed E identity");
    check(!strProp("obsProjectFile").isEmpty(),
          "s3: ordinary open installed a session file path");
    check(!boolProp("obsCanonicalCacheEmpty"),
          "s3: ordinary open installed canonical cache");
    check(intProp("obsThemeIndex") == 6,
          "s3(P0-C): ordinary open installs theme from canonical presentation (==6)");
    check(projectModelJson().contains(QStringLiteral("EEE")),
          "s3(P0-B): newly opened project facts present (not lost on first open)");
    check(!projectModelJson().contains(QStringLiteral("DDD")),
          "s3(P0-B): previous project facts do not leak into newly opened project");

    // ── 场景 4：纯清除无对话框副作用（P0-C）──
    note("scenario 4: pure session clear has no dialog side effect");
    clearSession();
    check(!boolProp("obsNewProjectDialogOpened"),
          "s4(P0-C): clearProjectSession does not open New Project dialog");
    check(boolProp("obsDocumentEmpty") && boolProp("obsCanonicalCacheEmpty")
              && strProp("obsProjectId").isEmpty(),
          "s4(P0-C): pure clear resets all canonical session authority");

    // JS 内部异常不得被静默吞掉并伪装成通过。
    check(jsError().isEmpty(),
          "no uncaught JS error during production-path scenarios");

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::filesystem::remove_all(root);
    return g_failures == 0 ? 0 : 1;
}
