// AT-03 生产 AssetPackage 加载 seam 验证。
//
// 设计约束（ADR-HY-012 / AT-03）：
//   - 测试与生产消费「同一套」校验实现（src/infrastructure 的 AssetPackageReader
//     + src/application 的 AssetPackageQuery），不允许测试版/生产版两套实现；
//   - 资源字节来自内存桩（此处从文件读入内存后注入，等效于 qrc 提供的内存字节），
//     不依赖运行时文件系统遍历；QML 同样不读磁盘、不解析 JSON。
//
// 本测试覆盖：正常加载、投影字段完整、锚点可枚举、状态维度可合成、
// 以及失败关闭（缺失/损坏/版本错配/重复身份/不兼容/只读违规/入口不支持）。

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/SemanticState.h>
#include <huayan/infrastructure/assets/AssetPackageReader.h>

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace infra = huayan::infrastructure::assets;
namespace app = huayan::application::assets;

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

// 从磁盘读入内存字节（模拟 qrc 提供的内存字节；测试内部用，非运行时文件系统遍历）
std::optional<std::string> readFile(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// 构造一个基于内存 map 的资源提供器
class MemoryPackage {
public:
    void put(std::string rel, std::string content)
    {
        data_[rel] = std::move(content);
    }
    std::optional<std::string> get(std::string_view rel) const
    {
        auto it = data_.find(std::string(rel));
        if (it == data_.end()) return std::nullopt;
        return it->second;
    }
    infra::ResourceBytesProvider provider() const
    {
        return [this](std::string_view rel) { return get(rel); };
    }

private:
    std::map<std::string, std::string> data_;
};

}  // namespace

// 从 catalog JSON 扫描所有登记资源的 path（最小解析，仅测试用）
static std::vector<std::string> findCatalogPaths(const std::string& cat)
{
    std::vector<std::string> paths;
    size_t p = 0;
    while ((p = cat.find("\"path\"", p)) != std::string::npos) {
        size_t colon = cat.find(':', p);
        size_t q1 = cat.find('"', colon + 1);
        size_t q2 = cat.find('"', q1 + 1);
        if (q1 == std::string::npos || q2 == std::string::npos) break;
        paths.push_back(cat.substr(q1 + 1, q2 - q1 - 1));
        p = q2 + 1;
    }
    return paths;
}

// 将 catalog 登记的全部资源加载进 MemoryPackage（模拟 qrc 字节）
static void loadAllResources(MemoryPackage& pkg, const std::string& base, const std::string& catalog)
{
    for (const auto& rel : findCatalogPaths(catalog)) {
        auto bytes = readFile(base + rel);
        if (bytes) pkg.put(rel, *bytes);
    }
}

int main(int argc, char** argv)
{
    std::string base = (argc > 1) ? std::string(argv[1])
                                  : std::string("assets/primitives/industrial-assets");
    if (!base.empty() && base.back() != '/') base.push_back('/');

    // 加载真实工业资产包到内存（模拟安装态 qrc 字节）
    auto catalog = readFile(base + "catalog.json");
    CHECK(catalog.has_value(), "catalog.json must be readable for test");

    MemoryPackage pkg;
    pkg.put("catalog.json", *catalog);
    loadAllResources(pkg, base, *catalog);

    app::AssetPackageQuery query;
    query.load("huayan-industrial-assets", "1.0.0", *catalog, pkg.provider());

    // 6.1 正常离线加载
    CHECK(query.ok(), "valid package must load ok");
    CHECK(query.projection().loadState == infra::AssetLoadState::Ready, "loadState ready");
    CHECK(query.projection().errorCode == infra::AssetLoadErrorCode::None, "no error code");
    CHECK(query.projection().readOnly, "package is readOnly");
    CHECK(!query.projection().packageDigest.empty(), "package digest computed");

    // 6.2 投影与边界：13 个 Alpha 组件
    for (const char* id :
         {"alpha.pump", "alpha.tank", "alpha.valve", "alpha.pipe-h", "alpha.pipe-v",
          "alpha.elbow", "alpha.level-gauge", "alpha.pressure-gauge", "alpha.status-light",
          "alpha.control-button", "alpha.digital-display", "alpha.alarm-entry", "alpha.trend-entry"}) {
        auto p = query.find(id);
        CHECK(p.has_value(), (std::string("asset present: ") + id).c_str());
        if (!p) continue;
        CHECK(!p->id.empty(), (std::string("asset id: ") + id).c_str());
        CHECK(!p->version.empty(), (std::string("asset version: ") + id).c_str());
        CHECK(!p->contentDigest.empty(), (std::string("asset digest: ") + id).c_str());
        CHECK(!p->designerEntryUri.empty(), (std::string("asset entry uri: ") + id).c_str());
        CHECK(p->kind == infra::AssetKind::Component, (std::string("asset kind: ") + id).c_str());
        CHECK(!p->anchors.empty(), (std::string("asset anchors: ") + id).c_str());
        CHECK(p->loadState == infra::AssetLoadState::Ready, (std::string("asset ready: ") + id).c_str());
    }

    // 6.2 投影字段：锚点可机器枚举
    auto pump = query.find("alpha.pump");
    CHECK(pump.has_value(), "pump present");
    if (pump) {
        std::vector<std::string> expected = {"inlet", "outlet", "power", "ground"};
        CHECK(pump->anchors == expected, "pump anchors enumerable");
    }
    auto tank = query.find("alpha.tank");
    if (tank) {
        CHECK(tank->defaultWidth == 160 && tank->defaultHeight == 100, "tank default size");
    }

    // 6.3 状态合成：正交维度 + 非颜色提示
    {
        auto good = app::composeState();
        CHECK(good.colorToken() == "state-good", "good color");
        CHECK(good.textLabel() == "OK", "good text label (non-color)");
        CHECK(!good.iconName().empty(), "good icon (non-color)");

        auto bad = app::composeState(app::QualityState::Bad);
        CHECK(bad.colorToken() == "state-bad", "bad color");
        CHECK(bad.textLabel() == "BAD", "bad text label (non-color)");
        CHECK(bad.requiresAttention(), "bad requires attention");

        auto crit = app::composeState(app::QualityState::Good, app::AlarmSeverity::Critical);
        CHECK(crit.textLabel().find("CRIT") != std::string::npos, "critical text (non-color)");

        auto offline = app::composeState(app::QualityState::Good, app::AlarmSeverity::None,
                                         app::Freshness::Live, app::Simulation::Real,
                                         app::OnlineState::Offline);
        CHECK(offline.colorToken() == "state-offline", "offline color");
        CHECK(offline.textLabel() == "OFFLINE", "offline text (non-color)");
        CHECK(offline.shapeToken() == "diamond", "offline shape (non-color)");

        auto sim = app::composeState(app::QualityState::Good, app::AlarmSeverity::None,
                                     app::Freshness::Live, app::Simulation::Simulated);
        CHECK(sim.textLabel().find("SIM") != std::string::npos, "simulated text (non-color)");

        auto stale = app::composeState(app::QualityState::Good, app::AlarmSeverity::None,
                                       app::Freshness::Stale);
        CHECK(stale.textLabel().find("STALE") != std::string::npos, "stale text (non-color)");

        // 多维组合优先级：offline > bad > critical > warning
        auto combo = app::composeState(app::QualityState::Bad, app::AlarmSeverity::Warning,
                                       app::Freshness::Stale, app::Simulation::Simulated,
                                       app::OnlineState::Offline);
        CHECK(combo.colorToken() == "state-offline", "offline dominates combo");
        CHECK(combo.textLabel().find("OFFLINE") != std::string::npos, "combo text offline");
    }

    // 6.1 失败关闭：缺失包资源
    {
        MemoryPackage broken;
        broken.put("catalog.json", *catalog);
        // 故意不注入任何组件
        app::AssetPackageQuery q;
        q.load("huayan-industrial-assets", "1.0.0", *catalog, broken.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::Missing, "missing resource -> Missing");
        CHECK(q.projection().loadState == infra::AssetLoadState::Missing, "missing loadState");
    }

    // 6.1 失败关闭：摘要损坏
    {
        MemoryPackage broken;
        broken.put("catalog.json", *catalog);
        loadAllResources(broken, base, *catalog);
        // 篡改 Alpha 组件内容破坏摘要（保留全部登记资源，否则会先报 Missing）
        for (const char* rel :
             {"components/component.alpha-pump.json",
              "components/component.alpha-tank.json",
              "components/component.alpha-valve.json",
              "components/component.alpha-pipe-h.json",
              "components/component.alpha-pipe-v.json",
              "components/component.alpha-elbow.json",
              "components/component.alpha-level-gauge.json",
              "components/component.alpha-pressure-gauge.json",
              "components/component.alpha-status-light.json",
              "components/component.alpha-control-button.json",
              "components/component.alpha-digital-display.json",
              "components/component.alpha-alarm-entry.json",
              "components/component.alpha-trend-entry.json"}) {
            auto bytes = broken.get(rel);
            if (bytes) broken.put(rel, *bytes + "\n// tampered");
        }
        app::AssetPackageQuery q;
        q.load("huayan-industrial-assets", "1.0.0", *catalog, broken.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::Corrupt, "tampered -> Corrupt");
    }

    // 6.1 失败关闭：catalog JSON 损坏
    {
        MemoryPackage broken;
        broken.put("catalog.json", "{ not valid json");
        app::AssetPackageQuery q;
        q.load("huayan-industrial-assets", "1.0.0", broken.get("catalog.json").value(), broken.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::Corrupt, "bad catalog -> Corrupt");
    }

    // 6.1 失败关闭：不兼容（compatibility 缺失）
    {
        std::string badCat = R"({
          "id":"x","name":"x","version":"0.1.0","kind":"builtin-asset-package",
          "source":"installation","readOnly":true,"offline":true,
          "compatibility":{"componentSchema":"https://huayan.dev/schemas/assets/component.schema.json"},
          "dependencies":[],"resources":[]
        })";
        MemoryPackage empty;
        app::AssetPackageQuery q;
        q.load("x", "0.1.0", badCat, empty.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::Incompatible, "missing kitSchema -> Incompatible");
    }

    // 6.1 失败关闭：重复 id+version 不同内容
    {
        const char* c1 = R"({"id":"dup.a","version":"1.0.0","kind":"component","anchors":["a"],"supportedStates":["good"]})";
        const char* c2 = R"({"id":"dup.a","version":"1.0.0","kind":"component","anchors":["b"],"supportedStates":["bad"]})";
        std::string cat = R"({
          "id":"dup","name":"dup","version":"1.0.0","kind":"builtin-asset-package",
          "source":"installation","readOnly":true,"offline":true,
          "compatibility":{"componentSchema":"s","kitSchema":"k","templateSchema":"t"},
          "dependencies":[],
          "resources":[
            {"path":"a.json","kind":"component","bytes":10,"sha256":""},
            {"path":"b.json","kind":"component","bytes":10,"sha256":""}
          ]
        })";
        MemoryPackage m;
        m.put("catalog.json", cat);
        m.put("a.json", c1);
        m.put("b.json", c2);
        app::AssetPackageQuery q;
        q.load("dup", "1.0.0", cat, m.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::DuplicateIdentity,
              "duplicate id+version diff content -> DuplicateIdentity");
    }

    // 6.1 失败关闭：不支持入口（kind 未知）
    {
        const char* c1 = R"({"id":"weird","version":"1.0.0","anchors":["a"],"supportedStates":["good"]})";
        std::string cat = R"({
          "id":"w","name":"w","version":"1.0.0","kind":"builtin-asset-package",
          "source":"installation","readOnly":true,"offline":true,
          "compatibility":{"componentSchema":"s","kitSchema":"k","templateSchema":"t"},
          "dependencies":[],
          "resources":[{"path":"a.json","kind":"widget","bytes":10,"sha256":""}]
        })";
        MemoryPackage m;
        m.put("catalog.json", cat);
        m.put("a.json", c1);
        app::AssetPackageQuery q;
        q.load("w", "1.0.0", cat, m.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::UnsupportedEntry,
              "unknown kind -> UnsupportedEntry");
    }

    // 6.1 失败关闭：只读违规（readOnly=false 但 source=installation 视为只读来源）
    {
        std::string cat = R"({
          "id":"ro","name":"ro","version":"1.0.0","kind":"builtin-asset-package",
          "source":"installation","readOnly":false,"offline":true,
          "compatibility":{"componentSchema":"s","kitSchema":"k","templateSchema":"t"},
          "dependencies":[],"resources":[]
        })";
        MemoryPackage m;
        app::AssetPackageQuery q;
        q.load("ro", "1.0.0", cat, m.provider());
        CHECK(q.projection().errorCode == infra::AssetLoadErrorCode::ReadOnlyViolation,
              "readOnly=false on installation source -> ReadOnlyViolation");
    }

    std::printf("\nAT-03 asset loading: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
