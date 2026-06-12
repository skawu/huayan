#include <QTest>
#include <QJsonArray>
#include <QJsonObject>

#include "CompositeFBTypeDefinition.h"
#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "FunctionBlock.h"
#include "SIFBRegistry.h"
#include "adapter/ProjectDocumentModelAdapter.h"

// ═══════════════════════════════════════════════════════════════
//  Composite FB Adapter 测试套件
// ═══════════════════════════════════════════════════════════════

class TestCompositeFBAdapter : public QObject
{
    Q_OBJECT

private slots:
    /// 测试 1：fbTypesToJson 包含 Basic + Composite 类型
    void testFbTypesToJsonIncludesBoth();

    /// 测试 2：fbTypesFromJson → 恢复 Basic + Composite 类型
    void testFbTypesFromJsonRestoresBoth();

    /// 测试 3：验证从恢复的注册表可创建 Composite 类型
    void testCreateFromRestoredComposite();

private:
    static constexpr const char *TEST_BASIC_TYPE   = "TestBasicAdapter";
    static constexpr const char *TEST_COMPOSITE_TYPE = "MotorControlAdapter";

    /// 创建测试用 Basic FBTypeDefinition
    static FBTypeDefinition createTestBasicDef();

    /// 创建测试用 CompositeFBTypeDefinition
    static CompositeFBTypeDefinition createTestCompositeDef();
};

// ── 辅助 ──────────────────────────────────────────────────────

FBTypeDefinition TestCompositeFBAdapter::createTestBasicDef()
{
    FBTypeDefinition def;
    def.typeName = QString::fromLatin1(TEST_BASIC_TYPE);
    def.category = QStringLiteral("basic");

    FBPortDefinition ei;
    ei.name = QStringLiteral("EI1");
    ei.type = QStringLiteral("event");
    def.eventInputs.append(ei);

    FBPortDefinition eo;
    eo.name = QStringLiteral("EO1");
    eo.type = QStringLiteral("event");
    def.eventOutputs.append(eo);

    FBPortDefinition di;
    di.name = QStringLiteral("DI1");
    di.type = QStringLiteral("data");
    di.dataType = QStringLiteral("BOOL");
    def.dataInputs.append(di);

    FBPortDefinition dout;
    dout.name = QStringLiteral("DO1");
    dout.type = QStringLiteral("data");
    dout.dataType = QStringLiteral("BOOL");
    def.dataOutputs.append(dout);

    return def;
}

CompositeFBTypeDefinition TestCompositeFBAdapter::createTestCompositeDef()
{
    CompositeFBTypeDefinition def;

    def.meta.typeName = QString::fromLatin1(TEST_COMPOSITE_TYPE);
    def.meta.category = QStringLiteral("composite");

    def.meta.eventInputs.append(
        {QStringLiteral("START"), QStringLiteral("event"), QStringLiteral()});
    def.meta.eventInputs.append(
        {QStringLiteral("STOP"),  QStringLiteral("event"), QStringLiteral()});
    def.meta.eventOutputs.append(
        {QStringLiteral("DONE"),  QStringLiteral("event"), QStringLiteral()});
    def.meta.eventOutputs.append(
        {QStringLiteral("ERROR"), QStringLiteral("event"), QStringLiteral()});

    def.meta.dataInputs.append(
        {QStringLiteral("SETPOINT"), QStringLiteral("data"), QStringLiteral("REAL")});
    def.meta.dataOutputs.append(
        {QStringLiteral("OUTPUT"),   QStringLiteral("data"), QStringLiteral("REAL")});

    def.internalNetwork.children = {
        {QStringLiteral("ai1"), QStringLiteral("AIBlock")},
        {QStringLiteral("ao1"), QStringLiteral("AOBlock")}
    };

    def.internalNetwork.eventConnections = {
        {QStringLiteral("ai1"), QStringLiteral("UPDATED"),
         QStringLiteral("ao1"), QStringLiteral("WRITE")}
    };

    def.internalNetwork.dataConnections = {
        {QStringLiteral("ai1"), QStringLiteral("VALUE"),
         QStringLiteral("ao1"), QStringLiteral("VALUE")}
    };

    return def;
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：fbTypesToJson 包含 Basic + Composite 类型
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBAdapter::testFbTypesToJsonIncludesBoth()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    // ── 1. 注册 Basic + Composite 类型 ────────────────────────
    reg.registerType(createTestBasicDef());

    CompositeFBTypeDefinition compositeDef = createTestCompositeDef();
    reg.registerType(compositeDef);

    // ── 2. fbTypesToJson ──────────────────────────────────────
    QJsonArray arr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);
    QVERIFY(!arr.isEmpty());

    // ── 3. 收集类型名、跟踪 Composite 条目是否有 internalNetwork ─
    QStringList typeNames;
    bool foundCompositeWithNetwork = false;
    for (const auto &v : arr) {
        const QJsonObject obj = v.toObject();
        const QString name = obj.value(QStringLiteral("typeName")).toString();
        if (!typeNames.contains(name))
            typeNames.append(name);
        if (name == QString::fromLatin1(TEST_COMPOSITE_TYPE)
            && obj.contains(QStringLiteral("internalNetwork"))) {
            foundCompositeWithNetwork = true;
        }
    }

    // ── 4. 验证包含 Basic 类型 ───────────────────────────────
    QVERIFY2(typeNames.contains(QString::fromLatin1(TEST_BASIC_TYPE)),
             qPrintable(QStringLiteral("fbTypesToJson must contain '%1'")
                            .arg(TEST_BASIC_TYPE)));

    // ── 5. 验证包含 Composite 类型 ───────────────────────────
    QVERIFY2(typeNames.contains(QString::fromLatin1(TEST_COMPOSITE_TYPE)),
             qPrintable(QStringLiteral("fbTypesToJson must contain '%1'")
                            .arg(TEST_COMPOSITE_TYPE)));

    // ── 6. 验证至少有一个 Composite 条目有 internalNetwork 字段
    QVERIFY2(foundCompositeWithNetwork,
             "fbTypesToJson composite entry must have internalNetwork field");

    // ── 7. 验证 SIFB builtIn 类型也包含在输出中 ──────────────
    QVERIFY(typeNames.contains(QStringLiteral("AIBlock")));

    // 清理
    reg.unregisterType(QString::fromLatin1(TEST_BASIC_TYPE));
    reg.unregisterType(QString::fromLatin1(TEST_COMPOSITE_TYPE));
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：fbTypesFromJson → 恢复 Basic + Composite 类型
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBAdapter::testFbTypesFromJsonRestoresBoth()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    // ── 1. 注册类型并导出 JSON ────────────────────────────────
    reg.registerType(createTestBasicDef());
    reg.registerType(createTestCompositeDef());

    QJsonArray exportedArr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);
    QVERIFY(!exportedArr.isEmpty());

    // ── 2. 注销已注册的类型 ──────────────────────────────────
    QVERIFY(reg.unregisterType(QString::fromLatin1(TEST_BASIC_TYPE)));
    QVERIFY(reg.unregisterType(QString::fromLatin1(TEST_COMPOSITE_TYPE)));
    QVERIFY(!reg.contains(QString::fromLatin1(TEST_BASIC_TYPE)));
    QVERIFY(!reg.contains(QString::fromLatin1(TEST_COMPOSITE_TYPE)));

    // ── 3. 从 JSON 恢复 ──────────────────────────────────────
    ProjectDocumentModelAdapter::fbTypesFromJson(reg, exportedArr);

    // ── 4. 验证 Basic 类型已恢复 ─────────────────────────────
    QVERIFY2(reg.contains(QString::fromLatin1(TEST_BASIC_TYPE)),
             "Basic type should be restored from JSON");

    FunctionBlock *basicFb = reg.create(QString::fromLatin1(TEST_BASIC_TYPE));
    QVERIFY(basicFb != nullptr);
    QCOMPARE(basicFb->fbType(), FBType::BASIC);
    QCOMPARE(basicFb->eventInputs.size(), 1);
    QCOMPARE(basicFb->eventInputs[0].name, QStringLiteral("EI1"));
    delete basicFb;

    // ── 5. 验证 Composite 类型已恢复 ─────────────────────────
    QVERIFY2(reg.contains(QString::fromLatin1(TEST_COMPOSITE_TYPE)),
             "Composite type should be restored from JSON");

    FunctionBlock *compositeFb = reg.create(
        QString::fromLatin1(TEST_COMPOSITE_TYPE));
    QVERIFY(compositeFb != nullptr);
    QCOMPARE(compositeFb->fbType(), FBType::COMPOSITE);

    // 验证端口也已恢复
    QCOMPARE(compositeFb->eventInputs.size(), 2);
    QCOMPARE(compositeFb->eventOutputs.size(), 2);
    QCOMPARE(compositeFb->dataInputs.size(), 1);
    QCOMPARE(compositeFb->dataOutputs.size(), 1);
    delete compositeFb;

    // 清理
    reg.unregisterType(QString::fromLatin1(TEST_BASIC_TYPE));
    reg.unregisterType(QString::fromLatin1(TEST_COMPOSITE_TYPE));
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：从恢复的注册表可创建 Composite 类型
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBAdapter::testCreateFromRestoredComposite()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    const SIFBRegistry &sifbReg = SIFBRegistry::instance();

    // ── 1. 注册复合类型并导出 ─────────────────────────────────
    reg.registerType(createTestCompositeDef());

    QJsonArray exportedArr = ProjectDocumentModelAdapter::fbTypesToJson(reg, sifbReg);
    QVERIFY(!exportedArr.isEmpty());

    reg.unregisterType(QString::fromLatin1(TEST_COMPOSITE_TYPE));
    QVERIFY(!reg.contains(QString::fromLatin1(TEST_COMPOSITE_TYPE)));

    // ── 2. fbTypesFromJson 恢复 ──────────────────────────────
    ProjectDocumentModelAdapter::fbTypesFromJson(reg, exportedArr);
    QVERIFY(reg.contains(QString::fromLatin1(TEST_COMPOSITE_TYPE)));

    // ── 3. 创建 CompositeFunctionBlock 并验证 ────────────────
    FunctionBlock *fb = reg.create(QString::fromLatin1(TEST_COMPOSITE_TYPE));
    QVERIFY(fb != nullptr);
    QCOMPARE(fb->fbType(), FBType::COMPOSITE);

    // ── 4. dynamic_cast 验证 ─────────────────────────────────
    CompositeFunctionBlock *compositeFb =
        dynamic_cast<CompositeFunctionBlock *>(fb);
    QVERIFY2(compositeFb != nullptr,
             "Restored composite type must produce CompositeFunctionBlock");

    // ── 5. 验证端口 ──────────────────────────────────────────
    QCOMPARE(compositeFb->eventInputs.size(), 2);
    QCOMPARE(compositeFb->eventInputs[0].name, QStringLiteral("START"));
    QCOMPARE(compositeFb->eventInputs[1].name, QStringLiteral("STOP"));
    QCOMPARE(compositeFb->eventOutputs.size(), 2);
    QCOMPARE(compositeFb->dataInputs.size(), 1);
    QCOMPARE(compositeFb->dataOutputs.size(), 1);

    delete fb;

    // 清理
    reg.unregisterType(QString::fromLatin1(TEST_COMPOSITE_TYPE));
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestCompositeFBAdapter)
#include "test_composite_fb_adapter.moc"
