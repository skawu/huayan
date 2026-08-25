// T6-4 真实数据校验打通 + #2199 直接 machine-contract 证据：
// 用 ProjectRepository 公开 API 真实落盘一个工程，读取磁盘 project.json，
// 再经 SchemaRegistry 校验应得到 Valid（完整 rapidjson 校验路径）；
// 并对 canonical 1.0.0 的机器契约维度做直接断言（R8）。
#include <huayan/foundation/schema/SchemaRegistry.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/domain/engineering/ProjectDocument.h>

#include <rapidjson/document.h>

#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <process.h>
#define HUAYAN_GETPID _getpid
#else
#include <unistd.h>
#define HUAYAN_GETPID getpid
#endif

static int g_fail = 0;
#define CONTRACT(cond, msg) do { \
    if (!(cond)) { std::cerr << "FAIL[contract]: " << (msg) << '\n'; ++g_fail; } \
    else { std::cout << "  ok: " << (msg) << '\n'; } \
} while (0)

int main()
{
    try {
#ifdef SCHEMA_DIR
    const std::string env = std::string("HUAYAN_SCHEMA_DIR=") + SCHEMA_DIR;
#ifdef _WIN32
    _putenv(env.c_str());
#else
    putenv(const_cast<char*>(env.c_str()));
#endif
#endif

    using namespace huayan::domain::engineering;
    using huayan::infrastructure::engineering::ProjectRepository;

    const auto stamp = std::to_string(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    const auto tmpRoot = std::filesystem::temp_directory_path()
        / ("huayan_proj_schema_test_" + stamp + "_" + std::to_string(HUAYAN_GETPID()));
    std::filesystem::create_directories(tmpRoot);

    ProjectRepository repo(tmpRoot);

    // ── 真实落盘 + SchemaRegistry 校验（完整 rapidjson 校验路径）──
    ProjectDocument doc;
    doc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";  // 合法 lowercase RFC 9562 UUIDv4
    doc.metadata.name = "Real Demo";
    doc.metadata.createdBy = "tester";
    doc.schemaVersion = "1.0.0";
    doc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
    doc.revision.sequence = 0;
    doc.revision.committedAt = "2026-08-24T00:00:00Z";
    doc.revision.committedBy = "tester";
    doc.revision.changeSummary = "initial";

    ModelPage page;
    page.id = "pg1";
    page.title = "Main";
    page.layoutPath = "layouts/main.json";
    page.componentIds.push_back("c1");
    doc.model.pages.push_back(page);

    ModelObject obj;
    obj.id = "o1";
    obj.name = "Screen";
    obj.type = "screen";
    doc.model.objects.push_back(obj);

    repo.createProject(doc);

    const auto projJson = tmpRoot / doc.metadata.id.value / "project.json";
    std::ifstream in(projJson, std::ios::binary);
    const std::string json((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());

    using namespace huayan::foundation::schema;
    std::string detail;
    const auto st = validateDocument("project-document.schema.json", json, detail);
    try { std::filesystem::remove_all(tmpRoot); } catch (...) {}
    if (st != SchemaCheckStatus::Valid) {
        std::cerr << "FAIL project-document.schema.json -> "
                  << schemaCheckStatusName(st) << " " << detail << '\n';
        std::cerr << "serialized: " << json << '\n';
        return 1;
    }
    std::cout << "OK: 真实 project.json 通过 schema 校验\n";

    // ── #2199 直接 machine-contract 证据（R8）──
    std::cout << "[#2199 direct contract]\n";
    {
        ProjectDocument cdoc;
        cdoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
        cdoc.metadata.name = "ContractProbe";
        cdoc.schemaVersion = "1.0.0";
        cdoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
        cdoc.revision.sequence = 0;
        cdoc.revision.committedAt = "2026-08-24T00:00:00Z";
        cdoc.revision.committedBy = "tester";
        cdoc.revision.changeSummary = "init";

        // legacy/compat 镜像填充，验证 canonical writer 不输出它们（R2）
        ModelObject lo; lo.id = "o_legacy"; cdoc.model.objects.push_back(lo);
        AssetReferenceItem ar; ar.assetId = "a1"; cdoc.assetReferences.push_back(ar);
        cdoc.revisionNumber = 5;
        cdoc.metadata.status = ProjectStatus::Active;
        cdoc.metadata.version = "9.9.9";
        cdoc.metadata.createdAt = 12345;

        const std::string out = ProjectRepository::serializeProject(cdoc);
        rapidjson::Document d;
        CONTRACT(!d.Parse(out.c_str()).HasParseError() && d.IsObject(),
                 "canonical output is a JSON object");

        // canonical writer schemaVersion exactly 1.0.0
        CONTRACT(d.HasMember("schemaVersion")
                 && std::string(d["schemaVersion"].GetString()) == "1.0.0",
                 "canonical writer schemaVersion exactly 1.0.0");

        // canonical persisted root exactly 7 envelopes（只 4 REQUIRED + 3 OPTIONAL 按需）
        CONTRACT(d.HasMember("schemaVersion") && d.HasMember("metadata")
                 && d.HasMember("revision") && d.HasMember("content"),
                 "canonical root has 4 required envelopes");
        CONTRACT(!d.HasMember("references") && !d.HasMember("validation")
                 && !d.HasMember("extensions"),
                 "optional envelopes omitted when empty");

        // R2: legacy 镜像不进入 canonical writer（root 不得出现第二事实源）
        CONTRACT(!d.HasMember("model")
                 && !d.HasMember("assetReferences")
                 && !d.HasMember("deploymentProfileRef")
                 && !d.HasMember("revisions")
                 && !d.HasMember("revisionNumber"),
                 "legacy/compat mirrors NOT in canonical persisted root (R2)");

        // R3: metadata 只持久化冻结字段
        CONTRACT(d["metadata"].HasMember("id") && d["metadata"].HasMember("name")
                 && !d["metadata"].HasMember("version")
                 && !d["metadata"].HasMember("status")
                 && !d["metadata"].HasMember("createdAt")
                 && !d["metadata"].HasMember("createdBy")
                 && !d["metadata"].HasMember("updatedAt")
                 && !d["metadata"].HasMember("updatedBy"),
                 "metadata owns only #2199 frozen fields (R3)");

        // content closed core（allowed 12 domain slots）。结构 slot 必为数组；
        // opaque slot 为空时合法省略（不在 root 强制出现）。
        const char* structSlots[] = {
            "objects", "presentation", "dataTagBindings", "dataAdapterMappings",
            "behaviorActions", "behaviorRules", "monitoringAlarms", "monitoringTrends"};
        for (const char* s : structSlots)
            CONTRACT(d["content"].HasMember(s) && d["content"][s].IsArray(),
                     std::string("content struct slot present as array: ") + s);

        // opaque slots 允许但可选（空时省略）
        const char* opaqueSlots[] = {
            "settings", "definitions", "applications", "semantics",
            "resources", "releaseConfig", "provenance"};
        for (const char* s : opaqueSlots)
            CONTRACT(d["content"].HasMember(s) ? d["content"][s].IsObject() : true,
                     std::string("content opaque slot allowed: ") + s);

        // R5: 不得出现自创 _kind discriminator
        // （data/behavior/monitoring 聚合键不得存在）
        CONTRACT(!d["content"].HasMember("data")
                 && !d["content"].HasMember("behavior")
                 && !d["content"].HasMember("monitoring"),
                 "no invented _kind aggregation keys (R5)");

        // R8: unknown root field fail-closed
        {
            std::string bad = out;
            // 注入未知 root 字段
            size_t pos = bad.rfind('}');
            std::string injected = ",\"unknownRootField\":\"x\"}";
            bad.replace(pos, 1, injected);
            bool threw = false;
            try { ProjectRepository::deserializeProject(bad); }
            catch (...) { threw = true; }
            CONTRACT(threw, "unknown root field rejected (fail-closed)");
        }

        // R8: unknown content domain fail-closed
        {
            std::string bad = out;
            size_t pos = bad.find("\"content\":{");
            size_t co = bad.find('}', pos);
            std::string injected = ",\"rogueDomain\":[]}";
            bad.replace(co, 1, injected);
            bool threw = false;
            try { ProjectRepository::deserializeProject(bad); }
            catch (...) { threw = true; }
            CONTRACT(threw, "unknown content domain rejected (fail-closed)");
        }

        // R8: implicit-latest / unsupported reference kind rejected
        {
            std::string bad = out;
            // 构造含 EXTERNAL reference + latest kind 的文档
            std::string refDoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{\"objects\":[]},"
                "\"references\":[{\"scope\":\"EXTERNAL\",\"requirement\":\"REQUIRED\","
                "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                "\"versionRequirement\":{\"kind\":\"latest\"}}]}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(refDoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "implicit/unsupported versionRequirement kind rejected (R7)");
        }

        // R8: unsupported / future schema writable-open=false
        {
            std::string fut = out;
            fut.replace(fut.find("\"1.0.0\""), 7, "\"2.0.0\"");
            bool threw = false;
            try { ProjectRepository::deserializeProject(fut); }
            catch (...) { threw = true; }
            CONTRACT(threw, "future schemaVersion rejected (writable-open=false)");
        }

        // R6: extensions opaque-preserve（object/number/boolean/null 不丢失类型）
        {
            ProjectDocument edoc;
            edoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
            edoc.metadata.name = "ExtProbe";
            edoc.schemaVersion = "1.0.0";
            edoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
            edoc.revision.sequence = 0;
            edoc.revision.committedAt = "2026-08-24T00:00:00Z";
            edoc.revision.committedBy = "tester";
            edoc.revision.changeSummary = "init";
            // 各种 JSON 类型的 namespaced 扩展值
            edoc.extensions["x.opts"] = "{\"theme\":\"dark\",\"count\":3,\"enabled\":true,\"n\":null}";
            edoc.extensions["x.num"] = "42";
            edoc.extensions["x.bool"] = "false";
            edoc.extensions["x.null"] = "null";
            const std::string eout = ProjectRepository::serializeProject(edoc);
            rapidjson::Document ed;
            CONTRACT(!ed.Parse(eout.c_str()).HasParseError(), "extensions output parses");
            if (!ed.Parse(eout.c_str()).HasParseError()) {
                const auto& ext = ed["extensions"];
                CONTRACT(ext.HasMember("x.opts") && ext["x.opts"].IsObject(),
                         "extension object value preserved as object");
                CONTRACT(ext["x.opts"].HasMember("count") && ext["x.opts"]["count"].IsInt()
                         && ext["x.opts"]["count"].GetInt() == 3,
                         "extension nested number preserved");
                CONTRACT(ext["x.opts"].HasMember("enabled") && ext["x.opts"]["enabled"].IsBool()
                         && ext["x.opts"]["enabled"].GetBool() == true,
                         "extension boolean preserved");
                CONTRACT(ext["x.opts"].HasMember("n") && ext["x.opts"]["n"].IsNull(),
                         "extension null preserved");
                CONTRACT(ext.HasMember("x.num") && ext["x.num"].IsInt()
                         && ext["x.num"].GetInt() == 42, "extension number preserved");
                CONTRACT(ext.HasMember("x.bool") && ext["x.bool"].IsBool()
                         && ext["x.bool"].GetBool() == false, "extension boolean scalar preserved");
                CONTRACT(ext.HasMember("x.null") && ext["x.null"].IsNull(),
                         "extension null scalar preserved");

                // round-trip：读回再序列化，类型仍保持
                auto back = ProjectRepository::deserializeProject(eout);
                const std::string eout2 = ProjectRepository::serializeProject(back);
                rapidjson::Document ed2;
                ed2.Parse(eout2.c_str());
                CONTRACT(ed2["extensions"]["x.opts"].IsObject()
                         && ed2["extensions"]["x.opts"]["count"].GetInt() == 3,
                         "extensions opaque round-trip preserves types");
            }
        }

        // R2/R5: opaque content slot 写入后 round-trip 保持（非数组，单 JSON object blob）
        {
            ProjectDocument odoc;
            odoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
            odoc.metadata.name = "OpaqueProbe";
            odoc.schemaVersion = "1.0.0";
            odoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
            odoc.revision.sequence = 0;
            odoc.revision.committedAt = "2026-08-24T00:00:00Z";
            odoc.revision.committedBy = "tester";
            odoc.revision.changeSummary = "init";
            odoc.content.settings = "{\"theme\":\"dark\"}";
            const std::string oout = ProjectRepository::serializeProject(odoc);
            rapidjson::Document od;
            CONTRACT(!od.Parse(oout.c_str()).HasParseError()
                     && od["content"]["settings"].IsObject()
                     && std::string(od["content"]["settings"]["theme"].GetString()) == "dark",
                     "opaque content slot written as JSON object");
            auto oback = ProjectRepository::deserializeProject(oout);
            CONTRACT(oback.content.settings == "{\"theme\":\"dark\"}",
                     "opaque content slot round-trip preserved");
        }

        // R7: EXTERNAL reference + EXACT/RANGE grammar 合法
        {
            std::string okRef =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{\"objects\":[]},"
                "\"references\":[{\"scope\":\"EXTERNAL\",\"requirement\":\"REQUIRED\","
                "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                "\"versionRequirement\":{\"kind\":\"EXACT\",\"exactVersion\":\"1.2.3\"}}]}";
            bool threw = false;
            ProjectDocument rd;
            try { rd = ProjectRepository::deserializeProject(okRef); }
            catch (...) { threw = true; }
            CONTRACT(!threw && rd.references.size() == 1
                     && rd.references[0].versionRequirement.kind == VersionRequirementKind::Exact,
                     "EXTERNAL + EXACT reference accepted (R7)");
        }
    }

    if (g_fail != 0) {
        std::cerr << "FAIL: " << g_fail << " direct-contract assertions failed\n";
        return 1;
    }
    std::cout << "OK: #2199 direct machine-contract assertions passed\n";
    return 0;
    } catch (const std::exception& e) {
        std::cerr << "EXCEPTION: " << e.what() << '\n';
        return 2;
    } catch (...) {
        std::cerr << "UNKNOWN EXCEPTION\n";
        return 2;
    }
}
