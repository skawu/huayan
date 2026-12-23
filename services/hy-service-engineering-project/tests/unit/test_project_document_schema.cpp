// T6-4 真实数据校验打通 + #2199 直接 machine-contract 证据：
// 用 ProjectRepository 公开 API 真实落盘一个工程，读取磁盘 project.json，
// 再经 SchemaRegistry 校验应得到 Valid（完整 rapidjson 校验路径）；
// 并对 canonical 1.0.0 的机器契约维度做直接断言（R8）。
#include <huayan/foundation/schema/SchemaRegistry.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/domain/engineering/ProjectDocument.h>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <cstdint>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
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

    // POSIX can open a directory with ifstream but reading it throws.
    // An invalid save target must be diagnosed without crashing or changing it.
    const auto directoryTarget = tmpRoot / "directory.hy";
    std::filesystem::create_directory(directoryTarget);
    const auto directoryRead = ProjectRepository::readDocumentFromPathDiagnosed(directoryTarget);
    CONTRACT(directoryRead.status == ProjectRepository::ProjectDocumentReadStatus::FileUnavailable,
             "directory target is rejected through the diagnosed canonical reader");
    CONTRACT(std::filesystem::is_directory(directoryTarget),
             "directory target remains unchanged");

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
    in.close();  // Windows: do not retain a handle on tmpRoot across cleanup.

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

        // R5: content 一级 exactly 12 opaque-object slots（WBS-02 §2 冻结顺序）。
        // 空 slot 合法省略；非空 slot 必须为 JSON object（opaque-preserve）。
        const char* k12Slots[] = {
            "settings", "definitions", "objects", "applications", "presentation",
            "data", "behavior", "monitoring", "semantics", "resources",
            "releaseConfig", "provenance"};
        // 非空 slot（objects 等）必须为 object，不得为 array/string（R5 same-shape）
        for (const char* s : k12Slots)
            CONTRACT(d["content"].HasMember(s) ? d["content"][s].IsObject() : true,
                     std::string("content slot is opaque object: ") + s);
        // data/behavior/monitoring 不得拆成子一级 domain：旧子结构 key 不得出现在
        // canonical content（若 data/behavior/monitoring 出现则须为 object，已由
        // k12Slots 循环覆盖）。
        CONTRACT(!d["content"].HasMember("dataTagBindings")
                 && !d["content"].HasMember("dataAdapterMappings")
                 && !d["content"].HasMember("behaviorActions")
                 && !d["content"].HasMember("behaviorRules")
                 && !d["content"].HasMember("monitoringAlarms")
                 && !d["content"].HasMember("monitoringTrends"),
                 "no split data/behavior/monitoring sub-domain slots (R5)");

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
                "\"content\":{},"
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

        // #2199 Round 4/5 Finding 1: 4 REQUIRED root envelopes 必须齐备 + 类型正确
        // 构造一个合法 baseline 文档模板（schemaVersion/metadata/revision/content 齐全）
        auto makeValidDoc = []() -> std::string {
            return std::string(
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{}}");
        };
        // 缺失 metadata
        {
            std::string doc = makeValidDoc();
            doc.replace(doc.find("\"metadata\":{"), 11, "");  // 去除 metadata 段
            // 重新闭合（简单做法：用模板去掉 metadata 键+值）
            std::string mdoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(mdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "missing metadata rejected (required envelope, fail-closed)");
        }
        // 缺失 revision
        {
            std::string rdoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"content\":{}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(rdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "missing revision rejected (required envelope, fail-closed)");
        }
        // 缺失 content
        {
            std::string cdoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(cdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "missing content rejected (required envelope, fail-closed)");
        }
        // content 类型错误（非 object）
        {
            std::string wdoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":\"not-an-object\"}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(wdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "wrong-type content (non-object) rejected (fail-closed)");
        }
        // metadata 类型错误（非 object）
        {
            std::string wdoc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":\"not-an-object\","
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(wdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "wrong-type metadata (non-object) rejected (fail-closed)");
        }

        // #2199 Round 4/5 Finding 2: 非空 opaque slot 必须合法 JSON object，否则 throw
        {
            ProjectDocument odoc;
            odoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
            odoc.metadata.name = "OpaqueFail";
            odoc.schemaVersion = "1.0.0";
            odoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
            odoc.revision.sequence = 0;
            odoc.revision.committedAt = "2026-08-24T00:00:00Z";
            odoc.revision.committedBy = "tester";
            odoc.revision.changeSummary = "init";
            odoc.content.settings = "not a json object";  // 非法 opaque blob
            bool threw = false;
            try { ProjectRepository::serializeProject(odoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "malformed opaque slot throws on canonical write (no silent omit)");
        }
        // #2199 Round 4/5 Finding 2: 已存在 canonical slot 若 value 非 object 必须 throw
        {
            std::string doc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{\"settings\":\"not-an-object\"}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(doc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "non-object content slot rejected on read (no silent accept)");
        }
        // #2199 Round 5/5 F2: 已存在 canonical slot 若 value 为 JSON null 必须 throw
        {
            std::string doc =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{\"settings\":null}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(doc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "present null content slot rejected on read (no silent accept, F2)");
        }

        // #3094 F-02: nested REQUIRED envelopes must not be silently
        // defaulted by the canonical reader (metadata/revision are objects).
        // All cases start from the canonical writer's valid output and change
        // exactly one field; no fake legacy/project fixture is introduced.
        {
            const auto canonicalJson = [](const rapidjson::Document& value) {
                rapidjson::StringBuffer b;
                rapidjson::Writer<rapidjson::StringBuffer> writer(b);
                value.Accept(writer);
                return std::string(b.GetString(), b.GetSize());
            };
            auto expectRefused = [&](const char* name, auto mutate) {
                rapidjson::Document malformed;
                malformed.Parse(out.c_str());
                if (malformed.HasParseError() || !malformed.IsObject()) {
                    CONTRACT(false, "canonical baseline for nested-required regressions");
                    return;
                }
                mutate(malformed);
                const std::string invalidJson = canonicalJson(malformed);
                // Committed file admission is strict; precommit projection is not admission.

                // Exercise the actual file-path seam consumed by Designer P23:
                // a malformed canonical .hy must never become an accepted doc.
                std::filesystem::create_directories(tmpRoot);
                const auto invalidPath = tmpRoot / "nested-required-invalid.hy";
                {
                    std::ofstream file(invalidPath, std::ios::binary | std::ios::trunc);
                    file.write(invalidJson.data(), static_cast<std::streamsize>(invalidJson.size()));
                }
                CONTRACT(!ProjectRepository::readDocumentFromPath(invalidPath).has_value(), name);
                const auto diagnosed = ProjectRepository::readDocumentFromPathDiagnosed(invalidPath);
                CONTRACT(diagnosed.status == ProjectRepository::ProjectDocumentReadStatus::InvalidOrCorrupt,
                         name);
                std::filesystem::remove(invalidPath);
            };
            bool acceptsValid = true;
            try { (void) ProjectRepository::deserializeProject(out); }
            catch (const std::exception&) { acceptsValid = false; }
            CONTRACT(acceptsValid, "valid canonical baseline remains readable");
            auto replacePresentation = [](rapidjson::Document& d, const char* json) {
                rapidjson::Document fragment;
                fragment.Parse(json);
                rapidjson::Value presentation;
                presentation.CopyFrom(fragment, d.GetAllocator());
                auto& content = d["content"];
                if (content.HasMember("presentation")) content["presentation"].Swap(presentation);
                else content.AddMember("presentation", presentation, d.GetAllocator());
            };
            expectRefused("presentation.pages rejects malformed scalar", [&](rapidjson::Document& d) {
                replacePresentation(d, R"({"pages":"not-an-array"})");
            });
            expectRefused("presentation.pages rejects non-object element", [&](rapidjson::Document& d) {
                replacePresentation(d, R"({"pages":[17]})");
            });
            expectRefused("presentation page.items rejects malformed scalar", [&](rapidjson::Document& d) {
                replacePresentation(d, R"({"pages":[{"id":"page-1","items":"not-an-array"}]})");
            });
            expectRefused("presentation page.items rejects non-object element", [&](rapidjson::Document& d) {
                replacePresentation(d, R"({"pages":[{"id":"page-1","items":[17]}]})");
            });
            // Legitimate empty and extensible presentations remain accepted.
            for (const char* shape : {R"({})", R"({"pages":[],"customExtension":{"value":1}})",
                                     R"({"pages":[{"id":"page-1","items":[],"customExtension":2}]})"}) {
                rapidjson::Document valid;
                valid.Parse(out.c_str());
                replacePresentation(valid, shape);
                const auto validPath = tmpRoot / "presentation-valid.hy";
                {
                    std::ofstream file(validPath, std::ios::binary | std::ios::trunc);
                    const auto bytes = canonicalJson(valid);
                    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
                }
                CONTRACT(ProjectRepository::readDocumentFromPath(validPath).has_value(),
                         "well-shaped empty or extensible presentation is readable");
                std::filesystem::remove(validPath);
            }
            expectRefused("metadata.id required", [](rapidjson::Document& d) {
                d["metadata"].RemoveMember("id");
            });
            expectRefused("metadata.name required", [](rapidjson::Document& d) {
                d["metadata"].RemoveMember("name");
            });
            expectRefused("metadata.name nonempty", [](rapidjson::Document& d) {
                d["metadata"]["name"].SetString("");
            });
            expectRefused("metadata.id string type", [](rapidjson::Document& d) {
                d["metadata"]["id"].SetInt(5);
            });
            expectRefused("revision.revisionId required", [](rapidjson::Document& d) {
                d["revision"].RemoveMember("revisionId");
            });
            expectRefused("revision.sequence required", [](rapidjson::Document& d) {
                d["revision"].RemoveMember("sequence");
            });
            expectRefused("revision.sequence nonnegative", [](rapidjson::Document& d) {
                d["revision"]["sequence"].SetInt(-1);
            });
            expectRefused("revision.sequence integer type", [](rapidjson::Document& d) {
                d["revision"]["sequence"].SetString("0");
            });
            expectRefused("revision.committedAt required", [](rapidjson::Document& d) {
                d["revision"].RemoveMember("committedAt");
            });
            expectRefused("revision.committedBy required", [](rapidjson::Document& d) {
                d["revision"].RemoveMember("committedBy");
            });
            expectRefused("revision.changeSummary required", [](rapidjson::Document& d) {
                d["revision"].RemoveMember("changeSummary");
            });
        }

        // #3095: revision.sequence is an exact non-negative signed int64.
        // The reader must not narrow to int32; both successor writers must
        // fail closed at INT64_MAX without touching last-good state.
        {
            const auto canonicalJson = [](const rapidjson::Document& value) {
                rapidjson::StringBuffer b;
                rapidjson::Writer<rapidjson::StringBuffer> writer(b);
                value.Accept(writer);
                return std::string(b.GetString(), b.GetSize());
            };
            auto withSequence = [&](auto mutate) -> std::string {
                rapidjson::Document d;
                d.Parse(out.c_str());
                if (d.HasParseError() || !d.IsObject()) {
                    CONTRACT(false, "canonical baseline for int64 sequence regressions");
                    return {};
                }
                mutate(d["revision"]["sequence"]);
                return canonicalJson(d);
            };

            const int64_t maxSeq = std::numeric_limits<int64_t>::max();
            const int64_t readableSequences[] = {
                0,
                2147483647LL,
                2147483648LL,
                9007199254740993LL,
                maxSeq};
            for (int64_t seq : readableSequences) {
                const std::string json = withSequence([seq](rapidjson::Value& value) {
                    value.SetInt64(seq);
                });
                bool accepted = false;
                int64_t readBack = -1;
                try {
                    readBack = ProjectRepository::deserializeProject(json).revision.sequence;
                    accepted = true;
                } catch (const std::exception&) {}
                CONTRACT(accepted && readBack == seq,
                         std::string("canonical sequence read exact: ") + std::to_string(seq));
            }

            auto expectSequenceRejected = [&](const char* name, auto mutate) {
                const std::string invalidJson = withSequence(mutate);
                // Committed file admission is strict; precommit projection is not admission.

                const auto invalidPath = tmpRoot / "sequence-invalid.hy";
                {
                    std::ofstream file(invalidPath, std::ios::binary | std::ios::trunc);
                    file.write(invalidJson.data(),
                               static_cast<std::streamsize>(invalidJson.size()));
                }
                CONTRACT(!ProjectRepository::readDocumentFromPath(invalidPath).has_value(), name);
                const auto diagnosed =
                    ProjectRepository::readDocumentFromPathDiagnosed(invalidPath);
                CONTRACT(diagnosed.status
                             == ProjectRepository::ProjectDocumentReadStatus::InvalidOrCorrupt,
                         name);
                std::filesystem::remove(invalidPath);
            };
            expectSequenceRejected("negative sequence rejected", [](rapidjson::Value& value) {
                value.SetInt64(-1);
            });
            expectSequenceRejected("non-integer sequence rejected", [](rapidjson::Value& value) {
                value.SetDouble(1.5);
            });
            expectSequenceRejected("sequence above int64 rejected", [maxSeq](rapidjson::Value& value) {
                value.SetUint64(static_cast<uint64_t>(maxSeq) + 1ULL);
            });

            const std::string saturatedJson = withSequence([maxSeq](rapidjson::Value& value) {
                value.SetInt64(maxSeq);
            });
            const auto saturated = ProjectRepository::deserializeProject(saturatedJson);
            CONTRACT(saturated.revision.sequence == maxSeq,
                     "INT64_MAX canonical target remains readable");

            // Path-targeted ordinary save (Designer P23 seam).
            const auto saturatedPath = tmpRoot / "sequence-saturated.hy";
            {
                std::ofstream file(saturatedPath, std::ios::binary | std::ios::trunc);
                file.write(saturatedJson.data(),
                           static_cast<std::streamsize>(saturatedJson.size()));
            }
            const auto incoming = ProjectRepository::deserializeProject(out);
            const auto pathOutcome = ProjectRepository::commitDocumentToPath(incoming, saturatedPath);
            CONTRACT(pathOutcome == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure,
                     "path save refuses INT64_MAX successor");
            {
                std::ifstream after(saturatedPath, std::ios::binary);
                const std::string remaining((std::istreambuf_iterator<char>(after)),
                                            std::istreambuf_iterator<char>());
                CONTRACT(remaining == saturatedJson,
                         "path refusal retains original canonical bytes");
            }
            const auto pathAfter = ProjectRepository::readDocumentFromPath(saturatedPath);
            CONTRACT(pathAfter.has_value() && pathAfter->revision.sequence == maxSeq,
                     "path refusal retains original revision");

            // In-memory stable model-save path. Seed a repository from the
            // saturated canonical file so its authority state is at INT64_MAX.
            const auto stableRoot = tmpRoot / "sequence-stable";
            const auto stableProjectDir = stableRoot / saturated.metadata.id.value;
            std::filesystem::create_directories(stableProjectDir);
            const auto stablePath = stableProjectDir / "project.json";
            {
                std::ofstream file(stablePath, std::ios::binary | std::ios::trunc);
                file.write(saturatedJson.data(),
                           static_cast<std::streamsize>(saturatedJson.size()));
            }
            ProjectRepository stableRepo(stableRoot);
            const auto loaded = stableRepo.getProject(saturated.metadata.id.value);
            CONTRACT(loaded.has_value() && loaded->revision.sequence == maxSeq,
                     "saturated authority state loads from canonical file");
            int64_t outNewRevision = -2;
            const auto modelOutcome = stableRepo.saveProjectModelStable(
                saturated.metadata.id.value, ProjectModel{}, maxSeq,
                "tester", "increment past int64 max", outNewRevision);
            CONTRACT(modelOutcome == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure
                     && outNewRevision == -1,
                     "stable model save refuses INT64_MAX successor");
            {
                std::ifstream after(stablePath, std::ios::binary);
                const std::string remaining((std::istreambuf_iterator<char>(after)),
                                            std::istreambuf_iterator<char>());
                CONTRACT(remaining == saturatedJson,
                         "stable refusal retains original canonical bytes");
            }
            const auto modelAfter = stableRepo.getProject(saturated.metadata.id.value);
            CONTRACT(modelAfter.has_value() && modelAfter->revision.sequence == maxSeq,
                     "stable refusal retains original in-memory revision");
        }

        // #3094 F-02: tightening the reader must not permit the ordinary-save
        // path to overwrite an existing file that is now rejected as invalid.
        // A genuinely new target must still save successfully.
        {
            std::filesystem::create_directories(tmpRoot);
            const auto existing = tmpRoot / "existing-invalid.hy";
            const std::string invalid = R"({"schemaVersion":"1.0.0","metadata":{},"revision":{},"content":{}})";
            {
                std::ofstream file(existing, std::ios::binary | std::ios::trunc);
                file.write(invalid.data(), static_cast<std::streamsize>(invalid.size()));
            }
            const auto validDoc = ProjectRepository::deserializeProject(out);
            const auto refused = ProjectRepository::commitDocumentToPath(validDoc, existing);
            CONTRACT(refused == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure,
                     "existing invalid canonical target cannot be overwritten as first save");
            std::ifstream after(existing, std::ios::binary);
            const std::string remaining((std::istreambuf_iterator<char>(after)),
                                        std::istreambuf_iterator<char>());
            CONTRACT(remaining == invalid, "rejected existing project retains original bytes");
            after.close();  // Windows: release before tmpRoot cleanup.

            // An existing legacy-shaped file is not a nonexistent path either.
            // Migration is an explicit operation, never ordinary Save overwrite.
            const auto legacy = tmpRoot / "existing-legacy.hy";
            const std::string legacyBytes = R"({"projectId":"legacy-test","model":{}})";
            {
                std::ofstream file(legacy, std::ios::binary | std::ios::trunc);
                file.write(legacyBytes.data(),
                           static_cast<std::streamsize>(legacyBytes.size()));
            }
            const auto legacyRefused = ProjectRepository::commitDocumentToPath(validDoc, legacy);
            CONTRACT(legacyRefused == huayan::application::engineering::ProjectWriteOutcome::PreCommitFailure,
                     "ordinary save refuses to overwrite an existing legacy-shaped project");
            std::ifstream legacyAfter(legacy, std::ios::binary);
            const std::string legacyRemaining((std::istreambuf_iterator<char>(legacyAfter)),
                                              std::istreambuf_iterator<char>());
            CONTRACT(legacyRemaining == legacyBytes,
                     "legacy-shaped project retains original bytes after refusal");
            legacyAfter.close();  // Windows: release before tmpRoot cleanup.

            const auto fresh = tmpRoot / "fresh-valid.hy";
            const auto committed = ProjectRepository::commitDocumentToPath(validDoc, fresh);
            CONTRACT(committed == huayan::application::engineering::ProjectWriteOutcome::Committed,
                     "genuinely new canonical target remains writable");
            CONTRACT(ProjectRepository::readDocumentFromPath(fresh).has_value(),
                     "fresh canonical target is readable after commit");
            std::filesystem::remove_all(tmpRoot);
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

        // R7: EXTERNAL reference + EXACT/RANGE grammar（正/负例）
        {
            const std::string head =
                "{\"schemaVersion\":\"1.0.0\","
                "\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{},";
            auto refs = [&](const char* refJson) {
                return head + "\"references\":[" + refJson + "]}";
            };
            // EXACT 正例
            {
                bool threw = false;
                ProjectDocument rd;
                try { rd = ProjectRepository::deserializeProject(
                    refs("{\"scope\":\"EXTERNAL\",\"requirement\":\"REQUIRED\","
                         "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                         "\"versionRequirement\":{\"kind\":\"EXACT\",\"exactVersion\":\"1.2.3\"}}")); }
                catch (...) { threw = true; }
                CONTRACT(!threw && rd.references.size() == 1
                         && rd.references[0].versionRequirement.kind == VersionRequirementKind::Exact,
                         "EXTERNAL + EXACT accepted (R7)");
            }
            // RANGE 正例
            {
                bool threw = false;
                ProjectDocument rd;
                try { rd = ProjectRepository::deserializeProject(
                    refs("{\"scope\":\"EXTERNAL\",\"requirement\":\"OPTIONAL\","
                         "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                         "\"versionRequirement\":{\"kind\":\"RANGE\",\"minInclusive\":\"1.0.0\",\"maxExclusive\":\"2.0.0\"}}")); }
                catch (...) { threw = true; }
                CONTRACT(!threw && rd.references.size() == 1
                         && rd.references[0].versionRequirement.kind == VersionRequirementKind::Range,
                         "EXTERNAL + RANGE accepted (R7)");
            }
            // RANGE 缺 bound 负例
            {
                bool threw = false;
                try { ProjectRepository::deserializeProject(
                    refs("{\"scope\":\"EXTERNAL\",\"requirement\":\"REQUIRED\","
                         "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                         "\"versionRequirement\":{\"kind\":\"RANGE\"}}")); }
                catch (...) { threw = true; }
                CONTRACT(threw, "RANGE without bound rejected (fail-closed, R7)");
            }
            // 缺 versionRequirement 负例（implicit latest）
            {
                bool threw = false;
                try { ProjectRepository::deserializeProject(
                    refs("{\"scope\":\"EXTERNAL\",\"requirement\":\"REQUIRED\","
                         "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\"}")); }
                catch (...) { threw = true; }
                CONTRACT(threw, "missing versionRequirement rejected (implicit latest, R7)");
            }
            // INTRA_PROJECT scope 负例（root references 只承载 EXTERNAL）
            {
                bool threw = false;
                try { ProjectRepository::deserializeProject(
                    refs("{\"scope\":\"INTRA_PROJECT\",\"requirement\":\"REQUIRED\","
                         "\"targetKind\":\"asset\",\"targetIdentity\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3303\","
                         "\"versionRequirement\":{\"kind\":\"EXACT\",\"exactVersion\":\"1.2.3\"}}")); }
                catch (...) { threw = true; }
                CONTRACT(threw, "INTRA_PROJECT in root references rejected (WBS-03, R7)");
            }
        }

        // R8: 缺 schemaVersion fail-closed
        {
            std::string noVer =
                "{\"metadata\":{\"id\":\"3f2504e0-4f89-41d3-9a0c-0305e82c3301\",\"name\":\"x\"},"
                "\"revision\":{\"revisionId\":\"4f2504e0-4f89-41d3-9a0c-0305e82c3302\",\"sequence\":0,"
                "\"committedAt\":\"2026-08-24T00:00:00Z\",\"committedBy\":\"t\",\"changeSummary\":\"i\"},"
                "\"content\":{}}";
            bool threw = false;
            try { ProjectRepository::deserializeProject(noVer); }
            catch (...) { threw = true; }
            CONTRACT(threw, "missing schemaVersion rejected (fail-closed, R8)");
        }

        // R6: malformed extension 不得静默字符串化（fail-closed）
        {
            ProjectDocument xdoc;
            xdoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
            xdoc.metadata.name = "ExtBad";
            xdoc.schemaVersion = "1.0.0";
            xdoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
            xdoc.revision.sequence = 0;
            xdoc.revision.committedAt = "2026-08-24T00:00:00Z";
            xdoc.revision.committedBy = "tester";
            xdoc.revision.changeSummary = "init";
            xdoc.extensions["x.bad"] = "this is {not json";
            bool threw = false;
            try { ProjectRepository::serializeProject(xdoc); }
            catch (...) { threw = true; }
            CONTRACT(threw, "malformed extension value fail-closed (R6)");
        }

        // R8: canonical representative read→save→read 语义 round-trip（12 slots opaque）
        {
            ProjectDocument rdoc;
            rdoc.metadata.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
            rdoc.metadata.name = "RoundTrip";
            rdoc.schemaVersion = "1.0.0";
            rdoc.revision.revisionId.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
            rdoc.revision.sequence = 0;
            rdoc.revision.committedAt = "2026-08-24T00:00:00Z";
            rdoc.revision.committedBy = "tester";
            rdoc.revision.changeSummary = "init";
            rdoc.content.objects = "{\"items\":[{\"id\":\"o1\"}]}";
            rdoc.content.data = "{\"tagBindings\":[],\"adapterMappings\":[]}";
            rdoc.content.provenance = "{\"source\":\"imported\"}";
            rdoc.extensions["x.flag"] = "{\"enabled\":true,\"n\":3}";
            const std::string r1 = ProjectRepository::serializeProject(rdoc);
            auto back1 = ProjectRepository::deserializeProject(r1);
            const std::string r2 = ProjectRepository::serializeProject(back1);
            auto back2 = ProjectRepository::deserializeProject(r2);
            CONTRACT(back1.content.objects == rdoc.content.objects
                     && back1.content.data == rdoc.content.data
                     && back1.content.provenance == rdoc.content.provenance,
                     "canonical content slots semantic round-trip (R8)");
            CONTRACT(back1.extensions["x.flag"] == rdoc.extensions["x.flag"],
                     "extensions opaque round-trip (R8)");
            CONTRACT(r2 == r1, "canonical write is idempotent on second round-trip (R8)");
        }

        // R8: canonical fixture read→save→read 语义 round-trip（schema vs fixtures 同形）
#ifdef FIXTURE_DIR
        {
            using huayan::foundation::schema::validateDocument;
            using huayan::foundation::schema::SchemaCheckStatus;
            const std::string fixtureDir = FIXTURE_DIR;
            const std::string schemaName = "project-document.schema.json";
            const char* validFixtures[] = {"valid/minimal.json", "valid/all-domains.json"};
            for (const char* rel : validFixtures) {
                const auto p = std::filesystem::path(fixtureDir) / rel;
                std::ifstream fin(p, std::ios::binary);
                std::string raw((std::istreambuf_iterator<char>(fin)),
                                std::istreambuf_iterator<char>());
                if (raw.empty()) { CONTRACT(false, std::string("fixture missing: ") + rel); continue; }
                std::string detail;
                const auto st = validateDocument(schemaName, raw, detail);
                CONTRACT(st == huayan::foundation::schema::SchemaCheckStatus::Valid,
                         std::string("fixture schema-valid: ") + rel);
                // read→save→read 语义 round-trip（writer 输出与 fixture 同形）
                try {
                    auto fd = ProjectRepository::deserializeProject(raw);
                    const std::string saved = ProjectRepository::serializeProject(fd);
                    auto fd2 = ProjectRepository::deserializeProject(saved);
                    const std::string saved2 = ProjectRepository::serializeProject(fd2);
                    CONTRACT(saved2 == saved,
                             std::string("fixture read->save->read idempotent: ") + rel);
                } catch (const std::exception& e) {
                    CONTRACT(false, std::string("fixture round-trip threw: ") + rel + " " + e.what());
                }
            }
        }
#endif

        // S2 regression: resolvable $defs/$ref are inlined into a draft-04
        // equivalent schema, but a dangling local ref must fail closed instead
        // of being downgraded to a top-level required check returning Valid.
        {
            using namespace huayan::foundation::schema;
            const auto probeRoot = std::filesystem::temp_directory_path()
                / ("huayan_schema_failclosed_" + stamp + "_" + std::to_string(HUAYAN_GETPID()));
            std::filesystem::create_directories(probeRoot);
            {
                std::ofstream out(probeRoot / "unsupported.schema.json", std::ios::binary);
                out << R"({"$schema":"https://json-schema.org/draft/2020-12/schema",)"
                       R"("type":"object","properties":{"name":{"$ref":"#/$defs/missing"}},)"
                       R"("required":["name"]})";
            }
            const std::string probeEnv = std::string("HUAYAN_SCHEMA_DIR=") + probeRoot.string();
#ifdef _WIN32
            _putenv(probeEnv.c_str());
#else
            putenv(const_cast<char*>(probeEnv.c_str()));
#endif
            std::string detail;
            const auto st = validateDocument(
                "unsupported.schema.json", R"({"name":42})", detail);
            CONTRACT(st == SchemaCheckStatus::SchemaLoadError
                     && detail.find("$defs") != std::string::npos,
                     "dangling $ref fails closed instead of returning Valid");
            try { std::filesystem::remove_all(probeRoot); } catch (...) {}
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
