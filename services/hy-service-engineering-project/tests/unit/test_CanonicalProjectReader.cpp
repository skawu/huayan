// #973（TD-03）：canonical content.data -> 运行时结构化读取（ingestion）回归。
//
// 验证 extractDataSources 从 opaque data slot 抽取 dataSources 数组，且与
// LegacyProjectConverter（#960）写入 content.data 的落点一致。夹具为测试目录内
// 虚构数据，不构成规范事实源。

#include <huayan/infrastructure/engineering/CanonicalProjectReader.h>

#include <huayan/domain/engineering/ProjectDocument.h>

#include <iostream>
#include <string>

namespace {

using huayan::infrastructure::engineering::CanonicalDataSourceNode;
using huayan::infrastructure::engineering::extractDataSources;
using huayan::infrastructure::engineering::CanonicalTrendConfig;
using huayan::infrastructure::engineering::extractTrendConfigs;

int g_tests = 0;
int g_pass = 0;

void check(bool condition, const char* name)
{
    ++g_tests;
    if (condition) {
        ++g_pass;
        std::cout << "  [PASS] " << name << '\n';
    } else {
        std::cout << "  [FAIL] " << name << '\n';
    }
}

}  // namespace

int main()
{
    // ── case 1: 基本抽取（字段对齐遗留 DataSourceNode）──────────────────────
    {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.data = R"({"tags":[{"name":"x"}],"dataSources":[{"type":"mock","id":"ds1","label":"Mock","enabled":true,"pollingIntervalMs":500,"config":{"a":1},"tagMappings":[{"tagName":"t1"}]}]})";
        const auto v = extractDataSources(doc);
        check(v.size() == 1, "case1 one data source extracted");
        if (!v.empty()) {
            const CanonicalDataSourceNode& n = v.front();
            check(n.type == "mock", "case1 type");
            check(n.id == "ds1", "case1 id");
            check(n.label == "Mock", "case1 label");
            check(n.enabled, "case1 enabled");
            check(n.pollingIntervalMs == 500, "case1 pollingIntervalMs");
            check(!n.config.empty(), "case1 config preserved as JSON text");
            check(n.tagMappings.size() == 1, "case1 one tag mapping");
        }
    }

    // ── case 2: 缺失 dataSources -> 空（不静默失败，也不抛）────────────────
    {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.data = R"({"tags":[]})";
        check(extractDataSources(doc).empty(), "case2 missing dataSources -> empty");
    }

    // ── case 3: 空 / 损坏 JSON -> 空（不抛异常）────────────────────────────
    {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.data = "{not-json";
        check(extractDataSources(doc).empty(), "case3 malformed -> empty");
    }

    // ── case 4: 多个数据源按序抽取 ─────────────────────────────────────────
    {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.data =
            R"({"dataSources":[{"type":"mqtt","id":"d2"},{"type":"opcua","id":"d3"}]})";
        const auto v = extractDataSources(doc);
        check(v.size() == 2, "case4 two data sources");
        if (v.size() == 2) {
            check(v[0].id == "d2" && v[1].id == "d3", "case4 ids preserve order");
        }
    }

    // ── case 5: 非对象元素被跳过，其余保留 ────────────────────────────────
    {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.data = R"({"dataSources":[42,{"type":"mock","id":"ok"}]})";
        const auto v = extractDataSources(doc);
        check(v.size() == 1 && v.front().id == "ok", "case5 non-object skipped");
        }

        // ── case 6: trendConfigs 基本抽取（字段对齐 legacy trendConfig）──────────
        {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.monitoring =
            R"({"trendConfigs":[{"id":"t1","tagName":"temp","label":"Temp","sampleIntervalMs":500,"maxSamples":120,"color":"#ff0000","enabled":true,"unit":"C","scaleMin":-10,"scaleMax":50}]})";
        const auto v = extractTrendConfigs(doc);
        check(v.size() == 1, "case6 one trend config extracted");
        if (!v.empty()) {
            const CanonicalTrendConfig& t = v.front();
            check(t.id == "t1", "case6 id");
            check(t.tagName == "temp", "case6 tagName");
            check(t.label == "Temp", "case6 label");
            check(t.sampleIntervalMs == 500, "case6 sampleIntervalMs");
            check(t.maxSamples == 120, "case6 maxSamples");
            check(t.color == "#ff0000", "case6 color");
            check(t.enabled, "case6 enabled");
            check(t.unit == "C", "case6 unit");
            check(t.scaleMin == -10.0, "case6 scaleMin");
            check(t.scaleMax == 50.0, "case6 scaleMax");
        }
        }

        // ── case 7: 缺失 trendConfigs -> 空 ─────────────────────────────────────
        {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.monitoring = R"({"alarmRules":[]})";
        check(extractTrendConfigs(doc).empty(), "case7 missing trendConfigs -> empty");
        }

        // ── case 8: 空 / 损坏 monitoring JSON -> 空 ─────────────────────────────
        {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.monitoring = "{not-json";
        check(extractTrendConfigs(doc).empty(), "case8 malformed -> empty");
        }

        // ── case 9: 多个 trendConfig 按序抽取 ───────────────────────────────────
        {
        ::huayan::domain::engineering::ProjectDocument doc;
        doc.content.monitoring =
            R"({"trendConfigs":[{"id":"a","tagName":"x"},{"id":"b","tagName":"y"}]})";
        const auto v = extractTrendConfigs(doc);
        check(v.size() == 2, "case9 two trend configs");
        if (v.size() == 2) {
            check(v[0].id == "a" && v[1].id == "b", "case9 ids preserve order");
        }
        }

        return g_pass == g_tests ? 0 : 1;
}
