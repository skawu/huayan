#include "PackageServiceImpl.h"
#include "ReleaseAuthority.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <huayan/infrastructure/engineering/PackageRepository.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#if defined(_WIN32)
#include <process.h>
#else
#include <sys/wait.h>
#endif
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const std::string& name)
{
    ++testCount;
    if (condition) {
        ++passCount;
        std::cout << "  ✓ " << name << '\n';
    } else {
        std::cout << "  ✗ " << name << '\n';
    }
}

bool containsCode(const std::string& message, const std::string& code)
{
    return message.find(code) != std::string::npos;
}

std::filesystem::path makeTempRoot(const char* suffix)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan_pkg_test_") + suffix);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

void writeAll(const std::filesystem::path& p, const std::string& text)
{
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
}

// DEV/TEST placeholder key pair matching the embedded release-authority PUBLIC key.
// The real controlled signer loads its PRIVATE key from a secret store at sign time;
// shipping binaries embed only the PUBLIC verification key. These placeholders let the
// process-level B1 positive-flow test run without committing a production secret.
static const char* kDevReleaseSigningKeyPem = R"KEY(
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEIOquYhAzGHxKKrbHO7ecpij7qBuOpCnbJWDmy0UzmOaNoAoGCCqGSM49
AwEHoUQDQgAEgDM4a5eflLGql83eTeQgOtT73+vnxUBwLlYbulsYhi5RPMJ6dmPx
OTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==
-----END EC PRIVATE KEY-----
)KEY";

// DEV/TEST approver key pair matching the embedded APPROVER PUBLIC key. Held ONLY by
// the trusted approval source (a separate principal), never by the release signer.
static const char* kDevApproverSigningKeyPem = R"KEY(
-----BEGIN EC PRIVATE KEY-----
MHcCAQEEIJHD1fv1SaNifVGUFubw4ixcpoKC2O0aUEJKvoVQOM0hoAoGCCqGSM49
AwEHoUQDQgAE+0+dAkHnJoyPjZihAuX/TMv6lcVjYM8nlI84EMlMM+wX6Bb/DP23
6p+78xvk9Oqj/F6XL1Oaufc4BdE9du2bug==
-----END EC PRIVATE KEY-----
)KEY";

// Spawn the PRODUCTION service executable with an explicit argv (no cmd.exe quoting).
// Each B1 role therefore runs as a separate OS process, exactly as in production.
#ifdef HUAYAN_PACKAGE_EXE_PATH
int spawnPackageExe(const std::vector<std::string>& args)
{
#if defined(_WIN32)
    std::vector<const char*> raw;
    raw.push_back(HUAYAN_PACKAGE_EXE_PATH);
    for (const auto& a : args) raw.push_back(a.c_str());
    raw.push_back(nullptr);
    return static_cast<int>(_spawnv(_P_WAIT, HUAYAN_PACKAGE_EXE_PATH, raw.data()));
#else
    std::string cmd = std::string("\"") + HUAYAN_PACKAGE_EXE_PATH + "\"";
    for (const auto& a : args) cmd += " \"" + a + "\"";
    const int status = std::system(cmd.c_str());
    return status != -1 && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}
#endif

// ── 测试替身 ────────────────────────────────────────────

struct MockProjectClient : public huayan::application::engineering::IProjectServiceClient {
    huayan::domain::engineering::ProjectSnapshot storedSnapshot;
    huayan::domain::engineering::ModelValidationResult storedValidation;
    bool throwOnGetSnapshot{false};
    bool throwOnValidate{false};

    huayan::domain::engineering::ProjectSnapshot getSnapshot(std::string_view) const override {
        if (throwOnGetSnapshot) throw std::runtime_error("PACKAGE_SNAPSHOT_NOT_FOUND: snapshot not found");
        return storedSnapshot;
    }
    huayan::domain::engineering::ModelValidationResult validateProject(std::string_view) const override {
        if (throwOnValidate) throw std::runtime_error("PACKAGE_PROJECT_NOT_FOUND: project not found");
        return storedValidation;
    }
};

struct MockAssetClient : public huayan::application::engineering::IAssetServiceClient {
    std::optional<huayan::domain::engineering::EngineeringAsset> storedAsset;
    std::optional<huayan::domain::engineering::AssetPackage> storedPackage;
    huayan::domain::engineering::AssetPackageValidationResult storedValidation;

    std::optional<huayan::domain::engineering::EngineeringAsset> getAsset(std::string_view) const override {
        return storedAsset;
    }
    std::optional<huayan::domain::engineering::AssetPackage> getAssetPackage(std::string_view) const override {
        return storedPackage;
    }
    huayan::domain::engineering::AssetPackageValidationResult validateAssetPackage(std::string_view) const override {
        return storedValidation;
    }
};

}  // anonymous namespace

int main()
{
    // ── Test 1: BuildRuntimePackage 成功 ──────────────────────
    {
        std::cout << "[Test 1] BuildRuntimePackage 成功\n";
        const auto root = makeTempRoot("t1");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");

        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        projClient->storedSnapshot.revision = 3;
        projClient->storedSnapshot.model.objects.push_back({"obj-001", "PLC", "Controller", ""});
        projClient->storedValidation = {};

        auto assetClient = std::make_unique<MockAssetClient>();

        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));

        auto result = svc.buildRuntimePackage("snap-001", "idem-001", "tester");
        check(result.status == "built", "构建成功");
        check(!result.packageId.empty(), "packageId 非空");
        check(result.packageVersion == "1.0.0", "版本为 1.0.0");

        auto pkg = svc.getRuntimePackage(result.packageId);
        check(pkg.has_value(), "getRuntimePackage 成功");
        check(pkg->projectId == "proj-001", "projectId 一致");
        check(pkg->projectRevision == 3, "projectRevision 一致");
        check(!pkg->manifestJson.empty(), "manifestJson 非空");
        check(!pkg->modelBundleJson.empty(), "modelBundleJson 非空");
        check(!pkg->contentHash.empty(), "contentHash 非空");
        std::filesystem::remove_all(root);
    }

    // ── Test 2: snapshotId 不存在 ─────────────────────────────
    {
        std::cout << "\n[Test 2] snapshotId 不存在\n";
        const auto root = makeTempRoot("t2");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->throwOnGetSnapshot = true;
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto result = svc.buildRuntimePackage("snap-nonexistent", "", "tester");
        check(result.status == "failed", "构建失败");
        check(containsCode(result.errorCode, "PACKAGE_SNAPSHOT_NOT_FOUND"), "错误码正确");
        std::filesystem::remove_all(root);
    }

    // ── Test 3: 工程校验失败 ──────────────────────────────────
    {
        std::cout << "\n[Test 3] 工程校验失败\n";
        const auto root = makeTempRoot("t3");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        huayan::domain::engineering::ValidationItem blocker;
        blocker.severity = huayan::domain::engineering::ValidationSeverity::Blocker;
        blocker.code = "E-001";
        blocker.message = "校验阻断";
        projClient->storedValidation.blockers.push_back(std::move(blocker));
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto result = svc.buildRuntimePackage("snap-001", "", "tester");
        check(result.status == "failed", "构建失败");
        check(containsCode(result.errorCode, "PACKAGE_PROJECT_VALIDATION_FAILED"), "错误码正确");
        std::filesystem::remove_all(root);
    }

    // ── Test 4: 资产引用缺失 ──────────────────────────────────
    {
        std::cout << "\n[Test 4] 资产引用缺失\n";
        const auto root = makeTempRoot("t4");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        projClient->storedSnapshot.assetReferences.push_back({"asset-missing", "1.0.0", ""});
        auto assetClient = std::make_unique<MockAssetClient>();
        assetClient->storedAsset = std::nullopt;  // 资产不存在
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto result = svc.buildRuntimePackage("snap-001", "", "tester");
        check(result.status == "failed", "构建失败");
        check(containsCode(result.errorCode, "PACKAGE_ASSET_MISSING"), "错误码正确");
        std::filesystem::remove_all(root);
    }

    // ── Test 5: 资产版本不一致 ────────────────────────────────
    {
        std::cout << "\n[Test 5] 资产版本不一致\n";
        const auto root = makeTempRoot("t5");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        projClient->storedSnapshot.assetReferences.push_back({"asset-001", "1.0.0", ""});
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::domain::engineering::EngineeringAsset asset;
        asset.assetId = "asset-001";
        asset.assetVersion = "2.0.0";  // 版本不匹配
        assetClient->storedAsset = asset;
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto result = svc.buildRuntimePackage("snap-001", "", "tester");
        check(result.status == "failed", "构建失败");
        check(containsCode(result.errorCode, "PACKAGE_ASSET_VERSION_CONFLICT"), "错误码正确");
        std::filesystem::remove_all(root);
    }

    // ── Test 6: 资产包校验失败 ──（由 validate 返回 failed）─────
    {
        std::cout << "\n[Test 6] validateRuntimePackage 对 failed 包正确反映\n";
        const auto root = makeTempRoot("t6");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        projClient->storedSnapshot.assetReferences.push_back({"asset-missing", "1.0.0", ""});
        auto assetClient = std::make_unique<MockAssetClient>();
        assetClient->storedAsset = std::nullopt;
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto buildResult = svc.buildRuntimePackage("snap-001", "", "tester");
        check(buildResult.status == "failed", "构建失败");

        // 现在验证该包
        // 由于构建失败，没有真正的 packageId。正常路径不走这里。
        // 直接用 validateRuntimePackage 检查不存在的包
        auto val = svc.validateRuntimePackage("nonexistent");
        check(val.passed == false, "不存在的包校验不通过");
        std::filesystem::remove_all(root);
    }

    // ── Test 7: 幂等构建 ──────────────────────────────────────
    {
        std::cout << "\n[Test 7] 相同 idempotencyKey 幂等构建\n";
        const auto root = makeTempRoot("t7");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto r1 = svc.buildRuntimePackage("snap-001", "idem-same", "tester");
        check(r1.status == "built", "第一次构建成功");
        auto r2 = svc.buildRuntimePackage("snap-001", "idem-same", "tester");
        check(r2.status == "built", "第二次构建也成功（幂等）");
        check(r1.packageId == r2.packageId, "两次返回相同 packageId");
        std::filesystem::remove_all(root);
    }

    // ── 辅助：直接仓库序列化验证 ──────────────────────────────
    {
        std::cout << "\n[Repo] 直接仓库序列化验证 projectRevision\n";
        const auto root = makeTempRoot("repo_rev");
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            huayan::domain::engineering::RuntimePackage pkg;
            pkg.packageId = "rev-test";
            pkg.packageVersion = "1.0.0";
            pkg.projectId = "proj-001";
            pkg.projectRevision = 3;
            pkg.snapshotId = "snap-001";
            pkg.createdBy = "tester";
            pkg.createdAt = 1000;
            pkg.updatedAt = 1000;
            repo->createPackage(pkg);
            auto read = repo->getPackage("rev-test");
            check(read->projectRevision == 3, "直接创建后 projectRevision=3");
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto read2 = repo2->getPackage("rev-test");
            check(read2.has_value(), "重建后数据存在");
            check(read2->projectRevision == 3, "重建后 projectRevision=3");
            check(read2->projectId == "proj-001", "重建后 projectId 正确");
            check(read2->packageVersion == "1.0.0", "重建后 packageVersion 正确");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 8: RuntimePackage + manifest 持久化 ──────────────
    {
        std::cout << "\n[Test 8] 持久化：重建后可恢复包和 manifest\n";
        const auto root = makeTempRoot("t8");
        std::string pkgId;
        std::string manifestJson;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient = std::make_unique<MockProjectClient>();
            projClient->storedSnapshot.snapshotId = "snap-001";
            projClient->storedSnapshot.projectId = "proj-001";
            projClient->storedSnapshot.revision = 3;
            auto assetClient = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc(
                std::move(repo), std::move(projClient), std::move(assetClient));
            auto r = svc.buildRuntimePackage("snap-001", "idem-persist", "tester");
            pkgId = r.packageId;
            auto pkg = svc.getRuntimePackage(pkgId);
            manifestJson = pkg->manifestJson;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient2 = std::make_unique<MockProjectClient>();
            auto assetClient2 = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc2(
                std::move(repo2), std::move(projClient2), std::move(assetClient2));
            auto pkg2 = svc2.getRuntimePackage(pkgId);
            check(pkg2.has_value(), "重建后可读取包");
            check(pkg2->manifestJson == manifestJson, "manifestJson 持久化");
            check(pkg2->projectId == "proj-001", "projectId 恢复");
            check(pkg2->projectRevision == 3, "projectRevision 恢复");
            check(pkg2->projectRevision == 3, "projectRevision 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 9: ModelBundle 持久化 ─────────────────────────────
    {
        std::cout << "\n[Test 9] modelBundle 持久化\n";
        const auto root = makeTempRoot("t9");
        std::string pkgId;
        std::string bundleJson;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient = std::make_unique<MockProjectClient>();
            projClient->storedSnapshot.snapshotId = "snap-001";
            projClient->storedSnapshot.projectId = "proj-001";
            projClient->storedSnapshot.revision = 5;
            auto assetClient = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc(
                std::move(repo), std::move(projClient), std::move(assetClient));
            auto r = svc.buildRuntimePackage("snap-001", "idem-bundle", "tester");
            pkgId = r.packageId;
            auto pkg = svc.getRuntimePackage(pkgId);
            bundleJson = pkg->modelBundleJson;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient2 = std::make_unique<MockProjectClient>();
            auto assetClient2 = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc2(
                std::move(repo2), std::move(projClient2), std::move(assetClient2));
            auto pkg2 = svc2.getRuntimePackage(pkgId);
            check(pkg2.has_value(), "重建后可读取");
            check(pkg2->modelBundleJson == bundleJson, "modelBundleJson 持久化");
            check(!pkg2->modelBundleJson.empty(), "modelBundleJson 非空");
            check(pkg2->projectRevision == 5, "projectRevision 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 10: createdAt/updatedAt 持久化 ──────────────────
    {
        std::cout << "\n[Test 10] createdAt/updatedAt 持久化\n";
        const auto root = makeTempRoot("t10");
        std::string pkgId;
        std::int64_t origCreatedAt = 0;
        std::int64_t origUpdatedAt = 0;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient = std::make_unique<MockProjectClient>();
            projClient->storedSnapshot.snapshotId = "snap-001";
            projClient->storedSnapshot.projectId = "proj-001";
            auto assetClient = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc(
                std::move(repo), std::move(projClient), std::move(assetClient));
            auto r = svc.buildRuntimePackage("snap-001", "idem-crpersist", "tester");
            pkgId = r.packageId;
            auto pkg = svc.getRuntimePackage(pkgId);
            origCreatedAt = pkg->createdAt;
            origUpdatedAt = pkg->updatedAt;
            check(origCreatedAt > 0, "createdAt > 0");
            check(origUpdatedAt > 0, "updatedAt > 0");
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient2 = std::make_unique<MockProjectClient>();
            auto assetClient2 = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc2(
                std::move(repo2), std::move(projClient2), std::move(assetClient2));
            auto pkg2 = svc2.getRuntimePackage(pkgId);
            check(pkg2.has_value(), "重建后可读取");
            check(pkg2->createdAt == origCreatedAt, "createdAt 不丢失");
            check(pkg2->updatedAt == origUpdatedAt, "updatedAt 不丢失");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 11: ResourceManifest 持久化 ──────────────────────
    {
        std::cout << "\n[Test 10] resourceManifest 持久化\n";
        const auto root = makeTempRoot("t10");
        std::string pkgId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient = std::make_unique<MockProjectClient>();
            projClient->storedSnapshot.snapshotId = "snap-001";
            projClient->storedSnapshot.projectId = "proj-001";
            auto assetClient = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc(
                std::move(repo), std::move(projClient), std::move(assetClient));
            auto r = svc.buildRuntimePackage("snap-001", "idem-res", "tester");
            pkgId = r.packageId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient2 = std::make_unique<MockProjectClient>();
            auto assetClient2 = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc2(
                std::move(repo2), std::move(projClient2), std::move(assetClient2));
            auto pkg2 = svc2.getRuntimePackage(pkgId);
            check(pkg2.has_value(), "重建后可读取");
            check(pkg2->resources.empty(), "resources 为空（未设置）");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 11: contentHash 对相同输入稳定 ────────────────────
    {
        std::cout << "\n[Test 11] contentHash 稳定性\n";
        const auto root = makeTempRoot("t11");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));

        // 幂等性确保相同 idempotencyKey 返回相同结果
        auto r1 = svc.buildRuntimePackage("snap-001", "idem-hash", "tester");
        auto r2 = svc.buildRuntimePackage("snap-001", "idem-hash", "tester");
        check(r1.packageId == r2.packageId, "幂等返回相同 packageId");
        std::filesystem::remove_all(root);
    }

    // ── Test 12: ExportRuntimePackage ──────────────────────────
    {
        std::cout << "\n[Test 12] ExportRuntimePackage（相对路径）\n";
        const auto root = makeTempRoot("t12");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto r = svc.buildRuntimePackage("snap-001", "idem-export", "tester");
        // 使用相对路径导出，文件应写入 exportRoot/<packageId>/
        auto er = svc.exportRuntimePackage(r.packageId, r.packageId, "tester");
        check(er.success == true, "导出成功");
        // 验证文件写入 exportRoot/<packageId>/ 而非当前目录
        auto exportDir = root / "exports" / r.packageId;
        check(std::filesystem::exists(exportDir / "package.json"),
              "package.json 在 exportRoot 内");
        check(std::filesystem::exists(exportDir / "manifest.json"),
              "manifest.json 在 exportRoot 内");
        check(std::filesystem::exists(exportDir / "model-bundle.json"),
              "model-bundle.json 在 exportRoot 内");
        check(std::filesystem::exists(exportDir / "resource-manifest.json"),
              "resource-manifest.json 在 exportRoot 内");
        // 不应写入当前目录
        check(!std::filesystem::exists(std::filesystem::current_path() / r.packageId / "package.json"),
              "不应写入当前工作目录");
        // 导出后状态变为 exported
        auto pkg = svc.getRuntimePackage(r.packageId);
        check(pkg->status == "exported", "导出后状态为 exported");
        std::filesystem::remove_all(root);
    }

    // ── Test 12b: 导出路径逃逸拒绝 ────────────────────────────
    {
        std::cout << "\n[Test 12b] 导出路径逃逸拒绝\n";
        const auto root = makeTempRoot("t12b");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto r = svc.buildRuntimePackage("snap-001", "idem-escape", "tester");

        // 绝对路径拒绝（Windows: C:\...，Unix: /...）
        bool caughtAbs = false;
        try {
#ifdef _WIN32
            svc.exportRuntimePackage(r.packageId, "C:\\Windows\\system32", "tester");
#else
            svc.exportRuntimePackage(r.packageId, "/etc/outside", "tester");
#endif
        } catch (const std::exception& ex) {
            caughtAbs = containsCode(ex.what(), "PACKAGE_EXPORT_FAILED");
        }
        check(caughtAbs, "绝对路径被拒绝");

        // ../ 逃逸拒绝
        bool caughtTraversal = false;
        try {
            svc.exportRuntimePackage(r.packageId, "../../../outside", "tester");
        } catch (const std::exception& ex) {
            caughtTraversal = containsCode(ex.what(), "PACKAGE_EXPORT_FAILED");
        }
        check(caughtTraversal, "../ 路径逃逸被拒绝");
        std::filesystem::remove_all(root);
    }

    // ── Test 13: ArchiveRuntimePackage ─────────────────────────
    {
        std::cout << "\n[Test 13] ArchiveRuntimePackage\n";
        const auto root = makeTempRoot("t13");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto r = svc.buildRuntimePackage("snap-001", "idem-archive", "tester");
        auto archived = svc.archiveRuntimePackage(r.packageId, r.packageVersion, "tester");
        check(archived.status == "archived", "归档后状态为 archived");

        // 重建后验证
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
                root / "packages", root / "exports");
            auto projClient2 = std::make_unique<MockProjectClient>();
            auto assetClient2 = std::make_unique<MockAssetClient>();
            huayan::service::engineeringpackage::PackageServiceImpl svc2(
                std::move(repo2), std::move(projClient2), std::move(assetClient2));
            auto pkg2 = svc2.getRuntimePackage(r.packageId);
            check(pkg2.has_value(), "重建后可读取");
            check(pkg2->status == "archived", "重建后状态仍为 archived");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 14: validateRuntimePackage ──────────────────────
    {
        std::cout << "\n[Test 14] validateRuntimePackage\n";
        const auto root = makeTempRoot("t14");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        auto r = svc.buildRuntimePackage("snap-001", "idem-val", "tester");
        auto val = svc.validateRuntimePackage(r.packageId);
        check(r.status == "built", "legacy summary build remains available");
        check(!val.passed && val.summary == "failed", "legacy summary cannot pass formal admission");
        bool foundAdmissionGate = false;
        for (const auto& item : val.items) {
            if (item.code == "PACKAGE_FORMAL_ADMISSION_UNAVAILABLE") foundAdmissionGate = true;
        }
        check(foundAdmissionGate, "legacy summary refusal has stable admission diagnostic");
        // 不存在的包
        auto val2 = svc.validateRuntimePackage("nonexistent-pkg");
        check(val2.passed == false, "不存在的包校验不通过");
        std::filesystem::remove_all(root);
    }

    // ── Test 15: listRuntimePackages ─────────────────────────
    {
        std::cout << "\n[Test 15] listRuntimePackages\n";
        const auto root = makeTempRoot("t15");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto projClient = std::make_unique<MockProjectClient>();
        projClient->storedSnapshot.snapshotId = "snap-001";
        projClient->storedSnapshot.projectId = "proj-001";
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));
        svc.buildRuntimePackage("snap-001", "idem-list1", "tester");
        svc.buildRuntimePackage("snap-001", "idem-list2", "tester");
        auto pkgs = svc.listRuntimePackages();
        check(pkgs.size() >= 2, "至少有 2 个包");
        std::filesystem::remove_all(root);
    }

    // ── Test 16: buildFormalRuntimePackage (production conforming path) ──
    // 证明生产服务（非 HUAYAN_BUILD_TESTS 专用 Producer）用的就是 #2966 契约：
    // 产出 native packageDigest、落盘 manifest/runtime-snapshot、并对草稿 fail-closed。
    {
        std::cout << "\n[Test 16] buildFormalRuntimePackage (native #2966 contract)\n";
        const auto root = makeTempRoot("t16");
        auto repo = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            root / "packages", root / "exports");
        auto* repoRaw = repo.get();
        auto projClient = std::make_unique<MockProjectClient>();
        auto assetClient = std::make_unique<MockAssetClient>();
        huayan::service::engineeringpackage::PackageServiceImpl svc(
            std::move(repo), std::move(projClient), std::move(assetClient));

        const std::filesystem::path fixture =
            std::filesystem::path(HUAYAN_EXAMPLES_DIR) / "pump-station-monitoring-canonical.hy";
        std::ifstream in(fixture, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string source = ss.str();
        check(!source.empty(), "可读取 canonical .hy 夹具");
        // 夹具本身是 draft(sequence==0)；测试显式构造“已提交修订”作为输入，
        // 而不是把示例 .hy 改成 1 冒充冻结证明（示例 draft 在 Test 17 单独拒绝）。
        const std::string needle = "\"sequence\": 0";
        const auto seqPos = source.find(needle);
        if (seqPos != std::string::npos)
            source.replace(seqPos, needle.size(), "\"sequence\": 1");
        check(source.find("\"sequence\": 1") != std::string::npos, "已构造已提交修订输入");

        const auto outDir = root / "formal";
        huayan::service::engineeringpackage::ReleaseApprovalRecord approval;
        approval.approver = "tester";
        approval.decision = "approved";
        approval.policyId = "manual-release";
        approval.decidedAt = "2026-11-13T00:00:00Z";
        approval.authorityId = huayan::service::engineeringpackage::ReleaseAuthority::authorityId();

        // B1: a caller-supplied approval LABEL is NOT authorization. The service holds
        // no signing private key, so this interface path must fail closed.
        const auto labelResult = svc.buildFormalRuntimePackage(source, outDir.string(), approval);
        check(labelResult.status == "failed"
                  && labelResult.errorCode == "RELEASE_APPROVAL_REQUIRED",
              "B1: 手工 approval 标签不能授权发布 (RELEASE_APPROVAL_REQUIRED)");
        check(labelResult.packageDigest.empty(), "B1: 未授权路径不产出 digest");

        // B1 positive flow: a bundle minted by the CONTROLLED SIGNER (out-of-process)
        // is consumed verify-only. Load the DEV signing key to simulate that signer.
        huayan::service::engineeringpackage::ReleaseAuthority::loadSigningKey(
            kDevReleaseSigningKeyPem);
        const auto bundle =
            huayan::service::engineeringpackage::ReleaseAuthority::signReleaseAuthority(
                source, approval);
        check(!bundle.revisionSignature.empty() && !bundle.approvalSignature.empty(),
              "B1: 受控签名器产出完整签名 bundle");
        auto result = svc.buildFormalRuntimePackageFromSignedBundle(
            source, outDir.string(), bundle);
        check(result.status == "built", "正式包构建成功（已签名 bundle 正向路径）");
        check(!result.packageId.empty(), "native packageId 非空");
        check(result.packageDigest.size() == 64, "packageDigest 为 64 字符 SHA-256");

        auto pkg = svc.getRuntimePackage(result.packageId);
        check(pkg.has_value(), "正式包已持久化");
        if (pkg.has_value()) {
            check(pkg->packageDigest == result.packageDigest, "持久化 digest 一致");
            check(std::filesystem::exists(outDir / "manifest.json"), "manifest.json 已落盘");
            check(std::filesystem::exists(outDir / "runtime-snapshot.json"), "runtime-snapshot.json 已落盘");
            check(std::filesystem::exists(outDir / "resources" / "tag-catalog.json"),
                  "resources/tag-catalog.json 已落盘");

            // E2: snapshotId/revision/baseline must be persisted or runValidation() fails.
            check(!pkg->snapshotId.empty(), "snapshotId 已持久化（validate 前提）");
            check(pkg->projectRevision == 1, "projectRevision 已持久化");
            check(pkg->releaseBaselineId.rfind("bl-", 0) == 0 && pkg->releaseBaselineId.size() == 67,
                  "releaseBaselineId 已持久化 (bl-<64hex>)");
            auto validation = svc.validateRuntimePackage(result.packageId);
            check(validation.passed, "buildFormal -> validate 通过");

            // E2: export the EXACT directory package and re-admit it independently.
            {
                const auto staging = root / "exports" / "exported-pkg.staging";
                std::filesystem::create_directories(staging);
                writeAll(staging / "guard.txt", "do-not-delete");
                bool stagingRejected = false;
                try {
                    (void)svc.exportRuntimePackage(result.packageId, "exported-pkg", "tester");
                } catch (const std::exception&) {
                    stagingRejected = true;
                }
                check(stagingRejected, "已有 staging 路径必须拒绝而不是删除");
                check(std::filesystem::exists(staging / "guard.txt"), "既有 staging 内容未被删除");
                std::filesystem::remove_all(staging);

                auto exported = svc.exportRuntimePackage(result.packageId, "exported-pkg", "tester");
                check(exported.success, "buildFormal -> export 成功");
                const auto reAdmit = huayan::infrastructure::runtime::RuntimePackageAdmission().admit(
                    root / "exports" / "exported-pkg");
                check(reAdmit.admitted, "导出的目录包可被原生 admit 再次接纳");

                // #3111: Another process can create an empty destination after
                // validation but before publication. POSIX rename would replace
                // that directory; the actual repository must refuse replacement.
                const auto lateTarget = root / "exports" / "late-export";
                bool stagedAdmitted = false;
                bool lateCreated = false;
                bool lateRejected = false;
                try {
                    lateRejected = !repoRaw->exportFormalDirectoryTo(
                        *pkg, "late-export", [&](const std::filesystem::path& staged) {
                            stagedAdmitted = huayan::infrastructure::runtime::
                                RuntimePackageAdmission().admit(staged).admitted;
                            if (!stagedAdmitted) return false;
                            lateCreated = std::filesystem::create_directory(lateTarget);
                            return lateCreated;
                        });
                } catch (const std::exception&) {
                    lateRejected = true;
                }
                check(stagedAdmitted && lateCreated && lateRejected,
                      "并发晚到的空目标必须被拒绝，且拒绝发生在真实包校验之后");
                check(std::filesystem::is_directory(lateTarget)
                          && std::filesystem::is_empty(lateTarget)
                          && !std::filesystem::exists(root / "exports" / "late-export.staging"),
                      "晚到目标保持原样且仅清理本次自有 staging");
            }

            // #3091: a persisted record that disagrees with its admitted package must fail.
            {
                const auto stored = *pkg;
                auto tampered = stored;
                tampered.snapshotId = "tampered-snapshot";
                (void)repoRaw->savePackage(tampered, tampered.packageVersion);
                const auto invalid = svc.validateRuntimePackage(result.packageId);
                check(!invalid.passed, "正式记录身份篡改后校验失败");
                (void)repoRaw->savePackage(stored, stored.packageVersion);
            }
        }

        // 草稿修订（sequence==0）必须 fail-closed，且不产出 digest（走同一正向重载）。
        const std::string draft =
            R"({"metadata":{"id":"x"},"revision":{"revisionId":"r","sequence":0},"content":{}})";
        const auto draftBundle =
            huayan::service::engineeringpackage::ReleaseAuthority::signReleaseAuthority(
                draft, approval);
        auto draftResult = svc.buildFormalRuntimePackageFromSignedBundle(
            draft, (root / "draft").string(), draftBundle);
        check(draftResult.status == "failed", "草稿修订 fail-closed");
        check(draftResult.packageDigest.empty(), "失败不产出 digest");

        std::filesystem::remove_all(root);
    }

    // ── Test 17: 负向门禁 — 手工 --approver 标签不得授权发布（真实进程） ──
    {
        std::cout << "\n[Test 17] service process --produce-formal negative gate\n";
        const auto root = makeTempRoot("t17");
        const std::filesystem::path fixture =
            std::filesystem::path(HUAYAN_EXAMPLES_DIR) / "pump-station-monitoring-canonical.hy";
        std::ifstream in(fixture, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string source = ss.str();
        const std::string needle = "\"sequence\": 0";
        const auto seqPos = source.find(needle);
        if (seqPos != std::string::npos)
            source.replace(seqPos, needle.size(), "\"sequence\": 1");
        const auto inputPath = root / "input.hy";
        writeAll(inputPath, source);
        const auto outDir = root / "cli-pkg";
#ifdef HUAYAN_PACKAGE_EXE_PATH
        const int rc = spawnPackageExe({"--produce-formal", inputPath.string(), "--out",
                                        outDir.string(), "--approver", "tester"});
        check(rc == 3, "--produce-formal 返回 RELEASE_APPROVAL_REQUIRED (rc=3, 实际="
                           + std::to_string(rc) + ")");
        check(!std::filesystem::exists(outDir / "manifest.json"),
              "未授权路径不落盘目录包");
#else
        check(false, "HUAYAN_PACKAGE_EXE_PATH 未定义（无法做进程级验证）");
#endif
        std::filesystem::remove_all(root);
    }

    // ── Test 18: B1 正向流程（三角色真实进程） ──
    // 审批人(approver 私钥) -> 受控签名器(验票 + release 私钥) -> 独立发布验证器
    // (仅公钥验签 + Producer + 原生 admit)。私钥全部外置，发布器不加载任何私钥。
    {
        std::cout << "\n[Test 18] B1 positive publish flow (issue-approval -> sign-release -> publish-signed)\n";
        const auto root = makeTempRoot("t18");
        const std::filesystem::path fixture =
            std::filesystem::path(HUAYAN_EXAMPLES_DIR) / "pump-station-monitoring-canonical.hy";
        std::ifstream in(fixture, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string source = ss.str();
        const std::string needle = "\"sequence\": 0";
        const auto seqPos = source.find(needle);
        if (seqPos != std::string::npos)
            source.replace(seqPos, needle.size(), "\"sequence\": 1");
        const auto inputPath = root / "input.hy";
        writeAll(inputPath, source);
        const auto approverKey = root / "approver.pem";
        const auto releaseKey = root / "release.pem";
        writeAll(approverKey, kDevApproverSigningKeyPem);
        writeAll(releaseKey, kDevReleaseSigningKeyPem);
        const auto ticketPath = root / "ticket.json";
        const auto bundlePath = root / "bundle.json";
        const auto outDir = root / "pkg";
#ifdef HUAYAN_PACKAGE_EXE_PATH
        const std::string inputArg = inputPath.string();
        const int rc1 = spawnPackageExe({"--issue-approval", "--project", inputArg,
                                         "--key", approverKey.string(), "--approver",
                                         "release-manager", "--policy-id", "manual-release",
                                         "--decided-at", "2026-11-14T00:00:00Z",
                                         "--out", ticketPath.string()});
        check(rc1 == 0, "step1 --issue-approval exit 0 (rc=" + std::to_string(rc1) + ")");
        check(std::filesystem::exists(ticketPath), "审批票已落盘");

        const int rc2 = spawnPackageExe({"--sign-release", "--project", inputArg,
                                         "--approval", ticketPath.string(), "--key",
                                         releaseKey.string(), "--out", bundlePath.string()});
        check(rc2 == 0, "step2 --sign-release exit 0 (rc=" + std::to_string(rc2) + ")");
        check(std::filesystem::exists(bundlePath), "已签名 release bundle 已落盘");

        const int rc3 = spawnPackageExe({"--publish-signed", "--project", inputArg,
                                         "--bundle", bundlePath.string(), "--out",
                                         outDir.string()});
        check(rc3 == 0, "step3 --publish-signed exit 0 (rc=" + std::to_string(rc3) + ")");
        const auto admitRes =
            huayan::infrastructure::runtime::RuntimePackageAdmission().admit(outDir);
        check(admitRes.admitted, "正向流程产出的目录包可被原生 admit 独立接纳");

        // Reuse the successful Test 18 inputs: only the output target changes.
        // A credential that cannot be committed must never report success.
        if (rc1 == 0 && rc2 == 0 && admitRes.admitted) {
            const auto blockedDir = root / "blocked-output";
            std::filesystem::create_directory(blockedDir);
            const auto sentinel = blockedDir / "keep.txt";
            writeAll(sentinel, "KEEP");
            const auto missingDir = root / "missing-output";
            const auto approval = [&](const std::filesystem::path& output) {
                return spawnPackageExe({"--issue-approval", "--project", inputArg,
                    "--key", approverKey.string(), "--approver", "release-manager",
                    "--policy-id", "manual-release", "--decided-at",
                    "2026-11-14T00:00:00Z", "--out", output.string()});
            };
            const auto sign = [&](const std::filesystem::path& output) {
                return spawnPackageExe({"--sign-release", "--project", inputArg,
                    "--approval", ticketPath.string(), "--key", releaseKey.string(),
                    "--out", output.string()});
            };
            check(approval(missingDir / "ticket.json") == 3 &&
                  !std::filesystem::exists(missingDir),
                  "B1: approval rejects a missing output parent");
            check(sign(missingDir / "bundle.json") == 3 &&
                  !std::filesystem::exists(missingDir),
                  "B1: signer rejects a missing output parent");
            check(approval(blockedDir) == 3 && std::filesystem::is_directory(blockedDir),
                  "B1: approval rejects a directory output");
            check(sign(blockedDir) == 3 && std::filesystem::is_directory(blockedDir),
                  "B1: signer rejects a directory output");
            std::ifstream preserved(sentinel, std::ios::binary);
            const std::string bytes((std::istreambuf_iterator<char>(preserved)),
                                    std::istreambuf_iterator<char>());
            check(bytes == "KEEP", "B1: rejected output preserves directory contents");
        } else {
            check(false, "B1: successful positive flow required for output failure regression");
        }

        // #3097: the same real CLI path must preserve 2^53+1 exactly; an unsigned
        // narrowing or double coercion cannot reproduce this source revision.
        {
            const std::string oneSeq = "\"sequence\": 1";
            std::string highSource = source;
            const auto highPos = highSource.find(oneSeq);
            check(highPos != std::string::npos, "2^53+1 CLI fixture has a committed sequence");
            if (highPos != std::string::npos) {
                highSource.replace(highPos, oneSeq.size(), "\"sequence\": 9007199254740993");
            }
            const auto highInput = root / "input-high.hy";
            writeAll(highInput, highSource);
            const auto highTicket = root / "ticket-high.json";
            const auto highBundle = root / "bundle-high.json";
            const auto highOut = root / "pkg-high";
            const std::string highInputArg = highInput.string();
            const int hrc1 = spawnPackageExe({"--issue-approval", "--project", highInputArg,
                                              "--key", approverKey.string(), "--approver",
                                              "release-manager", "--policy-id", "manual-release",
                                              "--decided-at", "2026-11-15T00:00:00Z",
                                              "--out", highTicket.string()});
            check(hrc1 == 0, "2^53+1 --issue-approval exit 0 (rc=" + std::to_string(hrc1) + ")");
            const int hrc2 = spawnPackageExe({"--sign-release", "--project", highInputArg,
                                              "--approval", highTicket.string(), "--key",
                                              releaseKey.string(), "--out", highBundle.string()});
            check(hrc2 == 0, "2^53+1 --sign-release exit 0 (rc=" + std::to_string(hrc2) + ")");
            const int hrc3 = spawnPackageExe({"--publish-signed", "--project", highInputArg,
                                              "--bundle", highBundle.string(), "--out",
                                              highOut.string()});
            check(hrc3 == 0, "2^53+1 --publish-signed exit 0 (rc=" + std::to_string(hrc3) + ")");
            const auto highAdmit =
                huayan::infrastructure::runtime::RuntimePackageAdmission().admit(highOut);
            check(highAdmit.admitted, "2^53+1 CLI package is admitted by native Runtime");
        }

        // A trusted approver's signature must bind the policy and decision
        // timestamp too. Previously both could be rewritten in the unsigned
        // ticket metadata while retaining a valid approver signature.
        {
            std::ifstream ticketFile(ticketPath, std::ios::binary);
            const std::string ticketText(
                (std::istreambuf_iterator<char>(ticketFile)),
                std::istreambuf_iterator<char>());
            for (const auto &change : std::vector<std::pair<std::string, std::string>>{
                     {"manual-release", "replaced-policy"},
                     {"2026-11-14T00:00:00Z", "2035-01-01T00:00:00Z"}}) {
                auto mutated = ticketText;
                const auto pos = mutated.find(change.first);
                check(pos != std::string::npos, "B1: original signed ticket contains field to tamper");
                if (pos != std::string::npos) {
                    mutated.replace(pos, change.first.size(), change.second);
                    const auto alteredTicket = root / (change.first == "manual-release" ? "tampered-policy.json" : "tampered-date.json");
                    writeAll(alteredTicket, mutated);
                    const auto rejectedBundle = root / (change.first == "manual-release" ? "tampered-policy.bundle" : "tampered-date.bundle");
                    const int rcTampered = spawnPackageExe({
                        "--sign-release", "--project", inputArg,
                        "--approval", alteredTicket.string(),
                        "--key", releaseKey.string(), "--out", rejectedBundle.string()});
                    check(rcTampered == 3 && !std::filesystem::exists(rejectedBundle),
                          "B1: approval policy/time alteration after signing must be rejected");
                }
            }
        }

        // 负向: 用错的私钥(release key)冒充审批人签票 -> 受控签名器必须拒绝。
        const auto forgedTicket = root / "forged-ticket.json";
        const int rcF1 = spawnPackageExe({"--issue-approval", "--project", inputArg,
                                          "--key", releaseKey.string(), "--approver",
                                          "mallory", "--policy-id", "manual-release",
                                          "--decided-at", "2026-11-14T00:00:00Z",
                                          "--out", forgedTicket.string()});
        check(rcF1 == 0, "伪造票签发命令本身可产出文件 (rc=" + std::to_string(rcF1) + ")");
        const int rcF2 = spawnPackageExe({"--sign-release", "--project", inputArg,
                                          "--approval", forgedTicket.string(), "--key",
                                          releaseKey.string(), "--out",
                                          (root / "forged-bundle.json").string()});
        check(rcF2 == 3, "受控签名器拒绝伪造审批票 (rc=3, 实际=" + std::to_string(rcF2) + ")");
#else
        check(false, "HUAYAN_PACKAGE_EXE_PATH 未定义（无法做进程级验证）");
#endif
        std::filesystem::remove_all(root);
    }

    // ── 统计 ──────────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
