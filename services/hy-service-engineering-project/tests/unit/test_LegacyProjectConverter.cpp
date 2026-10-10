// #960：LegacyProjectV0 / 历史 Qt wrapper → canonical ProjectDocument 转换矩阵回归。
//
// 覆盖冻结矩阵（5586751419 §Focused mandatory matrix 1~12）与
// 5584296063 的强制负向用例。夹具全部为测试目录内虚构数据，不构成规范事实源。

#include <huayan/infrastructure/engineering/LegacyProjectConverter.h>

#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <rapidjson/document.h>

#include <iostream>
#include <string>
#include <vector>

namespace {

using huayan::domain::engineering::isCanonicalId;
using huayan::infrastructure::engineering::LegacyConversionRequest;
using huayan::infrastructure::engineering::LegacyConversionResult;
using huayan::infrastructure::engineering::LegacyIdentityMapping;
using huayan::infrastructure::engineering::LegacyProjectConverter;
using huayan::infrastructure::engineering::LegacySourceShape;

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

bool hasReason(const LegacyConversionResult& r, const char* path, const char* reason)
{
    for (const auto& d : r.diagnostics) {
        if (d.path == path && d.reason == reason) return true;
    }
    return false;
}

bool contains(const std::string& text, const std::string& needle)
{
    return text.find(needle) != std::string::npos;
}

const char* kBareUuid = "7f1c2f9e-3a4b-4c5d-8e6f-1a2b3c4d5e6f";
const char* kRemapUuid = "3f8a1b4c-7d2e-4f9a-b1c3-9d8e7f6a5b4c";
const char* kPageUuid = "1c9d5e2a-6b7f-4c8d-9e0a-2b3c4d5e6f70";

/// 最小合法 bare legacy root（字段齐备；page id 默认已是 canonical，见 R3-3）。
std::string bareRoot(const std::string& projectId,
                     const std::string& entryPageId = kPageUuid,
                     const std::string& schemaVersion = "1.1",
                     const std::string& pageId = kPageUuid)
{
    return R"({"schemaVersion":")" + schemaVersion + R"(","projectId":")" + projectId + R"(",)"
           R"("name":"Legacy Demo","entryPageId":")" + entryPageId + R"(",)"
           R"("designResolution":{"width":1024,"height":768},"theme":{"mode":"dark"},)"
           R"("pages":[{"id":")" + pageId + R"(","title":"Overview","items":[]}],)"
           R"("tags":[{"name":"line.speed","dataType":"double"}],)"
           R"("dataSources":[{"type":"mock","id":"ds1","label":"Mock"}],)"
           R"("alarmRules":[{"id":"a1","tagName":"line.speed","condition":">"}],)"
           R"("trendConfig":[{"id":"t1","tagName":"line.speed"}]})";
}

/// 已证明的 legacy 1.0 形态（legacy_project.json 语义：无 theme，page/project id 均为自由字符串）。
std::string legacy10Root(const std::string& projectId, const std::string& pageId,
                         bool withTheme = false)
{
    std::string theme = withTheme ? R"(,"theme":{"mode":"dark"})" : "";
    return R"({"schemaVersion":"1.0","projectId":")" + projectId + R"(",)"
           R"("name":"Legacy 1.0 Demo","entryPageId":")" + pageId + R"(",)"
           R"("designResolution":{"width":1024,"height":768})" + theme + R"(,)"
           R"("pages":[{"id":")" + pageId + R"(","title":"Overview","items":[]}],)"
           R"("tags":[{"name":"legacy.tag","dataType":"double"}],)"
           R"("dataSources":[],"alarmRules":[],"trendConfig":[]})";
}

LegacyConversionRequest baseRequest(LegacySourceShape shape = LegacySourceShape::BareLegacyProjectV0)
{
    LegacyConversionRequest req;
    req.shape = shape;
    req.committedAt = "2026-09-09T00:00:00Z";
    req.committedBy = "hr-dev-01";
    return req;
}

/// canonical 输出必须严格 7 envelopes（无 legacy 镜像、无双写根）。
int countRootKeys(const std::string& canonicalJson)
{
    rapidjson::Document d;
    if (d.Parse(canonicalJson.c_str()).HasParseError() || !d.IsObject()) return -1;
    return static_cast<int>(d.MemberCount());
}

}  // namespace

int main()
{
    std::cout << "=== test_LegacyProjectConverter (#960 legacy -> canonical matrix) ===\n\n";

    // ── case 1: bare root + valid UUID identity -> PASS（身份保留）─────────
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid), baseRequest());
        check(r.ok(), "case1 bare UUID identity converts");
        check(r.document.metadata.id.value == kBareUuid, "case1 identity preserved");
        check(isCanonicalId(r.document.metadata.id.value), "case1 metadata.id is canonical");
        check(r.document.metadata.name == "Legacy Demo", "case1 name mapped to metadata.name");
        const std::string text =
            huayan::infrastructure::engineering::ProjectRepository::serializeProject(r.document);
        check(countRootKeys(text) == 4, "case1 canonical root has no legacy mirror envelopes");
        check(contains(text, "\"schemaVersion\":\"1.0.0\""), "case1 canonical schemaVersion 1.0.0");
    }

    // ── case 2: bare root + non-UUID identity + IdentityMap -> PASS（授权 remap）
    {
        LegacyConversionRequest req = baseRequest();
        req.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot("legacy-project"), req);
        check(r.ok(), "case2 non-UUID identity converts with authorized remap");
        check(r.document.metadata.id.value == kRemapUuid, "case2 remapped canonical id used");
        check(contains(r.document.content.provenance, "REMAP_WITH_IDENTITY_MAP"),
              "case2 provenance records remap policy");
        check(contains(r.document.content.provenance, "legacy-project"),
              "case2 provenance retains source identity");
    }

    // ── case 3: non-UUID identity 无 IdentityMap -> FAIL（不得 slug/hash）──
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot("legacy-project"), baseRequest());
        check(!r.ok(), "case3 non-UUID identity without map fails closed");
        check(hasReason(r, "projectId", "identity-remap-required"),
              "case3 fail reason identity-remap-required");
        check(!r.diagnostics.empty() && r.diagnostics.front().sourceIdentity == "legacy-project",
              "case3 diagnostic carries source identity context");
    }

    // ── case 4: 空 projectId -> FAIL ───────────────────────────────────────
    {
        LegacyConversionResult r = LegacyProjectConverter::convert(bareRoot(""), baseRequest());
        check(!r.ok(), "case4 empty projectId fails");
        check(hasReason(r, "projectId", "invalid-identity"), "case4 fail reason invalid-identity");
    }

    // ── case 5: owned reference（page）经 IdentityMap 重写 PASS ────────────
    {
        LegacyConversionRequest req = baseRequest();
        req.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        req.identityMap.push_back(LegacyIdentityMapping{"overview", kPageUuid, "page"});
        LegacyConversionResult r =
            LegacyProjectConverter::convert(
                bareRoot("legacy-project", "overview", "1.1", "overview"), req);
        check(r.ok(), "case5 mapped owned reference converts");
        check(contains(r.document.content.presentation, kPageUuid),
              "case5 page id rewritten through IdentityMap");
        check(contains(r.document.content.presentation, "\"entryPageId\":\"" + std::string(kPageUuid) + "\""),
              "case5 entryPageId follows IdentityMap rewrite");
    }

    // ── case 6: owned reference 未映射 -> FAIL ─────────────────────────────
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid, "ghost-page"), baseRequest());
        check(!r.ok(), "case6 unmapped entryPageId fails closed");
        check(hasReason(r, "entryPageId", "unmapped-owned-reference"),
              "case6 fail reason unmapped-owned-reference");
    }

    // ── case 7: presentation 归属（pages/theme/designResolution/entryPageId）─
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid), baseRequest());
        check(r.ok(), "case7 bare root converts");
        check(contains(r.document.content.presentation, "\"pages\""), "case7 pages in presentation");
        check(contains(r.document.content.presentation, "\"theme\""), "case7 theme in presentation");
        check(contains(r.document.content.presentation, "\"designResolution\""),
              "case7 designResolution in presentation");
        check(contains(r.document.content.presentation, "\"entryPageId\""),
              "case7 entryPageId in presentation");
        check(!contains(r.document.content.data, "\"theme\""), "case7 theme not leaked into data");
    }

    // ── case 8: data 归属（tags/dataSources）───────────────────────────────
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid), baseRequest());
        check(r.ok(), "case8 bare root converts");
        check(contains(r.document.content.data, "\"tags\""), "case8 tags in data");
        check(contains(r.document.content.data, "\"dataSources\""), "case8 dataSources in data");
        check(!contains(r.document.content.presentation, "\"dataSources\""),
              "case8 dataSources not leaked into presentation");
    }

    // ── case 9: monitoring 归属（alarmRules/trendConfig）───────────────────
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid), baseRequest());
        check(r.ok(), "case9 bare root converts");
        check(contains(r.document.content.monitoring, "\"alarmRules\""),
              "case9 alarmRules in monitoring");
        check(contains(r.document.content.monitoring, "\"trendConfigs\""),
              "case9 trend list normalized as trendConfigs in monitoring");
    }

    // ── case 10: 历史 Qt wrapper 受支持字段 -> PASS ────────────────────────
    {
        const std::string wrapper =
            R"({"documentVersion":"1.1.0","documentType":"huayan-project","storageFormat":"json",)"
            R"("project":)" + bareRoot(kBareUuid) + R"(})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            wrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok(), "case10 supported wrapper fields convert");
        check(contains(r.document.content.provenance, "historical-qt-wrapper"),
              "case10 provenance records wrapper shape");
        check(contains(r.document.content.provenance, "1.1.0"),
              "case10 wrapper documentVersion kept as provenance");
    }

    // ── case 11: wrapper 未知字段 -> FAIL（不静默丢弃）────────────────────
    {
        const std::string wrapper =
            R"({"documentVersion":"1.1.0","someUnknownWrapperFact":{"a":1},)"
            R"("project":)" + bareRoot(kBareUuid) + R"(})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            wrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r.ok(), "case11 unknown wrapper field fails");
        check(hasReason(r, "someUnknownWrapperFact", "unsupported-wrapper-field"),
              "case11 fail reason unsupported-wrapper-field with source path");
    }

    // ── case 12: 形状错配 / 缺 project -> FAIL ─────────────────────────────
    {
        const std::string wrapper = R"({"documentVersion":"1.1.0","project":)" + bareRoot(kBareUuid) + R"(})";
        LegacyConversionResult r1 = LegacyProjectConverter::convert(wrapper, baseRequest());
        check(!r1.ok() && hasReason(r1, "$", "shape-mismatch"), "case12 bare classification on wrapper fails");

        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            bareRoot(kBareUuid), baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r2.ok() && hasReason(r2, "project", "missing-legacy-project"),
              "case12 wrapper classification on bare root fails");
    }

    // ── case 13: malformed JSON / 错误类型 / 不支持 legacy 版本 -> FAIL ─────
    {
        LegacyConversionResult r1 = LegacyProjectConverter::convert("{not-json", baseRequest());
        check(!r1.ok() && hasReason(r1, "$", "malformed-json"), "case13 malformed json fails");

        const std::string wrongType =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"x","entryPageId":"overview","designResolution":{"width":1,"height":1},)"
            R"("theme":{},"pages":"not-an-array"})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(wrongType, baseRequest());
        check(!r2.ok() && hasReason(r2, "pages", "invalid-field-type"),
              "case13 wrong field type fails");

        LegacyConversionResult r3 =
            LegacyProjectConverter::convert(bareRoot(kBareUuid, kPageUuid, "9.9"), baseRequest());
        check(!r3.ok() && hasReason(r3, "schemaVersion", "unsupported-legacy-schema-version"),
              "case13 unsupported legacy schemaVersion fails");

        LegacyConversionResult r4 = LegacyProjectConverter::convert(
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"x","entryPageId":"overview","designResolution":{"width":1,"height":1},)"
            R"("theme":{},"pages":[{"id":"overview"}],"unknownFutureField":true})",
            baseRequest());
        check(!r4.ok() && hasReason(r4, "unknownFutureField", "unsupported-legacy-field"),
              "case13 unknown legacy field is never silently dropped");
    }

    // ── case 14: 迁移修订事实缺失 -> FAIL（无隐式默认）─────────────────────
    {
        LegacyConversionRequest req = baseRequest();
        req.committedBy.clear();
        LegacyConversionResult r = LegacyProjectConverter::convert(bareRoot(kBareUuid), req);
        check(!r.ok() && hasReason(r, "revision", "missing-migration-commit-facts"),
              "case14 missing migration commit facts fails");
    }

    // ── case 15: 输出经 canonical writer/reader 往返 + 兼容矩阵完整性 ───────
    {
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid), baseRequest());
        check(r.ok(), "case15 conversion succeeds");
        const std::string text =
            huayan::infrastructure::engineering::ProjectRepository::serializeProject(r.document);
        auto reopened =
            huayan::infrastructure::engineering::ProjectRepository::deserializeProject(text);
        check(reopened.metadata.id.value == r.document.metadata.id.value,
              "case15 canonical round-trip preserves identity");
        check(reopened.content.presentation == r.document.content.presentation,
              "case15 canonical round-trip preserves presentation");
        check(reopened.content.provenance == r.document.content.provenance,
              "case15 canonical round-trip preserves provenance");

        const auto matrix = huayan::infrastructure::engineering::legacyCompatibilityMatrix();
        check(matrix.size() >= 15, "case15 compatibility matrix is populated");
        int normalizedEntries = 0;
        for (const auto& rule : matrix) {
            if (rule.klass
                == huayan::infrastructure::engineering::LegacyFieldClass::Normalized) {
                ++normalizedEntries;
            }
        }
        check(normalizedEntries >= 5,
              "case15 matrix classifies structural-default wrapper facts as Normalized");
    }

    // ── case 16（round-2）：C++ ProjectDocument::toJson() 真实形态 -> PASS ──
    {
        const std::string producerWrapper =
            R"({"documentVersion":"1.0.0","documentType":"huayan-project","storageFormat":"json",)"
            R"("project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0") + R"(,)"
            R"("deploymentProfile":{"mode":"single","mqtt_broker":"","backend_image":"",)"
            R"("data_dir":"","log_dir":""},"metadata":{}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            producerWrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok(), "case16 real C++ producer wrapper converts");
        check(contains(r.document.content.provenance, "structural-default-deployment-profile"),
              "case16 default deploymentProfile normalized with provenance");
        check(contains(r.document.content.provenance, "empty-structural-default"),
              "case16 empty wrapper metadata normalized with provenance");
        check(r.document.metadata.id.value == kBareUuid, "case16 identity preserved");
    }

    // ── case 17（round-2）：DesignerProjectIO 形态 -> PASS 且归属正确 ──────
    {
        const std::string project =
            R"({"schemaVersion":"1.0.0","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Producer Shaped Demo","description":"fictional legacy description",)"
            R"("author":"fictional-author","createdAt":"2026-01-02T03:04:05Z",)"
            R"("modifiedAt":"2026-02-03T04:05:06Z","version":"0.9.9",)"
            R"("entryPageId":")" + std::string(kPageUuid) + R"(",)"
            R"("designResolution":{"width":1280,"height":720},)"
            R"("theme":{"mode":"light"},"pages":[{"id":")" + std::string(kPageUuid)
                + R"(","title":"Overview","items":[]}],)"
            R"("trendConfigs":[{"id":"t1","tagName":"fictional.tag"}]})";
        const std::string producerWrapper =
            R"({"documentVersion":"1.0.0","documentType":"huayan-project","storageFormat":"json",)"
            R"("project":)" + project + R"(,"metadata":{}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            producerWrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok(), "case17 DesignerProjectIO shaped input converts");
        check(r.document.metadata.description == "fictional legacy description",
              "case17 description -> metadata.description");
        check(contains(r.document.content.monitoring, "\"trendConfigs\""),
              "case17 trendConfigs alias normalized into monitoring");
        const std::string& prov = r.document.content.provenance;
        check(contains(prov, "fictional-author") && contains(prov, "0.9.9"),
              "case17 author/version kept as non-authoritative provenance");
        check(r.document.metadata.version == "1.0.0",
              "case17 legacy version must not become metadata.version");
        check(r.document.metadata.createdBy.empty() && r.document.metadata.createdAt == 0,
              "case17 legacy author/createdAt must not become metadata.created*");
        check(r.document.revision.committedBy == "hr-dev-01",
              "case17 migration revision remains independently supplied");
    }

    // ── case 18（round-2）：非默认 deployment -> FAIL ─────────────────────
    {
        const std::string wrapper =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"deploymentProfile":{"mode":"separated","mqtt_broker":"","backend_image":"",)"
              R"("data_dir":"","log_dir":""},"metadata":{}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            wrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r.ok(), "case18 non-default deployment fails closed");
        check(hasReason(r, "deploymentProfile", "non-default-deployment-fact"),
              "case18 fail reason non-default-deployment-fact with source path");

        const std::string wrapper2 =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"deploymentProfile":{"mode":"single","mqtt_broker":"tcp://fictional:1883",)"
              R"("backend_image":"","data_dir":"","log_dir":""},"metadata":{}})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            wrapper2, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r2.ok() && hasReason(r2, "deploymentProfile", "non-default-deployment-fact"),
              "case18 non-empty broker also fails closed");
    }

    // ── case 19（round-3 调整）：非空 wrapper metadata 无损保留为来源 provenance
    {
        const std::string wrapper =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"metadata":{"sample":true,"productVersion":"0.9.9","sampleRole":"fictional"}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            wrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok(), "case19 non-empty wrapper metadata converts as source provenance");
        const std::string& prov = r.document.content.provenance;
        check(contains(prov, "wrapperMetadata"), "case19 wrapperMetadata kept in provenance");
        check(contains(prov, "productVersion") && contains(prov, "fictional"),
              "case19 wrapper metadata preserved losslessly");
        check(contains(prov, "preserved-non-authoritative"),
              "case19 preservation recorded as non-authoritative");
        check(r.document.metadata.description.empty()
                  && r.document.metadata.industry.empty()
                  && r.document.metadata.scenario.empty(),
              "case19 wrapper metadata must not populate canonical metadata");
        check(r.document.revision.committedBy == "hr-dev-01"
                  && r.document.revision.changeSummary.find("legacy migration") == 0,
              "case19 wrapper metadata must not populate revision authority");

        const std::string malformed =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"metadata":"not-an-object"})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            malformed, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r2.ok() && hasReason(r2, "metadata", "invalid-field-type"),
              "case19 malformed wrapper metadata fails deterministically");
    }

    // ── case 20（round-2）：非空 fbTypes / deviceModel -> 透明保留进 extensions（#2972 B）──
    {
        const std::string wrapper =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"metadata":{},"fbTypes":{"FB_TOF":true}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            wrapper, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok() && !r.document.extensions["legacy.fbTypes"].empty(),
              "case20 non-empty fbTypes preserved transparently into extensions (B)");

        const std::string wrapper2 =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"metadata":{},"deviceModel":{"PLC1":{}}})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            wrapper2, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r2.ok() && !r2.document.extensions["legacy.deviceModel"].empty(),
              "case20 non-empty deviceModel preserved transparently into extensions (B)");
    }

    // ── case 21（round-2）：trendConfig + trendConfigs 同时出现 -> FAIL ────
    {
        const std::string project =
            R"({"schemaVersion":"1.0.0","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Ambiguous Trend Demo","entryPageId":"overview",)"
            R"("designResolution":{"width":800,"height":600},"theme":{},)"
            R"("pages":[{"id":"overview"}],"trendConfig":[{"id":"t1"}],)"
            R"("trendConfigs":[{"id":"t2"}]})";
        LegacyConversionResult r = LegacyProjectConverter::convert(project, baseRequest());
        check(!r.ok(), "case21 dual trend alias fails closed");
        check(hasReason(r, "trendConfig", "ambiguous-trend-config-alias"),
              "case21 fail reason ambiguous-trend-config-alias with source path");
    }

    // ── case 22（round-3）：legacy 版本集合 1.0/1.0.0/1.1/1.2 ─────────────
    {
        for (const char* v : {"1.0", "1.0.0", "1.1", "1.2"}) {
            LegacyConversionResult r =
                LegacyProjectConverter::convert(bareRoot(kBareUuid, kPageUuid, v), baseRequest());
            check(r.ok(), (std::string("case22 supported legacy version ") + v + " converts").c_str());
        }
        LegacyConversionResult rFuture =
            LegacyProjectConverter::convert(bareRoot(kBareUuid, kPageUuid, "2.0"), baseRequest());
        check(!rFuture.ok()
                  && hasReason(rFuture, "schemaVersion", "unsupported-legacy-schema-version"),
              "case22 future/unknown version fails closed");
    }

    // ── case 23（round-2）：deployment 历史别名 ───────────────────────────
    {
        const std::string aliasOnly =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"deployment":{"mode":"single","mqtt_broker":"","backend_image":"",)"
              R"("data_dir":"","log_dir":""},"metadata":{}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            aliasOnly, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r.ok(), "case23 default historical 'deployment' alias converts");

        const std::string both =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"deployment":{"mode":"single"},"deploymentProfile":{"mode":"single"},)"
              R"("metadata":{}})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            both, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r2.ok() && hasReason(r2, "deployment", "ambiguous-deployment-alias"),
              "case23 dual deployment alias fails closed");
    }

    // ── case 24（round-3）：legacy 1.0 形态（无 theme + 自由字符串 id）─────
    {
        LegacyConversionRequest req = baseRequest();
        req.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        req.identityMap.push_back(LegacyIdentityMapping{"overview", kPageUuid, "page"});
        LegacyConversionResult r =
            LegacyProjectConverter::convert(legacy10Root("legacy-project", "overview"), req);
        check(r.ok(), "case24 proven legacy 1.0 shape converts with project+page IdentityMap");
        check(contains(r.document.content.presentation, "\"theme\":{}"),
              "case24 missing 1.0 theme normalized to {}");
        check(contains(r.document.content.provenance, "legacy-1.0-default-empty-theme"),
              "case24 theme default recorded in provenance");
        check(contains(r.document.content.presentation, kPageUuid),
              "case24 page id remapped through page IdentityMap");
        check(r.document.metadata.id.value == kRemapUuid, "case24 project id remapped");

        // 同一 1.0 输入缺 page IdentityMap -> FAIL
        LegacyConversionRequest noMap = baseRequest();
        noMap.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        LegacyConversionResult r2 =
            LegacyProjectConverter::convert(legacy10Root("legacy-project", "overview"), noMap);
        check(!r2.ok(), "case24 missing page IdentityMap fails closed");
        check(hasReason(r2, "pages[].id", "identity-remap-required"),
              "case24 fail reason identity-remap-required on pages[].id");

        // 1.0 缺 theme 归一化不得推广：缺 designResolution 仍失败
        std::string noResolution = "{\"schemaVersion\":\"1.0\",\"projectId\":\"";
        noResolution += kBareUuid;
        noResolution += "\",\"name\":\"x\",\"entryPageId\":\"";
        noResolution += kPageUuid;
        noResolution += "\",\"pages\":[{\"id\":\"";
        noResolution += kPageUuid;
        noResolution += "\"}]}";
        LegacyConversionResult r3 = LegacyProjectConverter::convert(noResolution, baseRequest());
        check(!r3.ok() && hasReason(r3, "designResolution", "missing-required-legacy-field"),
              "case24 missing designResolution still fails (no generalized forgiveness)");
    }

    // ── case 25（round-3）：无字符串 fallback ─────────────────────────────
    {
        // entryPageId 与 pages[].id 字面一致但均非 canonical 且无映射 -> FAIL
        LegacyConversionResult r =
            LegacyProjectConverter::convert(bareRoot(kBareUuid, "overview", "1.1", "overview"),
                                            baseRequest());
        check(!r.ok(), "case25 matching free-string page/entry ids without map fail");
        check(hasReason(r, "pages[].id", "identity-remap-required"),
              "case25 no string-presence fallback for page identity");

        // canonical page id 可无映射直接保留
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            bareRoot(kBareUuid, kPageUuid, "1.1", kPageUuid), baseRequest());
        check(r2.ok(), "case25 canonical page id preserved without remap");
        check(contains(r2.document.content.presentation, kPageUuid),
              "case25 canonical page id kept in presentation");

        // entryPageId 非 canonical 且无映射 -> FAIL（即使 page 已 canonical）
        LegacyConversionResult r3 = LegacyProjectConverter::convert(
            bareRoot(kBareUuid, "overview", "1.1", kPageUuid), baseRequest());
        check(!r3.ok() && hasReason(r3, "entryPageId", "unmapped-owned-reference"),
              "case25 entryPageId without page mapping fails");
    }

    // ── case 26（round-3）：round-2 边界保持不变 ─────────────────────────
    {
        const std::string nonDefault =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"deploymentProfile":{"mode":"separated"},"metadata":{}})";
        LegacyConversionResult r = LegacyProjectConverter::convert(
            nonDefault, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(!r.ok() && hasReason(r, "deploymentProfile", "non-default-deployment-fact"),
              "case26 non-default deployment still fail-closed");

        const std::string fb =
            R"({"documentVersion":"1.0.0","project":)" + bareRoot(kBareUuid, kPageUuid, "1.0.0")
            + R"(,"metadata":{},"fbTypes":{"FB_TOF":true}})";
        LegacyConversionResult r2 = LegacyProjectConverter::convert(
            fb, baseRequest(LegacySourceShape::HistoricalQtWrapper));
        check(r2.ok() && !r2.document.extensions["legacy.fbTypes"].empty(),
              "case26 non-empty fbTypes preserved transparently into extensions (B)");
    }

    // ── case 27（Round-4）：IdentityMap 完整性三项 fail-closed ───────────
    {
        // (a) 同一 (sourceId, targetKind) 重复 → duplicate-identity-map-source
        LegacyConversionRequest dup = baseRequest();
        dup.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        dup.identityMap.push_back(LegacyIdentityMapping{"legacy-project", kBareUuid, "project"});
        LegacyConversionResult r1 =
            LegacyProjectConverter::convert(bareRoot("legacy-project"), dup);
        check(!r1.ok(), "case27a duplicate (sourceId,targetKind) fails");
        check(hasReason(r1, "identityMap", "duplicate-identity-map-source"),
              "case27a reason duplicate-identity-map-source");

        // 即使重复条目的 target 完全相同也必须失败（不得静默取首个匹配）
        LegacyConversionRequest dupSame = baseRequest();
        dupSame.identityMap.push_back(
            LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        dupSame.identityMap.push_back(
            LegacyIdentityMapping{"legacy-project", kRemapUuid, "project"});
        LegacyConversionResult r1b =
            LegacyProjectConverter::convert(bareRoot("legacy-project"), dupSame);
        check(!r1b.ok() && hasReason(r1b, "identityMap", "duplicate-identity-map-source"),
              "case27a identical duplicate also fails");

        // (b) 最终页面身份碰撞 → page-identity-collision
        std::string twoPagesSameId =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Duplicate Page Demo","entryPageId":"overview",)"
            R"("designResolution":{"width":1024,"height":768},"theme":{"mode":"dark"},)"
            R"("pages":[{"id":"overview","title":"A","items":[]},)"
            R"({"id":"overview","title":"B","items":[]}]})";
        LegacyConversionRequest pageReq = baseRequest();
        pageReq.identityMap.push_back(LegacyIdentityMapping{"overview", kPageUuid, "page"});
        LegacyConversionResult r2 =
            LegacyProjectConverter::convert(twoPagesSameId, pageReq);
        check(!r2.ok(), "case27b final page identity collision fails");
        check(hasReason(r2, "pages[].id", "page-identity-collision"),
              "case27b reason page-identity-collision");

        // (c) project 映射单源/单目标完整性 → identity-map-target-collision
        LegacyConversionRequest projReq = baseRequest();
        projReq.identityMap.push_back(LegacyIdentityMapping{"p1", kRemapUuid, "project"});
        projReq.identityMap.push_back(LegacyIdentityMapping{"p2", kRemapUuid, "project"});
        LegacyConversionResult r3 = LegacyProjectConverter::convert(bareRoot("p1"), projReq);
        check(!r3.ok(), "case27c project target collision fails");
        check(hasReason(r3, "identityMap", "identity-map-target-collision"),
              "case27c reason identity-map-target-collision");
    }

    // ── case 28（Round-5）：三种独立 page 碰撞形状（既有诊断，无新语义）──
    {
        constexpr const char* kOtherUuid = "2b1f0e3d-4c5a-4b6d-9e7f-8a9b0c1d2e3f";

        // (a) 两个页面已是**同一 canonical id**（无映射）→ page-identity-collision
        std::string bothCanonical =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Duplicate Canonical Pages","entryPageId":")" + std::string(kPageUuid)
            + R"(",)"
            R"("designResolution":{"width":1024,"height":768},"theme":{},)"
            R"("pages":[{"id":")" + std::string(kPageUuid) + R"(","title":"A","items":[]},)"
            R"({"id":")" + std::string(kPageUuid) + R"(","title":"B","items":[]}]})";
        LegacyConversionResult ra =
            LegacyProjectConverter::convert(bothCanonical, baseRequest());
        check(!ra.ok(), "case28a duplicate already-canonical page ids fail");
        check(hasReason(ra, "pages[].id", "page-identity-collision"),
              "case28a reason page-identity-collision");

        // (b) 一个 canonical page id 与某个 legacy 页映射后的 target 相同 → 碰撞
        std::string canonicalPlusMapped =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Canonical Plus Mapped","entryPageId":")" + std::string(kPageUuid)
            + R"(",)"
            R"("designResolution":{"width":1024,"height":768},"theme":{},)"
            R"("pages":[{"id":")" + std::string(kPageUuid) + R"(","title":"A","items":[]},)"
            R"({"id":"overview","title":"B","items":[]}]})";
        LegacyConversionRequest rbReq = baseRequest();
        rbReq.identityMap.push_back(LegacyIdentityMapping{"overview", kPageUuid, "page"});
        LegacyConversionResult rb =
            LegacyProjectConverter::convert(canonicalPlusMapped, rbReq);
        check(!rb.ok(), "case28b canonical id colliding with mapped target fails");
        check(hasReason(rb, "pages[].id", "page-identity-collision"),
              "case28b reason page-identity-collision");

        // (c) 两个**不同** legacy 页映射到同一 target → 碰撞
        std::string twoSourcesOneTarget =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Two Sources One Target","entryPageId":"alpha",)"
            R"("designResolution":{"width":1024,"height":768},"theme":{},)"
            R"("pages":[{"id":"alpha","title":"A","items":[]},)"
            R"({"id":"beta","title":"B","items":[]}]})";
        LegacyConversionRequest rcReq = baseRequest();
        rcReq.identityMap.push_back(LegacyIdentityMapping{"alpha", kPageUuid, "page"});
        rcReq.identityMap.push_back(LegacyIdentityMapping{"beta", kPageUuid, "page"});
        LegacyConversionResult rc =
            LegacyProjectConverter::convert(twoSourcesOneTarget, rcReq);
        check(!rc.ok(), "case28c two distinct legacy pages mapping to one target fail");
        // 两条源指向同一 target 先触发 target 唯一性，或最终身份闭包碰撞；两者均确定性失败
        const bool blocked = hasReason(rc, "identityMap", "identity-map-target-collision")
            || hasReason(rc, "pages[].id", "page-identity-collision");
        check(blocked, "case28c deterministic collision failure");

        // 无碰撞的对照：两个不同 canonical 页面 + entryPageId 合法 → PASS
        std::string distinctCanonical =
            R"({"schemaVersion":"1.1","projectId":")" + std::string(kBareUuid) + R"(",)"
            R"("name":"Distinct Canonical Pages","entryPageId":")" + std::string(kPageUuid)
            + R"(",)"
            R"("designResolution":{"width":1024,"height":768},"theme":{},)"
            R"("pages":[{"id":")" + std::string(kPageUuid) + R"(","title":"A","items":[]},)"
            R"({"id":")" + std::string(kOtherUuid) + R"(","title":"B","items":[]}]})";
        LegacyConversionResult rOk =
            LegacyProjectConverter::convert(distinctCanonical, baseRequest());
        check(rOk.ok(), "case28 control: distinct canonical page ids convert");
    }

    std::cout << "\n=== " << g_pass << "/" << g_tests << " passed ===\n";
    return g_pass == g_tests ? 0 : 1;
}
