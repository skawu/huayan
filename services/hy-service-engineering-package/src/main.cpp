#include "PackageServiceImpl.h"

#include <huayan/infrastructure/engineering/PackageRepository.h>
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
#include "runtime_native/ReleaseAuthorityCrypto.h"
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
    // B1 (P0-G): controlled release signer — the legitimate POSITIVE publish path.
    // A SEPARATE trusted process (the release signer) signs the release. It requires:
    //  (1) a trusted approval ticket that an APPROVER signed (verified below), and
    //  (2) the release PRIVATE key (loaded here from --key, never embedded in any
    //      shipping Runtime/Designer/Producer binary).
    // The Runtime verifies the resulting signature with only the PUBLIC key, so it can
    // never forge. A built-in fixed key or a manually-typed approver is NOT authorization.
    {
        std::string projectPath, ticketPath, keyPath, outPath;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--project" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--approval" && i + 1 < argc) ticketPath = argv[++i];
            else if (arg == "--key" && i + 1 < argc) keyPath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outPath = argv[++i];
        }
        if (!projectPath.empty() || !ticketPath.empty() || !keyPath.empty() || !outPath.empty()) {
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
            using huayan::infrastructure::runtime::releaseApprovalFactString;
            using huayan::infrastructure::runtime::ecdsaVerifySha256;
            const std::string sourceDigest =
                huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source);
            const std::string approvalFact = releaseApprovalFactString(
                ident->first, ident->second, sourceDigest, approver, decision, authorityId);
            if (!ecdsaVerifySha256(kApproverPublicKeyPem(), approvalFact, approverSig)) {
                std::cerr << "sign-release rejected: APPROVAL_NOT_AUTHORIZED: approver "
                             "signature is invalid or absent\n";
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
            approval.policyId = str("policyId");
            approval.decidedAt = str("decidedAt");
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
            std::ofstream outFile(outPath, std::ios::binary | std::ios::trunc);
            outFile << buf.GetString();
            std::cout << "sign-release ok: signed release bundle written to " << outPath << '\n';
            return 0;
        }
    }

    // P0-E2: production formal-package publish command (trunk app command).
    //   hy-service-engineering-package --produce-formal <project.hy> --out <dir> [--created-by <id>]
    // Emits the exact #2966 directory package (manifest + snapshot + resources) that an
    // independent Runtime admits. Fail-closed with a non-zero exit on any rejection.
    {
        std::string projectPath;
        std::string outDir;
        std::string approver;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--produce-formal" && i + 1 < argc) projectPath = argv[++i];
            else if (arg == "--out" && i + 1 < argc) outDir = argv[++i];
            else if (arg == "--approver" && i + 1 < argc) approver = argv[++i];
        }
        if (!projectPath.empty() || !outDir.empty()) {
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
