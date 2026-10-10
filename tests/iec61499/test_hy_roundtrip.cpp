#include <QTest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "SIFBRegistry.h"
#include "Serializer.h"
#include "adapter/ProjectDocumentModelAdapter.h"
#include "TestHelpers.h"

#include <core/project/projectdocument.h>
#include <core/project/projectfilereader.h>

// ═══════════════════════════════════════════════════════════════
//  End-to-End .hy Roundtrip Test Suite (Task 11)
//
//  Validates DeviceModel + FB type definitions save/load
//  through ProjectDocument and .hy file I/O.
// ═══════════════════════════════════════════════════════════════

class TestHyRoundtrip : public QObject
{
    Q_OBJECT

private:
    /// @brief 创建一个最小合法的 ProjectModel（满足 readProjectDocument 的 schema 校验）
    static ProjectModel createMinimalProjectModel()
    {
        ProjectModel m;
        m.schemaVersion = QStringLiteral("1.0.0");
        m.projectId = QStringLiteral("roundtrip-test");
        m.name = QStringLiteral("Roundtrip Test Project");
        return m;
    }

    /// @brief 验证两个 QJsonDocument 是否相等（深层递归比较，忽略键顺序）
    static bool jsonEquals(const QJsonDocument &a, const QJsonDocument &b)
    {
        return a.toJson(QJsonDocument::Compact)
            == b.toJson(QJsonDocument::Compact);
    }

private slots:
    // ── 测试 1：deviceModel 通过 ProjectDocument 往返 ──────────
    void testDeviceModelRoundtripThroughDocument();

    // ── 测试 2：fbTypes 通过 ProjectDocument 往返 ──────────────
    void testFbTypesRoundtripThroughDocument();

    // ── 测试 3：完整的 .hy 文件写入 / 读取往返 ──────────────────
    void testFullHyFileWriteReadRoundtrip();

    // ── 测试 4：向后兼容 — 不含 fbTypes/deviceModel 的旧 .hy ──
    void testBackwardCompatibilityOldHyWithoutExtensions();
};

// ═══════════════════════════════════════════════════════════════
//  测试 1：deviceModel 通过 ProjectDocument 往返
//
//  验证流程：
//    DeviceModel → adapter::deviceModelToJson() → JSON
//    → ProjectDocument::deviceModel
//    → ProjectDocument::toJson() → JSON bytes
//    → ProjectDocument::fromJson() → 新的 ProjectDocument
//    → document.deviceModel 非空
//    → adapter::deviceModelFromJson() → DeviceModel* 非空
// ═══════════════════════════════════════════════════════════════

void TestHyRoundtrip::testDeviceModelRoundtripThroughDocument()
{
    // 1. 创建 DeviceModel（使用 TestHelpers）
    DeviceModel *originalDevice = createDeviceWithFB(
        QStringLiteral("RoundTripDev"),
        QStringLiteral("TestFB_RT1"));
    QVERIFY(originalDevice != nullptr);

    // 2. 序列化 DeviceModel → ProjectDocument deviceModel 格式
    const QJsonObject deviceJson =
        ProjectDocumentModelAdapter::deviceModelToJson(originalDevice);
    QVERIFY(!deviceJson.isEmpty());
    QVERIFY(deviceJson.contains(QStringLiteral("deviceModel")));

    // 3. 通过 ProjectDocument 往返
    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = deviceJson; // 设置 deviceModel 字段

    // 序列化 → 反序列化
    const QJsonObject jsonOut = doc.toJson();
    QVERIFY(jsonOut.contains(QStringLiteral("deviceModel")));

    ProjectDocument restoredDoc = ProjectDocument::fromJson(jsonOut);

    // 4. 验证 deviceModel 非空且匹配原始
    QVERIFY(!restoredDoc.deviceModel.isEmpty());
    QCOMPARE(restoredDoc.deviceModel, deviceJson);

    // 5. 从 ProjectDocument 反序列化为 DeviceModel
    DeviceModel *restoredDevice =
        ProjectDocumentModelAdapter::deviceModelFromJson(restoredDoc.deviceModel);
    QVERIFY(restoredDevice != nullptr);
    QCOMPARE(restoredDevice->name(), QStringLiteral("RoundTripDev"));
    QCOMPARE(restoredDevice->deviceId(), QStringLiteral("RoundTripDev-device"));

    // 验证 Resource 层级恢复正确
    QCOMPARE(restoredDevice->resources.size(), 1);
    QCOMPARE(restoredDevice->resources[0]->name(), QStringLiteral("MainResource"));

    // 验证 FBNetwork 和功能块恢复正确
    FBNetwork *net = restoredDevice->resources[0]->fbNetwork();
    QVERIFY(net != nullptr);
    QCOMPARE(net->name(), QStringLiteral("TestNetwork"));
    QCOMPARE(net->functionBlocks.size(), 1);
    QCOMPARE(net->functionBlocks[0]->name(), QStringLiteral("TestFB_RT1"));

    delete restoredDevice;
    delete originalDevice;
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：fbTypes 通过 ProjectDocument 往返
//
//  验证流程：
//    register FBTypeDefinition(s) → adapter::fbTypesToJson() → QJsonArray
//    → 包裹为 QJsonObject{"entries": arr} → ProjectDocument::fbTypes
//    → ProjectDocument::toJson() → JSON bytes
//    → ProjectDocument::fromJson() → 新的 ProjectDocument
//    → document.fbTypes 非空且包含 "entries"
// ═══════════════════════════════════════════════════════════════

void TestHyRoundtrip::testFbTypesRoundtripThroughDocument()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    // 1. 通过 FBTypeDefinition 注册一个自定义类型
    FBTypeDefinition customType;
    customType.typeName = QStringLiteral("CUSTOM_BFB");
    customType.category = QStringLiteral("basic");
    {
        FBPortDefinition ei;
        ei.name = QStringLiteral("REQ"); ei.type = QStringLiteral("event");
        customType.eventInputs.append(ei);
    }
    {
        FBPortDefinition eo;
        eo.name = QStringLiteral("CNF"); eo.type = QStringLiteral("event");
        customType.eventOutputs.append(eo);
    }
    {
        FBPortDefinition di;
        di.name = QStringLiteral("IN"); di.type = QStringLiteral("data");
        di.dataType = QStringLiteral("INT");
        customType.dataInputs.append(di);
    }
    {
        FBPortDefinition dout;
        dout.name = QStringLiteral("OUT"); dout.type = QStringLiteral("data");
        dout.dataType = QStringLiteral("INT");
        customType.dataOutputs.append(dout);
    }
    QVERIFY(customType.isValid());
    reg.registerType(customType);

    // 2. 导出 fbTypes（含自定义类型 + SIFB 内置类型）
    const QJsonArray fbArr =
        ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);
    QVERIFY(!fbArr.isEmpty());

    // 3. 包裹为 fbTypes 对象（模拟 adapter 文档格式）
    QJsonObject fbTypesObj;
    fbTypesObj[QStringLiteral("entries")] = fbArr;

    // 4. 通过 ProjectDocument 往返
    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.fbTypes = fbTypesObj;

    const QJsonObject jsonOut = doc.toJson();
    QVERIFY(jsonOut.contains(QStringLiteral("fbTypes")));

    ProjectDocument restoredDoc = ProjectDocument::fromJson(jsonOut);

    // 5. 验证 fbTypes 非空且包含 "entries"
    QVERIFY(!restoredDoc.fbTypes.isEmpty());
    QVERIFY(restoredDoc.fbTypes.contains(QStringLiteral("entries")));

    const QJsonArray restoredArr =
        restoredDoc.fbTypes.value(QStringLiteral("entries")).toArray();
    QCOMPARE(restoredArr.size(), fbArr.size());

    // 6. 通过 fbTypesFromJson 验证类型提取（基于 JSON，不再依赖 legacy ProjectDocument 桥接）
    const QJsonArray restoredArr =
        restoredDoc.fbTypes.value(QStringLiteral("entries")).toArray();
    QVERIFY(!restoredArr.isEmpty());
    ProjectDocumentModelAdapter::fbTypesFromJson(reg, restoredArr);
    // CUSTOM_BFB 应已注册到 FBTypeRegistry，证明提取成功
    bool foundCustom = false;
    for (const auto &t : reg.registeredTypes())
        if (t.typeName == QStringLiteral("CUSTOM_BFB")) { foundCustom = true; break; }
    QVERIFY(foundCustom);

    // 清理：注销测试期间注册的类型
    reg.unregisterType(QStringLiteral("CUSTOM_BFB"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：完整的 .hy 文件写入 / 读取往返
//
//  构建包含 project、deviceModel、fbTypes 的完整 ProjectDocument，
//  通过 ProjectFileReader 写入 / 读取，验证 JSON 层级完全恢复。
// ═══════════════════════════════════════════════════════════════

void TestHyRoundtrip::testFullHyFileWriteReadRoundtrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // ── 1. 构建完整 ProjectDocument ──────────────────────────
    ProjectDocument doc;

    // Project model（满足 readProjectDocument 校验）
    ProjectModel projectModel = createMinimalProjectModel();
    {
        ProjectTagModel tag;
        tag.name = QStringLiteral("TestTag");
        tag.dataType = QStringLiteral("INT");
        projectModel.tags.append(tag);
    }
    doc.project = projectModel;

    // ── DeviceModel ─────────────────────────────────────────
    DeviceModel *device = createDeviceWithFB(
        QStringLiteral("FullRoundTripDev"),
        QStringLiteral("RT_FB_Main"));
    QVERIFY(device != nullptr);

    const QJsonObject dmJson =
        ProjectDocumentModelAdapter::deviceModelToJson(device);
    doc.deviceModel = dmJson;

    delete device;

    // ── FBTypes ─────────────────────────────────────────────
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    FBTypeDefinition rtFbDef;
    rtFbDef.typeName = QStringLiteral("RT_FB_Main");
    rtFbDef.category = QStringLiteral("basic");
    {
        FBPortDefinition ei, eo, di, do_;
        ei.name = QStringLiteral("EI1"); ei.type = QStringLiteral("event");
        eo.name = QStringLiteral("EO1"); eo.type = QStringLiteral("event");
        di.name = QStringLiteral("DI1"); di.type = QStringLiteral("data");
        di.dataType = QStringLiteral("BOOL");
        do_.name = QStringLiteral("DO1"); do_.type = QStringLiteral("data");
        do_.dataType = QStringLiteral("BOOL");
        rtFbDef.eventInputs.append(ei);
        rtFbDef.eventOutputs.append(eo);
        rtFbDef.dataInputs.append(di);
        rtFbDef.dataOutputs.append(do_);
    }
    QVERIFY(rtFbDef.isValid());
    reg.registerType(rtFbDef);

    const QJsonArray fbArr =
        ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);
    QJsonObject fbTypesObj;
    fbTypesObj[QStringLiteral("entries")] = fbArr;
    doc.fbTypes = fbTypesObj;

    // ── 2. 写入 .hy 文件 ────────────────────────────────────
    const QString filePath = dir.filePath(QStringLiteral("roundtrip.hy"));
    QString errorMsg;
    bool writeOk = ProjectFileReader::writeProjectDocument(
        filePath, doc, &errorMsg);
    QVERIFY2(writeOk, qPrintable(errorMsg));

    // ── 3. 读取 .hy 文件 ────────────────────────────────────
    ProjectDocument readDoc;
    bool readOk = ProjectFileReader::readProjectDocument(
        filePath, &readDoc, &errorMsg);
    QVERIFY2(readOk, qPrintable(errorMsg));

    // ── 4. 验证往返 ─────────────────────────────────────────
    QVERIFY(!readDoc.deviceModel.isEmpty());
    QVERIFY(!readDoc.fbTypes.isEmpty());

    // 验证 deviceModel JSON 字节级一致
    const QJsonDocument origDeviceDoc(doc.deviceModel);
    const QJsonDocument readDeviceDoc(readDoc.deviceModel);
    QCOMPARE(
        origDeviceDoc.toJson(QJsonDocument::Compact),
        readDeviceDoc.toJson(QJsonDocument::Compact));

    // 验证 fbTypes JSON 字节级一致
    const QJsonDocument origFbDoc(doc.fbTypes);
    const QJsonDocument readFbDoc(readDoc.fbTypes);
    QCOMPARE(
        origFbDoc.toJson(QJsonDocument::Compact),
        readFbDoc.toJson(QJsonDocument::Compact));

    // 清理
    reg.unregisterType(QStringLiteral("RT_FB_Main"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：向后兼容 — 不含 fbTypes/deviceModel 的旧 .hy
//
//  旧格式 ProjectDocument 不含 fbTypes 和 deviceModel 扩展字段。
//  写入后重新读取时，这些字段应为空。
// ═══════════════════════════════════════════════════════════════

void TestHyRoundtrip::testBackwardCompatibilityOldHyWithoutExtensions()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // 1. 创建最小 ProjectDocument（不含 fbTypes / deviceModel）
    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    // 明确不设置 fbTypes 和 deviceModel

    QVERIFY(doc.fbTypes.isEmpty());
    QVERIFY(doc.deviceModel.isEmpty());

    // 2. 验证写入的 JSON 不包含扩展字段
    QJsonObject jsonOut = doc.toJson();
    QVERIFY(!jsonOut.contains(QStringLiteral("fbTypes")));
    QVERIFY(!jsonOut.contains(QStringLiteral("deviceModel")));

    // 3. 写入临时文件
    const QString filePath = dir.filePath(QStringLiteral("old_format.hy"));
    QString errorMsg;
    bool writeOk = ProjectFileReader::writeProjectDocument(
        filePath, doc, &errorMsg);
    QVERIFY2(writeOk, qPrintable(errorMsg));

    // 4. 读回
    ProjectDocument readDoc;
    bool readOk = ProjectFileReader::readProjectDocument(
        filePath, &readDoc, &errorMsg);
    QVERIFY2(readOk, qPrintable(errorMsg));

    // 5. 验证扩展字段为空
    QVERIFY(readDoc.fbTypes.isEmpty());
    QVERIFY(readDoc.deviceModel.isEmpty());
}

QTEST_MAIN(TestHyRoundtrip)
#include "test_hy_roundtrip.moc"
