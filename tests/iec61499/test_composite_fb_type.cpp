#include <QTest>
#include <QJsonDocument>

#include "CompositeFBTypeDefinition.h"
#include "Connection.h"
#include "FBTypeDefinition.h"

// ═══════════════════════════════════════════════════════════════
//  CompositeFBTypeDefinition 测试套件
// ═══════════════════════════════════════════════════════════════

class TestCompositeFBType : public QObject
{
    Q_OBJECT

private slots:
    /// 测试 1：InternalFBNetwork 创建含 2 个子 FB、1 个事件连接、1 个数据连接
    /// — toJson/fromJson 往返、operator==、isValid()
    void testInternalFBNetworkRoundtrip();

    /// 测试 2：CompositeFBTypeDefinition 含 meta FBTypeDefinition + InternalFBNetwork
    /// — toJson 同时包含标准字段和 internalNetwork、fromJson 往返
    void testCompositeFBTypeDefinitionRoundtrip();

    /// 测试 3：无效 CompositeFBTypeDefinition（空 typeName）— isValid() 返回 false
    void testInvalidEmptyTypeName();

    /// 测试 4：无效连接引用不存在的子实例 — isValid() 返回 false
    void testInvalidConnectionMissingChild();

    /// 测试 5：JSON 向后兼容：序列化 + 反序列化产生相等结果（operator==）
    void testJsonBackwardCompatibility();

private:
    /// 创建带 AIBlock + AOBlock 子实例的 InternalFBNetwork
    static InternalFBNetwork createTestNetwork();

    /// 创建带 AUTO_CATEGORY 复合块的 CompositeFBTypeDefinition
    static CompositeFBTypeDefinition createTestCompositeDef();
};

// ── 辅助 ──────────────────────────────────────────────────────

InternalFBNetwork TestCompositeFBType::createTestNetwork()
{
    InternalFBNetwork net;

    FBChildInstance ai;
    ai.instanceName = QStringLiteral("ai1");
    ai.typeName     = QStringLiteral("AIBlock");

    FBChildInstance ao;
    ao.instanceName = QStringLiteral("ao1");
    ao.typeName     = QStringLiteral("AOBlock");

    net.children = { ai, ao };

    EventConnection ec;
    ec.sourceBlock = QStringLiteral("ai1");
    ec.sourcePort  = QStringLiteral("UPDATED");
    ec.targetBlock = QStringLiteral("ao1");
    ec.targetPort  = QStringLiteral("WRITE");
    net.eventConnections = { ec };

    DataConnection dc;
    dc.sourceBlock = QStringLiteral("ai1");
    dc.sourcePort  = QStringLiteral("VALUE");
    dc.targetBlock = QStringLiteral("ao1");
    dc.targetPort  = QStringLiteral("VALUE");
    net.dataConnections = { dc };

    return net;
}

CompositeFBTypeDefinition TestCompositeFBType::createTestCompositeDef()
{
    CompositeFBTypeDefinition def;

    // 构造 meta 类型定义
    def.meta.typeName = QStringLiteral("TestComposite");
    def.meta.category = QStringLiteral("composite");

    FBPortDefinition ei;
    ei.name = QStringLiteral("EI1");
    ei.type = QStringLiteral("event");
    def.meta.eventInputs.append(ei);

    FBPortDefinition eo;
    eo.name = QStringLiteral("EO1");
    eo.type = QStringLiteral("event");
    def.meta.eventOutputs.append(eo);

    FBPortDefinition di;
    di.name = QStringLiteral("DI1");
    di.type = QStringLiteral("data");
    di.dataType = QStringLiteral("REAL");
    def.meta.dataInputs.append(di);

    FBPortDefinition dout;
    dout.name = QStringLiteral("DO1");
    dout.type = QStringLiteral("data");
    dout.dataType = QStringLiteral("REAL");
    def.meta.dataOutputs.append(dout);

    def.internalNetwork = createTestNetwork();

    return def;
}

// ═══════════════════════════════════════════════════════════════
//  测试 1：InternalFBNetwork 创建 + 往返
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBType::testInternalFBNetworkRoundtrip()
{
    // ── 1. 创建包含 2 FB + 1 事件连接 + 1 数据连接的网络 ──
    InternalFBNetwork net = createTestNetwork();

    QCOMPARE(net.children.size(), 2);
    QCOMPARE(net.children[0].instanceName, QStringLiteral("ai1"));
    QCOMPARE(net.children[0].typeName, QStringLiteral("AIBlock"));
    QCOMPARE(net.children[1].instanceName, QStringLiteral("ao1"));
    QCOMPARE(net.children[1].typeName, QStringLiteral("AOBlock"));

    QCOMPARE(net.eventConnections.size(), 1);
    QCOMPARE(net.eventConnections[0].sourceBlock, QStringLiteral("ai1"));
    QCOMPARE(net.eventConnections[0].sourcePort, QStringLiteral("UPDATED"));
    QCOMPARE(net.eventConnections[0].targetBlock, QStringLiteral("ao1"));
    QCOMPARE(net.eventConnections[0].targetPort, QStringLiteral("WRITE"));

    QCOMPARE(net.dataConnections.size(), 1);
    QCOMPARE(net.dataConnections[0].sourceBlock, QStringLiteral("ai1"));
    QCOMPARE(net.dataConnections[0].sourcePort, QStringLiteral("VALUE"));
    QCOMPARE(net.dataConnections[0].targetBlock, QStringLiteral("ao1"));
    QCOMPARE(net.dataConnections[0].targetPort, QStringLiteral("VALUE"));

    // ── 2. isValid() ─────────────────────────────────────────
    QVERIFY(net.isValid());

    // ── 3. toJson → fromJson 往返 ───────────────────────────
    QJsonObject json = net.toJson();
    InternalFBNetwork restored = InternalFBNetwork::fromJson(json);

    // 验证往返后结构一致
    QVERIFY(net == restored);
    QCOMPARE(restored.children.size(), 2);
    QCOMPARE(restored.eventConnections.size(), 1);
    QCOMPARE(restored.dataConnections.size(), 1);
    QVERIFY(restored.isValid());

    // ── 4. operator== 自反性 ─────────────────────────────────
    QVERIFY(net == net);
    QVERIFY(restored == restored);

    // ── 5. operator== 与不相等网络 ──────────────────────────
    InternalFBNetwork net2;
    net2.children = { net.children[0] }; // 只有 1 个 child
    QVERIFY(!(net == net2));
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：CompositeFBTypeDefinition 创建 + 往返
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBType::testCompositeFBTypeDefinitionRoundtrip()
{
    // ── 1. 创建 CompositeFBTypeDefinition ────────────────────
    CompositeFBTypeDefinition def = createTestCompositeDef();
    QVERIFY(def.isValid());

    // ── 2. toJson 包含标准字段 + internalNetwork ─────────────
    QJsonObject json = def.toJson();
    QVERIFY(json.contains(QStringLiteral("typeName")));
    QCOMPARE(json.value(QStringLiteral("typeName")).toString(),
             QStringLiteral("TestComposite"));
    QVERIFY(json.contains(QStringLiteral("category")));
    QCOMPARE(json.value(QStringLiteral("category")).toString(),
             QStringLiteral("composite"));
    QVERIFY(json.contains(QStringLiteral("eventInputs")));
    QVERIFY(json.contains(QStringLiteral("dataInputs")));
    QVERIFY(json.contains(QStringLiteral("eventOutputs")));
    QVERIFY(json.contains(QStringLiteral("dataOutputs")));

    // 验证 internalNetwork 键存在且有效
    QVERIFY(json.contains(QStringLiteral("internalNetwork")));
    QJsonObject netJson = json.value(QStringLiteral("internalNetwork")).toObject();
    QVERIFY(netJson.contains(QStringLiteral("children")));
    QVERIFY(netJson.contains(QStringLiteral("eventConnections")));
    QVERIFY(netJson.contains(QStringLiteral("dataConnections")));

    // ── 3. fromJson 往返 ─────────────────────────────────────
    CompositeFBTypeDefinition restored = CompositeFBTypeDefinition::fromJson(json);
    QVERIFY(restored.isValid());
    QVERIFY(def == restored);
    QCOMPARE(restored.meta.typeName, QStringLiteral("TestComposite"));
    QCOMPARE(restored.meta.category, QStringLiteral("composite"));
    QCOMPARE(restored.internalNetwork.children.size(), 2);
    QCOMPARE(restored.internalNetwork.eventConnections.size(), 1);
    QCOMPARE(restored.internalNetwork.dataConnections.size(), 1);

    // ── 4. operator== 自反性 ─────────────────────────────────
    QVERIFY(def == def);
    QVERIFY(restored == restored);
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：无效 CompositeFBTypeDefinition（空 typeName）
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBType::testInvalidEmptyTypeName()
{
    // ── 1. meta.typeName 为空 ────────────────────────────────
    CompositeFBTypeDefinition def;
    def.meta.typeName = QString(); // 空 typeName
    def.meta.category = QStringLiteral("composite");
    def.internalNetwork = createTestNetwork();

    QVERIFY(!def.isValid());

    // ── 2. 空 typeName 但 valid network — 仍然无效 ────────────
    QVERIFY(def.internalNetwork.isValid());
    QVERIFY(!def.meta.isValid());
    QVERIFY(!def.isValid());

    // ── 3. 空白 typeName ─────────────────────────────────────
    CompositeFBTypeDefinition def2;
    def2.meta.typeName = QStringLiteral("   "); // 只有空白
    def2.meta.category = QStringLiteral("composite");
    def2.internalNetwork = createTestNetwork();
    // FBTypeDefinition::isValid 只检查 isEmpty()，空格不算空
    // 因此会返回 true（合法行为）
    QCOMPARE(def2.meta.isValid(), !def2.meta.typeName.isEmpty());
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：无效连接引用不存在的子实例
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBType::testInvalidConnectionMissingChild()
{
    // ── 1. 事件连接引用不存在的子 FB ──────────────────────────
    InternalFBNetwork net;
    FBChildInstance c1;
    c1.instanceName = QStringLiteral("fb1");
    c1.typeName     = QStringLiteral("AIBlock");
    net.children = { c1 };

    // 连接引用不存在的 "ghost" 实例
    EventConnection ec;
    ec.sourceBlock = QStringLiteral("fb1");
    ec.sourcePort  = QStringLiteral("UPDATED");
    ec.targetBlock = QStringLiteral("ghost"); // 不存在
    ec.targetPort  = QStringLiteral("EI1");
    net.eventConnections = { ec };

    QVERIFY(!net.isValid());

    // ── 2. 数据连接引用不存在的源子 FB ───────────────────────
    InternalFBNetwork net2;
    net2.children = { c1 };

    DataConnection dc;
    dc.sourceBlock = QStringLiteral("missing"); // 不存在
    dc.sourcePort  = QStringLiteral("VALUE");
    dc.targetBlock = QStringLiteral("fb1");
    dc.targetPort  = QStringLiteral("DI1");
    net2.dataConnections = { dc };

    QVERIFY(!net2.isValid());

    // ── 3. CompositeFBTypeDefinition 继承 invalid network ────
    CompositeFBTypeDefinition def;
    def.meta.typeName = QStringLiteral("BadComposite");
    def.meta.category = QStringLiteral("composite");
    def.internalNetwork = net; // network 无效
    QVERIFY(!def.isValid());

    // meta 本身有效，但 internalNetwork 无效
    QVERIFY(def.meta.isValid());
    QVERIFY(!def.internalNetwork.isValid());
    QVERIFY(!def.isValid());
}

// ═══════════════════════════════════════════════════════════════
//  测试 5：JSON 向后兼容 — 序列化 + 反序列化 → operator==
// ═══════════════════════════════════════════════════════════════

void TestCompositeFBType::testJsonBackwardCompatibility()
{
    // ── 1. 创建并序列化 ──────────────────────────────────────
    CompositeFBTypeDefinition original = createTestCompositeDef();
    QJsonObject json = original.toJson();

    // ── 2. 反序列化 ──────────────────────────────────────────
    CompositeFBTypeDefinition restored =
        CompositeFBTypeDefinition::fromJson(json);

    // ── 3. operator== 验证完整相等 ──────────────────────────
    QVERIFY(original == restored);

    // ── 4. 再次序列化 + 再次反序列化 ────────────────────────
    QJsonObject json2 = restored.toJson();
    CompositeFBTypeDefinition doubleRestored =
        CompositeFBTypeDefinition::fromJson(json2);
    QVERIFY(original == doubleRestored);

    // ── 5. 验证各个字段 ─────────────────────────────────────
    QCOMPARE(restored.meta.typeName, QStringLiteral("TestComposite"));
    QCOMPARE(restored.meta.category, QStringLiteral("composite"));
    QCOMPARE(restored.meta.eventInputs.size(), 1);
    QCOMPARE(restored.meta.eventOutputs.size(), 1);
    QCOMPARE(restored.meta.dataInputs.size(), 1);
    QCOMPARE(restored.meta.dataOutputs.size(), 1);
    QCOMPARE(restored.internalNetwork.children.size(), 2);
    QCOMPARE(restored.internalNetwork.eventConnections.size(), 1);
    QCOMPARE(restored.internalNetwork.dataConnections.size(), 1);
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestCompositeFBType)
#include "test_composite_fb_type.moc"
