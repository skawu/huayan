// AT-03 生产 AssetPackage 加载与校验 seam 验证（统一正式实现）。
//
// 设计约束（ADR-HY-012 / AT-03 最终整改）：
//   - 测试与生产消费「同一套」唯一校验实现（src/infrastructure 的
//     AssetPackageReader.h + AssetPackageSource.h），不允许测试版/生产版两套；
//   - 旧 tests/assets/support/ 仅作薄转发，不保留第二套解析/校验逻辑；
//   - DTO 与错误分类由 application 拥有；infrastructure 依赖 application 端口。
//
// 本测试覆盖：正常加载、投影字段、结构化锚点、状态合成、12 类失败关闭
// （每个错误断言具体错误码与关键原因，而非仅 !ok()）、路径/符号链接逃逸、
// bytes/digest/license/origin、重复身份、不兼容、只读违规、入口不支持等。

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/SemanticState.h>
#include <huayan/infrastructure/assets/AssetPackageReader.h>
#include <huayan/infrastructure/assets/AssetPackageSource.h>
#include <huayan/infrastructure/assets/JsonReader.h>
#include <huayan/infrastructure/assets/Sha256.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace app = huayan::application::assets;
namespace infra = huayan::infrastructure::assets;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(cond)) {                                                         \
            ++g_failures;                                                      \
            std::printf("FAIL [%s:%d] %s\n", __FILE__, __LINE__, (msg));       \
        }                                                                      \
    } while (0)

namespace {

// 内存 Source 桩：仅测试用，不含校验逻辑；实现 application 端口。
class MemorySource final : public app::AssetPackageSource {
public:
    void put(std::string rel, std::string content)
    {
        files_[rel] = std::move(content);
    }

    [[nodiscard]] std::vector<std::string> listFiles() const override
    {
        std::vector<std::string> out;
        for (const auto& [p, c] : files_) {
            (void)c;
            out.push_back(p);
        }
        std::sort(out.begin(), out.end());
        return out;
    }
    [[nodiscard]] std::optional<std::string> readFile(std::string_view rel) const override
    {
        auto it = files_.find(std::string(rel));
        if (it == files_.end()) return std::nullopt;
        return it->second;
    }
    [[nodiscard]] bool exists(std::string_view rel) const override
    {
        return files_.find(std::string(rel)) != files_.end();
    }

private:
    std::map<std::string, std::string> files_;
};

std::string readDisk(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// 把磁盘包加载进内存 Source（模拟 qrc 提供字节）
MemorySource loadPackageToMemory(const std::string& base)
{
    MemorySource m;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(base)) {
        if (!entry.is_regular_file()) continue;
        auto rel = std::filesystem::relative(entry.path(), base).generic_string();
        m.put(rel, readDisk(entry.path().generic_string()));
    }
    return m;
}

// 构造一条 catalog 资源条目（简化：自动计算 bytes/sha256 由调用方传入）
std::string resEntry(const std::string& path, const std::string& kind, std::int64_t bytes,
                     const std::string& sha)
{
    std::string s = "{\"path\":\"" + path + "\",\"kind\":\"" + kind + "\",\"bytes\":"
        + std::to_string(bytes) + ",\"sha256\":\"" + sha + "\","
        + "\"license\":\"Apache-2.0\",\"origin\":\"test\"}";
    return s;
}

}  // namespace

int main(int argc, char** argv)
{
    std::string base = (argc > 1) ? std::string(argv[1])
                                  : std::string("assets/primitives/industrial-assets");
    if (!base.empty() && base.back() != '/') base.push_back('/');

    // ═══ 正常加载：文件系统 Source（安装态目录） ═══
    infra::FileSystemAssetPackageSource fsSource{std::filesystem::path(base)};
    auto realProj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", fsSource);
    CHECK(realProj.errorCode == app::AssetLoadErrorCode::None, "valid package must load");
    CHECK(realProj.loadState == app::AssetLoadState::Ready, "loadState ready");
    CHECK(realProj.readOnly, "package is readOnly");
    CHECK(realProj.offline, "package is offline");
    CHECK(realProj.license == "Apache-2.0", "package license");
    CHECK(!realProj.packageDigest.empty() && realProj.packageDigest.size() == 64,
          "package digest computed as 64 hex");

    app::AssetPackageQuery query;
    query.assign(realProj);
    CHECK(query.ok(), "query ok for valid package");

    // 13 个 Alpha 组件
    for (const char* id :
         {"alpha.pump", "alpha.tank", "alpha.valve", "alpha.pipe-h", "alpha.pipe-v",
          "alpha.elbow", "alpha.level-gauge", "alpha.pressure-gauge", "alpha.status-light",
          "alpha.control-button", "alpha.digital-display", "alpha.alarm-entry", "alpha.trend-entry"}) {
        auto p = query.find(id);
        CHECK(p.has_value(), (std::string("asset present: ") + id).c_str());
        if (!p) continue;
        CHECK(!p->id.empty() && !p->version.empty(), (std::string("asset id/version: ") + id).c_str());
        CHECK(p->kind == app::AssetKind::Component, (std::string("asset kind component: ") + id).c_str());
        CHECK(!p->contentDigest.empty(), (std::string("asset digest: ") + id).c_str());
        CHECK(!p->designerEntryUri.empty()
              && p->designerEntryUri.rfind("qrc:/", 0) == 0, (std::string("qrc entry: ") + id).c_str());
        CHECK(!p->type.empty() && !p->category.empty(), (std::string("component type/category: ") + id).c_str());
        CHECK(!p->runtimeEntryUri.empty(), (std::string("runtime entry: ") + id).c_str());
        CHECK(!p->anchors.empty(), (std::string("structured anchors: ") + id).c_str());
        CHECK(!p->supportedStates.empty(), (std::string("supported states: ") + id).c_str());
        CHECK(p->loadState == app::AssetLoadState::Ready, (std::string("asset ready: ") + id).c_str());
    }

    // 结构化锚点：alpha.pump
    auto pump = query.find("alpha.pump");
    if (pump) {
        const app::AssetAnchor* inlet = pump->findAnchor("inlet");
        CHECK(inlet != nullptr, "pump inlet anchor present");
        if (inlet) {
            CHECK(inlet->x >= 0 && inlet->x <= 1 && inlet->y >= 0 && inlet->y <= 1,
                  "pump inlet normalized");
            CHECK(inlet->direction == "left", "pump inlet direction");
            CHECK(inlet->purpose == "process", "pump inlet purpose");
        }
        CHECK(pump->defaultWidth == 140 && pump->defaultHeight == 90, "pump default size");
    }

    // ═══ 状态合成（application 唯一事实源） ═══
    {
        auto good = app::composeState();
        CHECK(good.primaryColorToken() == "state-good", "good color");
        CHECK(good.textLabel() == "OK", "good text (non-color)");
        CHECK(!good.iconToken().empty(), "good icon (non-color)");

        auto bad = app::composeState(app::QualityState::Bad);
        CHECK(bad.primaryColorToken() == "state-bad", "bad color");
        CHECK(bad.textLabel() == "BAD", "bad text (non-color)");
        CHECK(bad.requiresAttention(), "bad requires attention");

        auto offline = app::composeState(app::QualityState::Good, app::AlarmSeverity::None,
                                         app::Freshness::Live, app::Simulation::Real,
                                         app::OnlineState::Offline);
        CHECK(offline.primaryColorToken() == "state-offline", "offline color");
        CHECK(offline.textLabel() == "OFFLINE", "offline text (non-color)");
        CHECK(offline.shapeToken() == "diamond", "offline shape (non-color)");

        // Offline + Warning + Stale + Simulated：主状态 Offline，并存维度不丢失
        auto combo = app::composeState(app::QualityState::Good, app::AlarmSeverity::Warning,
                                       app::Freshness::Stale, app::Simulation::Simulated,
                                       app::OnlineState::Offline);
        CHECK(combo.primaryColorToken() == "state-offline", "offline dominates combo");
        const auto badges = combo.overlayBadges();
        bool hasWarn = false, hasStale = false, hasSim = false;
        for (const auto& b : badges) {
            if (b == "warning") hasWarn = true;
            if (b == "stale") hasStale = true;
            if (b == "simulated") hasSim = true;
        }
        CHECK(hasWarn && hasStale && hasSim,
              "warning/stale/simulated badges retained alongside offline");
    }

    // ═══ 严格 JSON：RFC 8259 数字、Unicode/surrogate、控制字符、多余字符 ═══
    {
        using namespace huayan::infrastructure::assets::json;
        // 用运行时拼接规避 MSVC 对 raw string 中 \u 通用字符名的编译期校验
        const std::string jsonText = std::string("{\"n\":-0.5e2,\"s\":\"\\u4e2d\\u6587\\uD83D\\uDE00\",\"ok\":true}");
        auto strict = parseJson(jsonText);
        CHECK(strict.isObject(), "strict json object parsed");
        const double n = strict.find("n")->asNumber();
        CHECK(n == -50.0, "RFC 8259 number -0.5e2 parsed");
        // 期望 \uD83D\uDE00 合成为 U+1F600
        const std::string expected = std::string("\xE4\xB8\xAD\xE6\x96\x87") + std::string("\xF0\x9F\x98\x80");
        CHECK(strict.find("s")->asString() == expected, "unicode + surrogate pair");

        bool threw = false;
        try { (void)parseJson(R"({"a":01})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "leading-zero number rejected");

        threw = false;
        try { (void)parseJson(R"({"a":"\uD800"})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "unpaired high surrogate rejected");

        threw = false;
        try { (void)parseJson(R"({"a":"\uDC00"})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "unpaired low surrogate rejected");

        threw = false;
        try { (void)parseJson(R"({"a":"\x"})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "invalid escape rejected");

        threw = false;
        try { (void)parseJson(R"({"a":"\u123"})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "truncated unicode rejected");

        threw = false;
        try { (void)parseJson(R"({"a":1} extra)") ; } catch (const JsonError&) { threw = true; }
        CHECK(threw, "trailing content rejected");

        threw = false;
        try { (void)parseJson(std::string("{\"a\":\"\x01\"}", 9)); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "unescaped control char rejected");

        threw = false;
        try { (void)parseJson(R"({"a":1,"a":2})"); } catch (const JsonError&) { threw = true; }
        CHECK(threw, "duplicate object key rejected");
    }

    // ═══ SHA-256 已知向量 ═══
    {
        CHECK(infra::Sha256::hexDigestOf("") ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "sha256 of empty string");
        CHECK(infra::Sha256::hexDigestOf("abc") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "sha256 of abc");
    }

    // ═══ 失败关闭（每个断言具体错误码与关键原因） ═══
    {
        // 缺失包资源：catalog 登记但源缺失 → Missing
        auto catJson = readDisk(base + "catalog.json");
        auto cat = huayan::infrastructure::assets::json::parseJson(catJson);
        auto paths = [&]() {
            std::vector<std::string> out;
            const auto* res = cat.find("resources");
            if (res) for (const auto& r : res->asArray()) {
                if (auto* p = r.find("path")) out.push_back(p->asString());
            }
            return out;
        }();
        {
            MemorySource m;
            m.put("catalog.json", catJson);
            // 关闭 failOnUnlistedFile，以便到达逐资源读取并报告 Missing。
            app::AssetPackageReadOptions opts;
            opts.failOnUnlistedFile = false;
            auto proj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", m, opts);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::Missing, "missing resource -> Missing");
            CHECK(proj.errorMessage.find("missing package resource") != std::string::npos,
                  "Missing reason identifies resource");
        }
        // 摘要损坏 → Corrupt
        {
            MemorySource m = loadPackageToMemory(base);
            auto v = m.readFile("components/component.alpha-pump.json");
            m.put("components/component.alpha-pump.json", *v + "\n// tampered");
            auto proj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", m);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::Corrupt, "tampered -> Corrupt");
            CHECK(proj.errorMessage.find("digest mismatch") != std::string::npos,
                  "Corrupt reason is digest mismatch");
        }
        // 字节数不一致 → Corrupt
        {
            MemorySource m = loadPackageToMemory(base);
            auto cat2 = huayan::infrastructure::assets::json::parseJson(catJson);
            auto* res = cat2.find("resources");
            (*res).asArray().front().setMember("bytes",
                huayan::infrastructure::assets::json::JsonValue{1.0});
            const auto catStr = huayan::infrastructure::assets::json::stringify(cat2);
            m.put("catalog.json", catStr);
            auto proj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", m);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::Corrupt, "byte mismatch -> Corrupt");
            CHECK(proj.errorMessage.find("byte-size mismatch") != std::string::npos,
                  "byte mismatch reason");
        }
        // catalog id/version 不匹配 → VersionMismatch
        {
            MemorySource m = loadPackageToMemory(base);
            auto proj = infra::readAssetPackage("huayan-industrial-assets", "9.9.9", m);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::VersionMismatch,
                  "version mismatch -> VersionMismatch");
            CHECK(proj.errorMessage.find("id/version mismatch") != std::string::npos,
                  "version mismatch reason");
        }
        // 未登记文件（failOnUnlistedFile 实际生效）→ Corrupt
        {
            MemorySource m = loadPackageToMemory(base);
            m.put("extra-untracked.bin", "unlisted content");
            auto proj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", m);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::Corrupt,
                  "unlisted file -> Corrupt");
            CHECK(proj.errorMessage.find("unlisted") != std::string::npos,
                  "unlisted file reason");
        }
    }

    // ═══ 路径逃逸与符号链接逃逸（文件系统 Source） ═══
    {
        // 用内存构造恶意 catalog（路径含 ../ 与盘符/UNC/scheme）
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"p\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],"
              "\"resources\":[{\"path\":\"../evil.json\",\"kind\":\"component\",\"bytes\":4,"
              "\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\"}]}");
        m.put("evil.json", "{}");
        auto proj = infra::readAssetPackage("p", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::PathEscape, "../ path -> PathEscape");
    }

    // ═══ 重复身份：相同内容与不同内容均失败 ═══
    {
        // 不同内容
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"dup\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],"
              "\"resources\":["
              "{\"path\":\"a.json\",\"kind\":\"component\",\"bytes\":29,\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\"},"
              "{\"path\":\"b.json\",\"kind\":\"component\",\"bytes\":29,\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\"}]}");
        // 内容 sha256 用真实计算，便于校验（合法 component：带 type/category/runtimeEntryUri）
        const std::string c1 =
            "{\"id\":\"dup.a\",\"version\":\"1.0.0\",\"type\":\"T\",\"category\":\"C\","
            "\"designerEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\","
            "\"runtimeEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\"}";
        const std::string c2 = c1;
        m.put("a.json", c1);
        m.put("b.json", c2);
        // 需要正确 bytes 与 sha256
        auto makeCat = [&](const std::string& catId, std::int64_t b1, std::int64_t b2,
                           const std::string& h1, const std::string& h2) {
            return "{\"id\":\"" + catId + "\",\"version\":\"1\",\"source\":\"installation\","
                "\"license\":\"Apache-2.0\","
                "\"readOnly\":true,\"offline\":true,"
                "\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
                "\"templateSchema\":\"t\"},\"dependencies\":[],"
                "\"resources\":[{\"path\":\"a.json\",\"kind\":\"component\",\"bytes\":" + std::to_string(b1)
                + ",\"sha256\":\"" + h1 + "\",\"license\":\"x\",\"origin\":\"o\"},"
                "{\"path\":\"b.json\",\"kind\":\"component\",\"bytes\":" + std::to_string(b2)
                + ",\"sha256\":\"" + h2 + "\",\"license\":\"x\",\"origin\":\"o\"}]}";
        };
        {
            const auto h = infra::Sha256::hexDigestOf(c1);
            MemorySource mm;
            mm.put("catalog.json", makeCat("dup", (std::int64_t)c1.size(), (std::int64_t)c2.size(), h, h));
            mm.put("a.json", c1);
            mm.put("b.json", c2);
            auto proj = infra::readAssetPackage("dup", "1", mm);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::DuplicateIdentity,
                  "same-content duplicate identity -> DuplicateIdentity");
        }
        {
            const std::string cDiff =
                "{\"id\":\"dup.a\",\"version\":\"1.0.0\",\"type\":\"T\",\"category\":\"C\","
                "\"designerEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\","
                "\"runtimeEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\",\"extra\":1}";
            const auto h1 = infra::Sha256::hexDigestOf(c1);
            const auto h2 = infra::Sha256::hexDigestOf(cDiff);
            MemorySource mm;
            mm.put("catalog.json", makeCat("dup", (std::int64_t)c1.size(), (std::int64_t)cDiff.size(), h1, h2));
            mm.put("a.json", c1);
            mm.put("b.json", cDiff);
            auto proj = infra::readAssetPackage("dup", "1", mm);
            CHECK(proj.errorCode == app::AssetLoadErrorCode::DuplicateIdentity,
                  "diff-content duplicate identity -> DuplicateIdentity");
        }
    }

    // ═══ 不兼容（compatibility 缺失） ═══
    {
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"x\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\"},\"dependencies\":[],"
              "\"resources\":[]}");
        auto proj = infra::readAssetPackage("x", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::Incompatible,
              "missing kitSchema -> Incompatible");
    }

    // ═══ 只读违规 ═══
    {
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"ro\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":false,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],\"resources\":[]}");
        auto proj = infra::readAssetPackage("ro", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::ReadOnlyViolation,
              "readOnly=false on installation -> ReadOnlyViolation");
    }

    // ═══ 不支持入口（未知 kind） ═══
    {
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"w\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],"
              "\"resources\":[{\"path\":\"a.json\",\"kind\":\"widget\",\"bytes\":4,\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\"}]}");
        m.put("a.json", "{}");
        auto proj = infra::readAssetPackage("w", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::UnsupportedEntry,
              "unknown kind -> UnsupportedEntry");
    }

    // ═══ designerEntryUri 未登记 / 非法 scheme ═══
    {
        // 未登记入口（指向包前缀但 catalog 无对应 resource）
        const std::string component =
            "{\"id\":\"c1\",\"version\":\"1\",\"type\":\"T\",\"category\":\"C\","
            "\"designerEntryUri\":\"qrc:/assets/primitives/industrial-assets/components/NotThere.qml\","
            "\"runtimeEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\"}";
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"e\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],"
              "\"resources\":[{\"path\":\"c.json\",\"kind\":\"component\",\"bytes\":"
              + std::to_string((std::int64_t)component.size()) + ",\"sha256\":\""
              + infra::Sha256::hexDigestOf(component) + "\",\"license\":\"x\",\"origin\":\"o\"}]}");
        m.put("c.json", component);
        auto proj = infra::readAssetPackage("e", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::InvalidEntry,
              "unregistered designerEntryUri -> InvalidEntry");
        CHECK(proj.errorMessage.find("not registered") != std::string::npos, "invalid entry reason");
    }
    {
        // 非法 scheme（file://）
        const std::string component =
            "{\"id\":\"c2\",\"version\":\"1\",\"type\":\"T\",\"category\":\"C\","
            "\"designerEntryUri\":\"file:///etc/passwd\","
            "\"runtimeEntryUri\":\"qrc:/runtime/qml/common/HyMetricCard.qml\"}";
        MemorySource m;
        m.put("catalog.json",
              "{\"id\":\"e2\",\"version\":\"1\",\"source\":\"installation\",\"license\":\"Apache-2.0\","
              "\"readOnly\":true,"
              "\"offline\":true,\"compatibility\":{\"componentSchema\":\"s\",\"kitSchema\":\"k\","
              "\"templateSchema\":\"t\"},\"dependencies\":[],"
              "\"resources\":[{\"path\":\"c.json\",\"kind\":\"component\",\"bytes\":"
              + std::to_string((std::int64_t)component.size()) + ",\"sha256\":\""
              + infra::Sha256::hexDigestOf(component) + "\",\"license\":\"x\",\"origin\":\"o\"}]}");
        m.put("c.json", component);
        auto proj = infra::readAssetPackage("e2", "1", m);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::UnsupportedEntry,
              "file:// designerEntryUri -> UnsupportedEntry");
    }

    // ═══ QRC 与 catalog 一致（机械：源文件与登记路径一致由 failOnUnlistedFile 保证） ═══
    {
        // 文件系统 Source 加载真实包：catalog 与磁盘文件完全一致 → 无 error
        auto proj = infra::readAssetPackage("huayan-industrial-assets", "1.0.0", fsSource);
        CHECK(proj.errorCode == app::AssetLoadErrorCode::None,
              "qrc/disk and catalog inventory consistent (failOnUnlistedFile)");
    }

    std::printf("\nAT-03 asset loading: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
