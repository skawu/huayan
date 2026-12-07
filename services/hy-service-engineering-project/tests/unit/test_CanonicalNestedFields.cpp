// Canonical ProjectDocument metadata/revision contract — #1177 / #2199.
// Exercise the real ProjectRepository reader, not a copied validation helper.
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using huayan::infrastructure::engineering::ProjectRepository;
using Mutator = std::function<void(rapidjson::Document&)>;

constexpr const char* kValid = R"JSON({
  "schemaVersion":"1.0.0",
  "metadata":{
    "id":"3f2504e0-4f89-41d3-9a0c-0305e82c3301",
    "name":"Industrial Application"
  },
  "revision":{
    "revisionId":"4f2504e0-4f89-41d3-9a0c-0305e82c3302",
    "sequence":0,
    "parentRevision":null,
    "committedAt":"2026-11-12T00:00:00Z",
    "committedBy":"tester",
    "changeSummary":"initial"
  },
  "content":{}
})JSON";

int failures = 0;
int cases = 0;
std::filesystem::path testFile;

std::string mutate(const Mutator& edit)
{
    rapidjson::Document d;
    d.Parse(kValid);
    if (d.HasParseError() || !d.IsObject())
        throw std::runtime_error("invalid canonical test fixture");
    edit(d);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    d.Accept(writer);
    return std::string(buffer.GetString(), buffer.GetSize());
}

bool canRead(const std::string& json)
{
    {
        std::ofstream out(testFile, std::ios::binary | std::ios::trunc);
        if (!out || !out.write(json.data(), static_cast<std::streamsize>(json.size())))
            return false;
    }
    const auto result = ProjectRepository::readDocumentFromPathDiagnosed(testFile);
    return result.ok() && result.document.schemaVersion == "1.0.0";
}

void check(bool success, const char* label)
{
    ++cases;
    if (!success) {
        ++failures;
        std::cerr << "[FAIL] " << label << '\n';
    } else {
        std::cout << "[PASS] " << label << '\n';
    }
}
} // namespace

int main()
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    testFile = std::filesystem::temp_directory_path() /
               ("huayan-canonical-nested-" + std::to_string(stamp) + ".json");
    check(canRead(kValid), "minimal canonical with empty content is allowed");

#ifdef FIXTURE_DIR
    // Use the established #2199 fixtures, including the persistence-valid
    // draft with unresolved release references. Persistence must not reject it
    // merely because Effective/Release later needs dependency resolution.
    const auto fixtureRoot = std::filesystem::path(FIXTURE_DIR) / "valid";
    for (const char* filename : {
             "minimal.json", "all-domains.json", "opaque-extension.json",
             "references-resources.json", "draft-unresolved.json"}) {
        const auto diagnosed = ProjectRepository::readDocumentFromPathDiagnosed(
            fixtureRoot / filename);
        check(diagnosed.ok(), "existing canonical 1.0.0 fixture accepted");
    }
#endif

    // Designer's first-save precommit projection still decodes a model before
    // the single atomic committer issues the final revision identity.
    bool precommitDecode = false;
    try {
        ProjectRepository::deserializeProject(mutate([](auto& d) {
            d["metadata"].RemoveMember("id");
            d["revision"].RemoveMember("revisionId");
        }));
        precommitDecode = true;
    } catch (const std::exception&) {}
    check(precommitDecode, "precommit model projection remains available");


    check(canRead(mutate([](auto& d) {
        d["revision"]["committedBy"].SetString(rapidjson::StringRef(""));
        d["revision"]["changeSummary"].SetString(rapidjson::StringRef(""));
    })), "empty string values stay legal where schema only requires string type");
    check(canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["metadata"].AddMember("description", rapidjson::Value("Optional text", a), a);
        d["revision"].AddMember("sourceRevision", rapidjson::Value(rapidjson::kNullType), a);
    })), "optional metadata string and nullable sourceRevision accepted");
    check(canRead(mutate([](auto& d) {
        d["revision"]["sequence"].SetInt64(2147483648LL);
    })), "signed 64-bit revision sequence supported");
    const auto largeRevision = mutate([](auto& d) {
        d["revision"]["sequence"].SetInt64(2147483648LL);
    });
    if (canRead(largeRevision)) {
        const auto decoded = ProjectRepository::readDocumentFromPathDiagnosed(testFile);
        check(decoded.ok() && decoded.document.revision.sequence == 2147483648LL,
              "large valid revision sequence not silently reset to zero");
    } else {
        check(false, "large revision sequence must be readable");
    }

    check(!canRead(mutate([](auto& d) {
        d["metadata"].RemoveMember("id");
    })), "missing metadata.id rejected");
    check(!canRead(mutate([](auto& d) {
        d["metadata"]["id"].SetString(rapidjson::StringRef("legacy-id"));
    })), "non-UUID metadata.id rejected");
    check(!canRead(mutate([](auto& d) {
        d["metadata"]["id"].SetString(rapidjson::StringRef("3F2504E0-4F89-41D3-9A0C-0305E82C3301"));
    })), "uppercase identity rejected");
    check(!canRead(mutate([](auto& d) {
        d["metadata"]["id"].SetString(rapidjson::StringRef("00000000-0000-0000-0000-000000000000"));
    })), "nil identity rejected");
    check(!canRead(mutate([](auto& d) {
        d["metadata"].RemoveMember("name");
    })), "missing metadata.name rejected");
    check(ProjectRepository::readDocumentFromPathDiagnosed(testFile).status
              == ProjectRepository::ProjectDocumentReadStatus::InvalidOrCorrupt,
          "missing canonical name classified as invalid-or-corrupt, not legacy");
    check(!canRead(mutate([](auto& d) {
        d["schemaVersion"].SetString(rapidjson::StringRef("9.0.0"));
    })), "future canonical version rejected");
    check(ProjectRepository::readDocumentFromPathDiagnosed(testFile).status
              == ProjectRepository::ProjectDocumentReadStatus::UnsupportedVersion,
          "future canonical version preserves unsupported-version classification");
    check(!canRead(mutate([](auto& d) {
        d["metadata"]["name"].SetString(rapidjson::StringRef(""));
    })), "empty metadata.name rejected");
    check(!canRead(mutate([](auto& d) {
        d["metadata"]["name"].SetInt(25);
    })), "numeric metadata.name rejected");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["metadata"].AddMember("description", rapidjson::Value(3), a);
    })), "optional metadata.description wrong type rejected");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["metadata"].AddMember("version", rapidjson::Value("3.0.0", a), a);
    })), "legacy metadata.version rejected");

    // Duplicate names are legal JSON syntax but not safe canonical authority:
    // FindMember may validate the first value while a loop visits a later one.
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d.AddMember("metadata", rapidjson::Value(rapidjson::kObjectType), a);
    })), "duplicate root metadata cannot override a validated envelope");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["metadata"].AddMember("id", rapidjson::Value("not-a-uuid", a), a);
    })), "duplicate metadata identity rejected");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["revision"].AddMember("sequence", rapidjson::Value(-1), a);
    })), "duplicate revision sequence rejected");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d.AddMember("schemaVersion", rapidjson::Value("9.0.0", a), a);
    })), "duplicate root schemaVersion rejected");

    check(!canRead(mutate([](auto& d) {
        d["revision"].RemoveMember("revisionId");
    })), "missing revisionId rejected");
    check(!canRead(mutate([](auto& d) {
        d["revision"]["revisionId"].SetString(rapidjson::StringRef("bad-revision"));
    })), "bad revisionId UUID rejected");
    check(!canRead(mutate([](auto& d) {
        d["revision"].RemoveMember("sequence");
    })), "missing revision sequence rejected");
    check(!canRead(mutate([](auto& d) {
        d["revision"]["sequence"].SetInt(-1);
    })), "negative revision sequence rejected");
    check(!canRead(mutate([](auto& d) {
        d["revision"]["sequence"].SetDouble(2.5);
    })), "fractional sequence rejected");

    for (const char* key : {"committedAt", "committedBy", "changeSummary"}) {
        check(!canRead(mutate([key](auto& d) {
            d["revision"].RemoveMember(key);
        })), "missing required revision string rejected");
        check(!canRead(mutate([key](auto& d) {
            d["revision"][key].SetInt(100);
        })), "wrong-type required revision string rejected");
    }
    check(!canRead(mutate([](auto& d) {
        d["revision"]["parentRevision"].SetInt(1);
    })), "invalid optional parentRevision type rejected");
    check(!canRead(mutate([](auto& d) {
        auto& a = d.GetAllocator();
        d["revision"].AddMember("arbitraryField", rapidjson::Value(7), a);
    })), "unknown revision field rejected");

    check(!canRead(mutate([](auto& d) {
        d["revision"].SetNull();
    })), "null revision envelope rejected");
    check(!canRead(mutate([](auto& d) {
        d.RemoveMember("content");
    })), "missing content envelope rejected");
    // Startup repository scan must obey the same strict file-admission rule;
    // it must not use the more permissive precommit model decoder.
    const auto root = std::filesystem::path(testFile.string() + "-repo");
    const auto validId = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
    const auto invalidId = "5f2504e0-4f89-41d3-9a0c-0305e82c3303";
    const auto validDir = root / validId;
    const auto invalidDir = root / invalidId;
    const auto misplacedDir = root / "misplaced-project";
    std::filesystem::create_directories(validDir);
    std::filesystem::create_directories(invalidDir);
    std::filesystem::create_directories(misplacedDir);
    const auto writeFixture = [](const std::filesystem::path& target,
                                 const std::string& value) {
        std::ofstream out(target, std::ios::binary | std::ios::trunc);
        out.write(value.data(), static_cast<std::streamsize>(value.size()));
        return static_cast<bool>(out);
    };
    const auto invalidStored = mutate([invalidId](auto& d) {
        d["metadata"]["id"].SetString(
            invalidId, static_cast<rapidjson::SizeType>(std::strlen(invalidId)),
            d.GetAllocator());
        d["metadata"].RemoveMember("name");
    });
    check(writeFixture(validDir / "project.json", kValid), "valid repository file stored");
    check(writeFixture(invalidDir / "project.json", invalidStored),
          "invalid repository file stored");
    check(writeFixture(misplacedDir / "project.json", kValid),
          "valid document with wrong directory identity stored");
    // A valid project directory must not import another project's auxiliary
    // validation or snapshot claims. The wrong-owner files remain untouched.
    const std::string foreignValidation =
        std::string("{\"projectId\":\"") + invalidId
        + "\",\"revision\":0,\"blockers\":[],\"errors\":[],\"warnings\":[],"
          "\"suggestions\":[],\"summary\":\"foreign\"}";
    check(writeFixture(validDir / "validation.json", foreignValidation),
          "foreign-owner validation fixture stored");
    const auto snapshots = validDir / "snapshots";
    std::filesystem::create_directories(snapshots);
    const auto snapshotJson = [](const char* snapshotId, const char* projectId) {
        return std::string("{\"snapshotId\":\"") + snapshotId
            + "\",\"projectId\":\"" + projectId
            + "\",\"revision\":0,\"model\":{},\"assetReferences\":[],\"createdAt\":0}";
    };
    check(writeFixture(snapshots / "snap-valid.json", snapshotJson("snap-valid", validId)),
          "valid owned snapshot stored");
    check(writeFixture(snapshots / "snap-foreign.json",
                       snapshotJson("snap-foreign", invalidId)),
          "foreign-owner snapshot fixture stored");
    check(writeFixture(snapshots / "snap-wrong-filename.json",
                       snapshotJson("snap-other-id", validId)),
          "snapshot filename/identity mismatch fixture stored");
    {
        ProjectRepository repository(root);
        const auto catalog = repository.listProjects();
        check(catalog.size() == 1, "startup shows only one valid canonical project");
        check(repository.getProject(validId).has_value(),
              "valid canonical remains available after restart");
        check(!repository.getProject(invalidId).has_value(),
              "invalid canonical cannot enter the service project index");
        check(!repository.getValidationResult(invalidId).has_value()
                  && !repository.getValidationResult(validId).has_value(),
              "foreign validation cannot contaminate any project's index");
        check(repository.getSnapshot("snap-valid").has_value(),
              "valid historical snapshot remains available after restart");
        check(!repository.getSnapshot("snap-foreign").has_value(),
              "foreign snapshot cannot contaminate another project's index");
        check(!repository.getSnapshot("snap-other-id").has_value(),
              "snapshot file name must match its declared identity");
    }
    check(std::filesystem::exists(invalidDir / "project.json"),
          "rejected project file preserved for recovery");
    check(std::filesystem::exists(misplacedDir / "project.json"),
          "misplaced valid document preserved without changing ownership");
    check(std::filesystem::exists(validDir / "validation.json")
              && std::filesystem::exists(snapshots / "snap-foreign.json")
              && std::filesystem::exists(snapshots / "snap-wrong-filename.json"),
          "rejected auxiliary facts preserved for diagnosis");
    std::error_code removeError;
    std::filesystem::remove_all(root, removeError);

    std::error_code cleanupError;
    std::filesystem::remove(testFile, cleanupError);
    std::cout << "CANONICAL_NESTED_FIELDS: " << cases - failures
              << "/" << cases << " passed\n";
    return failures ? 1 : 0;
}
