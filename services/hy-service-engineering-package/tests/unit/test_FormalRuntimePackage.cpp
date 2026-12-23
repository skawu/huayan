#include "FormalRuntimePackageProducer.h"
#include "ReleaseAuthority.h"
#include "ReleaseBaselineFreeze.h"
#include "runtime_native/ReleaseRevisionSequence.h"
#include "runtime_native/ReleaseSourceDigest.h"
#include "runtime_native/RuntimePackageAdmission.h"
#include "runtime_native/FormalRuntimeProjection.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>

namespace eng = huayan::service::engineeringpackage;
namespace rt = huayan::infrastructure::runtime;

namespace {

int failed = 0;

void check(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL " << message << "\n";
        ++failed;
    } else {
        std::cout << "PASS " << message << "\n";
    }
}

std::filesystem::path examplesDir()
{
#ifdef HUAYAN_EXAMPLES_DIR
    return HUAYAN_EXAMPLES_DIR;
#else
    return "examples/projects";
#endif
}

std::filesystem::path tmpDir()
{
#ifdef HUAYAN_TMP_DIR
    return HUAYAN_TMP_DIR;
#else
    return std::filesystem::temp_directory_path();
#endif
}

void configureSchemaDir()
{
#ifdef HUAYAN_SCHEMAS_DIR
#if defined(_WIN32)
    _putenv_s("HUAYAN_SCHEMA_DIR", HUAYAN_SCHEMAS_DIR);
#else
    setenv("HUAYAN_SCHEMA_DIR", HUAYAN_SCHEMAS_DIR, 1);
#endif
#endif
}

std::string readAll(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeAll(const std::filesystem::path& p, const std::string& s)
{
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << s;
}

rapidjson::Document parse(const std::string& s)
{
    rapidjson::Document doc;
    doc.Parse(s.c_str());
    return doc;
}

std::string serialize(rapidjson::Document& doc)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);
    return std::string(buffer.GetString(), buffer.GetSize());
}

/// Build an explicitly COMMITTED revision from a draft example (test input model).
/// This is NOT a fixture bump: the example stays draft and is separately rejected.
std::string committedCopy(const std::filesystem::path& example, const std::filesystem::path& out,
                          std::int64_t sequence = 1)
{
    auto doc = parse(readAll(example));
    if (doc.HasParseError() || !doc.HasMember("revision") || !doc["revision"].IsObject()) {
        return {};
    }
    auto& rev = doc["revision"];
    if (!rev.HasMember("sequence")) rev.AddMember("sequence", rapidjson::Value(), doc.GetAllocator());
    rev["sequence"].SetInt64(sequence);
    std::string text = serialize(doc);
    writeAll(out, text);
    return text;
}

/// Mutate the engineering `content` subtree while leaving the revision envelope
/// byte-identical (the exact pseudo-baseline counterexample: same revision, changed
/// content must NOT keep the same baseline id).
void tamperContent(rapidjson::Document& doc)
{
    auto& content = doc["content"];
    if (content.HasMember("data") && content["data"].IsObject()) {
        auto& tags = content["data"]["tags"];
        if (tags.IsArray() && !tags.Empty() && tags[0].IsObject() && tags[0].HasMember("value")) {
            tags[0]["value"].SetDouble(999.5);
            return;
        }
    }
    auto& pages = content["presentation"]["pages"];
    if (pages.IsArray() && !pages.Empty() && pages[0].HasMember("items")) {
        auto& items = pages[0]["items"];
        if (items.IsArray() && !items.Empty() && items[0].IsObject() && items[0].HasMember("x")) {
            items[0]["x"].SetDouble(12345.0);
            return;
        }
    }
}

bool hasCode(const std::vector<rt::RuntimePackageDiagnostic>& diags, const std::string& code)
{
    return std::any_of(diags.begin(), diags.end(),
                       [&](const rt::RuntimePackageDiagnostic& d) { return d.code == code; });
}

std::string stringMemberText(const rapidjson::Value& object, const char* key)
{
    if (!object.IsObject()) return {};
    const auto it = object.FindMember(key);
    return (it != object.MemberEnd() && it->value.IsString())
               ? it->value.GetString() : std::string{};
}

void recomputePackageDigestFromManifest(rapidjson::Document& man)
{
    rt::RuntimePackageIntegrityFacts facts;
    const auto& pkg = man["package"];
    const auto& src = man["source"];
    const auto& snap = man["snapshot"];
    const auto& runtime = man["runtime"];
    facts.packageId = stringMemberText(pkg, "id");
    facts.packageVersion = stringMemberText(pkg, "version");
    facts.projectId = stringMemberText(src, "projectId");
    facts.projectRevision = src["projectRevision"].GetUint64();
    facts.releaseBaselineId = stringMemberText(src, "releaseBaselineId");
    facts.snapshotId = stringMemberText(snap, "snapshotId");
    facts.runtimeProduct = stringMemberText(runtime, "product");
    facts.runtimeContract = stringMemberText(runtime, "contract");
    facts.entries.push_back({stringMemberText(snap, "path"), snap["size"].GetUint64(),
                             stringMemberText(snap, "sha256")});
    if (man.HasMember("resources") && man["resources"].IsArray()) {
        for (const auto& res : man["resources"].GetArray())
            facts.entries.push_back({stringMemberText(res, "path"), res["size"].GetUint64(),
                                     stringMemberText(res, "sha256")});
    }
    if (man.HasMember("dependencies") && man["dependencies"].IsArray()) {
        for (const auto& d : man["dependencies"].GetArray())
            facts.dependencies.push_back({stringMemberText(d, "id"),
                                          stringMemberText(d, "version"),
                                          stringMemberText(d, "sha256")});
    }
    if (man.HasMember("adapters") && man["adapters"].IsArray()) {
        for (const auto& a : man["adapters"].GetArray())
            facts.adapters.push_back({stringMemberText(a, "capability"),
                                      stringMemberText(a, "version")});
    }
    if (man.HasMember("environmentRequirements") && man["environmentRequirements"].IsArray()) {
        for (const auto& e : man["environmentRequirements"].GetArray())
            facts.environmentRequirements.push_back({stringMemberText(e, "requirementKey"),
                                                     stringMemberText(e, "kind"),
                                                     stringMemberText(e, "contract")});
    }
    const auto digest = rt::RuntimePackageAdmission::packageDigestHex(facts);
    man["integrity"]["packageDigest"].SetString(digest.c_str(), man.GetAllocator());
}

/// Keep a package self-consistent after a controlled resource edit so admission
/// reaches the signed-source projection gate instead of failing on a stale digest.
void recomputeManifestIntegrityAfterResourceEdit(const std::filesystem::path& packageRoot,
                                                 const std::string& relativePath)
{
    auto man = parse(readAll(packageRoot / "manifest.json"));
    if (man.HasParseError() || !man.IsObject()) return;
    if (man.HasMember("resources") && man["resources"].IsArray()) {
        for (auto& res : man["resources"].GetArray()) {
            if (!res.IsObject() || stringMemberText(res, "path") != relativePath) continue;
            const auto bytes = readAll(packageRoot / relativePath);
            res["size"].SetUint64(static_cast<std::uint64_t>(bytes.size()));
            const auto digest = rt::RuntimePackageAdmission::sha256Hex(bytes);
            res["sha256"].SetString(digest.c_str(), man.GetAllocator());
        }
    }
    recomputePackageDigestFromManifest(man);
    writeAll(packageRoot / "manifest.json", serialize(man));
}

void recomputeManifestIntegrityAfterSnapshotEdit(const std::filesystem::path& packageRoot)
{
    auto man = parse(readAll(packageRoot / "manifest.json"));
    if (man.HasParseError() || !man.IsObject()) return;
    const auto bytes = readAll(packageRoot / "runtime-snapshot.json");
    man["snapshot"]["size"].SetUint64(static_cast<std::uint64_t>(bytes.size()));
    const auto digest = rt::RuntimePackageAdmission::sha256Hex(bytes);
    man["snapshot"]["sha256"].SetString(digest.c_str(), man.GetAllocator());
    recomputePackageDigestFromManifest(man);
    writeAll(packageRoot / "manifest.json", serialize(man));
}

void recomputeManifestDigestOnly(const std::filesystem::path& packageRoot)
{
    auto man = parse(readAll(packageRoot / "manifest.json"));
    if (man.HasParseError() || !man.IsObject()) return;
    recomputePackageDigestFromManifest(man);
    writeAll(packageRoot / "manifest.json", serialize(man));
}

// DEV/TEST ONLY: ephemeral release signing key for this test's sign/verify round-trip.
// It is NEVER embedded in Runtime/Designer/Producer binaries; those embed only the
// PUBLIC verification key. The real controlled signer loads its PRIVATE key from a
// secret store at sign time. This placeholder pair exists so the unit test can exercise
// the full sign -> package -> verify path without committing a production secret.
static const char* kTestReleaseSigningKeyPem = R"KEY(
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEIOquYhAzGHxKKrbHO7ecpij7qBuOpCnbJWDmy0UzmOaNoAoGCCqGSM49
AwEHoUQDQgAEgDM4a5eflLGql83eTeQgOtT73+vnxUBwLlYbulsYhi5RPMJ6dmPx
OTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==
-----END EC PRIVATE KEY-----
)KEY";

/// Build a trusted authority bundle for a canonical source, simulating the managed
/// repository/release service signing path (B1). The signing key lives only in the
/// controlled signer (here, a test-loaded DEV key); signing requires an EXPLICIT,
/// attributable approval record — so a .hy edited on disk cannot reproduce a valid
/// signature or self-approve.
eng::ReleaseAuthorityBundle signBundle(const std::string& source)
{
    eng::ReleaseApprovalRecord approval;
    approval.approver = "release-manager";
    approval.decision = "approved";
    approval.policyId = "manual-release";
    approval.decidedAt = "2026-11-13T00:00:00Z";
    approval.authorityId = eng::ReleaseAuthority::authorityId();
    return eng::ReleaseAuthority::signReleaseAuthority(source, approval);
}

}  // namespace

int main()
{
    std::cout << std::unitbuf;
    configureSchemaDir();

    // Load the DEV/TEST release signing key so the controlled-signer path can be exercised.
    // Shipping binaries never load a signing key and therefore can only verify, not forge.
    eng::ReleaseAuthority::loadSigningKey(kTestReleaseSigningKeyPem);

    // Asymmetric ECDSA P-256 / SHA-256 release-authority signer (replaces the prior
    // HMAC trust anchor): signing requires the controlled-signer PRIVATE key and produces
    // a signature that verifies ONLY against the embedded PUBLIC key. A verifier that
    // lacks the private key (Runtime/Designer/Producer) can verify but never forge.
    {
        eng::ReleaseRevisionFacts facts;
        facts.projectId = "project-test";
        facts.revisionId = "revision-test";
        facts.sequence = 42;
        facts.committedAt = "2026-11-13T00:00:00Z";
        facts.committedBy = "reviewer";
        facts.sourceDigest = std::string(64, 'a');
        const auto sig = eng::ReleaseAuthority::signRevision(facts);
        check(!sig.empty(), "release authority signer mints an ECDSA P-256 signature");
        check(eng::ReleaseAuthority::verifyRevision(facts, sig),
              "signed revision verifies against the release authority public key");
        eng::ReleaseRevisionFacts tampered = facts;
        tampered.committedBy = "attacker";
        check(!eng::ReleaseAuthority::verifyRevision(tampered, sig),
              "tampered revision facts fail release-authority verification");
    }

    const auto base = tmpDir() / "formal-pkg-p0e";
    std::error_code ec;
    std::filesystem::remove_all(base, ec);
    std::filesystem::create_directories(base, ec);

    // Standard FIPS 180-4 SHA-256 known-answer tests. Self-consistent producer/admission
    // round trips cannot detect a shared implementation bug in the SHA-256 constants.
    // Verify both in-memory and file hashing before generating any RuntimePackage.
    {
        check(rt::RuntimePackageAdmission::sha256Hex("") ==
                  "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
              "SHA-256 known-answer: empty string");
        check(rt::RuntimePackageAdmission::sha256Hex("abc") ==
                  "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "SHA-256 known-answer: abc");
        const auto shaFile = base / "sha256-abc.bin";
        writeAll(shaFile, "abc");
        check(rt::RuntimePackageAdmission::sha256FileHex(shaFile) ==
                  "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
              "SHA-256 file known-answer: abc");
    }

    eng::FormalRuntimePackageProducer producer;
    const auto pumpExample = examplesDir() / "pump-station-monitoring-canonical.hy";
    const auto tankExample = examplesDir() / "tank-level-monitoring-canonical.hy";

    // Reject malformed nested presentation shapes in the shared deterministic
    // projection, rather than silently dropping pages, items or bindings.
    {
        const auto expectProjection = [&](rapidjson::Document& doc, const char* error,
                                          const std::string& label) {
            rt::RuntimeFormalProjectionResult projection;
            const bool ok = rt::buildFormalRuntimeProjection(
                doc, doc["metadata"]["id"].GetString(),
                doc["revision"]["sequence"].GetUint64(),
                doc["revision"]["revisionId"].GetString(),
                "shape-test-baseline", "shape-test", projection);
            check(error == nullptr ? (ok && projection.ok)
                                   : (!ok && !projection.ok && projection.errorCode == error),
                  label);
        };
        const auto source = readAll(pumpExample);
        for (int variant = 0; variant < 8; ++variant) {
            auto doc = parse(source);
            auto& presentation = doc["content"]["presentation"];
            const char* expected = "PACKAGE_PROJECTION_SHAPE_INVALID";
            switch (variant) {
            case 0: presentation.SetArray(); break;
            case 1: presentation["pages"][0].SetNull(); break;
            case 2: presentation["pages"][0]["items"].SetObject(); break;
            case 3: presentation["pages"][0]["items"][0].SetNull(); break;
            case 4:
                presentation["pages"][0]["items"][0]["bindingModels"].SetObject();
                expected = "PACKAGE_BINDING_INVALID"; break;
            case 5:
                presentation["pages"][0]["items"][0]["bindingModels"].SetNull();
                expected = "PACKAGE_BINDING_INVALID"; break;
            case 6:
                presentation["pages"][0]["items"][0].RemoveMember("bindingModels");
                expected = nullptr; break;
            case 7:
                presentation["pages"][0]["items"][0]["bindingModels"].SetArray();
                expected = nullptr; break;
            }
            expectProjection(doc, expected, "presentation shape variant " + std::to_string(variant));
        }
        auto original = parse(source);
        expectProjection(original, nullptr, "unchanged pump projection remains valid");
        auto tank = parse(readAll(tankExample));
        expectProjection(tank, nullptr, "unchanged tank projection remains valid");
    }

    // ===== E1: draft example is a Candidate, NOT a released baseline =====
    {
        auto r = producer.produce(pumpExample, base / "draft", "p0e-test", eng::ReleaseAuthorityBundle{});
        check(!r.ok && r.errorCode == "PACKAGE_CANDIDATE_NOT_RELEASED",
              "draft example rejected as candidate (not a baseline)");
        check(!std::filesystem::exists(base / "draft"), "no package dir for a draft candidate");
    }

    // ===== E1: committed pump/tank accepted by NATIVE admit() =====
    {
        committedCopy(pumpExample, base / "pump-committed.hy");
        auto r = producer.produce(base / "pump-committed.hy", base / "pump", "p0e-test",
                                  signBundle(readAll(base / "pump-committed.hy")));
        check(r.ok, "produce(pump committed) ok [" + r.errorCode + "]");
        if (r.ok) {
            check(r.releaseBaselineId.rfind("bl-", 0) == 0 && r.releaseBaselineId.size() == 67,
                  "releaseBaselineId is bl-<64hex>");
            const auto res = rt::RuntimePackageAdmission().admit(std::filesystem::path(r.packageDir));
            check(res.admitted, "native admit(pump) accepts");
            check(std::filesystem::exists(std::filesystem::path(r.tagCatalogPath)),
                  "resources/tag-catalog.json exists");
            const std::string catalog = readAll(r.tagCatalogPath);
            check(catalog.find("motor_status") != std::string::npos
                      && catalog.find("\"int\"") != std::string::npos,
                  "tag catalog carries real dataType (motor_status=int)");
        }

        committedCopy(tankExample, base / "tank-committed.hy");
        auto rt2 = producer.produce(base / "tank-committed.hy", base / "tank", "p0e-test",
                                    signBundle(readAll(base / "tank-committed.hy")));
        check(rt2.ok, "produce(tank committed) ok [" + rt2.errorCode + "]");
        if (rt2.ok) {
            const auto res = rt::RuntimePackageAdmission().admit(std::filesystem::path(rt2.packageDir));
            check(res.admitted, "native admit(tank) accepts");
        }
    }

    // ===== #3097: exact non-negative int64 revision across the release chain =====
    {
        const std::int64_t maxSourceSeq = std::numeric_limits<std::int64_t>::max();
        const std::uint64_t maxPackageSeq = static_cast<std::uint64_t>(maxSourceSeq);

        rapidjson::Document probe(rapidjson::kObjectType);
        auto& probeAlloc = probe.GetAllocator();
        for (std::int64_t seq : std::array<std::int64_t, 4>{0, 2147483648LL, 9007199254740993LL, maxSourceSeq}) {
            probe.RemoveMember("sequence");
            probe.AddMember("sequence", rapidjson::Value().SetInt64(seq), probeAlloc);
            const auto parsed = rt::readRevisionSequence(probe, "sequence");
            check(parsed.has_value() && *parsed == static_cast<std::uint64_t>(seq),
                  "exact int64 sequence accepted: " + std::to_string(seq));
        }
        probe.RemoveMember("sequence");
        check(!rt::readRevisionSequence(probe, "sequence").has_value(),
              "missing sequence is not coerced to zero");
        auto expectProbeRejected = [&](const char* name, auto mutate) {
            probe.RemoveMember("sequence");
            probe.AddMember("sequence", rapidjson::Value(), probeAlloc);
            mutate(probe["sequence"]);
            check(!rt::readRevisionSequence(probe, "sequence").has_value(), name);
        };
        expectProbeRejected("negative sequence rejected", [](rapidjson::Value& v) {
            v.SetInt64(-1);
        });
        expectProbeRejected("fractional sequence rejected", [](rapidjson::Value& v) {
            v.SetDouble(1.5);
        });
        expectProbeRejected("sequence above INT64_MAX rejected",
                            [maxPackageSeq](rapidjson::Value& v) {
                                v.SetUint64(maxPackageSeq + 1ULL);
                            });
        expectProbeRejected("string sequence rejected", [](rapidjson::Value& v) {
            v.SetString("1");
        });

        // sequence=0 is a readable legal draft, but formal /1 packages require a
        // positive committed revision; no draft may be silently promoted.
        {
            auto draftDoc = parse(readAll(base / "pump-committed.hy"));
            draftDoc["revision"]["sequence"].SetInt64(0);
            const auto draftSource = serialize(draftDoc);
            const auto draftBundle = signBundle(draftSource);
            check(!draftBundle.revisionSignature.empty(),
                  "sequence=0 remains a readable legal draft");
            const auto frozen = eng::ReleaseBaselineFreeze::freeze(
                draftSource, "p0e-test", draftBundle);
            check(!frozen.ok && frozen.candidate
                      && frozen.errorCode == "RELEASE_BASELINE_CANDIDATE_DRAFT",
                  "formal /1 rejects draft sequence=0");
        }

        // Invalid source revisions fail before signing/freezing; they never become 0.
        auto expectSourceRejected = [&](const char* name, auto mutate) {
            auto doc = parse(readAll(base / "pump-committed.hy"));
            mutate(doc["revision"]);
            const auto source = serialize(doc);
            const auto badBundle = signBundle(source);
            check(badBundle.revisionSignature.empty(),
                  std::string(name) + " sequence is not signed");
            const auto frozen = eng::ReleaseBaselineFreeze::freeze(
                source, "p0e-test", badBundle);
            check(!frozen.ok && frozen.errorCode == "RELEASE_BASELINE_SHAPE_INVALID",
                  std::string(name) + " sequence is rejected by freeze");
        };
        expectSourceRejected("negative", [](rapidjson::Value& rev) {
            rev["sequence"].SetInt64(-1);
        });
        expectSourceRejected("fractional", [](rapidjson::Value& rev) {
            rev["sequence"].SetDouble(1.5);
        });
        expectSourceRejected("above INT64_MAX", [maxPackageSeq](rapidjson::Value& rev) {
            rev["sequence"].SetUint64(maxPackageSeq + 1ULL);
        });
        expectSourceRejected("string", [](rapidjson::Value& rev) {
            rev["sequence"].SetString("1");
        });
        expectSourceRejected("missing", [](rapidjson::Value& rev) {
            rev.RemoveMember("sequence");
        });

        // Real controlled-test signing -> Producer -> independent native admission
        // must preserve exact decimal values, including 2^53+1 and INT64_MAX.
        const std::int64_t legalSequences[] = {
            2147483648LL, 9007199254740992LL, 9007199254740993LL, maxSourceSeq};
        int caseIndex = 0;
        for (std::int64_t seq : legalSequences) {
            const std::string exact = std::to_string(seq);
            const auto sourcePath = base / ("sequence-" + std::to_string(caseIndex) + ".hy");
            const auto packagePath = base / ("sequence-pkg-" + std::to_string(caseIndex));
            const auto source = committedCopy(pumpExample, sourcePath, seq);
            check(!source.empty(), "committed source constructed for sequence " + exact);
            const auto bundle = signBundle(source);
            check(bundle.revision.sequence == static_cast<std::uint64_t>(seq)
                      && !bundle.revisionSignature.empty(),
                  "signer binds exact sequence " + exact);
            auto produced = producer.produce(sourcePath, packagePath, "p0e-test", bundle);
            check(produced.ok && produced.projectRevision == static_cast<std::uint64_t>(seq),
                  "producer emits exact sequence " + exact + " [" + produced.errorCode + "]");
            if (produced.ok) {
                const auto manifest = readAll(packagePath / "manifest.json");
                const auto snapshot = readAll(packagePath / "runtime-snapshot.json");
                const std::string needle = "\"projectRevision\":" + exact;
                check(manifest.find(needle) != std::string::npos
                          && snapshot.find(needle) != std::string::npos,
                      "package JSON keeps exact decimal sequence " + exact);
                const auto admitted = rt::RuntimePackageAdmission().admit(packagePath);
                check(admitted.admitted, "native admission accepts exact sequence " + exact);
            }
            ++caseIndex;
        }

        // #3097 signed-source binding: self-consistent integrity and valid signatures
        // must still bind the actual resources/project.json bytes to the signed digest.
        {
            const auto sourcePath = base / "source-binding.hy";
            const auto packagePath = base / "source-binding-pkg";
            const auto source = committedCopy(pumpExample, sourcePath, 21);
            auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                             signBundle(source));
            check(produced.ok, "produce reference package for signed-source binding");
            if (produced.ok) {
                const auto baseline =
                    parse(readAll(packagePath / "resources" / "release-baseline.json"));
                const std::string signedDigest = baseline["sourceDigest"].GetString();
                const auto shippedSource = readAll(packagePath / "resources" / "project.json");
                check(rt::canonicalSourceDigest(shippedSource) == signedDigest,
                      "shipped project.json reproduces the signed sourceDigest");

                auto tampered = parse(shippedSource);
                auto& alloc = tampered.GetAllocator();
                if (!tampered.HasMember("metadata") || !tampered["metadata"].IsObject())
                    tampered.AddMember("metadata", rapidjson::Value(rapidjson::kObjectType), alloc);
                if (!tampered["metadata"].HasMember("name"))
                    tampered["metadata"].AddMember("name", rapidjson::Value(), alloc);
                tampered["metadata"]["name"].SetString("tampered source", alloc);
                const auto tamperedJson = serialize(tampered);
                check(rt::canonicalSourceDigest(tamperedJson) != signedDigest,
                      "source tamper changes the canonical sourceDigest");
                writeAll(packagePath / "resources" / "project.json", tamperedJson);
                recomputeManifestIntegrityAfterResourceEdit(packagePath, "resources/project.json");
                const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                check(!after.admitted
                          && hasCode(after.diagnostics, "PACKAGE_RELEASE_SOURCE_MISMATCH"),
                      "self-consistent tampered source rejected by native admission");
            }
        }

        // #3097 signed-source projection closure: the /1 snapshot/catalog/environment
        // must be derived from the exact source that the release authority signed.
        {
            const auto findItem = [](rapidjson::Value& doc, const std::string& id) -> rapidjson::Value* {
                for (auto& page : doc["content"]["presentation"]["pages"].GetArray()) {
                    for (auto& item : page["items"].GetArray()) {
                        if (item.IsObject() && stringMemberText(item, "id") == id) return &item;
                    }
                }
                return nullptr;
            };
            const auto findBinding = [](rapidjson::Value& snap,
                                        const std::string& id) -> rapidjson::Value* {
                for (auto& binding : snap["bindings"].GetArray()) {
                    if (binding.IsObject() && stringMemberText(binding, "id") == id) return &binding;
                }
                return nullptr;
            };

            // Positive: pump keeps full signed execution fields in project.json and a
            // deterministic /1 projection in the package; quality paths stay legal.
            {
                const auto sourcePath = base / "projection-pump.hy";
                const auto packagePath = base / "projection-pump-pkg";
                const auto source = committedCopy(pumpExample, sourcePath, 30);
                auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                                 signBundle(source));
                check(produced.ok, "produce projection reference package");
                if (produced.ok) {
                    const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                    check(after.admitted, "native admit accepts deterministic projection");
                    auto snap = parse(readAll(packagePath / "runtime-snapshot.json"));
                    check(snap["bindings"].Size() == 10,
                          "all ten enabled pump bindings are projected");
                    const auto* running = findBinding(snap, "bm.pump.running");
                    check(running != nullptr
                              && stringMemberText(*running, "itemId") == "pump-01"
                              && stringMemberText(*running, "transformExpression") == "value === 1"
                              && stringMemberText(*running, "sourcePath") == "value",
                          "projection keeps item ownership, transform and sourcePath");
                    if (running != nullptr) {
                        const auto optionsIt = running->FindMember("options");
                        check(optionsIt != running->MemberEnd() && optionsIt->value.IsObject()
                                  && stringMemberText(optionsIt->value, "valueType") == "bool"
                                  && optionsIt->value.HasMember("fallback")
                                  && optionsIt->value["fallback"].IsBool()
                                  && optionsIt->value["fallback"].GetBool(),
                              "projection keeps the signed fallback and valueType");
                    }
                    int qualityPaths = 0;
                    for (const auto& binding : snap["bindings"].GetArray()) {
                        if (stringMemberText(binding, "sourcePath") == "quality") ++qualityPaths;
                    }
                    check(qualityPaths == 1, "legal quality source path survives projection");
                    const auto catalog = parse(readAll(packagePath / "resources" / "tag-catalog.json"));
                    check(catalog["tags"].Size() == 3
                              && stringMemberText(catalog["tags"][0], "dataType") == "double",
                          "tag catalog is the exact typed projection of the signed source");
                }
            }

            // Embedded NUL must not collapse distinct signed identities into one.
            {
                const auto source = readAll(pumpExample);
                const auto project = [&](rapidjson::Document& doc,
                                         rt::RuntimeFormalProjectionResult& out) {
                    const auto& m = doc["metadata"]["id"];
                    const auto& r = doc["revision"]["revisionId"];
                    return rt::buildFormalRuntimeProjection(
                        doc, std::string_view(m.GetString(), m.GetStringLength()),
                        doc["revision"]["sequence"].GetUint64(),
                        std::string_view(r.GetString(), r.GetStringLength()),
                        "identity-test-baseline", "identity-test", out);
                };
                for (int variant = 0; variant < 7; ++variant) {
                    auto doc = parse(source);
                    auto& alloc = doc.GetAllocator();
                    auto* pump = findItem(doc, "pump-01");
                    check(pump != nullptr, "identity fixture has pump");
                    if (pump == nullptr) continue;
                    auto& tag = doc["content"]["data"]["tags"][0];
                    rapidjson::Value* field = nullptr;
                    const char* expected = nullptr;
                    switch (variant) {
                    case 0: field = &(*pump)["id"]; expected = "PACKAGE_OBJECT_ID_INVALID"; break;
                    case 1: field = &tag["name"]; expected = "PACKAGE_TAG_DEFINITION_INVALID"; break;
                    case 2: field = &(*pump)["bindingModels"][0]["id"]; expected = "PACKAGE_BINDING_ID_INVALID"; break;
                    case 3: field = &(*pump)["bindingModels"][0]["sourceRef"]; expected = "PACKAGE_BINDING_INVALID"; break;
                    case 4: field = &doc["metadata"]["id"]; expected = "PACKAGE_PROJECTION_SHAPE_INVALID"; break;
                    case 5: field = &doc["revision"]["revisionId"]; expected = "PACKAGE_PROJECTION_SHAPE_INVALID"; break;
                    case 6: field = &tag["dataType"]; expected = "PACKAGE_TAG_TYPE_MISSING"; break;
                    }
                    std::string altered(field->GetString(), field->GetStringLength());
                    altered += std::string("\0alias", 6);
                    field->SetString(altered.data(), static_cast<rapidjson::SizeType>(altered.size()), alloc);
                    rt::RuntimeFormalProjectionResult out;
                    check(!project(doc, out) && out.errorCode == expected,
                          "embedded NUL rejected in identity variant " + std::to_string(variant));
                }
                auto doc = parse(source);
                auto& tag = doc["content"]["data"]["tags"][0];
                auto& alloc = doc.GetAllocator();
                if (!tag.HasMember("description")) tag.AddMember("description", rapidjson::Value(), alloc);
                tag["description"].SetString("A\0B", 3, alloc);
                rt::RuntimeFormalProjectionResult out;
                const bool ok = project(doc, out);
                check(ok, "free-text metadata is not rejected as identity");
                if (ok) {
                    const auto& desc = out.tagCatalog["tags"][0]["description"];
                    check(std::string(desc.GetString(), desc.GetStringLength()) == std::string("A\0B", 3),
                          "signed description retains all three bytes");
                }
            }

            // Self-consistent snapshot tamper: digest and signature stay valid, but the
            // snapshot is no longer the signed source's deterministic projection.
            {
                const auto sourcePath = base / "projection-snapshot-tamper.hy";
                const auto packagePath = base / "projection-snapshot-tamper-pkg";
                const auto source = committedCopy(pumpExample, sourcePath, 31);
                auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                                 signBundle(source));
                check(produced.ok, "produce package for snapshot projection tamper");
                if (produced.ok) {
                    auto snap = parse(readAll(packagePath / "runtime-snapshot.json"));
                    auto* running = findBinding(snap, "bm.pump.running");
                    if (running != nullptr) {
                        running->FindMember("transformExpression")->value.SetString(
                            "value === 2", snap.GetAllocator());
                    }
                    writeAll(packagePath / "runtime-snapshot.json", serialize(snap));
                    recomputeManifestIntegrityAfterSnapshotEdit(packagePath);
                    const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                    check(!after.admitted
                              && hasCode(after.diagnostics, "PACKAGE_RUNTIME_PROJECTION_MISMATCH"),
                          "self-consistent tampered snapshot projection rejected");
                }
            }

            // Self-consistent tag-catalog tamper: the typed catalog must match the
            // signed source exactly, not merely carry some declared tag names.
            {
                const auto sourcePath = base / "projection-catalog-tamper.hy";
                const auto packagePath = base / "projection-catalog-tamper-pkg";
                const auto source = committedCopy(pumpExample, sourcePath, 32);
                auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                                 signBundle(source));
                check(produced.ok, "produce package for tag catalog tamper");
                if (produced.ok) {
                    auto catalog = parse(readAll(packagePath / "resources" / "tag-catalog.json"));
                    catalog["tags"][0]["dataType"].SetString("string", catalog.GetAllocator());
                    writeAll(packagePath / "resources" / "tag-catalog.json", serialize(catalog));
                    recomputeManifestIntegrityAfterResourceEdit(
                        packagePath, "resources/tag-catalog.json");
                    const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                    check(!after.admitted
                              && hasCode(after.diagnostics, "PACKAGE_RUNTIME_PROJECTION_MISMATCH"),
                          "self-consistent tampered tag catalog rejected");
                }
            }

            // One item may not have two enabled bindings for the same targetProperty:
            // the scene's per-property map would silently keep only the last one.
            {
                auto doc = parse(readAll(base / "projection-pump.hy"));
                auto* pump = findItem(doc, "pump-01");
                if (pump != nullptr) {
                    auto& alloc = doc.GetAllocator();
                    rapidjson::Value duplicate(rapidjson::kObjectType);
                    duplicate.AddMember("id", rapidjson::Value("bm.pump.running.dup", alloc), alloc)
                        .AddMember("sourceType", rapidjson::Value("tag", alloc), alloc)
                        .AddMember("sourceRef", rapidjson::Value("pressure", alloc), alloc)
                        .AddMember("sourcePath", rapidjson::Value("value", alloc), alloc)
                        .AddMember("targetProperty", rapidjson::Value("isRunning", alloc), alloc)
                        .AddMember("enabled", rapidjson::Value(true), alloc)
                        .AddMember("transformExpression", rapidjson::Value("", alloc), alloc);
                    (*pump)["bindingModels"].PushBack(std::move(duplicate), alloc);
                }
                const auto sourcePath = base / "projection-duplicate-target.hy";
                const auto source = serialize(doc);
                writeAll(sourcePath, source);
                const auto result = producer.produce(
                    sourcePath, base / "projection-duplicate-target-pkg", "p0e-test",
                    signBundle(source));
                check(!result.ok && result.errorCode == "PACKAGE_BINDING_TARGET_DUPLICATE",
                      "duplicate enabled target on one item is rejected by the Producer");
            }

            // A non-approved transform must be rejected, not stripped from the package.
            {
                auto doc = parse(readAll(base / "projection-pump.hy"));
                auto* pump = findItem(doc, "pump-01");
                if (pump != nullptr) {
                    (*pump)["bindingModels"][0]["transformExpression"].SetString(
                        "fetch('/x')", doc.GetAllocator());
                }
                const auto sourcePath = base / "projection-unsupported-expr.hy";
                const auto source = serialize(doc);
                writeAll(sourcePath, source);
                const auto result = producer.produce(
                    sourcePath, base / "projection-unsupported-expr-pkg", "p0e-test",
                    signBundle(source));
                check(!result.ok && result.errorCode == "PACKAGE_BINDING_EXPRESSION_UNSUPPORTED",
                      "unsupported transform expression is rejected by the Producer");
            }

            // Non-empty source semantics outside /1 are rejected instead of dropped.
            {
                auto doc = parse(readAll(base / "projection-pump.hy"));
                auto& alloc = doc.GetAllocator();
                rapidjson::Value behavior(rapidjson::kObjectType);
                rapidjson::Value rules(rapidjson::kArrayType);
                rapidjson::Value rule(rapidjson::kObjectType);
                rule.AddMember("id", rapidjson::Value("rule.unsupported", alloc), alloc);
                rules.PushBack(std::move(rule), alloc);
                behavior.AddMember("rules", std::move(rules), alloc);
                doc["content"].AddMember("behavior", std::move(behavior), alloc);
                const auto sourcePath = base / "projection-unsupported-content.hy";
                const auto source = serialize(doc);
                writeAll(sourcePath, source);
                const auto result = producer.produce(
                    sourcePath, base / "projection-unsupported-content-pkg", "p0e-test",
                    signBundle(source));
                check(!result.ok && result.errorCode == "PACKAGE_PROJECTION_UNSUPPORTED_CONTENT",
                      "non-empty unsupported model behavior is rejected by the Producer");
            }

            // An orphan member presentation reference must not escape the /1
            // rejection just because definitions/objects/applications are absent.
            {
                const auto dual = parse(readAll(examplesDir() / "dual-pump-monitoring-canonical.hy"));
                const auto& refs = dual["content"]["presentation"]["pages"][0]["items"];
                const rapidjson::Value* realRefs = nullptr;
                for (const auto& item : refs.GetArray()) {
                    if (item.HasMember("memberPresentationRefs")
                        && item["memberPresentationRefs"].IsArray()
                        && !item["memberPresentationRefs"].Empty()) {
                        realRefs = &item["memberPresentationRefs"];
                        break;
                    }
                }
                check(realRefs != nullptr, "dual-pump provides actual member presentation references");
                if (realRefs != nullptr) {
                    for (int variant = 0; variant < 4; ++variant) {
                        auto doc = parse(readAll(base / "projection-pump.hy"));
                        auto* item = findItem(doc, "pump-01");
                        check(item != nullptr, "pump fixture supplies the target item");
                        if (item == nullptr) continue;
                        auto& alloc = doc.GetAllocator();
                        rapidjson::Value memberRefs(rapidjson::kArrayType);
                        if (variant == 0) memberRefs.CopyFrom(*realRefs, alloc);
                        else if (variant == 1) memberRefs.SetObject();
                        else if (variant == 2) memberRefs.SetNull();
                        item->AddMember("memberPresentationRefs", std::move(memberRefs), alloc);
                        const auto name = std::string("projection-member-ref-") + std::to_string(variant);
                        const auto sourcePath = base / (name + ".hy");
                        const auto packagePath = base / (name + "-pkg");
                        const auto source = serialize(doc);
                        writeAll(sourcePath, source);
                        const auto result = producer.produce(sourcePath, packagePath, "p0e-test",
                                                             signBundle(source));
                        if (variant == 3) {
                            check(result.ok, "explicit empty member reference list remains compatible");
                            if (result.ok) check(rt::RuntimePackageAdmission().admit(packagePath).admitted,
                                                 "empty member reference list remains admissible");
                        } else {
                            check(!result.ok && result.errorCode == "PACKAGE_PROJECTION_UNSUPPORTED_BINDING",
                                  "nonempty or malformed member references rejected by Producer");
                            check(!std::filesystem::exists(packagePath),
                                  "rejected member reference publishes no package");
                        }
                    }
                }
            }

            // Read-only preflight is the same frozen projection used by Producer
            // and Admission. It cannot normalize signed source or grant approval.
            {
                const std::string source = readAll(base / "projection-pump.hy");
                rt::RuntimeFormalProjectionResult compatible;
                check(rt::checkFormalRuntimeProjection(source, compatible),
                      "saved supported source passes projection preflight");
                check(!compatible.checkedProjectId.empty() && !compatible.checkedRevisionId.empty()
                      && !compatible.checkedRevisionSequence.empty(),
                      "preflight returns source identity for independent approval comparison");
                auto doc = parse(source);
                auto* item = findItem(doc, "pump-01");
                check(item != nullptr, "preflight fixture contains pump");
                if (item != nullptr) {
                    auto& alloc = doc.GetAllocator();
                    rapidjson::Value overlay(rapidjson::kArrayType);
                    rapidjson::Value simple(rapidjson::kObjectType);
                    simple.AddMember("targetProperty", "value", alloc);
                    simple.AddMember("sourceRef", "pressure", alloc);
                    overlay.PushBack(std::move(simple), alloc);
                    if (item->HasMember("bindings")) (*item)["bindings"] = std::move(overlay);
                    else item->AddMember("bindings", std::move(overlay), alloc);
                    const std::string unsupported = serialize(doc);
                    rt::RuntimeFormalProjectionResult rejected;
                    check(!rt::checkFormalRuntimeProjection(unsupported, rejected)
                          && rejected.errorCode == "PACKAGE_PROJECTION_UNSUPPORTED_BINDING"
                          && rejected.errorMessage.find("pump-01") != std::string::npos,
                          "non-empty editor overlay rejected with exact item identity");
                    item->RemoveMember("bindings");
                    auto& model = (*item)["bindingModels"][0];
                    if (!model.HasMember("options"))
                        model.AddMember("options", rapidjson::Value(rapidjson::kObjectType), alloc);
                    auto& options = model["options"];
                    if (options.HasMember("fallbackValue")) options["fallbackValue"].SetInt(0);
                    else options.AddMember("fallbackValue", 0, alloc);
                    rt::RuntimeFormalProjectionResult alias;
                    check(!rt::checkFormalRuntimeProjection(serialize(doc), alias)
                          && alias.errorCode == "PACKAGE_BINDING_OPTIONS_UNSUPPORTED"
                          && alias.errorMessage.find("fallbackValue") != std::string::npos,
                          "unsupported fallback alias rejected before approval");
                }
                auto exact = parse(source);
                exact["revision"]["sequence"].SetUint64(9007199254740993ULL);
                check(rt::checkFormalRuntimeProjection(serialize(exact), compatible)
                      && compatible.checkedRevisionSequence == "9007199254740993",
                      "preflight identity preserves revision above JS safe integer");
                auto draft = parse(source);
                draft["revision"]["sequence"].SetUint64(0);
                check(!rt::checkFormalRuntimeProjection(serialize(draft), compatible)
                      && compatible.checkedRevisionSequence.empty()
                      && compatible.checkedRevisionId.empty() && compatible.checkedProjectId.empty(),
                      "failed recheck clears previous successful source identity");
                rt::RuntimeFormalProjectionResult candidate;
                check(!rt::checkFormalRuntimeProjection(serialize(draft), candidate)
                      && candidate.errorCode == "PACKAGE_CANDIDATE_NOT_RELEASED",
                      "draft is not promoted by projection preflight");
            }

            // A disabled binding is signed source semantics but must not require a
            // data source or appear in the active runtime projection.
            {
                auto doc = parse(readAll(base / "projection-pump.hy"));
                auto* pump = findItem(doc, "pump-01");
                if (pump != nullptr) {
                    (*pump)["bindingModels"][0]["enabled"].SetBool(false);
                    (*pump)["bindingModels"][0]["sourceRef"].SetString(
                        "ghost_disabled", doc.GetAllocator());
                }
                const auto sourcePath = base / "projection-disabled.hy";
                const auto packagePath = base / "projection-disabled-pkg";
                const auto source = serialize(doc);
                writeAll(sourcePath, source);
                auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                                 signBundle(source));
                check(produced.ok, "disabled binding with undeclared source still packages");
                if (produced.ok) {
                    const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                    check(after.admitted, "disabled binding does not block native admission");
                    const auto snapshotJson = readAll(packagePath / "runtime-snapshot.json");
                    check(snapshotJson.find("ghost_disabled") == std::string::npos,
                          "disabled binding is absent from the active runtime projection");
                    auto snap = parse(snapshotJson);
                    check(snap["bindings"].Size() == 9,
                          "only the nine enabled pump bindings are active");
                }
            }

            // Dependency and environment closures must match the signed source/baseline,
            // even when the attacker recomputes the package digest.
            {
                const auto sourcePath = base / "projection-closure.hy";
                const auto packagePath = base / "projection-closure-pkg";
                const auto source = committedCopy(pumpExample, sourcePath, 33);
                auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                                 signBundle(source));
                check(produced.ok, "produce package for dependency/environment closure");
                if (produced.ok) {
                    const std::string originalManifest = readAll(packagePath / "manifest.json");
                    {
                        auto man = parse(originalManifest);
                        auto& alloc = man.GetAllocator();
                        rapidjson::Value dep(rapidjson::kObjectType);
                        dep.AddMember("id", rapidjson::Value("ghost-dep", alloc), alloc)
                            .AddMember("version", rapidjson::Value("1.0.0", alloc), alloc)
                            .AddMember("sha256", rapidjson::Value(std::string(64, 'a').c_str(), alloc), alloc);
                        man["dependencies"].PushBack(std::move(dep), alloc);
                        writeAll(packagePath / "manifest.json", serialize(man));
                        recomputeManifestDigestOnly(packagePath);
                        const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                        check(!after.admitted
                                  && hasCode(after.diagnostics, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH"),
                              "manifest dependency outside the signed baseline is rejected");
                    }
                    writeAll(packagePath / "manifest.json", originalManifest);
                    {
                        // A valid signed source with empty references must not accept
                        // a dependency injected consistently into BOTH unsigned lists.
                        const auto baselinePath = packagePath / "resources" / "release-baseline.json";
                        const auto originalBaseline = readAll(baselinePath);
                        auto baseline = parse(originalBaseline);
                        auto man = parse(originalManifest);
                        const auto appendGhost = [](rapidjson::Document& doc) {
                            auto& alloc = doc.GetAllocator();
                            rapidjson::Value dep(rapidjson::kObjectType);
                            dep.AddMember("id", rapidjson::Value("ghost-dep", alloc), alloc)
                                .AddMember("version", rapidjson::Value("1.0.0", alloc), alloc)
                                .AddMember("sha256", rapidjson::Value(std::string(64, 'a').c_str(), alloc), alloc);
                            doc["dependencies"].PushBack(std::move(dep), alloc);
                        };
                        appendGhost(baseline);
                        appendGhost(man);
                        writeAll(baselinePath, serialize(baseline));
                        writeAll(packagePath / "manifest.json", serialize(man));
                        recomputeManifestIntegrityAfterResourceEdit(
                            packagePath, "resources/release-baseline.json");
                        rt::RuntimeAdmissionTarget target;
                        target.installedDependencies.push_back(
                            {"ghost-dep", "1.0.0", std::string(64, 'a')});
                        const auto after = rt::RuntimePackageAdmission(target).admit(packagePath);
                        check(!after.admitted
                                  && hasCode(after.diagnostics, "PACKAGE_RELEASE_DEPENDENCY_MISMATCH"),
                              "consistent injected dependency absent from signed source is rejected");
                        writeAll(baselinePath, originalBaseline);
                        writeAll(packagePath / "manifest.json", originalManifest);
                        const auto restored = rt::RuntimePackageAdmission().admit(packagePath);
                        check(restored.admitted, "original empty-closure package remains admitted");
                    }
                    {
                        auto man = parse(originalManifest);
                        auto& alloc = man.GetAllocator();
                        rapidjson::Value env(rapidjson::kObjectType);
                        env.AddMember("requirementKey", rapidjson::Value("ghost.env", alloc), alloc)
                            .AddMember("kind", rapidjson::Value("mqtt", alloc), alloc)
                            .AddMember("contract", rapidjson::Value("ghost.env/1", alloc), alloc);
                        man["environmentRequirements"].PushBack(std::move(env), alloc);
                        writeAll(packagePath / "manifest.json", serialize(man));
                        recomputeManifestDigestOnly(packagePath);
                        const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                        check(!after.admitted
                                  && hasCode(after.diagnostics, "PACKAGE_RUNTIME_PROJECTION_MISMATCH"),
                              "environment requirement outside the signed projection is rejected");
                    }
                }
            }
        }

        // A valid signature over a non-approved decision is still not a release.
        {
            const auto sourcePath = base / "approval-decision.hy";
            const auto packagePath = base / "approval-decision-pkg";
            const auto source = committedCopy(pumpExample, sourcePath, 22);
            auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                             signBundle(source));
            check(produced.ok, "produce reference package for approval decision");
            if (produced.ok) {
                auto baseline = parse(readAll(packagePath / "resources" / "release-baseline.json"));
                auto& alloc = baseline.GetAllocator();
                auto& approval = baseline["releaseApproval"];
                eng::ReleaseApprovalFacts facts;
                facts.projectId = baseline["projectId"].GetString();
                facts.revisionId = baseline["revisionId"].GetString();
                facts.sourceDigest = baseline["sourceDigest"].GetString();
                facts.approver = approval["approver"].GetString();
                facts.decision = "pending";
                facts.authorityId = approval["authorityId"].GetString();
                const auto pendingSig = eng::ReleaseAuthority::signApproval(facts);
                check(!pendingSig.empty(), "test signer can mint a signed pending decision");
                approval["decision"].SetString("pending", alloc);
                approval["signature"].SetString(pendingSig.c_str(), alloc);
                writeAll(packagePath / "resources" / "release-baseline.json", serialize(baseline));
                recomputeManifestIntegrityAfterResourceEdit(
                    packagePath, "resources/release-baseline.json");
                const auto after = rt::RuntimePackageAdmission().admit(packagePath);
                check(!after.admitted
                          && hasCode(after.diagnostics, "PACKAGE_RELEASE_APPROVAL_INVALID"),
                      "signed non-approved decision rejected by native admission");
            }
        }

        // Native admission must reject malformed revisions before integrity/signature
        // checks, with no zero substitution.
        {
            const auto sourcePath = base / "sequence-admission.hy";
            const auto packagePath = base / "sequence-admission-pkg";
            const auto source = committedCopy(pumpExample, sourcePath, 7);
            auto produced = producer.produce(sourcePath, packagePath, "p0e-test",
                                             signBundle(source));
            check(produced.ok, "produce reference package for admission negatives");
            if (produced.ok) {
                const auto validManifest = readAll(packagePath / "manifest.json");
                auto expectManifestRejected = [&](const char* name, auto mutate) {
                    auto doc = parse(validManifest);
                    mutate(doc["source"]["projectRevision"]);
                    writeAll(packagePath / "manifest.json", serialize(doc));
                    const auto result = rt::RuntimePackageAdmission().admit(packagePath);
                    check(!result.admitted
                              && hasCode(result.diagnostics, "PACKAGE_MANIFEST_INVALID"),
                          std::string(name) + " manifest revision rejected by native admission");
                };
                expectManifestRejected("negative", [](rapidjson::Value& v) {
                    v.SetInt64(-1);
                });
                expectManifestRejected("fractional", [](rapidjson::Value& v) {
                    v.SetDouble(1.5);
                });
                expectManifestRejected("above INT64_MAX",
                                       [maxPackageSeq](rapidjson::Value& v) {
                                           v.SetUint64(maxPackageSeq + 1ULL);
                                       });
                expectManifestRejected("null", [](rapidjson::Value& v) {
                    v.SetNull();
                });
                expectManifestRejected("string", [](rapidjson::Value& v) {
                    v.SetString("7");
                });
                writeAll(packagePath / "manifest.json", validManifest);
            }
        }
    }

    // G1.1: a NORMAL user with no manual env var still gets real, shipped canonical
    // schema validation (bundled HUAYAN_DEFAULT_SCHEMA_DIR) and can freeze a compliant
    // committed project. This is genuine schema validation, not a disabled gate.
    {
        const char* currentSchemaDir = std::getenv("HUAYAN_SCHEMA_DIR");
        const std::string savedSchemaDir = currentSchemaDir ? currentSchemaDir : "";
        const std::string committed = readAll(base / "pump-committed.hy");
#ifdef _WIN32
        _putenv_s("HUAYAN_SCHEMA_DIR", "");
#else
        unsetenv("HUAYAN_SCHEMA_DIR");
#endif
        const auto normal = eng::ReleaseBaselineFreeze::freeze(committed, "schema-test", signBundle(committed));
        check(normal.ok && normal.record.schemaStatus == "Valid",
              "normal user (no env var) freezes via bundled canonical schema ["
                  + normal.errorCode + "]");
#ifdef _WIN32
        _putenv_s("HUAYAN_SCHEMA_DIR", (base / "missing-schema-directory").string().c_str());
#else
        setenv("HUAYAN_SCHEMA_DIR", (base / "missing-schema-directory").string().c_str(), 1);
#endif
        const auto missing = eng::ReleaseBaselineFreeze::freeze(committed, "schema-test", signBundle(committed));
        check(!missing.ok && missing.errorCode == "RELEASE_BASELINE_SCHEMA_UNAVAILABLE",
              "schema file genuinely unreadable => release freeze fail-closed");
#ifdef _WIN32
        _putenv_s("HUAYAN_SCHEMA_DIR", savedSchemaDir.c_str());
#else
        if (savedSchemaDir.empty()) unsetenv("HUAYAN_SCHEMA_DIR");
        else setenv("HUAYAN_SCHEMA_DIR", savedSchemaDir.c_str(), 1);
#endif
    }

    // G1.2 / B1: the trusted authority closes the review #3097/5887252885 forgery.
    // A frozen baseline is ONLY valid when the revision is signed by the managed
    // release authority and a signed, approved ReleaseApproval matches the source.
    {
        const std::string original = readAll(base / "pump-committed.hy");
        const auto originalBundle = signBundle(original);  // test signer (not real operator approval)

        // Missing release policy or unknown issuer is not even a structurally
        // admissible approval. This does not prove real operator authorization.
        eng::ReleaseApprovalRecord incompletePolicy;
        incompletePolicy.approver = "release-manager";
        incompletePolicy.decision = "approved";
        incompletePolicy.decidedAt = "2026-11-13T00:00:00Z";
        incompletePolicy.authorityId = eng::ReleaseAuthority::authorityId();
        const auto noPolicy = eng::ReleaseAuthority::signReleaseAuthority(
            original, incompletePolicy);
        check(noPolicy.revisionSignature.empty() && noPolicy.approvalSignature.empty(),
              "B1: approval without policyId cannot be signed");
        incompletePolicy.policyId = "manual-release";
        incompletePolicy.authorityId = "unrecognized-release-issuer";
        const auto badIssuer = eng::ReleaseAuthority::signReleaseAuthority(
            original, incompletePolicy);
        check(badIssuer.revisionSignature.empty() && badIssuer.approvalSignature.empty(),
              "B1: unrecognized authorityId cannot be signed");

        // Forgery 1: impersonate a different committer (not the "unverified" marker). The
        // source facts no longer match the signed bundle -> reject (signature reused invalid).
        auto committed = parse(original);
        committed["revision"]["committedBy"].SetString("mallory", committed.GetAllocator());
        const auto unverified = eng::ReleaseBaselineFreeze::freeze(serialize(committed), "x", originalBundle);
        check(!unverified.ok
                  && (unverified.errorCode == "RELEASE_BASELINE_REVISION_MISMATCH"
                      || unverified.errorCode == "RELEASE_BASELINE_UNAUTHORIZED"),
              "B1: edited committedBy (stale bundle) rejected");

        // Forgery 2: future-dated committedAt -> rejected by the independent future-date guard.
        auto forged = parse(original);
        forged["revision"]["committedAt"].SetString("2999-01-01T00:00:00Z", forged.GetAllocator());
        const auto future = eng::ReleaseBaselineFreeze::freeze(serialize(forged), "x", originalBundle);
        check(!future.ok && future.errorCode == "RELEASE_BASELINE_UNAUTHORIZED",
              "B1: future-dated committedAt (stale bundle) rejected");

        // Forgery 3: a signed revision but NO valid approval in the bundle -> reject.
        auto noApprovalBundle = originalBundle;
        noApprovalBundle.approval = eng::ReleaseApprovalFacts{};
        noApprovalBundle.approvalSignature.clear();
        const auto missing = eng::ReleaseBaselineFreeze::freeze(original, "x", noApprovalBundle);
        check(!missing.ok && missing.errorCode == "RELEASE_BASELINE_APPROVAL_INVALID",
              "B1: revision signed but ReleaseApproval missing/invalid is rejected");

        // Forgery 4: tamper content (changes sourceDigest) but keep the original bundle
        // -> source digest mismatch -> reject.
        auto tampered = parse(original);
        tamperContent(tampered);
        const auto badApproval = eng::ReleaseBaselineFreeze::freeze(serialize(tampered), "x", originalBundle);
        check(!badApproval.ok && badApproval.errorCode == "RELEASE_BASELINE_REVISION_MISMATCH",
              "B1: tampered content (stale bundle digest) rejected");

        // Forgery 5: a bogus revision signature (attacker does not hold the key) -> reject.
        auto bogusBundle = originalBundle;
        bogusBundle.revisionSignature =
            "0000000000000000000000000000000000000000000000000000000000000000";
        const auto forgedSig = eng::ReleaseBaselineFreeze::freeze(original, "x", bogusBundle);
        check(!forgedSig.ok && forgedSig.errorCode == "RELEASE_BASELINE_REVISION_UNSIGNED",
              "B1: forged revision signature (unknown key) rejected");

        // Positive: a properly managed+signed revision+approval freezes and re-verifies.
        const auto good = eng::ReleaseBaselineFreeze::freeze(original, "x", originalBundle);
        check(good.ok && good.record.approval.decision == "approved",
              "B1: managed signed revision + approved release freezes");
        std::string vd;
        check(eng::ReleaseBaselineFreeze::verify(good.record, original, vd),
              "B1: frozen baseline re-verifies against its signed source");
    }

    // ===== B1 (P0-G): trusted authority requires an EXPLICIT, attributable approval =====
    {
        // committedCopy returns canonical JSON CONTENT, not a filesystem path.
        // Wrapping it in readAll() attempts to open the entire JSON as a path
        // (and aborts on Windows once the path exceeds the platform limit).
        const auto src = committedCopy(pumpExample, base / "auth.hy");
        check(!src.empty() && std::filesystem::exists(base / "auth.hy"),
              "B1: committed approval fixture exists and contains canonical JSON");
        if (src.empty()) {
            std::cerr << "FAIL B1: cannot construct committed approval fixture\n";
            return 1;
        }

        // (a) signing WITHOUT a valid approval record fails closed (no auto-approval).
        eng::ReleaseApprovalRecord empty;
        const auto unsignedBundle = eng::ReleaseAuthority::signReleaseAuthority(src, empty);
        check(unsignedBundle.revisionSignature.empty()
                  && unsignedBundle.approvalSignature.empty(),
              "B1: signing without an explicit approval record fails closed");
        check(!eng::ReleaseAuthority::verify(unsignedBundle),
              "B1: unsigned bundle does not verify");

        // (b) a real revision + an authorized, attributable approval signs and verifies.
        eng::ReleaseApprovalRecord approval;
        approval.approver = "release-manager";
        approval.decision = "approved";
        approval.policyId = "manual-release";
        approval.decidedAt = "2026-11-13T00:00:00Z";
        approval.authorityId = eng::ReleaseAuthority::authorityId();
        const auto bundle = eng::ReleaseAuthority::signReleaseAuthority(src, approval);
        check(!bundle.revisionSignature.empty() && !bundle.approvalSignature.empty(),
              "B1: authorized approval yields a signed bundle");
        check(eng::ReleaseAuthority::verify(bundle),
              "B1: signed bundle verifies independently");

        // (c) forging the approver identity without re-signing is rejected.
        auto forged = bundle;
        forged.approval.approver = "mallory";
        check(!eng::ReleaseAuthority::verify(forged),
              "B1: forged approver (stale signature) rejected");

        // (d) changing the approved content (source digest) is rejected.
        auto changed = bundle;
        changed.revision.sourceDigest = "tampered-digest";
        check(!eng::ReleaseAuthority::verify(changed),
              "B1: changed content (stale digest) rejected");

        // (e) publishing a .hy through the service without a valid approval is rejected.
        huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
        const auto bad = producer.produce(base / "auth.hy", base / "auth-bad", "tester",
                                          unsignedBundle);
        check(!bad.ok, "B1: publish without authorized approval is rejected by the Producer");
    }

    // ===== E1: same revision, changed content => DIFFERENT baseline (the counterexample) =====
    {
        const auto committedPath = base / "same-rev.hy";
        committedCopy(pumpExample, committedPath);
        auto sourceA = readAll(committedPath);

        auto docB = parse(sourceA);
        tamperContent(docB);
        auto sourceB = serialize(docB);

        const auto freezeA = eng::ReleaseBaselineFreeze::freeze(sourceA, "p0e-test", signBundle(sourceA));
        const auto freezeB = eng::ReleaseBaselineFreeze::freeze(sourceB, "p0e-test", signBundle(sourceB));
        check(freezeA.ok && freezeB.ok, "both revisions freeze");
        check(freezeA.record.revisionId == freezeB.record.revisionId
                  && freezeA.record.sequence == freezeB.record.sequence,
              "counterexample keeps the SAME revision facts");
        check(freezeA.record.baselineId != freezeB.record.baselineId,
              "changed content yields a DIFFERENT baselineId");

        std::string detail;
        check(eng::ReleaseBaselineFreeze::verify(freezeA.record, sourceA, detail),
              "baseline re-verifies against its own source");
        detail.clear();
        check(!eng::ReleaseBaselineFreeze::verify(freezeA.record, sourceB, detail),
              "baseline REJECTS a tampered source (" + detail + ")");

        // Produce both to distinct dirs and confirm the package baseline differs too.
        writeAll(base / "same-rev-a.hy", sourceA);
        writeAll(base / "same-rev-b.hy", sourceB);
        auto pa = producer.produce(base / "same-rev-a.hy", base / "pkg-same-a", "p0e-test",
                                   signBundle(sourceA));
        auto pb = producer.produce(base / "same-rev-b.hy", base / "pkg-same-b", "p0e-test",
                                   signBundle(sourceB));
        check(pa.ok && pb.ok && pa.releaseBaselineId != pb.releaseBaselineId,
              "packages bind different baselines for identical revision + changed content");
    }

    // ===== E1: unauthorized (missing committedBy) fails closed =====
    {
        auto doc = parse(readAll(base / "pump-committed.hy"));
        doc["revision"].RemoveMember("committedBy");
        writeAll(base / "unauth.hy", serialize(doc));
        auto r = producer.produce(base / "unauth.hy", base / "unauth", "p0e-test",
                                  eng::ReleaseAuthorityBundle{});
        check(!r.ok && r.errorCode == "RELEASE_BASELINE_UNAUTHORIZED",
              "missing committedBy => RELEASE_BASELINE_UNAUTHORIZED");
    }

    // ===== E1: binding references an undeclared tag => fail closed =====
    {
        auto doc = parse(readAll(base / "pump-committed.hy"));
        auto& items = doc["content"]["presentation"]["pages"][0]["items"];
        items[0]["bindingModels"][0]["sourceRef"].SetString("ghost_tag", doc.GetAllocator());
        writeAll(base / "unresolved.hy", serialize(doc));
        auto r = producer.produce(base / "unresolved.hy", base / "unresolved", "p0e-test",
                                 signBundle(readAll(base / "unresolved.hy")));
        check(!r.ok && r.errorCode == "PACKAGE_BINDING_TAG_UNRESOLVED",
              "binding to undeclared tag => PACKAGE_BINDING_TAG_UNRESOLVED");
    }

    // ===== E1: tag without dataType => fail closed (no typeless package) =====
    {
        auto doc = parse(readAll(base / "pump-committed.hy"));
        doc["content"]["data"]["tags"][0].RemoveMember("dataType");
        writeAll(base / "typeless.hy", serialize(doc));
        auto r = producer.produce(base / "typeless.hy", base / "typeless", "p0e-test",
                                 signBundle(readAll(base / "typeless.hy")));
        check(!r.ok && r.errorCode == "PACKAGE_TAG_TYPE_MISSING",
              "tag without dataType => PACKAGE_TAG_TYPE_MISSING");
    }

    // ===== E1: output collision must not overwrite, and no staging leftovers =====
    {
        const auto out = base / "collision";
        std::filesystem::create_directories(out, ec);
        writeAll(out / "keep.txt", "sentinel");
        auto r = producer.produce(base / "pump-committed.hy", out, "p0e-test",
                                  signBundle(readAll(base / "pump-committed.hy")));
        check(!r.ok && r.errorCode == "PACKAGE_OUTPUT_EXISTS",
              "existing output path is not overwritten (PACKAGE_OUTPUT_EXISTS)");
        check(readAll(out / "keep.txt") == "sentinel", "existing output content preserved");
        int staging = 0;
        for (const auto& e : std::filesystem::directory_iterator(base, ec))
            if (e.path().filename().string().find(".staging-") != std::string::npos) ++staging;
        check(staging == 0, "no staging directory left behind after a failed commit");
    }

    // ===== native admission negatives (unchanged invariants) =====
    {
        const auto out = base / "tamper";
        // 'tamper' dir must be fresh; produce first.
        std::filesystem::remove_all(out, ec);
        auto r = producer.produce(base / "pump-committed.hy", out, "p0e-test",
                                  signBundle(readAll(base / "pump-committed.hy")));
        check(r.ok, "produce for tamper case");
        auto snapPath = out / "runtime-snapshot.json";
        std::string s = readAll(snapPath);
        if (!s.empty()) { s[1] = (s[1] == 'x') ? 'y' : 'x'; writeAll(snapPath, s); }
        auto res = rt::RuntimePackageAdmission().admit(out);
        check(!res.admitted && hasCode(res.diagnostics, "PACKAGE_INTEGRITY_MISMATCH"),
              "tampered snapshot => PACKAGE_INTEGRITY_MISMATCH");
    }
    {
        const auto out = base / "missing";
        std::filesystem::remove_all(out, ec);
        auto r = producer.produce(base / "pump-committed.hy", out, "p0e-test",
                                  signBundle(readAll(base / "pump-committed.hy")));
        check(r.ok, "produce for missing case");
        std::filesystem::remove(out / "runtime-snapshot.json", ec);
        auto res = rt::RuntimePackageAdmission().admit(out);
        check(!res.admitted && hasCode(res.diagnostics, "RUNTIME_SNAPSHOT_INVALID"),
              "missing snapshot => RUNTIME_SNAPSHOT_INVALID");
    }
    {
        const auto out = base / "broken";
        std::filesystem::create_directories(out, ec);
        writeAll(out / "manifest.json", "{ this is not valid json ");
        writeAll(out / "runtime-snapshot.json", "{}");
        auto res = rt::RuntimePackageAdmission().admit(out);
        check(!res.admitted && hasCode(res.diagnostics, "PACKAGE_MANIFEST_INVALID"),
              "malformed manifest => PACKAGE_MANIFEST_INVALID");
    }
    {
        const auto out = base / "legacy";
        std::filesystem::create_directories(out, ec);
        writeAll(out / "manifest.json",
                 R"({"contract":"runtime-package-manifest/1","package":{"id":"x","version":"1.0.0"},)"
                 R"("source":{"projectId":"p","projectRevision":"1","releaseBaselineId":"b"},)"
                 R"("runtime":{"product":"huayan-runtime","contract":"runtime-package-manifest/1"},)"
                 R"("snapshot":{"snapshotId":"s","path":"runtime-snapshot.json","size":0,)"
                 R"("sha256":"0000000000000000000000000000000000000000000000000000000000000000"},)"
                 R"("integrity":{"algorithm":"SHA-256","contract":"huayan.runtime-package-integrity/1",)"
                 R"("packageDigest":"0000000000000000000000000000000000000000000000000000000000000000"},)"
                 R"("environmentRequirements":[]})");
        writeAll(out / "runtime-snapshot.json", "{}");
        auto res = rt::RuntimePackageAdmission().admit(out);
        check(!res.admitted, "legacy product is rejected by native admission");
    }

    std::cout << (failed == 0 ? "FORMAL-RUNTIME-PACKAGE PASS\n"
                              : "FORMAL-RUNTIME-PACKAGE FAIL\n");
    return failed == 0 ? 0 : 1;
}
