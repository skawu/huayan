#include "PackageServiceImpl.h"

#include <huayan/infrastructure/engineering/PackageRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>
#include <huayan/foundation/config/ServiceConfig.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

#include "ReleaseAuthority.h"
#include "FormalRuntimePackageProducer.h"
#include "runtime_native/ReleaseAuthorityCrypto.h"
#include "runtime_native/ReleaseRevisionSequence.h"
#include "runtime_native/RuntimePackageAdmission.h"
#include "runtime_native/FormalRuntimeProjection.h"
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace {

std::atomic_bool g_running{true};

void handleSignal(int) { g_running = false; }

std::string readFileText(const std::filesystem::path& p)
{
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

const rapidjson::Value* member(const rapidjson::Value& o, const char* k)
{
    if (!o.IsObject()) return nullptr;
    const auto it = o.FindMember(k);
    return it == o.MemberEnd() ? nullptr : &it->value;
}

// Derive (projectId, revisionId) from a canonical project source.
std::optional<std::pair<std::string, std::string>> projectIdentity(std::string_view source)
{
    rapidjson::Document d;
    d.Parse(source.data(), source.size());
    if (d.HasParseError() || !d.IsObject()) return std::nullopt;
    const auto* m = member(d, "metadata");
    const auto* r = member(d, "revision");
    if (!m || !m->IsObject() || !r || !r->IsObject()) return std::nullopt;
    const auto* id = member(*m, "id");
    const auto* rid = member(*r, "revisionId");
    if (!id || !id->IsString() || !rid || !rid->IsString()) return std::nullopt;
    return std::make_pair(std::string(id->GetString()), std::string(rid->GetString()));
}

std::string stringMember(const rapidjson::Value& o, const char* k)
{
    const auto* v = member(o, k);
    return (v && v->IsString()) ? std::string(v->GetString()) : std::string();
}

bool hasCommand(int argc, char** argv, std::string_view flag)
{
    for (int i = 1; i < argc; ++i) {
        if (flag == argv[i]) return true;
    }
    return false;
}

struct ServiceConfig {
    std::string serviceName{"hy-service-engineering-package"};
    std::string packageRoot{"/userdata/huayan/packages"};
    std::string exportRoot{"/userdata/huayan/packages/exports"};
    std::string tempRoot{"/userdata/huayan/temp/package"};
    bool enableContentHash{true};
    int maxPackageSizeMb{1024};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig config;
    config.packageRoot = provider.get("package.packageRoot",
        "HUAYAN_PACKAGE_ROOT", config.packageRoot);
    config.exportRoot = provider.get("package.exportRoot",
        "HUAYAN_PACKAGE_EXPORT_ROOT", config.exportRoot);
    config.tempRoot = provider.get("package.tempRoot",
        "HUAYAN_PACKAGE_TEMP_ROOT", config.tempRoot);
    config.logLevel = provider.get("package.logLevel",
        "HUAYAN_PACKAGE_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "packageRoot=" << config.packageRoot << '\n'
              << "exportRoot=" << config.exportRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "enableContentHash=" << (config.enableContentHash ? "true" : "false") << '\n'
              << "maxPackageSizeMb=" << config.maxPackageSizeMb << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv)
{
    // Independent read-only check for the approver/signer. The displayed
    // source digest uses the same authority as the actual approval signature.
    // This command cannot be combined with a signing or publication command.
    if (hasCommand(argc, argv, "--check-release-source")) {
        if (argc != 4 || std::string_view(argv[1]) != "--check-release-source"
            || std::string_view(argv[2]) != "--project" || std::string_view(argv[3]).empty()) {
            std::cerr << "--check-release-source requires exactly --project <p.hy>\n";
            return 2;
        }
        const std::string source = readFileText(argv[3]);
        huayan::infrastructure::runtime::RuntimeFormalProjectionResult projection;
        if (!huayan::infrastructure::runtime::checkFormalRuntimeProjection(source, projection)) {
            std::cerr << "release-source-check rejected: " << projection.errorCode
                      << ": " << projection.errorMessage << '\n';
            return 3;
        }
        std::cout << "projectId=" << projection.checkedProjectId << '\n'
                  << "revisionId=" << projection.checkedRevisionId << '\n'
                  << "revisionSequence=" << projection.checkedRevisionSequence << '\n'
                  << "sourceDigest="
                  << huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source)
                  << "\nprojection=compatible; approval/signature/package=not-issued\n";
        return 0;
    }

    // B1 (P0-G): TRUSTED APPROVAL SOURCE (step 1 of the positive publish flow).
    // The approver is a separate off-line principal holding the APPROVER private key
    // (--key, never embedded). It signs the approval facts for ONE exact project
    // revision + source digest; the ticket alone carries no release-signing power.
    // A manually typed approver string is NOT an approval: --sign-release verifies
    // the ticket signature against the embedded APPROVER PUBLIC key.
    if (hasCommand(argc, argv, "--issue-approval")) {
        std::string projectPath, keyPath, outPath, approver, policyId, decidedAt;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--project" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--key" && i + 1 < argc) keyPath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outPath = argv[++i];
            else if (arg == "--approver" && i + 1 < argc) approver = argv[++i];
            else if (arg == "--policy-id" && i + 1 < argc) policyId = argv[++i];
            else if (arg == "--decided-at" && i + 1 < argc) decidedAt = argv[++i];
        }
        if (projectPath.empty() || keyPath.empty() || outPath.empty()) {
            std::cerr << "--issue-approval requires --project <p.hy> --key <approver.pem> "
                         "--out <ticket.json> [--approver <id>] [--policy-id <id>] "
                         "[--decided-at <iso8601>]\n";
            return 2;
        }
        // Issuing a signed approval cannot silently invent an approver, policy,
        // or decision timestamp. All three must originate from the authorized
        // approval action (the approver private key remains out of the product).
        if (approver.empty() || policyId.empty() || decidedAt.empty()) {
            std::cerr << "issue-approval rejected: explicit --approver, --policy-id, "
                         "and --decided-at are all required\n";
            return 2;
        }
        const std::string source = readFileText(projectPath);
        const auto ident = projectIdentity(source);
        if (!ident) {
            std::cerr << "issue-approval rejected: cannot derive project identity from source\n";
            return 3;
        }
        huayan::infrastructure::runtime::RuntimeFormalProjectionResult projection;
        if (!huayan::infrastructure::runtime::checkFormalRuntimeProjection(source, projection)) {
            std::cerr << "issue-approval rejected: " << projection.errorCode
                      << ": " << projection.errorMessage << '\n';
            return 3;
        }
        using huayan::infrastructure::runtime::ecdsaSignSha256;
        using huayan::infrastructure::runtime::releaseApprovalTicketFactString;
        using huayan::service::engineeringpackage::ReleaseAuthority;
        const std::string sourceDigest = ReleaseAuthority::canonicalSourceDigest(source);
        const std::string decision = "approved";
        const std::string authorityId = ReleaseAuthority::authorityId();
        const std::string fact = releaseApprovalTicketFactString(
            ident->first, ident->second, sourceDigest, approver, decision,
            authorityId, policyId, decidedAt);
        const std::string signature = ecdsaSignSha256(readFileText(keyPath), fact);
        if (signature.empty()) {
            std::cerr << "issue-approval rejected: approver key is invalid or absent\n";
            return 3;
        }
        rapidjson::Document out(rapidjson::kObjectType);
        auto& al = out.GetAllocator();
        out.AddMember("approver", rapidjson::Value(approver.c_str(), al), al);
        out.AddMember("decision", rapidjson::Value(decision.c_str(), al), al);
        out.AddMember("authorityId", rapidjson::Value(authorityId.c_str(), al), al);
        out.AddMember("policyId", rapidjson::Value(policyId.c_str(), al), al);
        out.AddMember("decidedAt", rapidjson::Value(decidedAt.c_str(), al), al);
        out.AddMember("approverSignature", rapidjson::Value(signature.c_str(), al), al);
        rapidjson::StringBuffer buf;
        rapidjson::Writer<rapidjson::StringBuffer> w(buf);
        out.Accept(w);
        const auto committed = huayan::infrastructure::storage::commitFileAtomically(
            std::filesystem::path(outPath), std::string(buf.GetString(), buf.GetSize()));
        if (!committed.committed()) {
            const bool unknown = committed.status == huayan::infrastructure::storage::PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
            std::cerr << "issue-approval rejected: "
                      << (unknown ? "OUTPUT_COMMIT_UNKNOWN: " : "OUTPUT_COMMIT_FAILED: ")
                      << committed.detail << '\n';
            return 3;
        }
        std::cout << "issue-approval ok: signed approval ticket written to " << outPath << '\n';
        return 0;
    }

    // B1 (P0-G): controlled release signer — the legitimate POSITIVE publish path.
    // A SEPARATE trusted process (the release signer) signs the release. It requires:
    //  (1) a trusted approval ticket that an APPROVER signed (verified below), and
    //  (2) the release PRIVATE key (loaded here from --key, never embedded in any
    //      shipping Runtime/Designer/Producer binary).
    // The Runtime verifies the resulting signature with only the PUBLIC key, so it can
    // never forge. A built-in fixed key or a manually-typed approver is NOT authorization.
    if (hasCommand(argc, argv, "--sign-release")) {
        std::string projectPath, ticketPath, keyPath, outPath;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--project" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--approval" && i + 1 < argc) ticketPath = argv[++i];
            else if (arg == "--key" && i + 1 < argc) keyPath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outPath = argv[++i];
        }
        {
            if (projectPath.empty() || ticketPath.empty() || keyPath.empty() || outPath.empty()) {
                std::cerr << "--sign-release requires --project <p.hy> --approval <ticket.json> "
                             "--key <release.pem> --out <bundle.json>\n";
                return 2;
            }
            const std::string source = readFileText(projectPath);
            const std::string ticketJson = readFileText(ticketPath);
            rapidjson::Document ticket;
            ticket.Parse(ticketJson.data(), ticketJson.size());
            if (ticket.HasParseError() || !ticket.IsObject()) {
                std::cerr << "sign-release rejected: malformed approval ticket\n";
                return 3;
            }
            const auto str = [&](const char* k) -> std::string {
                const auto* v = member(ticket, k);
                return (v && v->IsString()) ? v->GetString() : std::string();
            };
            const std::string approver = str("approver");
            const std::string decision = str("decision");
            const std::string authorityId = str("authorityId");
            const std::string approverSig = str("approverSignature");
            if (approver.empty() || decision.empty() || authorityId.empty() || approverSig.empty()) {
                std::cerr << "sign-release rejected: approval ticket missing required fields\n";
                return 3;
            }
            const auto ident = projectIdentity(source);
            if (!ident) {
                std::cerr << "sign-release rejected: cannot derive project identity from source\n";
                return 3;
            }
            // Independent verification of the trusted approval source: the approver must have
            // signed the approval facts for THIS project/revision/source. A typed approver
            // string is not authorization; only a valid approver signature is.
            using huayan::infrastructure::runtime::kApproverPublicKeyPem;
            using huayan::infrastructure::runtime::releaseApprovalTicketFactString;
            using huayan::infrastructure::runtime::ecdsaVerifySha256;
            const std::string sourceDigest =
                huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source);
            const std::string policyId = str("policyId");
            const std::string decidedAt = str("decidedAt");
            if (decision != "approved" || policyId.empty() || decidedAt.empty()) {
                std::cerr << "sign-release rejected: approval policy, date or decision is invalid\n";
                return 3;
            }
            const std::string approvalFact = releaseApprovalTicketFactString(
                ident->first, ident->second, sourceDigest, approver, decision,
                authorityId, policyId, decidedAt);
            if (!ecdsaVerifySha256(kApproverPublicKeyPem(), approvalFact, approverSig)) {
                std::cerr << "sign-release rejected: APPROVAL_NOT_AUTHORIZED: approver "
                             "signature is invalid or absent\n";
                return 3;
            }
            huayan::infrastructure::runtime::RuntimeFormalProjectionResult projection;
            if (!huayan::infrastructure::runtime::checkFormalRuntimeProjection(source, projection)) {
                std::cerr << "sign-release rejected: " << projection.errorCode
                          << ": " << projection.errorMessage << '\n';
                return 3;
            }
            if (!huayan::service::engineeringpackage::ReleaseAuthority::loadSigningKey(
                    readFileText(keyPath))) {
                std::cerr << "sign-release rejected: cannot load release signing key\n";
                return 3;
            }
            huayan::service::engineeringpackage::ReleaseApprovalRecord approval;
            approval.approver = approver;
            approval.decision = decision;
            approval.policyId = policyId;
            approval.decidedAt = decidedAt;
            approval.authorityId = authorityId;
            const auto bundle =
                huayan::service::engineeringpackage::ReleaseAuthority::signReleaseAuthority(source, approval);
            if (bundle.revisionSignature.empty() || bundle.approvalSignature.empty()) {
                std::cerr << "sign-release rejected: signing failed (no controlled signer key?)\n";
                return 3;
            }
            rapidjson::Document out(rapidjson::kObjectType);
            auto& al = out.GetAllocator();
            rapidjson::Value rev(rapidjson::kObjectType);
            rev.AddMember("projectId", rapidjson::Value(bundle.revision.projectId.c_str(), al), al);
            rev.AddMember("revisionId", rapidjson::Value(bundle.revision.revisionId.c_str(), al), al);
            rev.AddMember("sequence", bundle.revision.sequence, al);
            rev.AddMember("committedAt", rapidjson::Value(bundle.revision.committedAt.c_str(), al), al);
            rev.AddMember("committedBy", rapidjson::Value(bundle.revision.committedBy.c_str(), al), al);
            rev.AddMember("sourceDigest", rapidjson::Value(bundle.revision.sourceDigest.c_str(), al), al);
            out.AddMember("revision", rev, al);
            out.AddMember("revisionSignature", rapidjson::Value(bundle.revisionSignature.c_str(), al), al);
            rapidjson::Value app(rapidjson::kObjectType);
            app.AddMember("projectId", rapidjson::Value(bundle.approval.projectId.c_str(), al), al);
            app.AddMember("revisionId", rapidjson::Value(bundle.approval.revisionId.c_str(), al), al);
            app.AddMember("sourceDigest", rapidjson::Value(bundle.approval.sourceDigest.c_str(), al), al);
            app.AddMember("approver", rapidjson::Value(bundle.approval.approver.c_str(), al), al);
            app.AddMember("decision", rapidjson::Value(bundle.approval.decision.c_str(), al), al);
            app.AddMember("authorityId", rapidjson::Value(bundle.approval.authorityId.c_str(), al), al);
            out.AddMember("approval", app, al);
            out.AddMember("approvalSignature", rapidjson::Value(bundle.approvalSignature.c_str(), al), al);
            rapidjson::StringBuffer buf;
            rapidjson::Writer<rapidjson::StringBuffer> w(buf);
            out.Accept(w);
            const auto committed = huayan::infrastructure::storage::commitFileAtomically(
                std::filesystem::path(outPath), std::string(buf.GetString(), buf.GetSize()));
            if (!committed.committed()) {
                const bool unknown = committed.status == huayan::infrastructure::storage::PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
                std::cerr << "sign-release rejected: "
                          << (unknown ? "OUTPUT_COMMIT_UNKNOWN: " : "OUTPUT_COMMIT_FAILED: ")
                          << committed.detail << '\n';
                return 3;
            }
            std::cout << "sign-release ok: signed release bundle written to " << outPath << '\n';
            return 0;
        }
    }

    // B1 (P0-G): INDEPENDENT PUBLISH + VERIFICATION (step 3 of the positive publish
    // flow). This command deliberately loads NO private key. It consumes the signed
    // release bundle emitted by the controlled signer, re-verifies it with the
    // embedded PUBLIC key, binds the signed facts to the ACTUAL project source,
    // asks the Producer to freeze/emit the formal #2966 package, and finally lets the
    // native RuntimePackageAdmission independently re-admit the produced directory.
    //   --publish-signed --project <p.hy> --bundle <bundle.json> --out <dir>
    if (hasCommand(argc, argv, "--publish-signed")) {
        std::string projectPath, bundlePath, outDir;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--project" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--bundle" && i + 1 < argc) bundlePath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outDir = argv[++i];
        }
        if (projectPath.empty() || bundlePath.empty() || outDir.empty()) {
            std::cerr << "--publish-signed requires --project <p.hy> --bundle <bundle.json> "
                         "--out <dir>\n";
            return 2;
        }
        const std::string bundleJson = readFileText(bundlePath);
        rapidjson::Document doc;
        doc.Parse(bundleJson.data(), bundleJson.size());
        if (doc.HasParseError() || !doc.IsObject()) {
            std::cerr << "publish-signed rejected: RELEASE_BUNDLE_INVALID: malformed bundle JSON\n";
            return 3;
        }
        const auto* rev = member(doc, "revision");
        const auto* app = member(doc, "approval");
        if (!rev || !rev->IsObject() || !app || !app->IsObject()) {
            std::cerr << "publish-signed rejected: RELEASE_BUNDLE_INVALID: missing revision/approval\n";
            return 3;
        }
        const auto sequence =
            huayan::infrastructure::runtime::readRevisionSequence(*rev, "sequence");
        if (!sequence.has_value()) {
            std::cerr << "publish-signed rejected: RELEASE_BUNDLE_INVALID: "
                         "revision.sequence must be an exact non-negative int64\n";
            return 3;
        }
        huayan::service::engineeringpackage::ReleaseAuthorityBundle bundle;
        bundle.revision.projectId = stringMember(*rev, "projectId");
        bundle.revision.revisionId = stringMember(*rev, "revisionId");
        bundle.revision.sequence = *sequence;
        bundle.revision.committedAt = stringMember(*rev, "committedAt");
        bundle.revision.committedBy = stringMember(*rev, "committedBy");
        bundle.revision.sourceDigest = stringMember(*rev, "sourceDigest");
        bundle.revisionSignature = stringMember(doc, "revisionSignature");
        bundle.approval.projectId = stringMember(*app, "projectId");
        bundle.approval.revisionId = stringMember(*app, "revisionId");
        bundle.approval.sourceDigest = stringMember(*app, "sourceDigest");
        bundle.approval.approver = stringMember(*app, "approver");
        bundle.approval.decision = stringMember(*app, "decision");
        bundle.approval.authorityId = stringMember(*app, "authorityId");
        bundle.approvalSignature = stringMember(doc, "approvalSignature");
        // (1) Independent verify-only check: PUBLIC key, no signing key loaded.
        if (!huayan::service::engineeringpackage::ReleaseAuthority::verify(bundle)) {
            std::cerr << "publish-signed rejected: RELEASE_AUTHORITY_UNVERIFIED: "
                         "bundle signatures are invalid or not bound to the same revision\n";
            return 3;
        }
        // (2) Bind the signed facts to the actual source being published (no replay).
        const std::string source = readFileText(projectPath);
        const auto ident = projectIdentity(source);
        const std::string sourceDigest =
            huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source);
        if (!ident || bundle.revision.projectId != ident->first
            || bundle.revision.revisionId != ident->second
            || bundle.revision.sourceDigest != sourceDigest) {
            std::cerr << "publish-signed rejected: RELEASE_BUNDLE_REPLAY: signed bundle does not "
                         "match this project revision/source\n";
            return 3;
        }
        // (3) Producer freezes the signed facts into the formal #2966 package.
        huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
        const auto produced = producer.produce(
            std::filesystem::path(projectPath), std::filesystem::path(outDir),
            "release-publisher", bundle);
        if (!produced.ok) {
            std::cerr << "publish-signed rejected: " << produced.errorCode << ": "
                      << produced.error << '\n';
            return 3;
        }
        // (4) Independent native admission re-verifies the embedded signed baseline.
        const auto admitted = huayan::infrastructure::runtime::RuntimePackageAdmission().admit(
            std::filesystem::path(produced.packageDir));
        if (!admitted.admitted) {
            std::cerr << "publish-signed rejected: PACKAGE_NOT_ADMITTED: independent Runtime "
                         "refused the produced package\n";
            for (const auto& d : admitted.diagnostics)
                std::cerr << "  " << d.code << " :: " << d.message << " @ " << d.path << '\n';
            return 3;
        }
        std::cout << "publish-signed ok: package=" << produced.packageDir
                  << " digest=" << produced.packageDigest
                  << " baseline=" << produced.releaseBaselineId << '\n';
        return 0;
    }

    // P0-E2: negative gate. A caller-controlled --approver label is NOT a verified
    // approval record; production signing requires --issue-approval -> --sign-release
    // -> --publish-signed. This command stays fail-closed on purpose.
    //   hy-service-engineering-package --produce-formal <project.hy> --out <dir> --approver <id>
    if (hasCommand(argc, argv, "--produce-formal")) {
        std::string projectPath;
        std::string outDir;
        std::string approver;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--produce-formal" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outDir = argv[++i];
            else if (arg == "--approver" && i + 1 < argc) approver = argv[++i];
        }
        {
            if (projectPath.empty() || outDir.empty()) {
                std::cerr << "--produce-formal requires both <project.hy> and --out <dir>\n";
                return 2;
            }
            if (approver.empty()) {
                std::cerr << "--produce-formal requires --approver <operator-id> "
                             "(release is authorized only by an explicit approval)\n";
                return 2;
            }
            // P0-B1: --approver is a caller-controlled label, not a verified
            // approval record. The normal CLI must not sign a production
            // ReleaseBaseline until a separate trusted issuer supplies an
            // independently verified decision for the exact project revision.
            std::cerr << "formal-package rejected: RELEASE_APPROVAL_REQUIRED: "
                         "a verified managed release approval is required; "
                         "--approver alone cannot authorize production signing\n";
            return 3;


        }
    }

    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);

    try {
        const auto config = loadConfig();
        if (cli.printConfig) {
            printConfig(config);
            return 0;
        }

        auto repository = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            std::filesystem::path(config.packageRoot),
            std::filesystem::path(config.exportRoot));

        // 创建空实现 client（生产环境会替换为真实远程调用实现）
        struct StubProjectClient : public huayan::application::engineering::IProjectServiceClient {
            huayan::domain::engineering::ProjectSnapshot getSnapshot(std::string_view) const override {
                return {};
            }
            huayan::domain::engineering::ModelValidationResult validateProject(std::string_view) const override {
                return {};
            }
        };
        struct StubAssetClient : public huayan::application::engineering::IAssetServiceClient {
            std::optional<huayan::domain::engineering::EngineeringAsset> getAsset(std::string_view) const override {
                return std::nullopt;
            }
            std::optional<huayan::domain::engineering::AssetPackage> getAssetPackage(std::string_view) const override {
                return std::nullopt;
            }
            huayan::domain::engineering::AssetPackageValidationResult validateAssetPackage(std::string_view) const override {
                return {};
            }
        };

        huayan::service::engineeringpackage::PackageServiceImpl service(
            std::move(repository),
            std::make_unique<StubProjectClient>(),
            std::make_unique<StubAssetClient>());

        if (cli.healthCheck) {
            std::cout << config.serviceName << " health=ready\n";
            return 0;
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        std::cout << config.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << config.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-engineering-package failed: " << ex.what() << '\n';
        return 1;
    }
}
