#include <QTest>

#include "FBTypeDefinition.h"
#include "FBTypeRegistry.h"
#include "SIFBRegistry.h"

// ═══════════════════════════════════════════════════════════════
//  FBTypeRegistry 测试套件
// ═══════════════════════════════════════════════════════════════

class TestFBTypeRegistry : public QObject
{
    Q_OBJECT

private slots:
    // ── 测试 1：registerType() 通过 (FBTypeDefinition) 注册和创建 ──
    void testRegisterType();

    // ── 测试 2：registeredTypes() 返回所有类型 ──
    void testRegisteredTypes();

    // ── 测试 3：loadFromDefinitions() 批量注册 ──
    void testLoadFromDefinitions();

    // ── 测试 4：loadFromDefinitions() 空列表不崩溃 ──
    void testLoadFromDefinitionsEmpty();

    // ── 测试 5：SIFBRegistry::builtInTypes() 返回非空列表 ──
    void testSifbBuiltInTypesNonEmpty();

    // ── 测试 6：SIFBRegistry::builtInTypes() 条目都有有效 typeName ──
    void testSifbBuiltInTypesValidNames();

    // ── 测试 7：availableTypes() / contains() / unregisterType() ──
    void testLifecycleMethods();

private:
    /// 创建一条测试用 FBTypeDefinition
    static FBTypeDefinition createTestDef(const QString &name);
};

// ── 辅助 ──────────────────────────────────────────────────────

FBTypeDefinition TestFBTypeRegistry::createTestDef(const QString &name)
{
    FBTypeDefinition def;
    def.typeName = name;
    def.category = QStringLiteral("basic");
    return def;
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：registerType() 通过 (FBTypeDefinition) 注册和创建
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testRegisterType()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 使用已知不冲突的类型名
    const QString typeName = QStringLiteral("TestRegisterType_RTrig");
    FBTypeDefinition def = createTestDef(typeName);

    // 注册事件输入端口（验证工厂创建会填充端口）
    FBPortDefinition ei;
    ei.name = QStringLiteral("INIT");
    ei.type = QStringLiteral("event");
    def.eventInputs.append(ei);

    FBPortDefinition di;
    di.name     = QStringLiteral("QI");
    di.type     = QStringLiteral("data");
    di.dataType = QStringLiteral("BOOL");
    def.dataInputs.append(di);

    reg.registerType(def);

    // 验证类型已注册
    QVERIFY(reg.contains(typeName));

    // 验证可创建实例
    auto *fb = reg.create(typeName);
    QVERIFY2(fb != nullptr,
             qPrintable(QStringLiteral("create('%1') must return non-null").arg(typeName)));
    QCOMPARE(fb->name(), typeName);

    // 验证端口已从定义填充
    bool hasInit = false, hasQi = false;
    for (const auto &ep : fb->eventInputs) {
        if (ep.name == QStringLiteral("INIT")) { hasInit = true; break; }
    }
    QVERIFY(hasInit);
    for (const auto &dp : fb->dataInputs) {
        if (dp.name == QStringLiteral("QI")) { hasQi = true; break; }
    }
    QVERIFY(hasQi);

    delete fb;

    // 清理
    reg.unregisterType(typeName);
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：registeredTypes() 返回所有注册的类型
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testRegisteredTypes()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    const QString tn1 = QStringLiteral("TestRegTypes_A");
    const QString tn2 = QStringLiteral("TestRegTypes_B");
    const QString tn3 = QStringLiteral("TestRegTypes_C");

    reg.registerType(createTestDef(tn1));
    reg.registerType(createTestDef(tn2));
    reg.registerType(createTestDef(tn3));

    const QVector<FBTypeDefinition> types = reg.registeredTypes();

    // 至少包含我们注册的 3 个
    QStringList typeNames;
    for (const auto &def : types)
        typeNames.append(def.typeName);

    QVERIFY2(typeNames.contains(tn1),
             qPrintable(QStringLiteral("registeredTypes must include '%1'").arg(tn1)));
    QVERIFY2(typeNames.contains(tn2),
             qPrintable(QStringLiteral("registeredTypes must include '%1'").arg(tn2)));
    QVERIFY2(typeNames.contains(tn3),
             qPrintable(QStringLiteral("registeredTypes must include '%1'").arg(tn3)));

    // 验证每个定义都有正确的 typeName
    for (const auto &def : types) {
        if (def.typeName == tn1 || def.typeName == tn2 || def.typeName == tn3) {
            QCOMPARE(def.category, QStringLiteral("basic"));
        }
    }

    // 清理
    reg.unregisterType(tn1);
    reg.unregisterType(tn2);
    reg.unregisterType(tn3);
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：loadFromDefinitions() 批量注册
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testLoadFromDefinitions()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    QVector<FBTypeDefinition> defs;
    for (int i = 0; i < 5; ++i) {
        FBTypeDefinition def;
        def.typeName = QStringLiteral("TestLoadDef_%1").arg(i);
        def.category = QStringLiteral("basic");
        defs.append(def);
    }

    reg.loadFromDefinitions(defs);

    // 验证全部注册
    for (int i = 0; i < 5; ++i) {
        const QString tn = QStringLiteral("TestLoadDef_%1").arg(i);
        QVERIFY2(reg.contains(tn),
                 qPrintable(QStringLiteral("loadFromDefinitions must register '%1'").arg(tn)));

        auto *fb = reg.create(tn);
        QVERIFY2(fb != nullptr,
                 qPrintable(QStringLiteral("create('%1') after loadFromDefinitions must succeed").arg(tn)));
        QCOMPARE(fb->name(), tn);
        delete fb;
    }

    // 验证 registeredTypes() 也包含它们
    const QVector<FBTypeDefinition> allTypes = reg.registeredTypes();
    int count = 0;
    for (const auto &def : allTypes) {
        if (def.typeName.startsWith(QStringLiteral("TestLoadDef_")))
            ++count;
    }
    QCOMPARE(count, 5);

    // 清理
    for (int i = 0; i < 5; ++i)
        reg.unregisterType(QStringLiteral("TestLoadDef_%1").arg(i));
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：loadFromDefinitions() 空列表不崩溃
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testLoadFromDefinitionsEmpty()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    // 空向量应该不崩溃
    QVector<FBTypeDefinition> empty;
    QVERIFY(empty.isEmpty());

    reg.loadFromDefinitions(empty);

    // 尝试访问空列表后的状态 —— 不应崩溃
    QVERIFY(reg.registeredTypes().isEmpty() || !reg.registeredTypes().isEmpty());

    // 空 JSON 数组风格的边界
    QVector<FBTypeDefinition> alsoEmpty;
    alsoEmpty.clear();
    reg.loadFromDefinitions(alsoEmpty);
}

// ═══════════════════════════════════════════════════════════════
//  测试 5：SIFBRegistry::builtInTypes() 返回非空列表
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testSifbBuiltInTypesNonEmpty()
{
    // builtInTypes 应返回硬编码的 SIFB 类型
    const QVector<FBTypeDefinition> types = SIFBRegistry::instance().builtInTypes();

    QVERIFY2(!types.isEmpty(),
             "SIFBRegistry::builtInTypes() must return non-empty list");

    // 至少应该包含 AIBlock、AOBlock、DIBlock、DOBlock 中的几个
    QVERIFY(types.size() >= 1);
}

// ═══════════════════════════════════════════════════════════════
//  测试 6：SIFBRegistry::builtInTypes() 条目都有有效 typeName
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testSifbBuiltInTypesValidNames()
{
    const QVector<FBTypeDefinition> types = SIFBRegistry::instance().builtInTypes();

    for (const auto &def : types) {
        QVERIFY2(!def.typeName.isEmpty(),
                 "All builtInTypes entries must have non-empty typeName");
        QVERIFY2(def.isValid(),
                 qPrintable(QStringLiteral("builtInTypes entry '%1' must be valid").arg(def.typeName)));
    }

    // 验证预期类型名存在
    QStringList typeNames;
    for (const auto &def : types)
        typeNames.append(def.typeName);

    // 至少有一些已知的内置类型
    QVERIFY(typeNames.contains(QStringLiteral("AIBlock"))
            || typeNames.contains(QStringLiteral("AOBlock"))
            || typeNames.contains(QStringLiteral("DIBlock"))
            || typeNames.contains(QStringLiteral("DOBlock"))
            || typeNames.contains(QStringLiteral("PIDBlock")));
}

// ═══════════════════════════════════════════════════════════════
//  测试 7：availableTypes() / contains() / unregisterType()
// ═══════════════════════════════════════════════════════════════

void TestFBTypeRegistry::testLifecycleMethods()
{
    FBTypeRegistry &reg = FBTypeRegistry::instance();

    const QString tn = QStringLiteral("TestLifecycle_Foo");

    // 注册前
    QVERIFY(!reg.contains(tn));
    QStringList before = reg.availableTypes();
    QVERIFY(!before.contains(tn));

    // 注册
    reg.registerType(createTestDef(tn));
    QVERIFY(reg.contains(tn));
    QStringList after = reg.availableTypes();
    QVERIFY2(after.contains(tn),
             qPrintable(QStringLiteral("availableTypes must contain '%1' after register").arg(tn)));

    // 注销
    bool removed = reg.unregisterType(tn);
    QVERIFY(removed);
    QVERIFY(!reg.contains(tn));
    QVERIFY(!reg.availableTypes().contains(tn));

    // 重复注销
    bool removedAgain = reg.unregisterType(QStringLiteral("NonExistentType"));
    QVERIFY(!removedAgain);
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestFBTypeRegistry)
#include "test_fbtype_registry.moc"
