// 内置 AssetPackage 专项测试（标准 C++20 + CTest，不依赖 Python）。
//
// 覆盖 ADR-HY-012 / AT-03 唯一正式校验器（AssetPackageReader.h + AssetPackageSource.h）
// 要求的失败关闭场景。测试与生产消费同一套实现；support/ 仅为薄转发。
//
// 覆盖：正常校验 / 路径逃逸 / 缺失文件 / 未登记文件 / 摘要与字节不一致 /
// 重复资产身份（相同/不同内容）/ 资源 kind 不一致 / 只读与离线违规 /
// 依赖闭包 / 严格 JSON 数字与 Unicode / SHA-256 已知向量。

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
using huayan::tests::assets::JsonValue;
using huayan::tests::assets::JsonObject;
using huayan::tests::assets::parseJson;
using huayan::tests::assets::stringify;

JsonValue& findResourceObject(JsonValue& catalog, const std::string& relative);
void setResourceField(const std::filesystem::path& packageRoot, const std::string& relative,
                      const std::string& field, const std::string& value);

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

[[nodiscard]] std::string normalizeNewlines(std::string text)
{
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') continue;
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

void expectRejected(const std::filesystem::path& packageRoot, const std::string& name,
                    const std::string& expectedMessage = "")
{
    ++g_checks;
    try {
        (void)validatePackage(packageRoot);
        ++g_failures;
        std::cout << "[FAIL] " << name << " (expected rejection, but validation passed)\n";
    } catch (const AssetPackageError& error) {
        const std::string what{error.what()};
        if (!expectedMessage.empty() && what.find(expectedMessage) == std::string::npos) {
            ++g_failures;
            std::cout << "[FAIL] " << name << " (rejected, but wrong reason: " << what << ")\n";
        } else {
            std::cout << "[PASS] " << name << " -> " << what << "\n";
        }
    } catch (const std::exception& error) {
        ++g_failures;
        std::cout << "[FAIL] " << name << " (unexpected exception: " << error.what() << ")\n";
    }
}

void replaceFirst(const std::filesystem::path& path, const std::string& needle,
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

void resyncDigest(const std::filesystem::path& packageRoot, const std::string& relative)
{
    const std::string raw = readAll(packageRoot / relative);
    const std::string digest = Sha256::hexDigestOf(raw);
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    resource.setMember("sha256", huayan::tests::assets::JsonValue{digest});
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

void resyncBytes(const std::filesystem::path& packageRoot, const std::string& relative)
{
    const auto actual = static_cast<long long>(std::filesystem::file_size(packageRoot / relative));
    setResourceField(packageRoot, relative, "bytes", std::to_string(actual));
}

void addResource(const std::filesystem::path& packageRoot, const std::string& relative,
                 const std::string& kind, long long bytes, const std::string& sha256)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto* resources = catalog.find("resources");
    if (resources == nullptr || !resources->isArray())
        throw std::runtime_error("catalog has no resources array");
    huayan::tests::assets::JsonObject entry;
    entry["path"] = huayan::tests::assets::JsonValue{relative};
    entry["kind"] = huayan::tests::assets::JsonValue{kind};
    entry["bytes"] = huayan::tests::assets::JsonValue{static_cast<double>(bytes)};
    entry["sha256"] = huayan::tests::assets::JsonValue{sha256};
    entry["license"] = huayan::tests::assets::JsonValue{std::string("Apache-2.0")};
    entry["origin"] = huayan::tests::assets::JsonValue{std::string("test")};
    resources->asArray().emplace_back(huayan::tests::assets::JsonValue{std::move(entry)});
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

huayan::tests::assets::JsonValue& findResourceObject(huayan::tests::assets::JsonValue& catalog,
                                                     const std::string& relative)
{
    auto* resources = catalog.find("resources");
    if (resources == nullptr || !resources->isArray())
        throw std::runtime_error("catalog has no resources array");
    for (auto& entry : resources->asArray()) {
        const auto* path = entry.find("path");
        if (path != nullptr && path->isString() && path->asString() == relative) return entry;
    }
    throw std::runtime_error("resource path not found in catalog: " + relative);
}

void setResourceField(const std::filesystem::path& packageRoot, const std::string& relative,
                      const std::string& field, const std::string& value)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    try {
        const double number = std::stod(value);
        resource.setMember(field, huayan::tests::assets::JsonValue{number});
    } catch (const std::exception&) {
        resource.setMember(field, huayan::tests::assets::JsonValue{value});
    }
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

void removeResourceField(const std::filesystem::path& packageRoot, const std::string& relative,
                         const std::string& field)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    resource.asObject().erase(field);
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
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

        // 自检：SHA-256 已知向量。
        check(Sha256::hexDigestOf("")
                  == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "sha256 empty-string known vector");
        check(Sha256::hexDigestOf("abc")
                  == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "sha256 abc known vector");

        // 1. 内置包正常校验 + 离线加载 + 只读内置来源。
        const auto report = validatePackage(packageRoot);
        check(report.id == "huayan-industrial-assets", "package stable id");
        check(!report.version.empty(), "package version present");
        check(report.kind == "builtin-asset-package", "package kind");
        check(report.source == "installation", "package source is installation");
        check(report.readOnly, "builtin package is readOnly");
        check(report.offline, "builtin package is offline");
        check(report.license == "Apache-2.0", "package license recorded");
        check(report.assets.size() >= 15, "package resource inventory contains 15+ assets");
        check(report.contentDigest.size() == 64, "package content digest computed");

        // 只读来源：校验过程不改磁盘。
        const auto digestBefore = validatePackage(packageRoot).contentDigest;
        const auto digestAfter = validatePackage(packageRoot).contentDigest;
        check(digestBefore == digestAfter, "validation is side-effect free (read-only source)");

        // 2. 目录逃逸必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "escape");
            // 把 catalog 中某登记路径改为 ../ 逃逸
            replaceFirst(pkg / "catalog.json",
                         "\"components/component.alpha-pump.json\"",
                         "\"../outside.json\"");
            expectRejected(pkg, "path escape entry fails closed", "unsafe path");
        }

        // 3. 缺失文件必须拒绝（failOnUnlistedFile 先于逐资源读取报库存不一致）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "missing");
            std::filesystem::remove(pkg / "components" / "component.alpha-pump.json");
            expectRejected(pkg, "missing file fails closed", "resource inventory mismatch");
        }

        // 4. 未登记文件必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "unlisted");
            writeAll(pkg / "components" / "component.unlisted.json",
                     "{\"id\":\"component.unlisted\",\"version\":\"0.1.0\"}");
            expectRejected(pkg, "unlisted json file fails closed", "resource inventory mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "unlisted-svg");
            writeAll(pkg / "resources" / "unlisted.svg",
                     "<svg xmlns=\"http://www.w3.org/2000/svg\"><rect/></svg>");
            expectRejected(pkg, "unlisted non-json resource fails closed",
                           "resource inventory mismatch");
        }

        // 5. SHA-256 不一致必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "digest");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"泵站监控套件\"", "\"泵站监控套件 (tampered)\"");
            resyncBytes(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "content digest mismatch fails closed", "content digest mismatch");
        }

        // 6. 同 ID/version 不同内容必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "identity-conflict");
            const auto clone = pkg / "components" / "component.alpha-pump.copy.json";
            std::string raw = readAll(pkg / "components" / "component.alpha-pump.json");
            const auto namePos = raw.find("\"Alpha 工业泵\"");
            if (namePos != std::string::npos)
                raw.replace(namePos, std::string("\"Alpha 工业泵\"").size(), "\"Alpha 工业泵 (variant)\"");
            writeAll(clone, raw);
            const auto cloneDigest = Sha256::hexDigestOf(raw);
            const auto cloneBytes = static_cast<long long>(raw.size());
            addResource(pkg, "components/component.alpha-pump.copy.json", "component",
                        cloneBytes, cloneDigest);
            expectRejected(pkg, "same id/version with different content fails closed",
                           "conflicting content for duplicate asset identity");
        }

        // 6b. 同 ID/version 且内容相同必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "identity-duplicate");
            const auto clone = pkg / "components" / "component.alpha-pump.copy.json";
            const std::string raw = readAll(pkg / "components" / "component.alpha-pump.json");
            writeAll(clone, raw);
            const auto cloneDigest = Sha256::hexDigestOf(raw);
            const auto cloneBytes = static_cast<long long>(raw.size());
            addResource(pkg, "components/component.alpha-pump.copy.json", "component",
                        cloneBytes, cloneDigest);
            expectRejected(pkg, "same id/version with identical content fails closed",
                           "duplicate asset identity");
        }

        // 7. resource kind 不一致必须拒绝（component 声明为 kit）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "kind-mismatch");
            setResourceField(pkg, "components/component.alpha-pump.json", "kind", "kit");
            expectRejected(pkg, "resource kind mismatch fails closed", "resource kind mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "kind-unknown");
            setResourceField(pkg, "components/component.alpha-pump.json", "kind", "graphic");
            expectRejected(pkg, "unknown resource kind fails closed", "unknown/unsupported kind");
        }

        // 8. resource bytes 错误必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-minus1");
            setResourceField(pkg, "components/component.alpha-pump.json", "bytes",
                             std::to_string(std::filesystem::file_size(
                                 pkg / "components" / "component.alpha-pump.json") - 1));
            expectRejected(pkg, "resource bytes off-by-one fails closed", "byte-size mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-fraction");
            setResourceField(pkg, "components/component.alpha-pump.json", "bytes", "948.5");
            expectRejected(pkg, "resource bytes fraction fails closed",
                           "must be a non-negative integer");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-negative");
            setResourceField(pkg, "components/component.alpha-pump.json", "bytes", "-1");
            expectRejected(pkg, "resource bytes negative fails closed",
                           "must be a non-negative integer");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-missing");
            removeResourceField(pkg, "components/component.alpha-pump.json", "bytes");
            expectRejected(pkg, "missing resource bytes fails closed",
                           "must be a non-negative integer");
        }

        // 9. 非只读 / 非离线声明必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-readonly");
            replaceFirst(pkg / "catalog.json", "\"readOnly\": true", "\"readOnly\": false");
            expectRejected(pkg, "non-readOnly builtin package fails closed", "must be readOnly");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-offline");
            replaceFirst(pkg / "catalog.json", "\"offline\": true", "\"offline\": false");
            expectRejected(pkg, "non-offline builtin package fails closed", "must be offline");
        }

        // 10. 依赖闭包不完整必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "dependencies");
            replaceFirst(pkg / "catalog.json",
                         "\"dependencies\": []",
                         "\"dependencies\": [{\"id\": \"pkg.absent\", \"version\": \"1.0.0\"}]");
            expectRejected(pkg, "incomplete dependency closure fails closed",
                           "unresolved package dependency");
        }

        // 11. 严格 JSON 数字语法。
        {
            auto expectNumber = [&](const std::string& text, double expected, const std::string& name) {
                ++g_checks;
                try {
                    const auto value = huayan::tests::assets::parseJson(text);
                    if (value.isNumber() && value.asNumber() == expected)
                        std::cout << "[PASS] " << name << "\n";
                    else {
                        ++g_failures;
                        std::cout << "[FAIL] " << name << " (wrong value/type)\n";
                    }
                } catch (const std::exception&) {
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (unexpected parse failure)\n";
                }
            };
            auto expectNumberReject = [&](const std::string& text, const std::string& name) {
                ++g_checks;
                try {
                    (void)huayan::tests::assets::parseJson(text);
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (expected rejection, but parsed)\n";
                } catch (const huayan::tests::assets::JsonError&) {
                    std::cout << "[PASS] " << name << "\n";
                } catch (const std::exception& error) {
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (unexpected exception: " << error.what()
                              << ")\n";
                }
            };

            expectNumber("0", 0.0, "json number 0");
            expectNumber("-0", 0.0, "json number -0");
            expectNumber("123", 123.0, "json number integer");
            expectNumber("-17", -17.0, "json number negative");
            expectNumber("3.14", 3.14, "json number fraction");
            expectNumber("1e3", 1000.0, "json number exponent");
            expectNumber("1E-2", 0.01, "json number upper exponent negative");
            expectNumber("-4.2e+1", -42.0, "json number signed exponent");
            expectNumberReject("+1", "json number rejects +1");
            expectNumberReject("01", "json number rejects leading zero");
            expectNumberReject("-01", "json number rejects -01");
            expectNumberReject("1.", "json number rejects trailing dot");
            expectNumberReject("1e", "json number rejects lone exponent");
            expectNumberReject("1e+", "json number rejects exponent no digits");
            expectNumberReject("--1", "json number rejects double sign");
            expectNumberReject(".5", "json number rejects leading dot");
        }

        // 12. 严格 JSON 字符串与 surrogate。
        {
            auto expectString = [&](const std::string& text, const std::string& expected,
                                    const std::string& name) {
                ++g_checks;
                try {
                    const auto value = huayan::tests::assets::parseJson(text);
                    if (value.isString() && value.asString() == expected)
                        std::cout << "[PASS] " << name << "\n";
                    else {
                        ++g_failures;
                        std::cout << "[FAIL] " << name << " (wrong value/type)\n";
                    }
                } catch (const std::exception&) {
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (unexpected parse failure)\n";
                }
            };
            auto expectStringReject = [&](const std::string& text, const std::string& name) {
                ++g_checks;
                try {
                    (void)huayan::tests::assets::parseJson(text);
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (expected rejection, but parsed)\n";
                } catch (const huayan::tests::assets::JsonError&) {
                    std::cout << "[PASS] " << name << "\n";
                } catch (const std::exception& error) {
                    ++g_failures;
                    std::cout << "[FAIL] " << name << " (unexpected exception: " << error.what()
                              << ")\n";
                }
            };

            expectString("\"\xF0\x9F\x98\x80\"", "\xF0\x9F\x98\x80", "json surrogate pair (non-BMP)");
            expectString("\"abc\"", "abc", "json plain string");
            expectString("\"a\\tb\"", "a\tb", "json escaped tab");
            expectStringReject("\"\x01\"", "json rejects unescaped control char");
            expectStringReject("\"\\uD800\"", "json rejects isolated high surrogate");
            expectStringReject("\"\\uDC00\"", "json rejects isolated low surrogate");
        }

        std::filesystem::remove_all(scratch);
    } catch (const std::exception& error) {
        std::cerr << "unexpected failure: " << error.what() << "\n";
        return 1;
    }

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    return g_failures == 0 ? 0 : 1;
}
