// test_engineering_canonical_contract.cpp — 工程域 canonical 契约编译/语义回归（#2714）
//
// 三重目的：
//   1. **编译期证明**：把工程域**全部** canonical 头在同一个 TU 内 include —— 若任何
//      被退役的重复定义族以任何形式重新出现（同名不同类型/不同布局），本 TU 立即
//      编译失败（这正是本任务 scope 5 要求"证明不可能出现第二处定义"的机制）。
//   2. **语义锁定**：把两族曾经**语义不同**的点钉死为 canonical 语义：
//      - `isValidationPassed` 只看 `blockers`（不再要求遗留族的 `valid` 标志）；
//      - `ProjectStatus` 含 `Frozen`（遗留族只有 Draft/Active/Archived）；
//      - `ProjectMetadata` 默认 `version == "1.0.0"`、`status == Draft`。
//   3. **归属锁定**：`AssetReferenceItem` / `DeploymentProfileRef` 只来自 canonical
//      `ProjectDocument.h`，`ModelValidationResult` 只来自 `ModelValidationResult.h`。
#include <QObject>
#include <QTest>

#include <cstdint>
#include <type_traits>

#include <huayan/domain/engineering/AssetModels.h>
#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/domain/engineering/DeploymentModels.h>
#include <huayan/domain/engineering/EngineeringContent.h>
#include <huayan/domain/engineering/IndustrialObjectModel.h>
#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/Module.h>
#include <huayan/domain/engineering/PackageModels.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectModel.h>
#include <huayan/domain/engineering/ProjectRevision.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>
#include <huayan/domain/engineering/ReferenceSpec.h>
#include <huayan/domain/engineering/ReleaseModels.h>
#include <huayan/domain/engineering/RevisionEnvelope.h>

namespace eng = huayan::domain::engineering;

// ── 归属锁定（编译期）：类型必须可由 canonical 族的组合推导 ─────────────────
static_assert(std::is_default_constructible_v<eng::ModelValidationResult>);
static_assert(std::is_default_constructible_v<eng::ValidationItem>);
static_assert(std::is_default_constructible_v<eng::ProjectModel>);
static_assert(std::is_default_constructible_v<eng::ProjectDocument>);
static_assert(std::is_default_constructible_v<eng::ProjectMetadata>);
static_assert(std::is_default_constructible_v<eng::ProjectRevision>);
static_assert(std::is_default_constructible_v<eng::ProjectSnapshot>);
static_assert(std::is_default_constructible_v<eng::AssetReferenceItem>);
static_assert(std::is_default_constructible_v<eng::DeploymentProfileRef>);
static_assert(std::is_default_constructible_v<eng::ReferenceSpec>);

/// canonical 的 `ProjectStatus` 必须含 `Frozen`（遗留族缺此状态，属语义收敛点）。
static_assert(static_cast<std::uint8_t>(eng::ProjectStatus::Draft) == 0);
static_assert(static_cast<std::uint8_t>(eng::ProjectStatus::Active) == 1);
static_assert(static_cast<std::uint8_t>(eng::ProjectStatus::Frozen) == 2);
static_assert(static_cast<std::uint8_t>(eng::ProjectStatus::Archived) == 3);

/// canonical 的严重度必须只含四档（遗留族把 Info 放在 0，canonical 以 Blocker 起始）。
static_assert(static_cast<std::uint8_t>(eng::ValidationSeverity::Blocker) == 0);
static_assert(static_cast<std::uint8_t>(eng::ValidationSeverity::Error) == 1);
static_assert(static_cast<std::uint8_t>(eng::ValidationSeverity::Warning) == 2);
static_assert(static_cast<std::uint8_t>(eng::ValidationSeverity::Suggestion) == 3);

class TestEngineeringCanonicalContract : public QObject
{
    Q_OBJECT

private slots:
    /// 校验通过判据 = `blockers` 为空（不含遗留族的 `valid` 标志参与）。
    void testValidationPassedDependsOnBlockersOnly()
    {
        eng::ModelValidationResult result;
        QVERIFY(eng::isValidationPassed(result));

        result.warnings.push_back(eng::ValidationItem{});
        QVERIFY2(eng::isValidationPassed(result),
                 "仅有 warning 不应阻断（canonical 判据只看 blockers）");

        result.blockers.push_back(eng::ValidationItem{});
        QVERIFY2(!eng::isValidationPassed(result),
                 "存在 blocker 必须不通过（canonical 判据）");
    }

    /// 元数据默认值锁定（遗留族的默认与字段集合不同）。
    void testProjectMetadataDefaults()
    {
        eng::ProjectMetadata meta;
        QCOMPARE(QString::fromStdString(meta.version), QStringLiteral("1.0.0"));
        QVERIFY2(meta.status == eng::ProjectStatus::Draft,
                 "canonical ProjectMetadata 默认状态必须为 Draft");
        QVERIFY(meta.id.empty());
        QVERIFY(!static_cast<bool>(meta.id));
    }

    /// 文档聚合必须由 canonical 子结构组成（同一 TU 内共存即证明无第二处定义）。
    void testDocumentComposition()
    {
        eng::ProjectDocument doc;
        doc.metadata.status = eng::ProjectStatus::Frozen;
        doc.model.pages.push_back(eng::ModelPage{});
        doc.assetReferences.push_back(eng::AssetReferenceItem{});
        doc.deploymentProfileRef = eng::DeploymentProfileRef{};

        QVERIFY2(doc.metadata.status == eng::ProjectStatus::Frozen,
                 "canonical ProjectStatus 必须支持 Frozen（遗留族缺此状态）");
        QCOMPARE(doc.model.pages.size(), std::size_t{1});
        QCOMPARE(doc.assetReferences.size(), std::size_t{1});
        QVERIFY(doc.deploymentProfileRef.profileId.empty());
    }

    void testIndustrialObjectInstanceRespectsDefinition()
    {
        eng::ObjectTypeDefinition pump;
        pump.id = eng::generateCanonicalId();
        pump.version = "1.0.0";
        pump.name = "Centrifugal pump";
        eng::ObjectMemberDefinition rated;
        rated.id = eng::generateCanonicalId();
        rated.name = "Rated pressure";
        rated.category = eng::ObjectMemberCategory::Parameter;
        rated.valueType = eng::ObjectValueType::Number;
        rated.configurable = true;
        pump.members.push_back(rated);
        eng::ObjectMemberDefinition measurement;
        measurement.id = eng::generateCanonicalId();
        measurement.name = "Outlet pressure";
        measurement.category = eng::ObjectMemberCategory::Measurement;
        measurement.valueType = eng::ObjectValueType::Number;
        measurement.configurable = false;
        pump.members.push_back(measurement);
        QVERIFY(eng::validateObjectType(pump).empty());

        eng::IndustrialObjectInstance secondPump;
        secondPump.id = eng::generateCanonicalId();
        secondPump.typeRef = {pump.id, pump.version};
        secondPump.name = "Pump 2";
        secondPump.parameterValues.insert({rated.id.value, eng::ObjectScalar{1.6}});
        QVERIFY(eng::validateObjectInstance(pump, secondPump).empty());

        secondPump.parameterValues.insert({measurement.id.value, eng::ObjectScalar{86.5}});
        const auto invalid = eng::validateObjectInstance(pump, secondPump);
        QVERIFY(!invalid.empty());
        QCOMPARE(QString::fromStdString(invalid.front().code),
                 QStringLiteral("override-not-permitted"));
        secondPump.parameterValues.erase(measurement.id.value);

        secondPump.typeRef.version = "latest";
        const auto unresolved = eng::validateObjectInstance(pump, secondPump);
        QVERIFY(!unresolved.empty());
        QCOMPARE(QString::fromStdString(unresolved.front().code),
                 QStringLiteral("unresolved-definition-version"));
    }

    /// 严重度可转字符串（canonical 提供的 toString 契约）。
    void testSeverityToString()
    {
        QCOMPARE(QString::fromUtf8(eng::toString(eng::ValidationSeverity::Blocker).data()),
                 QStringLiteral("blocker"));
        QCOMPARE(QString::fromUtf8(eng::toString(eng::ValidationSeverity::Suggestion).data()),
                 QStringLiteral("suggestion"));
    }
};

QTEST_MAIN(TestEngineeringCanonicalContract)
#include "test_engineering_canonical_contract.moc"
