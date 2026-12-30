// 内置 AssetPackage 专项测试（标准 C++20 + CTest，不依赖 Python）。
//
// 覆盖 ADR-HY-012 要求的失败关闭场景：
//   内置包正常校验 / 路径逃逸 / 缺失文件 / 未登记文件 / 重复资产身份 /
//   SHA-256 不一致 / 引用缺失 / Component 版本错配 / Kit 版本错配 /
//   Template 版本错配 / 同 ID/version 不同内容 / 只读内置来源 / 离线加载。

#include "support/AssetPackageValidator.h"
#include "support/MinimalJson.h"
#include "support/Sha256.h"

#include <algorithm>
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

// 资源辅助函数前向声明（定义在文件下方）。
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
/// 若 expectedMessage 非空，还必须命中该错误子串，否则记为失败。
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
        if (!expectedMessage.empty()
            && what.find(expectedMessage) == std::string::npos) {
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

    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    resource.setMember("sha256", huayan::tests::assets::JsonValue{digest});
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

/// 更新 catalog.json 中某个资源的字节数为磁盘实际大小（用于内容已变更但需保持字节一致的情形）。
void resyncBytes(const std::filesystem::path& packageRoot, const std::string& relative)
{
    const auto actual = static_cast<long long>(
        std::filesystem::file_size(packageRoot / relative));
    setResourceField(packageRoot, relative, "bytes", std::to_string(actual));
}
void addResource(const std::filesystem::path& packageRoot, const std::string& relative,
                 const std::string& kind, long long bytes, const std::string& sha256)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto* resources = catalog.find("resources");
    if (resources == nullptr || !resources->isArray()) {
        throw std::runtime_error("catalog has no resources array");
    }
    huayan::tests::assets::JsonObject entry;
    entry["path"] = huayan::tests::assets::JsonValue{relative};
    entry["kind"] = huayan::tests::assets::JsonValue{kind};
    entry["bytes"] = huayan::tests::assets::JsonValue{static_cast<double>(bytes)};
    entry["sha256"] = huayan::tests::assets::JsonValue{sha256};
    resources->asArray().emplace_back(huayan::tests::assets::JsonValue{std::move(entry)});
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

/// 在已解析的 catalog 对象中定位 path == relative 的资源对象（失败关闭）。
huayan::tests::assets::JsonValue& findResourceObject(huayan::tests::assets::JsonValue& catalog,
                                                    const std::string& relative)
{
    auto* resources = catalog.find("resources");
    if (resources == nullptr || !resources->isArray()) {
        throw std::runtime_error("catalog has no resources array");
    }
    for (auto& entry : resources->asArray()) {
        const auto* path = entry.find("path");
        if (path != nullptr && path->isString() && path->asString() == relative) {
            return entry;
        }
    }
    throw std::runtime_error("resource path not found in catalog: " + relative);
}

/// 替换 catalog.json 中某条资源的指定字段值（按路径定位）。
/// field 为字符串字段（如 kind）时写入字符串值；为数字字段（如 bytes）时写入数值。
void setResourceField(const std::filesystem::path& packageRoot, const std::string& relative,
                      const std::string& field, const std::string& value)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    // 尝试按数字解析；失败则按字符串写入。
    try {
        const double number = std::stod(value);
        resource.setMember(field, huayan::tests::assets::JsonValue{number});
    } catch (const std::exception&) {
        resource.setMember(field, huayan::tests::assets::JsonValue{value});
    }
    writeAll(packageRoot / "catalog.json", huayan::tests::assets::stringify(catalog));
}

/// 删除 catalog.json 中某条资源的指定字段（用于缺失字段测试）。
void removeResourceField(const std::filesystem::path& packageRoot, const std::string& relative,
                         const std::string& field)
{
    std::string catalogText = readAll(packageRoot / "catalog.json");
    auto catalog = huayan::tests::assets::parseJson(catalogText);
    auto& resource = findResourceObject(catalog, relative);
    resource.asObject().erase(field);
    std::cout << "[DBG-RF " << relative << ":" << field << "] " << huayan::tests::assets::stringify(catalog) << "\n";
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
        // 内置包当前含 11 组件 + 4 套件 + 4 模板 = 19 个资产。此快照需与
        // assets/primitives/industrial-assets/catalog.json 的 components/kits/templates
        // 条目数保持一致（资产包演进增长时同步更新，而非放松校验）。
        check(report.assets.size() == 19, "package resource inventory size");
        // #104: both new version-pinned read-only presentation assets must
        // be present at their exact package paths, not just raise the count.
        const auto hasExactPresentation = [&](const std::string& id, const std::string& path) {
            return std::count_if(report.assets.begin(), report.assets.end(),
                [&](const auto& asset) {
                    return asset.key.id == id && asset.key.version == "0.1.0"
                        && asset.kind == "component" && asset.relativePath == path;
                }) == 1;
        };
        check(hasExactPresentation("component.industrial.metric-readout",
                    "components/component.industrial-metric-readout.json"),
              "modern metric readout exact package identity and path");
        check(hasExactPresentation("component.industrial.state-badge",
                    "components/component.industrial-state-badge.json"),
              "modern state badge exact package identity and path");
        check(report.contentDigest.size() == 64, "package content digest computed");
        // 内置包含 4 个模板 plan。需与 catalog.json 的 templates 条目数一致。
        check(report.planCount == 4, "template plan resolved offline");

        // 1b. 组件默认 bindingModels.targetProperty 必须 ⊆ bindableProperties（规范词汇）。
        // 防止默认绑定指向预览侧/旧名属性，导致在运行时（HyXxx.qml 消费规范名）
        // 被 applyBindingValue 静默丢弃（找不到属性即 continue）。这是 #1177 Stream B
        // 发现的真实「Designer/Runtime 组件分叉」缺陷的回归锁。
        {
            const std::vector<std::string> components = {
                "components/component.industrial-pump.json",
                "components/component.industrial-metric-card.json",
                "components/component.industrial-status-light.json",
                "components/component.industrial-labeled-value.json",
                "components/component.industrial-tank.json",
                "components/component.industrial-valve.json",
                "components/component.industrial-pipe.json",
                "components/component.industrial-motor.json",
                "components/component.industrial-belt-conveyor.json"
            };
            for (const auto& rel : components) {
                const std::string raw = readAll(packageRoot / rel);
                auto doc = huayan::tests::assets::parseJson(raw);
                std::vector<std::string> ids;
                auto* bps = doc.find("bindableProperties");
                if (bps && bps->isArray()) {
                    for (auto& b : bps->asArray()) {
                        auto* id = b.find("id");
                        if (id && id->isString())
                            ids.push_back(id->asString());
                    }
                }
                auto* bms = doc.find("bindingModels");
                if (bms && bms->isArray()) {
                    for (auto& m : bms->asArray()) {
                        auto* tp = m.find("targetProperty");
                        if (tp && tp->isString()) {
                            const std::string name = tp->asString();
                            bool ok = false;
                            for (const auto& id : ids)
                                if (id == name) { ok = true; break; }
                            check(ok, rel + " default binding targetProperty '" + name
                                          + "' must be a bindableProperty (canonical vocabulary)");
                        }
                    }
                }
            }
        }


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
            expectRejected(pkg, "path escape entry fails closed", "escapes package root");
        }

        // 3. 缺失文件必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "missing");
            std::filesystem::remove(pkg / "components" / "component.industrial-pump.json");
            expectRejected(pkg, "missing file fails closed", "missing package resource");
        }

        // 4. 未登记文件必须拒绝（仅 .json）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "unlisted");
            writeAll(pkg / "components" / "component.unlisted.json",
                     "{\"id\":\"component.unlisted\",\"version\":\"0.1.0\"}");
            expectRejected(pkg, "unlisted json file fails closed",
                           "resource inventory mismatch");
        }

        // 4b. 未登记的非 JSON 资源必须拒绝（资源库存检查不限于 .json）。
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
                         "\"泵站监控套件\"",
                         "\"泵站监控套件 (tampered)\"");
            resyncBytes(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "content digest mismatch fails closed",
                           "content digest mismatch");
        }

        // 6. 同 ID/version 不同内容必须拒绝（clone 完整登记到 components + resources）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "identity-conflict");
            const auto clone = pkg / "components" / "component.industrial-pump.copy.json";
            std::string raw = readAll(pkg / "components" / "component.industrial-pump.json");
            const auto namePos = raw.find("\"工业泵\"");
            if (namePos != std::string::npos) {
                raw.replace(namePos, std::string("\"工业泵\"").size(), "\"工业泵 (variant)\"");
            }
            writeAll(clone, raw);
            const auto cloneDigest = Sha256::hexDigestOf(raw);
            const auto cloneBytes = static_cast<long long>(raw.size());
            // 将 clone 加入 components 登记与 resources 清单（路径/类型/字节/摘要齐全）。
            // 在 components 数组末尾追加 clone：`]\n}` 唯一对应 components 数组收尾，
            // 不依赖末项组件名（包演进时末项会变，旧针会失效）。
            replaceFirst(pkg / "catalog.json",
                         "]\n}",
                         ",\n    \"components/component.industrial-pump.copy.json\"\n  ]\n}");
            addResource(pkg, "components/component.industrial-pump.copy.json", "component",
                        cloneBytes, cloneDigest);
            expectRejected(pkg, "same id/version with different content fails closed",
                           "conflicting content for duplicate asset identity");
        }

        // 6b. 同 ID/version 且内容相同必须拒绝（重复资产身份）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "identity-duplicate");
            const auto clone = pkg / "components" / "component.industrial-pump.copy.json";
            const std::string raw = readAll(pkg / "components" / "component.industrial-pump.json");
            writeAll(clone, raw);
            const auto cloneDigest = Sha256::hexDigestOf(raw);
            const auto cloneBytes = static_cast<long long>(raw.size());
            // 在 components 数组末尾追加 clone：`]\n}` 唯一对应 components 数组收尾，
            // 不依赖末项组件名（包演进时末项会变，旧针会失效）。
            replaceFirst(pkg / "catalog.json",
                         "]\n}",
                         ",\n    \"components/component.industrial-pump.copy.json\"\n  ]\n}");
            addResource(pkg, "components/component.industrial-pump.copy.json", "component",
                        cloneBytes, cloneDigest);
            expectRejected(pkg, "same id/version with identical content fails closed",
                           "duplicate asset identity");
        }

        // 7. 引用缺失必须拒绝（Kit 引用不存在的 Component）。
        {
            auto pkg = copyPackage(packageRoot, scratch, "missing-ref");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"component.industrial.pump\"",
                         "\"component.industrial.does-not-exist\"");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            resyncBytes(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "unresolved component reference fails closed",
                           "unresolved component");
        }

        // 8. Component 版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "component-version");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "\"id\": \"component.industrial.pump\",\n      \"version\": \"0.1.0\"",
                         "\"id\": \"component.industrial.pump\",\n      \"version\": \"9.9.9\"");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            resyncBytes(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "component version mismatch fails closed",
                           "unresolved component");
        }

        // 9. Kit 版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "kit-version");
            replaceFirst(pkg / "templates" / "template.pump-station-overview.json",
                         "\"id\": \"kit.pump-station.monitoring\",\n      \"version\": \"0.1.0\"",
                         "\"id\": \"kit.pump-station.monitoring\",\n      \"version\": \"9.9.9\"");
            resyncDigest(pkg, "templates/template.pump-station-overview.json");
            resyncBytes(pkg, "templates/template.pump-station-overview.json");
            expectRejected(pkg, "kit version mismatch fails closed", "unresolved kit");
        }

        // 10. Template 页面组件版本错配必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "template-version");
            replaceFirst(pkg / "templates" / "template.pump-station-overview.json",
                         "\"id\": \"component.industrial.metric-card\",\n          \"version\": \"0.1.0\"",
                         "\"id\": \"component.industrial.metric-card\",\n          \"version\": \"9.9.9\"");
            resyncDigest(pkg, "templates/template.pump-station-overview.json");
            resyncBytes(pkg, "templates/template.pump-station-overview.json");
            expectRejected(pkg, "template component version mismatch fails closed",
                           "unresolved component");
        }

        // 11. 资产层反向定义模型语义必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "model-semantics");
            replaceFirst(pkg / "kits" / "kit.pump-station-monitoring.json",
                         "  \"tagTemplates\": [",
                         "  \"stateMachines\": [],\n  \"tagTemplates\": [");
            resyncDigest(pkg, "kits/kit.pump-station-monitoring.json");
            resyncBytes(pkg, "kits/kit.pump-station-monitoring.json");
            expectRejected(pkg, "kit-level model semantics fails closed",
                           "kit must not define model semantics");
        }

        // 11b. resource kind 错误必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "kind-mismatch");
            // component 路径声明为 kit。
            setResourceField(pkg, "components/component.industrial-pump.json", "kind", "kit");
            expectRejected(pkg, "resource kind mismatch fails closed",
                           "resource kind mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "kind-unknown");
            setResourceField(pkg, "components/component.industrial-pump.json", "kind", "graphic");
            expectRejected(pkg, "unknown resource kind fails closed",
                           "unknown resource kind");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "kind-missing");
            setResourceField(pkg, "components/component.industrial-pump.json", "kind", "");
            expectRejected(pkg, "missing resource kind fails closed",
                           "must be a non-empty string");
        }

        // 11c. resource bytes 错误必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-minus1");
            setResourceField(pkg, "components/component.industrial-pump.json", "bytes", "1515");
            expectRejected(pkg, "resource bytes off-by-one fails closed",
                           "byte-size mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-plus1");
            setResourceField(pkg, "components/component.industrial-pump.json", "bytes", "1517");
            expectRejected(pkg, "resource bytes off-by-one (high) fails closed",
                           "byte-size mismatch");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-fraction");
            setResourceField(pkg, "components/component.industrial-pump.json", "bytes", "1516.5");
            expectRejected(pkg, "resource bytes fraction fails closed",
                           "bytes must be a non-negative integer");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-negative");
            setResourceField(pkg, "components/component.industrial-pump.json", "bytes", "-1");
            expectRejected(pkg, "resource bytes negative fails closed",
                           "bytes must be a non-negative integer");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "bytes-missing");
            removeResourceField(pkg, "components/component.industrial-pump.json", "bytes");
            expectRejected(pkg, "missing resource bytes fails closed",
                           "missing required field 'bytes'");
        }

        // 12. 非只读 / 非离线声明必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-readonly");
            replaceFirst(pkg / "catalog.json", "\"readOnly\": true", "\"readOnly\": false");
            expectRejected(pkg, "non-readOnly builtin package fails closed",
                           "must be readOnly");
        }
        {
            auto pkg = copyPackage(packageRoot, scratch, "not-offline");
            replaceFirst(pkg / "catalog.json", "\"offline\": true", "\"offline\": false");
            expectRejected(pkg, "non-offline builtin package fails closed",
                           "must be offline");
        }

        // 13. 依赖闭包不完整必须拒绝。
        {
            auto pkg = copyPackage(packageRoot, scratch, "dependencies");
            replaceFirst(pkg / "catalog.json",
                         "\"dependencies\": []",
                         "\"dependencies\": [{\"id\": \"pkg.absent\", \"version\": \"1.0.0\"}]");
            expectRejected(pkg, "incomplete dependency closure fails closed",
                           "unresolved package dependency");
        }

        // 14. MinimalJson 严格数字语法。
        {
            auto expectNumber = [&](const std::string& text, double expected, const std::string& name) {
                ++g_checks;
                try {
                    const auto value = huayan::tests::assets::parseJson(text);
                    if (value.isNumber() && value.asNumber() == expected) {
                        std::cout << "[PASS] " << name << "\n";
                    } else {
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
            expectNumber("-2.5", -2.5, "json number negative fraction");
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
            expectNumberReject("1+2", "json number rejects embedded sign");
            expectNumberReject(".5", "json number rejects leading dot");
        }

        // 15. MinimalJson 严格字符串与 surrogate。
        {
            auto expectString = [&](const std::string& text, const std::string& expected,
                                    const std::string& name) {
                ++g_checks;
                try {
                    const auto value = huayan::tests::assets::parseJson(text);
                    if (value.isString() && value.asString() == expected) {
                        std::cout << "[PASS] " << name << "\n";
                    } else {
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

            // 合法 surrogate pair：U+1F600 笑脸（非 BMP）。
            expectString("\"😀\"", "\xF0\x9F\x98\x80", "json surrogate pair (non-BMP)");
            expectString("\"abc\"", "abc", "json plain string");
            expectString("\"a\\tb\"", "a\tb", "json escaped tab");
            expectStringReject("\"\x01\"", "json rejects unescaped control char");
            expectStringReject("\"\\uD800\"", "json rejects isolated high surrogate");
            expectStringReject("\"\\uDC00\"", "json rejects isolated low surrogate");
            expectStringReject("\"\\uD800\\u0000\"", "json rejects high surrogate not followed by low");
        }

        std::filesystem::remove_all(scratch);
    } catch (const std::exception& error) {
        std::cerr << "unexpected failure: " << error.what() << "\n";
        return 1;
    }

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    return g_failures == 0 ? 0 : 1;
}
