#include "AssetServiceImpl.h"

#include <huayan/infrastructure/engineering/AssetRepository.h>

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name)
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
        / (std::string("huayan_asset_test_") + suffix);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

huayan::service::engineeringasset::AssetServiceImpl makeService(const std::filesystem::path& root)
{
    auto repository = std::make_unique<huayan::infrastructure::engineering::AssetRepository>(root);
    return huayan::service::engineeringasset::AssetServiceImpl(std::move(repository));
}

}  // namespace

int main()
{
    using huayan::domain::engineering::AssetManifestItem;

    // ── Test 1: createAsset 后 getAsset 成功 ──────────────────
    {
        std::cout << "[Test 1] createAsset 后 getAsset\n";
        const auto root = makeTempRoot("t1");
        auto svc = makeService(root);
        auto asset = svc.createAsset("Object Template", "object-template", "{}", "tester");
        check(!asset.assetId.empty(), "assetId 非空");
        check(asset.assetVersion == "1.0.0", "版本为 1.0.0");
        check(asset.status == "draft", "状态为 draft");

        auto got = svc.getAsset(asset.assetId);
        check(got.has_value(), "getAsset 成功");
        check(got->assetName == "Object Template", "名称一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 2: createAsset 后重建 Repository 可恢复 ──────────
    {
        std::cout << "\n[Test 2] 持久化：重建后 getAsset 恢复\n";
        const auto root = makeTempRoot("t2");
        std::string assetId;
        std::string assetVersion;
        {
            auto svc = makeService(root);
            auto a = svc.createAsset("Persist Test", "component-asset", "{}", "tester");
            assetId = a.assetId;
            assetVersion = a.assetVersion;
        }
        {
            auto svc2 = makeService(root);
            auto got = svc2.getAsset(assetId);
            check(got.has_value(), "重建后可读取");
            check(got->assetVersion == assetVersion, "版本一致");
            check(got->status == "draft", "状态为 draft");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 3: updateAsset 后版本递增 ────────────────────────
    {
        std::cout << "\n[Test 3] updateAsset 版本递增\n";
        const auto root = makeTempRoot("t3");
        auto svc = makeService(root);
        auto a = svc.createAsset("Updatable", "tag-template", "{}", "tester");
        auto updated = svc.updateAsset(a.assetId, a.assetVersion, "{\"key\":1}", "dev", "add field");
        check(updated.assetVersion == "1.0.1", "版本升为 1.0.1");
        check(updated.status == "draft", "状态仍为 draft");

        auto updated2 = svc.updateAsset(a.assetId, updated.assetVersion, "{\"key\":2}", "dev", "update field");
        check(updated2.assetVersion == "1.0.2", "版本升为 1.0.2");
        std::filesystem::remove_all(root);
    }

    // ── Test 4: 旧 baseVersion 更新失败 ───────────────────────
    {
        std::cout << "\n[Test 4] 旧 baseVersion 冲突\n";
        const auto root = makeTempRoot("t4");
        auto svc = makeService(root);
        auto a = svc.createAsset("Conflict Test", "page-template", "{}", "tester");
        svc.updateAsset(a.assetId, a.assetVersion, "{}", "dev", "first update");

        bool caught = false;
        try {
            svc.updateAsset(a.assetId, "1.0.0", "{}", "dev", "stale");
        } catch (const std::exception& ex) {
            caught = containsCode(ex.what(), "ASSET_VERSION_CONFLICT");
        }
        check(caught, "旧版本抛出 ASSET_VERSION_CONFLICT");
        std::filesystem::remove_all(root);
    }

    // ── Test 5: releaseAsset 后状态为 released ────────────────
    {
        std::cout << "\n[Test 5] releaseAsset 状态变化\n";
        const auto root = makeTempRoot("t5");
        auto svc = makeService(root);
        auto a = svc.createAsset("Release Test", "alarm-template", "{}", "tester");
        auto released = svc.releaseAsset(a.assetId, a.assetVersion, "tester");
        check(released.status == "released", "状态变为 released");
        std::filesystem::remove_all(root);
    }

    // ── Test 6: released 资产再次 update 失败 ────────────────
    {
        std::cout << "\n[Test 6] released 资产不可更新\n";
        const auto root = makeTempRoot("t6");
        auto svc = makeService(root);
        auto a = svc.createAsset("State Lock", "rule-template", "{}", "tester");
        auto released = svc.releaseAsset(a.assetId, a.assetVersion, "tester");

        bool caught = false;
        try {
            svc.updateAsset(released.assetId, released.assetVersion, "{}", "dev", "try update released");
        } catch (const std::exception& ex) {
            caught = containsCode(ex.what(), "ASSET_STATE_CONFLICT");
        }
        check(caught, "released 资产更新抛出 ASSET_STATE_CONFLICT");
        std::filesystem::remove_all(root);
    }

    // ── Test 7: deprecateAsset 后状态为 deprecated ────────────
    {
        std::cout << "\n[Test 7] deprecateAsset 状态变化\n";
        const auto root = makeTempRoot("t7");
        auto svc = makeService(root);
        auto a = svc.createAsset("Deprecate Test", "component-asset", "{}", "tester");
        auto dep = svc.deprecateAsset(a.assetId, a.assetVersion, "废弃原因", "tester");
        check(dep.status == "deprecated", "状态变为 deprecated");

        // deprecated 资产不可更新
        bool caught = false;
        try {
            svc.updateAsset(dep.assetId, dep.assetVersion, "{}", "dev", "try update deprecated");
        } catch (const std::exception& ex) {
            caught = containsCode(ex.what(), "ASSET_STATE_CONFLICT");
        }
        check(caught, "deprecated 资产更新抛出 ASSET_STATE_CONFLICT");
        std::filesystem::remove_all(root);
    }

    // ── Test 8: createAssetPackage + getAssetPackage ────────────
    {
        std::cout << "\n[Test 8] createAssetPackage\n";
        const auto root = makeTempRoot("t8");
        auto svc = makeService(root);
        auto a = svc.createAsset("Package Member", "component-asset", "{}", "tester");
        auto pkg = svc.createAssetPackage(
            "Test Kit", "device-kit",
            std::vector<AssetManifestItem>{{a.assetId, a.assetVersion, a.assetType}},
            "tester");
        check(!pkg.packageId.empty(), "packageId 非空");
        check(pkg.assetRefs.size() == 1, "assetRefs 为 1");
        check(pkg.status == "draft", "包状态为 draft");

        auto got = svc.getAssetPackage(pkg.packageId);
        check(got.has_value(), "getAssetPackage 成功");
        check(got->assetRefs.size() == 1, "包中 assetRefs 一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 9: 资产包持久化 ──────────────────────────────────
    {
        std::cout << "\n[Test 9] 资产包重建恢复\n";
        const auto root = makeTempRoot("t9");
        std::string pkgId;
        std::string assetId;
        {
            auto svc = makeService(root);
            auto a = svc.createAsset("Package Persist", "object-template", "{}", "tester");
            assetId = a.assetId;
            auto pkg = svc.createAssetPackage(
                "Persist Kit", "industry-template",
                std::vector<AssetManifestItem>{{a.assetId, a.assetVersion, a.assetType}},
                "tester");
            pkgId = pkg.packageId;
        }
        {
            auto svc2 = makeService(root);
            auto got = svc2.getAssetPackage(pkgId);
            check(got.has_value(), "重建后可读取包");
            check(got->assetRefs.size() == 1, "assetRefs 恢复");
            check(got->assetRefs[0].assetId == assetId, "assetRefs[0].assetId 一致");
            check(!got->manifest.packageId.empty(), "manifest 已恢复");
            check(got->manifest.assets.size() == 1, "manifest.assets 恢复");

            auto gotAsset = svc2.getAsset(assetId);
            check(gotAsset.has_value(), "资产也可恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 10: validateAssetPackage 存在资产返回 passed ──────
    {
        std::cout << "\n[Test 10] validateAssetPackage 通过\n";
        const auto root = makeTempRoot("t10");
        auto svc = makeService(root);
        auto a = svc.createAsset("Validatable", "adapter-template", "{}", "tester");
        auto pkg = svc.createAssetPackage(
            "Valid Kit", "asset-package",
            std::vector<AssetManifestItem>{{a.assetId, a.assetVersion, a.assetType}},
            "tester");
        auto result = svc.validateAssetPackage(pkg.packageId);
        check(result.passed == true, "校验通过");
        check(result.summary == "passed", "摘要为 passed");
        std::filesystem::remove_all(root);
    }

    // ── Test 11: validateAssetPackage 缺失资产返回 failed ─────
    {
        std::cout << "\n[Test 11] validateAssetPackage 缺失资产\n";
        const auto root = makeTempRoot("t11");
        auto svc = makeService(root);
        auto pkg = svc.createAssetPackage(
            "Broken Kit", "asset-package",
            std::vector<AssetManifestItem>{{"nonexistent-asset", "1.0.0", "component-asset"}},
            "tester");
        auto result = svc.validateAssetPackage(pkg.packageId);
        check(result.passed == false, "校验不通过");
        check(result.summary == "failed", "摘要为 failed");
        bool hasMissing = false;
        for (const auto& item : result.items) {
            if (containsCode(item.code, "ASSET_DEPENDENCY_MISSING")) hasMissing = true;
        }
        check(hasMissing, "包含 ASSET_DEPENDENCY_MISSING");
        std::filesystem::remove_all(root);
    }

    // ── Test 12: instantiateAssetPackage 成功 ──────────────────
    {
        std::cout << "\n[Test 12] instantiateAssetPackage 成功\n";
        const auto root = makeTempRoot("t12");
        auto svc = makeService(root);
        auto a = svc.createAsset("Instantiable", "trend-template", "{}", "tester");
        auto pkg = svc.createAssetPackage(
            "Instant Kit", "asset-package",
            std::vector<AssetManifestItem>{{a.assetId, a.assetVersion, a.assetType}},
            "tester");
        auto inst = svc.instantiateAssetPackage(pkg.packageId, pkg.packageVersion, "project-1", "tester");
        check(inst.packageId == pkg.packageId, "packageId 一致");
        check(inst.packageVersion == pkg.packageVersion, "packageVersion 一致");
        check(inst.targetProjectId == "project-1", "targetProjectId 正确");
        check(!inst.assetReferenceJson.empty(), "assetReferenceJson 非空");
        check(!inst.modelFragmentsJson.empty(), "modelFragmentsJson 非空");
        std::filesystem::remove_all(root);
    }

    // ── Test 13: instantiateAssetPackage 版本不一致失败 ───────
    {
        std::cout << "\n[Test 13] instantiate 版本冲突\n";
        const auto root = makeTempRoot("t13");
        auto svc = makeService(root);
        auto a = svc.createAsset("Versioned Asset", "component-asset", "{}", "tester");
        auto pkg = svc.createAssetPackage(
            "Versioned Kit", "device-kit",
            std::vector<AssetManifestItem>{{a.assetId, a.assetVersion, a.assetType}},
            "tester");
        bool caught = false;
        try {
            svc.instantiateAssetPackage(pkg.packageId, "9.9.9", "project-1", "tester");
        } catch (const std::exception& ex) {
            caught = containsCode(ex.what(), "ASSET_PACKAGE_VERSION_CONFLICT");
        }
        check(caught, "版本不一致抛出 ASSET_PACKAGE_VERSION_CONFLICT");
        std::filesystem::remove_all(root);
    }

    // ── Test 14: releaseAsset 旧版冲突 ────────────────────────
    {
        std::cout << "\n[Test 14] releaseAsset 版本冲突\n";
        const auto root = makeTempRoot("t14");
        auto svc = makeService(root);
        auto a = svc.createAsset("Release Conflict", "rule-template", "{}", "tester");
        svc.releaseAsset(a.assetId, a.assetVersion, "tester");
        bool caught = false;
        try {
            svc.releaseAsset(a.assetId, "0.0.1", "tester");
        } catch (const std::exception& ex) {
            caught = containsCode(ex.what(), "ASSET_VERSION_CONFLICT");
        }
        check(caught, "旧 baseVersion release 抛出 ASSET_VERSION_CONFLICT");
        std::filesystem::remove_all(root);
    }

    // ── Test 15: 空 assetId 的资产包校验失败 ──────────────────
    {
        std::cout << "\n[Test 15] 空 assetId 校验失败\n";
        const auto root = makeTempRoot("t15");
        auto svc = makeService(root);
        auto pkg = svc.createAssetPackage(
            "Empty Ref Kit", "device-kit",
            std::vector<AssetManifestItem>{{"", "1.0.0", "component-asset"}},
            "tester");
        auto result = svc.validateAssetPackage(pkg.packageId);
        check(result.passed == false, "空引用校验不通过");
        bool hasEmpty = false;
        for (const auto& item : result.items) {
            if (containsCode(item.code, "ASSET_PACKAGE_INVALID") &&
                item.message.find("empty") != std::string::npos) {
                hasEmpty = true;
            }
        }
        check(hasEmpty, "包含空 assetId 错误");
        std::filesystem::remove_all(root);
    }

    // ── Test 16: modelPayload 含 metadata/resourceRefs 不干扰顶层 ──
    {
        std::cout << "\n[Test 16] modelPayload 含内部字段不影响顶层恢复\n";
        const auto root = makeTempRoot("t16");
        // modelPayload 中包含与顶层同名的字段 metadata、resourceRefs、dependencies
        const std::string payloadWithInternal =
            "{\"metadata\":{\"inner_key\":\"inner_val\"},"
            "\"resourceRefs\":[{\"internal\":\"true\"}],"
            "\"dependencies\":[{\"internal\":\"true\"}],"
            "\"compatibility\":{\"internal\":\"true\"}}";
        {
            auto svc = makeService(root);
            auto a = svc.createAsset("Payload Test", "component-asset", payloadWithInternal, "tester");
            a.metadata.industry = "mining";
            a.metadata.tags.push_back("test-tag");
            a.resourceRefs.push_back({"rsc-001", "1.0", "icon"});
            a.dependencies.push_back({"asset", "dep-asset", "1.0", true});
            // 通过 repository 直接写入（因为 service layer 的 createAsset 不支持这些字段）
        }
        {
            // 重建后验证顶层字段不受 modelPayload 干扰
            auto svc2 = makeService(root);
            auto assets = svc2.listAssets();
            check(assets.size() >= 1, "至少有 1 个资产");
            // 找到我们的资产
            for (const auto& a : assets) {
                if (a.assetName == "Payload Test") {
                    check(a.metadata.industry.empty(), "顶层 metadata.industry 应为空（未设置）");
                    check(a.metadata.tags.empty(), "顶层 metadata.tags 应为空（未设置）");
                    check(a.resourceRefs.empty(), "顶层 resourceRefs 应为空（未设置）");
                    check(a.dependencies.empty(), "顶层 dependencies 应为空（未设置）");
                }
            }
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 17: validateAssetPackage 版本不匹配失败 ────────────
    {
        std::cout << "\n[Test 17] 资产包引用版本不匹配\n";
        const auto root = makeTempRoot("t17");
        auto svc = makeService(root);
        auto a = svc.createAsset("Versioned", "component-asset", "{}", "tester");
        auto updated = svc.updateAsset(a.assetId, a.assetVersion, "{\"v\":2}", "dev", "升级");
        // 创建包时引用旧版本 1.0.0，但资产实际是 1.0.1
        auto pkg = svc.createAssetPackage(
            "Version Mismatch Kit", "device-kit",
            std::vector<AssetManifestItem>{{a.assetId, "1.0.0", a.assetType}},
            "tester");
        auto result = svc.validateAssetPackage(pkg.packageId);
        check(result.passed == false, "版本不匹配校验不通过");
        bool hasVersionErr = false;
        for (const auto& item : result.items) {
            if (containsCode(item.code, "ASSET_VERSION_CONFLICT")) {
                hasVersionErr = true;
                break;
            }
        }
        check(hasVersionErr, "包含 ASSET_VERSION_CONFLICT 错误");
        // instantiateAssetPackage 也应拒绝
        bool instFailed = false;
        try {
            svc.instantiateAssetPackage(pkg.packageId, pkg.packageVersion, "project-1", "tester");
        } catch (const std::exception& ex) {
            instFailed = containsCode(ex.what(), "ASSET_INSTANTIATION_FAILED");
        }
        check(instFailed, "instantiate 抛出 ASSET_INSTANTIATION_FAILED");
        std::filesystem::remove_all(root);
    }

    // ── 统计 ──────────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
