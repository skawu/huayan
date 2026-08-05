// 内置 AssetPackage 专项测试（标准 C++20 + CTest，不依赖 Python）。
//
// 覆盖 ADR-HY-012 要求的失败关闭场景：
//   内置包正常校验 / 路径逃逸 / 缺失文件 / 未登记文件 / 重复资产身份 /
//   SHA-256 不一致 / 引用缺失 / Component 版本错配 / Kit 版本错配 /
//   Template 版本错配 / 同 ID/version 不同内容 / 只读内置来源 / 离线加载。

#include "support/AssetPackageValidator.h"
#include "support/MinimalJson.h"
#include "support/Sha256.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using huayan::tests::assets::AssetPackageError;
using huayan::tests::assets::Sha256;
using huayan::tests::assets::validatePackage;

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const std::string& name)
{
    ++g_checks;
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++g_failures;
        std::cout << "[FAIL] " << name << "\n";
    }
}

[[nodiscard]] std::string readAll(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

/// 归一化换行，使 fixture 片段不依赖仓库/检出的 CRLF 或 LF 设置。
[[nodiscard]] std::string normalizeNewlines(std::string text)
{
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') {
                continue;
            }
            out.push_back('\n');
            continue;
        }
        out.push_back(text[i]);
    }
    return out;
}

void writeAll(const std::filesystem::path& path, const std::string& content)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream << content;
}

/// 复制资产包到临时目录，便于构造失败关闭场景。
[[nodiscard]] std::filesystem::path copyPackage(const std::filesystem::path& source,
                                                const std::filesystem::path& scratch,
                                                const std::string& name)
{
    const auto destination = scratch / name;
    std::filesystem::remove_all(destination);
    std::filesystem::copy(source, destination,
                          std::filesystem::copy_options::recursive
                              | std::filesystem::copy_options::overwrite_existing);
    return destination;
}

/// 断言给定包必然校验失败（失败关闭）。
void expectRejected(const std::filesystem::path& packageRoot, const std::string& name)
{
    ++g_checks;
    try {
        (void)validatePackage(packageRoot);
        ++g_failures;
        std::cout << "[FAIL] " << name << " (expected rejection, but validation passed)\n";
    } catch (const AssetPackageError& error) {
        std::cout << "[PASS] " << name << " -> " << error.what() << "\n";
    } catch (const std::exception& error) {
        ++g_failures;
        std::cout << "[FAIL] " << name << " (unexpected exception: " << error.what() << ")\n";
    }
}

/// 就地替换文件内容中的首个匹配片段。
void replaceFirst(const std::filesystem::path& path,
                  const std::string& needle,
                  const std::string& replacement)
{
    std::string content = normalizeNewlines(readAll(path));
    const auto position = content.find(needle);
    if (position == std::string::npos) {
        throw std::runtime_error("fixture needle not found in " + path.generic_string() + ": "
                                 + needle);
    }
    content.replace(position, needle.size(), replacement);
    writeAll(path, content);
}

/// 更新 catalog.json 中某个资源的摘要，使其与磁盘内容重新一致。
void resyncDigest(const std::filesystem::path& packageRoot, const std::string& relative)
{
    const std::string raw = readAll(packageRoot / relative);
    const std::string digest = Sha256::hexDigestOf(raw);

    std::string catalog = readAll(packageRoot / "catalog.json");
    const auto pathPos = catalog.find("\"" + relative + "\"");
    if (pathPos == std::string::npos) {
        throw std::runtime_error("resource path not found in catalog: " + relative);
    }
    const auto shaPos = catalog.find("\"sha256\"", pathPos);
    const auto valueStart = catalog.find('"', catalog.find(':', shaPos)) + 1;
    const auto valueEnd = catalog.find('"', valueStart);
    catalog.replace(valueStart, valueEnd - valueStart, digest);
    writeAll(packageRoot / "catalog.json", catalog);
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::cerr << "usage: builtin_asset_package_test <package-root> <scratch-dir>\n";
        return 2;
    }

    const std::filesystem::path packageRoot{argv[1]};
    const std::filesystem::path scratch{argv[2]};

    try {
        std::filesystem::create_directories(scratch);

        // 自检：SHA-256 实现正确性（FIPS 180-4 已知向量）。
        check(Sha256::hexDigestOf("")
                  == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "sha256 empty-string known vector");
        check(Sha256::hexDigestOf("abc")
                  == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "sha256 abc known vector");

        // 1. 内置包正常校验 + 离线加载 + 只读内置来源。
        const auto report = validatePackage(packageRoot);
        check(report.id == "catalog.huayan.industrial-assets", "package stable id");
        check(!report.version.empty(), "package version present");
        check(report.kind == "builtin-asset-package", "package kind");
        check(report.source == "installation", "package source is installation");
        check(report.readOnly, "builtin package is readOnly");
        check(report.offline, "builtin package is offline");
        check(report.license == "Apache-2.0", "package license recorded");
        check(report.assets.size() == 4, "package resource inventory size");
        check(report.contentDigest.size() == 64, "package content digest computed");
        check(report.planCount == 1, "template plan resolved offline");

        // 内置安装资产必须只读：磁盘文件不被校验过程修改。
        const auto digestBefore = validatePackage(packageRoot).contentDigest;
        const auto digestAfter = validatePackage(packageRoot).contentDigest;
        check(digestBefore == digestAfter, "validation is side-effect free (read-only source)");

        // 2. 目录逃逸必须拒绝（直接验证路径解析器本身，确保按逃逸原因拒绝）。
        {
            ++g_checks;
            bool rejectedAsEscape = false;
            try {
                (void)huayan::tests::assets::detail::resolvePackagePath(packageRoot,
                                                                        "../outside.json");
            } catch (const AssetPackageError& error) {
                rejectedAsEscape = std::string{error.what()}.find("escapes package root")
                    != std::string::npos;
            }
            if (rejectedAsEscape) {
                std::cout << "[PASS] path escape rejected by package path resolver\n";
            } else {
                ++g_failures;
                std::cout << "[FAIL] path escape rejected by package path resolver\n";
            }

            // 同时确认逃逸路径写入 catalog 后整体校验也失败关闭。
            auto pkg = copyPackage(packageRoot, scratch, "escape");
            replaceFirst(pkg / "catalog.json",
                         "\"components/component.industrial-pump.json\",\n    \"components/component.industrial-metric-card.json\"",
                         "\"../outside.json\"");
            expectRejected(pkg, "path escape entry fails closed");
        }

        // 3. 缺失文件必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "missing");
            std::filesystem::remove(pkg / "components" / "component.industrial-pump.json");
            expectRejected(pkg, "missing file fails closed");
        }

        // 4. 未登记文件必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "unlisted");
            writeAll(pkg / "components" / "component.unlisted.json",
                     "{\"id\":\"component.unlisted\",\"version\":\"0.1.0\"}");
            expectRejected(pkg, "unlisted file fails closed");
        }

        // 5. SHA-256 不一致必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "digest");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"泵站监控套件\"",
                         "\"泵站监控套件 (tampered)\"");
            expectRejected(pkg, "content digest mismatch fails closed");
        }

        // 6. 同 ID/version 不同内容必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "identity-conflict");
            const auto clone = pkg / "components" / "component.industrial-pump.copy.json";
            std::string raw = readAll(pkg / "components" / "component.industrial-pump.json");
            const auto namePos = raw.find("\"工业泵\"");
            if (namePos != std::string::npos) {
                raw.replace(namePos, std::string("\"工业泵\"").size(), "\"工业泵 (variant)\"");
            }
            writeAll(clone, raw);
            replaceFirst(pkg / "catalog.json",
                         "\"components/component.industrial-metric-card.json\"\n  ]",
                         "\"components/component.industrial-metric-card.json\",\n    \"components/component.industrial-pump.copy.json\"\n  ]");
            replaceFirst(pkg / "catalog.json",
                         "  \"templates\": [",
                         "  \"__pad\": 0,\n  \"templates\": [");
            expectRejected(pkg, "same id/version with different content fails closed");
        }

        // 7. 引用缺失必须拒绝（Kit 引用不存在的 Component）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "missing-ref");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"component.industrial.pump\"",
                         "\"component.industrial.does-not-exist\"");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "unresolved component reference fails closed");
        }

        // 8. Component 版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "component-version");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"id\": \"component.industrial.pump\",\n      \"version\": \"0.1.0\"",
                         "\"id\": \"component.industrial.pump\",\n      \"version\": \"9.9.9\"");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "component version mismatch fails closed");
        }

        // 9. Kit 版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "kit-version");
            replaceFirst(pkg / "templates" / "template.pump-station-overview.json",
                         "\"id\": \"kit.pump-station.monitoring\",\n      \"version\": \"0.1.0\"",
                         "\"id\": \"kit.pump-station.monitoring\",\n      \"version\": \"9.9.9\"");
            resyncDigest(pkg, "templates/template.pump-station-overview.json");
            expectRejected(pkg, "kit version mismatch fails closed");
        }

        // 10. Template 页面组件版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "template-version");
            replaceFirst(pkg / "templates" / "template.pump-station-overview.json",
                         "\"id\": \"component.industrial.metric-card\",\n          \"version\": \"0.1.0\"",
                         "\"id\": \"component.industrial.metric-card\",\n          \"version\": \"9.9.9\"");
            resyncDigest(pkg, "templates/template.pump-station-overview.json");
            expectRejected(pkg, "template component version mismatch fails closed");
        }

        // 11. 资产层反向定义模型语义必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "model-semantics");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "  \"tagTemplates\": [",
                         "  \"stateMachines\": [],\n  \"tagTemplates\": [");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "kit-level model semantics fails closed");
        }

        // 12. 非只读 / 非离线声明必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-readonly");
            replaceFirst(pkg / "catalog.json", "\"readOnly\": true", "\"readOnly\": false");
            expectRejected(pkg, "non-readOnly builtin package fails closed");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-offline");
            replaceFirst(pkg / "catalog.json", "\"offline\": true", "\"offline\": false");
            expectRejected(pkg, "non-offline builtin package fails closed");
        }

        // 13. 依赖闭包不完整必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "dependencies");
            replaceFirst(pkg / "catalog.json",
                         "\"dependencies\": []",
                         "\"dependencies\": [{\"id\": \"pkg.absent\", \"version\": \"1.0.0\"}]");
            expectRejected(pkg, "incomplete dependency closure fails closed");
        }

        std::filesystem::remove_all(scratch);
    } catch (const std::exception& error) {
        std::cerr << "unexpected failure: " << error.what() << "\n";
        return 1;
    }

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    return g_failures == 0 ? 0 : 1;
}
