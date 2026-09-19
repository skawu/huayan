// #983：Runtime canonical 工程加载链的确定性回归。
//
// 证明目标（Issue #983 验收标准 + comment 5658667939 §HR-05）：
//   * canonical 是 Runtime 唯一 Authority（唯一成功态 = CanonicalLoaded）；
//   * legacy/unmigrated 输入**不能**形成 runnable candidate，只报 migration-required；
//   * unsupported / invalid / 校验阻断 / I-O 失败都有确定性分类与技术诊断；
//   * Runtime 生产加载链机械上不存在旧 `ProjectFileReader` fallback 入口。
//
// 本测试不依赖 Qt/GUI：直接驱动 Runtime 生产加载入口与 canonical codec。

#include "project/runtimecanonicalload.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifndef HUAYAN_RUNTIME_SOURCE_DIR
#error "HUAYAN_RUNTIME_SOURCE_DIR must be defined by the build"
#endif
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

bool contains(const std::vector<std::string>& lines, const std::string& needle)
{
    return std::any_of(lines.begin(), lines.end(), [&needle](const std::string& line) {
        return line.find(needle) != std::string::npos;
    });
}

using huayan::runtime::RuntimeProjectLoadResult;
using huayan::runtime::RuntimeProjectLoadState;

RuntimeProjectLoadResult loadFixture(const std::string& name)
{
    return huayan::runtime::loadRuntimeProjectFromCanonicalPath(fixture(name));
}

/// 所有失败态的共同契约：fail-closed + 稳定 token + 非空用户说明 + 日志可核对。
void checkFailureContract(const RuntimeProjectLoadResult& result,
                          RuntimeProjectLoadState expected,
                          const std::string& expectedToken,
                          const std::string& caseName)
{
    check(result.state == expected, caseName + ": exact state");
    if (result.state != expected) {
        std::cout << "      actual state=" << huayan::runtime::runtimeProjectLoadStateToken(result.state)
                  << " detail=" << result.detail << "\n";
    }
    check(!result.ok(), caseName + ": not ok (fail-closed)");
    check(huayan::runtime::runtimeProjectLoadFailsClosed(result.state),
          caseName + ": failsClosed=true");
    check(std::string(huayan::runtime::runtimeProjectLoadStateToken(result.state)) == expectedToken,
          caseName + ": stable token = " + expectedToken);
    check(std::string(huayan::runtime::runtimeProjectPrimaryMessage(result.state)).size() > 0,
          caseName + ": non-empty primary user message");
    check(!result.detail.empty(), caseName + ": technical detail present");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) != 0,
          caseName + ": CLI exit code is non-zero");

    const auto lines = huayan::runtime::runtimeProjectLoadLogLines(result);
    check(contains(lines, "state=" + expectedToken), caseName + ": log carries state token");
    check(contains(lines, "failClosed=true"), caseName + ": log marks fail-closed");
    check(!contains(lines, "authority="), caseName + ": log never claims Authority on failure");
}

void canonicalSuccessCase()
{
    const auto result = loadFixture("canonical-valid.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded, "canonical: loaded state");
    check(result.ok(), "canonical: ok()");
    check(result.authority == "huayan::domain::engineering::ProjectDocument",
          "canonical: authority is engineering ProjectDocument");
    check(result.document.metadata.id.value == "5f0f2b1e-0f6a-4a3f-9f18-8a5c1b2d3e4f",
          "canonical: identity comes from canonical metadata.id");
    check(result.document.metadata.name == "Fictional Runtime Fixture Project",
          "canonical: name comes from canonical metadata.name");
    check(result.document.model.pages.size() == 1,
          "canonical: canonical content.presentation decoded into derived model mirror");
    check(result.document.content.presentation.find("page-fictional-overview") != std::string::npos,
          "canonical: opaque presentation slot preserved verbatim");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 0, "canonical: exit code 0");
    check(!huayan::runtime::runtimeProjectLoadFailsClosed(result.state),
          "canonical: failsClosed=false");

    const auto lines = huayan::runtime::runtimeProjectLoadLogLines(result);
    check(contains(lines, "state=canonical-project-loaded"), "canonical: log state token");
    check(contains(lines, "authority=huayan::domain::engineering::ProjectDocument"),
          "canonical: log authority line");
    check(!contains(lines, "failClosed=true"), "canonical: log has no fail-closed marker");
}

void legacyCases()
{
    for (const char* name : {"legacy-bare.json", "legacy-qt-wrapper.json"}) {
        const std::string caseName = std::string("legacy [") + name + "]";
        const auto result = loadFixture(name);
        checkFailureContract(result, RuntimeProjectLoadState::LegacyMigrationRequired,
                             "legacy-migration-required", caseName);
        check(std::string(huayan::runtime::runtimeProjectLoadStateReadStatus(result.state))
                  == "legacy-unmigrated",
              caseName + ": canonical read classification = legacy-unmigrated");
        // legacy 输入绝不产生可运行 candidate（没有身份、没有模型事实）。
        check(result.document.metadata.id.value.empty(), caseName + ": no canonical identity");
        check(result.document.model.pages.empty(), caseName + ": no derived model facts");
        check(huayan::runtime::runtimeProjectLoadExitCode(result) == 3,
              caseName + ": exit code 3 (migration required)");
    }
}

void unsupportedVersionCase()
{
    const auto result = loadFixture("canonical-unsupported-version.json");
    checkFailureContract(result, RuntimeProjectLoadState::UnsupportedCanonicalVersion,
                         "unsupported-canonical-version", "unsupported-version");
    check(result.schemaVersion == "2.0.0", "unsupported-version: schemaVersion reported");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 4,
          "unsupported-version: exit code 4");
}

void invalidCanonicalCase()
{
    const auto result = loadFixture("canonical-invalid.json");
    checkFailureContract(result, RuntimeProjectLoadState::InvalidCanonicalProject,
                         "invalid-canonical-project", "invalid-canonical");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 5,
          "invalid-canonical: exit code 5");
}

void canonicalValidationFailureCase()
{
    const auto result = loadFixture("canonical-validation-blocker.json");
    checkFailureContract(result, RuntimeProjectLoadState::CanonicalValidationFailure,
                         "canonical-validation-failure", "canonical-validation-failure");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 5,
          "canonical-validation-failure: exit code 5");
}

void notAProjectCase()
{
    const auto result = loadFixture("not-a-project.json");
    checkFailureContract(result, RuntimeProjectLoadState::NotACanonicalProject,
                         "not-a-canonical-project", "not-a-project");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 6,
          "not-a-project: exit code 6");
}

void ioFailureCase()
{
    const auto missing = std::filesystem::path(HUAYAN_RUNTIME_FIXTURE_DIR)
        / "fictional-does-not-exist-983.json";
    const auto result = huayan::runtime::loadRuntimeProjectFromCanonicalPath(missing);
    checkFailureContract(result, RuntimeProjectLoadState::FileIOFailure,
                         "project-file-io-failure", "io-failure");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 2, "io-failure: exit code 2");
}

void emptyFileCase()
{
    const auto path = std::filesystem::temp_directory_path()
        / "huayan-983-empty-fictional.json";
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << "";
    }
    const auto result = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
    check(result.state == RuntimeProjectLoadState::FileIOFailure,
          "empty-file: empty canonical target reports file I/O failure");
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

/// 去掉行注释与块注释（扫描只针对**代码**，注释中的历史说明不算 fallback 入口）。
std::string stripComments(const std::string& text)
{
    std::string out;
    out.reserve(text.size());
    bool inBlock = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const char next = (i + 1 < text.size()) ? text[i + 1] : '\0';
        if (inBlock) {
            if (c == '*' && next == '/') {
                inBlock = false;
                ++i;
            } else if (c == '\n') {
                out.push_back('\n');
            }
            continue;
        }
        if (c == '/' && next == '*') {
            inBlock = true;
            ++i;
            continue;
        }
        if (c == '/' && next == '/') {
            while (i < text.size() && text[i] != '\n') {
                ++i;
            }
            out.push_back('\n');
            continue;
        }
        out.push_back(c);
    }
    return out;
}

/// 机械证明：Runtime 生产加载链**不存在**旧 fallback 入口（#983 验收标准 4/8）。
void legacyFallbackMechanicallyAbsent()
{
    const std::filesystem::path srcRoot =
        std::filesystem::path(HUAYAN_RUNTIME_SOURCE_DIR) / "src";
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(srcRoot)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto ext = entry.path().extension().string();
        if (ext == ".cpp" || ext == ".h" || ext == ".hpp") {
            files.push_back(entry.path());
        }
    }
    check(!files.empty(), "fallback-scan: runtime production sources discovered");

    const std::vector<std::string> forbidden = {
        "ProjectFileReader", "readProjectDocument", "readProject("};
    std::size_t scanned = 0;
    std::size_t violations = 0;
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        std::stringstream buffer;
        buffer << in.rdbuf();
        const std::string code = stripComments(buffer.str());
        ++scanned;
        for (const auto& token : forbidden) {
            if (code.find(token) != std::string::npos) {
                ++violations;
                check(false, "fallback-scan: " + file.string() + " still references " + token);
            }
        }
    }
    check(scanned == files.size(),
          "fallback-scan: scanned " + std::to_string(scanned) + " runtime source files");
    // 真实契约断言（TD-16 / #2719）：旧实现为恒真占位断言，在**扫描集合为空**时
    // 也会谎报"无遗留回退入口"（假绿）。这里断言：扫描非空且违规计数为 0。
    check(!files.empty() && violations == 0,
          "fallback-scan: no ProjectFileReader/legacy fallback entry remains");
}

}  // namespace

int main()
{
    std::cout << "== #983 Runtime canonical load chain regression ==\n";
    canonicalSuccessCase();
    legacyCases();
    unsupportedVersionCase();
    invalidCanonicalCase();
    canonicalValidationFailureCase();
    notAProjectCase();
    ioFailureCase();
    emptyFileCase();
    legacyFallbackMechanicallyAbsent();

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    if (g_failures != 0) {
        std::cout << "RESULT: FAILED\n";
        return 1;
    }
    std::cout << "RESULT: PASSED\n";
    return 0;
}
