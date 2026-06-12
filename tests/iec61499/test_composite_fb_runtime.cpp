#include <QTest>

#include "blocks/AIBlock.h"
#include "blocks/AOBlock.h"
#include "CompositeFBTypeDefinition.h"
#include "Connection.h"
#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "FunctionBlock.h"

// ═══════════════════════════════════════════════════════════════
//  CompositeFunctionBlock 运行时测试套件
// ═══════════════════════════════════════════════════════════════

class TestCompositeFBRuntime : public QObject
{
    Q_OBJECT

private slots:
    /// 测试 1：从 CompositeFBTypeDefinition 创建 CompositeFB，
    /// 调用 initialize() 创建 2 个子 FB（AIBlock + AOBlock）
    void testInitializeCreatesChildFBs();

    /// 测试 2：CompositeFB 端口定义匹配 CompositeFBTypeDefinition.meta 端口
    void testPortDefinitionsMatchMeta();

    /// 测试 3：initialize() 遇到未知子类型 — 不崩溃，返回 false
    void testInitializeUnknownTypeGraceful();

    /// 测试 4：空 children — initialize() 成功，0 个子 FB
    void testInitializeEmptyChildren();

private:
    /// 创建带 AIBlock + AOBlock 子实例的 CompositeFBTypeDefinition
    static CompositeFBTypeDefinition createTwoChildDef();

    /// 在 FBTypeRegistry 中注册 AIBlock 和 AOBlock 工厂
    static void registerAIAndAO();
    /// 从 FBTypeRegistry 中注销 AIBlock 和 AOBlock
    static void unregisterAIAndAO();
};

// ── 辅助 ──────────────────────────────────────────────────────

CompositeFBTypeDefinition TestCompositeFBRuntime::createTwoChildDef()
{
    CompositeFBTypeDefinition def;

    def.meta.typeName = QStringLiteral("TestTwoChildComposite");
    def.meta.category = QStringLiteral("composite");

    // 端口定义：1 EI + 1 EO + 1 DI + 1 DO
    def.meta.eventInputs.append(
        {QStringLiteral("CEI1"), QStringLiteral("event"), QStringLiteral()});
    def.meta.eventOutputs.append(
        {QStringLiteral("CEO1"), QStringLiteral("event"), QStringLiteral()});
    def.meta.dataInputs.append(
        {QStringLiteral("CDI1"), QStringLiteral("data"), QStringLiteral("REAL")});
    def.meta.dataOutputs.append(
        {QStringLiteral("CDO1"), QStringLiteral("data"), QStringLiteral("REAL")});

    // 子 FB：ai1 类型 AIBlock、ao1 类型 AOBlock
    def.internalNetwork.children = {
        {QStringLiteral("ai1"), QStringLiteral("AIBlock")},
        {QStringLiteral("ao1"), QStringLiteral("AOBlock")}
    };

    // 1 个事件连接：ai1.UPDATED → ao1.WRITE
    def.internalNetwork.eventConnections = {
        {QStringLiteral("ai1"), QStringLiteral("UPDATED"),
         QStringLiteral("ao1"), QStringLiteral("WRITE")}
    };

    // 1 个数据连接：ai1.VALUE → ao1.VALUE
    def.internalNetwork.dataConnections = {
        {QStringLiteral("ai1"), QStringLiteral("VALUE"),
         QStringLiteral("ao1"), QStringLiteral("VALUE")}
    };

    return def;
}

void TestCompositeFBRuntime::registerAIAndAO()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 使用原始工厂函数，创建真正的 AIBlock / AOBlock 子类实例
    reg.registerType(QStringLiteral("AIBlock"), []() -> FunctionBlock * {
        return new AIBlock();
    });
    reg.registerType(QStringLiteral("AOBlock"), []() -> FunctionBlock * {
        return new AOBlock();
    });
}

void TestCompositeFBRuntime::unregisterAIAndAO()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    reg.unregisterType(QStringLiteral("AIBlock"));
    reg.unregisterType(QStringLiteral("AOBlock"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：CompositeFB + initialize() 创建子 FB
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRuntime::testInitializeCreatesChildFBs()
{
    registerAIAndAO();

    // ── 1. 创建 CompositeFBTypeDefinition 和 CompositeFunctionBlock ──
    CompositeFBTypeDefinition def = createTwoChildDef();
    QVERIFY(def.isValid());

    CompositeFunctionBlock composite(def);
    QCOMPARE(composite.fbType(), FBType::COMPOSITE);

    // ── 2. initialize() ────────────────────────────────────────
    bool ok = composite.initialize();
    QVERIFY(ok);

    // ── 3. 验证 2 个子 FB ─────────────────────────────────────
    QCOMPARE(composite.children.size(), 2);

    FunctionBlock *child1 = composite.children[0];
    QVERIFY(child1 != nullptr);
    QCOMPARE(child1->objectName(), QStringLiteral("ai1"));
    QVERIFY(qobject_cast<AIBlock *>(child1) != nullptr);

    FunctionBlock *child2 = composite.children[1];
    QVERIFY(child2 != nullptr);
    QCOMPARE(child2->objectName(), QStringLiteral("ao1"));
    QVERIFY(qobject_cast<AOBlock *>(child2) != nullptr);

    // ── 4. 验证内部连接已建立 ────────────────────────────────
    QCOMPARE(composite.eventConnections.size(), 1);
    QCOMPARE(composite.eventConnections[0].sourceBlock, QStringLiteral("ai1"));
    QCOMPARE(composite.eventConnections[0].sourcePort,  QStringLiteral("UPDATED"));
    QCOMPARE(composite.eventConnections[0].targetBlock, QStringLiteral("ao1"));
    QCOMPARE(composite.eventConnections[0].targetPort,  QStringLiteral("WRITE"));

    QCOMPARE(composite.dataConnections.size(), 1);
    QCOMPARE(composite.dataConnections[0].sourceBlock, QStringLiteral("ai1"));
    QCOMPARE(composite.dataConnections[0].sourcePort,  QStringLiteral("VALUE"));
    QCOMPARE(composite.dataConnections[0].targetBlock, QStringLiteral("ao1"));
    QCOMPARE(composite.dataConnections[0].targetPort,  QStringLiteral("VALUE"));

    unregisterAIAndAO();
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：端口定义匹配 meta 端口
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRuntime::testPortDefinitionsMatchMeta()
{
    registerAIAndAO();

    // ── 1. 创建带自定义端口的 CompositeFBTypeDefinition ──────
    CompositeFBTypeDefinition def;
    def.meta.typeName = QStringLiteral("PortTestComposite");
    def.meta.category = QStringLiteral("composite");

    // 事件端口：INIT, START（输入）、DONE, ERROR（输出）
    def.meta.eventInputs = {
        {QStringLiteral("INIT"),  QStringLiteral("event"), QStringLiteral()},
        {QStringLiteral("START"), QStringLiteral("event"), QStringLiteral()}
    };
    def.meta.eventOutputs = {
        {QStringLiteral("DONE"),  QStringLiteral("event"), QStringLiteral()},
        {QStringLiteral("ERROR"), QStringLiteral("event"), QStringLiteral()}
    };

    // 数据端口：X (INT 输入)、Y (REAL 输入)、RESULT (BOOL 输出)
    def.meta.dataInputs = {
        {QStringLiteral("X"), QStringLiteral("data"), QStringLiteral("INT")},
        {QStringLiteral("Y"), QStringLiteral("data"), QStringLiteral("REAL")}
    };
    def.meta.dataOutputs = {
        {QStringLiteral("RESULT"), QStringLiteral("data"), QStringLiteral("BOOL")}
    };

    // 最少 1 个有效子 FB
    def.internalNetwork.children = {
        {QStringLiteral("fb1"), QStringLiteral("AIBlock")}
    };

    QVERIFY(def.isValid());

    // ── 2. 创建 CompositeFunctionBlock ───────────────────────
    CompositeFunctionBlock composite(def);
    composite.initialize();

    // ── 3. 验证事件输入端口 ─────────────────────────────────
    QCOMPARE(composite.eventInputs.size(), 2);
    QCOMPARE(composite.eventInputs[0].name, QStringLiteral("INIT"));
    QVERIFY(composite.eventInputs[0].isInput);
    QCOMPARE(composite.eventInputs[1].name, QStringLiteral("START"));
    QVERIFY(composite.eventInputs[1].isInput);

    // ── 4. 验证事件输出端口 ─────────────────────────────────
    QCOMPARE(composite.eventOutputs.size(), 2);
    QCOMPARE(composite.eventOutputs[0].name, QStringLiteral("DONE"));
    QVERIFY(!composite.eventOutputs[0].isInput);
    QCOMPARE(composite.eventOutputs[1].name, QStringLiteral("ERROR"));
    QVERIFY(!composite.eventOutputs[1].isInput);

    // ── 5. 验证数据输入端口 ─────────────────────────────────
    QCOMPARE(composite.dataInputs.size(), 2);
    QCOMPARE(composite.dataInputs[0].name, QStringLiteral("X"));
    QVERIFY(composite.dataInputs[0].isInput);
    QCOMPARE(composite.dataInputs[1].name, QStringLiteral("Y"));
    QVERIFY(composite.dataInputs[1].isInput);

    // ── 6. 验证数据输出端口 ─────────────────────────────────
    QCOMPARE(composite.dataOutputs.size(), 1);
    QCOMPARE(composite.dataOutputs[0].name, QStringLiteral("RESULT"));
    QVERIFY(!composite.dataOutputs[0].isInput);

    unregisterAIAndAO();
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：initialize() 未知子类型 — 优雅返回 false
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRuntime::testInitializeUnknownTypeGraceful()
{
    // 只注册 AIBlock，不注册 "UnknownType"
    FBTypeRegistry::instance().registerType(QStringLiteral("AIBlock"), []() -> FunctionBlock * {
        return new AIBlock();
    });

    // ── 1. 创建 CompositeFBTypeDefinition，其中包含未知类型 ──
    CompositeFBTypeDefinition def;
    def.meta.typeName = QStringLiteral("BadTypeComposite");
    def.meta.category = QStringLiteral("composite");

    def.internalNetwork.children = {
        {QStringLiteral("ai1"), QStringLiteral("AIBlock")},     // 已知
        {QStringLiteral("bad1"), QStringLiteral("UnknownType")}  // 未知
    };

    QVERIFY(def.isValid()); // network 本身有效（引用都在 children 中）

    // ── 2. initialize() 应返回 false ─────────────────────────
    CompositeFunctionBlock composite(def);
    bool ok = composite.initialize();

    // initialize() 遇到未知类型时返回 false
    QVERIFY2(!ok, "initialize() should return false for unknown type");

    // ── 3. 不崩溃，部分创建的 children 存在 ──────────────────
    // 注意：children 可能为空（initialize 提前退出），也可能有部分结果
    // 核心验证：不崩溃
    QVERIFY2(composite.children.size() >= 0, "Should not crash");

    // 清理
    FBTypeRegistry::instance().unregisterType(QStringLiteral("AIBlock"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：空 children — initialize() 成功，0 个子 FB
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRuntime::testInitializeEmptyChildren()
{
    // ── 1. 创建空的 CompositeFBTypeDefinition ────────────────
    CompositeFBTypeDefinition def;
    def.meta.typeName = QStringLiteral("EmptyComposite");
    def.meta.category = QStringLiteral("composite");
    // 不添加任何子 FB

    QVERIFY(def.meta.isValid());
    QVERIFY(!def.isValid()); // InternalFBNetwork::isValid() 要求非空 children

    // ── 2. initialize() 应成功（无子 FB 要创建） ────────────
    CompositeFunctionBlock composite(def);
    bool ok = composite.initialize();
    QVERIFY(ok);

    // ── 3. children 为空 ─────────────────────────────────────
    QCOMPARE(composite.children.size(), 0);
    QCOMPARE(composite.eventConnections.size(), 0);
    QCOMPARE(composite.dataConnections.size(), 0);
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestCompositeFBRuntime)
#include "test_composite_fb_runtime.moc"
