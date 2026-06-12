#include <QTest>

#include "CompositeFBTypeDefinition.h"
#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "FunctionBlock.h"

// ═══════════════════════════════════════════════════════════════
//  Composite FB 类型注册测试套件
// ═══════════════════════════════════════════════════════════════

class TestCompositeFBRegistry : public QObject
{
    Q_OBJECT

private slots:
    /// 测试 1：注册 CompositeFBTypeDefinition "MotorControl" 到 FBTypeRegistry
    void testRegisterCompositeType();

    /// 测试 2：compositeDefinitions() 包含 "MotorControl"
    void testCompositeDefinitionsContains();

    /// 测试 3：通过 registry.create() 创建非空 FunctionBlock*
    void testCreateCompositeType();

    /// 测试 4：dynamic_cast<CompositeFunctionBlock*> 成功
    void testDynamicCastToComposite();

    /// 测试 5：同时注册 Basic + Composite 类型，两者均可创建
    void testBasicAndCompositeCoexist();

    /// 测试 6：compositeDefinitions() 返回正确的 QVector
    void testCompositeDefinitionsVector();

private:
    static constexpr const char *COMPOSITE_TYPE_NAME = "MotorControl";

    /// 创建测试用 CompositeFBTypeDefinition
    static CompositeFBTypeDefinition createMotorControlDef();

    /// 清理注册的类型
    void cleanup();
};

// ── 辅助 ──────────────────────────────────────────────────────

CompositeFBTypeDefinition TestCompositeFBRegistry::createMotorControlDef()
{
    CompositeFBTypeDefinition def;

    def.meta.typeName = QString::fromLatin1(COMPOSITE_TYPE_NAME);
    def.meta.category = QStringLiteral("composite");

    // 事件端口
    def.meta.eventInputs.append(
        {QStringLiteral("START"), QStringLiteral("event"), QStringLiteral()});
    def.meta.eventInputs.append(
        {QStringLiteral("STOP"),  QStringLiteral("event"), QStringLiteral()});
    def.meta.eventOutputs.append(
        {QStringLiteral("RUNNING"), QStringLiteral("event"), QStringLiteral()});
    def.meta.eventOutputs.append(
        {QStringLiteral("STOPPED"), QStringLiteral("event"), QStringLiteral()});

    // 数据端口
    def.meta.dataInputs.append(
        {QStringLiteral("SPEED"), QStringLiteral("data"), QStringLiteral("REAL")});
    def.meta.dataOutputs.append(
        {QStringLiteral("CURRENT_SPEED"), QStringLiteral("data"), QStringLiteral("REAL")});

    // 子 FB 实例
    def.internalNetwork.children = {
        {QStringLiteral("ctrl"), QStringLiteral("PIDBlock")},
        {QStringLiteral("mon"),  QStringLiteral("DIBlock")}
    };

    // 内部连接
    def.internalNetwork.eventConnections = {
        {QStringLiteral("ctrl"), QStringLiteral("RUNNING"),
         QStringLiteral("mon"),  QStringLiteral("UPDATE")}
    };

    return def;
}

void TestCompositeFBRegistry::cleanup()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();
    reg.unregisterType(QString::fromLatin1(COMPOSITE_TYPE_NAME));
    reg.unregisterType(QStringLiteral("TestBasicBlock"));
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：注册 CompositeFBTypeDefinition
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testRegisterCompositeType()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    CompositeFBTypeDefinition def = createMotorControlDef();
    QVERIFY(def.isValid());

    // 注册前：不应存在
    QVERIFY(!reg.contains(QString::fromLatin1(COMPOSITE_TYPE_NAME)));

    // 注册
    reg.registerType(def);

    // 注册后：应存在
    QVERIFY(reg.contains(QString::fromLatin1(COMPOSITE_TYPE_NAME)));

    cleanup();
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：compositeDefinitions() 包含注册的复合类型
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testCompositeDefinitionsContains()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    CompositeFBTypeDefinition def = createMotorControlDef();
    reg.registerType(def);

    // compositeDefinitions() 应包含注册的类型
    QVector<CompositeFBTypeDefinition> composites = reg.compositeDefinitions();

    bool found = false;
    for (const auto &c : composites) {
        if (c.meta.typeName == QString::fromLatin1(COMPOSITE_TYPE_NAME)) {
            found = true;
            // 验证定义完整
            QVERIFY(c == def);
            break;
        }
    }
    QVERIFY2(found, "compositeDefinitions() must contain MotorControl");

    cleanup();
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：通过 registry.create() 创建实例
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testCreateCompositeType()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    CompositeFBTypeDefinition def = createMotorControlDef();
    reg.registerType(def);

    // 创建实例
    FunctionBlock *fb = reg.create(QString::fromLatin1(COMPOSITE_TYPE_NAME));
    QVERIFY2(fb != nullptr,
             qPrintable(QStringLiteral("create('%1') must return non-null")
                            .arg(COMPOSITE_TYPE_NAME)));

    // 验证基本属性（构造函数已设置端口，无需 initialize）
    QCOMPARE(fb->fbType(), FBType::COMPOSITE);

    // 端口来自 meta 定义
    QCOMPARE(fb->eventInputs.size(), 2);
    QCOMPARE(fb->eventInputs[0].name, QStringLiteral("START"));
    QCOMPARE(fb->eventInputs[1].name, QStringLiteral("STOP"));
    QCOMPARE(fb->eventOutputs.size(), 2);
    QCOMPARE(fb->dataInputs.size(), 1);
    QCOMPARE(fb->dataOutputs.size(), 1);

    delete fb;
    cleanup();
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：dynamic_cast<CompositeFunctionBlock*> 成功
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testDynamicCastToComposite()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    CompositeFBTypeDefinition def = createMotorControlDef();
    reg.registerType(def);

    FunctionBlock *fb = reg.create(QString::fromLatin1(COMPOSITE_TYPE_NAME));
    QVERIFY(fb != nullptr);

    // dynamic_cast 应成功
    CompositeFunctionBlock *compositeFb =
        dynamic_cast<CompositeFunctionBlock *>(fb);
    QVERIFY2(compositeFb != nullptr,
             "create(MotorControl) must return CompositeFunctionBlock");

    // 同时验证 qobject_cast 也成功
    CompositeFunctionBlock *qcast =
        qobject_cast<CompositeFunctionBlock *>(fb);
    QVERIFY(qcast != nullptr);

    delete fb;
    cleanup();
}

// ═══════════════════════════════════════════════════════════════
//  测试 5：同时注册 Basic + Composite 类型，两者均可创建
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testBasicAndCompositeCoexist()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // ── 1. 注册 Basic 类型 ────────────────────────────────────
    FBTypeDefinition basicDef;
    basicDef.typeName = QStringLiteral("TestBasicBlock");
    basicDef.category = QStringLiteral("basic");
    basicDef.eventInputs.append(
        {QStringLiteral("EI1"), QStringLiteral("event"), QStringLiteral()});
    basicDef.eventOutputs.append(
        {QStringLiteral("EO1"), QStringLiteral("event"), QStringLiteral()});
    reg.registerType(basicDef);

    // ── 2. 注册 Composite 类型 ───────────────────────────────
    CompositeFBTypeDefinition compositeDef;
    compositeDef.meta.typeName = QString::fromLatin1(COMPOSITE_TYPE_NAME);
    compositeDef.meta.category = QStringLiteral("composite");
    compositeDef.meta.eventInputs.append(
        {QStringLiteral("START"), QStringLiteral("event"), QStringLiteral()});
    compositeDef.internalNetwork.children = {
        {QStringLiteral("fb1"), QStringLiteral("TestBasicBlock")}
    };
    reg.registerType(compositeDef);

    // ── 3. 验证 Basic 可创建 ─────────────────────────────────
    QVERIFY(reg.contains(QStringLiteral("TestBasicBlock")));
    FunctionBlock *basicFb = reg.create(QStringLiteral("TestBasicBlock"));
    QVERIFY(basicFb != nullptr);
    QCOMPARE(basicFb->fbType(), FBType::BASIC);
    QVERIFY(qobject_cast<BasicFunctionBlock *>(basicFb) != nullptr);
    QCOMPARE(basicFb->eventInputs.size(), 1);
    QCOMPARE(basicFb->eventInputs[0].name, QStringLiteral("EI1"));

    // ── 4. 验证 Composite 可创建 ─────────────────────────────
    QVERIFY(reg.contains(QString::fromLatin1(COMPOSITE_TYPE_NAME)));
    FunctionBlock *compositeFb = reg.create(
        QString::fromLatin1(COMPOSITE_TYPE_NAME));
    QVERIFY(compositeFb != nullptr);
    QCOMPARE(compositeFb->fbType(), FBType::COMPOSITE);
    QVERIFY(qobject_cast<CompositeFunctionBlock *>(compositeFb) != nullptr);

    // ── 5. 两者类型不同 ──────────────────────────────────────
    QVERIFY(basicFb != compositeFb);
    QVERIFY(basicFb->fbType() != compositeFb->fbType());

    delete basicFb;
    delete compositeFb;
    cleanup();
}

// ═══════════════════════════════════════════════════════════════
//  测试 6：compositeDefinitions() 返回正确的 QVector
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBRegistry::testCompositeDefinitionsVector()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 注册 2 个复合类型（使用唯一名称避免与之前测试残留冲突）
    const QString tn1 = QStringLiteral("MotorControl_VecTest");
    const QString tn2 = QStringLiteral("SafetyMonitor_VecTest");

    CompositeFBTypeDefinition def1;
    def1.meta.typeName = tn1;
    def1.meta.category = QStringLiteral("composite");
    def1.meta.eventInputs.append(
        {QStringLiteral("START"), QStringLiteral("event"), QStringLiteral()});
    def1.internalNetwork.children = {
        {QStringLiteral("fb1"), QStringLiteral("AIBlock")}
    };
    reg.registerType(def1);

    CompositeFBTypeDefinition def2;
    def2.meta.typeName = tn2;
    def2.meta.category = QStringLiteral("composite");
    def2.meta.eventInputs.append(
        {QStringLiteral("CHECK"), QStringLiteral("event"), QStringLiteral()});
    def2.internalNetwork.children = {
        {QStringLiteral("fb1"), QStringLiteral("DIBlock")}
    };
    reg.registerType(def2);

    // compositeDefinitions() 应包含刚注册的 2 个类型
    QVector<CompositeFBTypeDefinition> composites =
        reg.compositeDefinitions();

    QStringList names;
    for (const auto &c : composites)
        names.append(c.meta.typeName);
    QVERIFY2(names.contains(tn1),
             qPrintable(QStringLiteral("compositeDefinitions must contain '%1'").arg(tn1)));
    QVERIFY2(names.contains(tn2),
             qPrintable(QStringLiteral("compositeDefinitions must contain '%1'").arg(tn2)));

    // 验证定义内容完整
    for (const auto &c : composites) {
        if (c.meta.typeName == tn1) {
            QCOMPARE(c.meta.category, QStringLiteral("composite"));
            QCOMPARE(c.meta.eventInputs.size(), 1);
            QCOMPARE(c.internalNetwork.children.size(), 1);
        }
        if (c.meta.typeName == tn2) {
            QCOMPARE(c.meta.category, QStringLiteral("composite"));
            QCOMPARE(c.meta.eventInputs.size(), 1);
            QCOMPARE(c.internalNetwork.children.size(), 1);
        }
    }

    reg.unregisterType(tn1);
    reg.unregisterType(tn2);
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestCompositeFBRegistry)
#include "test_composite_fb_registry.moc"
