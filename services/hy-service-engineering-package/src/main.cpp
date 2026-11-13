#include "PackageServiceImpl.h"
#include "FormalRuntimePackageProducer.h"
#include "ReleaseAuthority.h"

#include <huayan/infrastructure/engineering/PackageRepository.h>
#include <huayan/foundation/config/ServiceConfig.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>

namespace {

std::atomic_bool g_running{true};

void handleSignal(int) { g_running = false; }

// RFC 3339 / ISO-8601 UTC timestamp for an explicit approval decision.
std::string utcTimestamp()
{
    const auto now = std::time(nullptr);
    std::tm tm{};
    gmtime_s(&tm, &now);
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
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

            huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
            std::string source;
            {
                std::ifstream in(projectPath, std::ios::binary);
                if (!in) {
                    std::cerr << "formal-package: cannot read project: " << projectPath << "\n";
                    return 1;
                }
                source.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            }
            // B1 (P0-G): the release is authorized only by an explicit, attributable
            // approval. The operator running this command is the named approver.
            huayan::service::engineeringpackage::ReleaseApprovalRecord approval;
            approval.approver = approver;
            approval.decision = "approved";
            approval.policyId = "manual-release";
            approval.decidedAt = utcTimestamp();
            approval.authorityId =
                huayan::service::engineeringpackage::ReleaseAuthority::authorityId();
            const auto authority =
                huayan::service::engineeringpackage::ReleaseAuthority::signReleaseAuthority(
                    source, approval);
            const auto r = producer.produce(projectPath, outDir, approver, authority);
            if (!r.ok) {
                std::cerr << "formal-package produce failed: " << r.errorCode << ": " << r.error
                          << "\n";
                return 1;
            }
            std::cout << "formal-package produced packageId=" << r.packageId
                      << " releaseBaselineId=" << r.releaseBaselineId
                      << " projectRevision=" << r.projectRevision
                      << " packageDigest=" << r.packageDigest << " dir=" << r.packageDir << "\n";
            return 0;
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
