#include <huayan/domain/engineering/PackageModels.h>

#include <iostream>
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

}  // namespace

int main()
{
    using namespace huayan::domain::engineering;

    std::cout << "=== test_PackageDomain ===\n\n";

    {
        std::cout << "[Domain] RuntimePackage 基本字段\n";
        RuntimePackage pkg;
        pkg.packageId = "pkg-001";
        pkg.packageVersion = "1.0.0";
        pkg.status = "built";
        pkg.projectId = "proj-001";
        pkg.projectRevision = 3;
        pkg.snapshotId = "snap-001";
        pkg.idempotencyKey = "key-001";
        pkg.contentHash = "abc123";
        pkg.createdBy = "tester";
        pkg.createdAt = 1000;

        check(pkg.packageId == "pkg-001", "packageId 设置");
        check(pkg.packageVersion == "1.0.0", "packageVersion 设置");
        check(pkg.status == "built", "status 默认 built");
        check(pkg.projectRevision == 3, "projectRevision 设置");
    }

    {
        std::cout << "\n[Domain] PackageAssetVersionRef\n";
        PackageAssetVersionRef ref;
        ref.assetId = "asset-001";
        ref.assetVersion = "1.0.0";
        ref.assetType = "component-asset";
        ref.status = "resolved";
        check(ref.assetId == "asset-001", "assetId");
        check(ref.status == "resolved", "status");
    }

    {
        std::cout << "\n[Domain] ResourceManifestEntry\n";
        ResourceManifestEntry entry;
        entry.resourceId = "rsc-001";
        entry.resourceVersion = "1.0";
        entry.filePath = "/assets/icon.png";
        entry.fileSize = 1024;
        entry.contentHash = "def456";
        check(entry.resourceId == "rsc-001", "resourceId");
        check(entry.fileSize == 1024, "fileSize");
    }

    {
        std::cout << "\n[Domain] PackageBuildRecord\n";
        PackageBuildRecord rec;
        rec.buildId = "build-001";
        rec.packageId = "pkg-001";
        rec.status = "built";
        rec.errorCode = "";
        rec.idempotencyKey = "key-001";
        rec.startedAt = 1000;
        rec.finishedAt = 1005;
        check(rec.buildId == "build-001", "buildId");
        check(rec.status == "built", "status");
    }

    {
        std::cout << "\n[Domain] PackageValidationResult\n";
        PackageValidationResult res;
        res.packageId = "pkg-001";
        res.passed = true;
        check(res.passed == true, "passed");
        res.items.push_back({"error", "PACKAGE_ASSET_MISSING", "asset not found", "asset-001"});
        res.passed = false;
        res.summary = "failed";
        check(res.passed == false, "可设为 false");
        check(res.items.size() == 1, "有校验条目");
    }

    {
        std::cout << "\n[Domain] PackageBuildResult\n";
        PackageBuildResult br;
        br.packageId = "pkg-001";
        br.packageVersion = "1.0.0";
        br.status = "built";
        br.contentHash = "abc";
        check(br.status == "built", "built 状态");
        check(br.contentHash == "abc", "contentHash");
    }

    {
        std::cout << "\n[Domain] PackageExportResult\n";
        PackageExportResult er;
        er.packageId = "pkg-001";
        er.exportPath = "/exports/pkg-001";
        er.success = true;
        er.exportedAt = 2000;
        check(er.success == true, "success");
        check(er.exportPath == "/exports/pkg-001", "exportPath");
    }

    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
