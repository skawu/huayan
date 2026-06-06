#include <QTest>
#include <QJsonDocument>

#include "Connection.h"
#include "DeviceModel.h"
#include "FBNetworkOps.h"
#include "FunctionBlock.h"
#include "Serializer.h"

// ═══════════════════════════════════════════════════════════════
//  FBNetworkOps + Serializer 测试套件
// ═══════════════════════════════════════════════════════════════

class TestFBNetworkSerializer : public QObject
{
    Q_OBJECT

private slots:
    // ── 测试 1：FBNetwork 添加功能块 + 事件连接，验证连接存在 ──
    void testAddFBAndEventConnection();

    // ── 测试 2：序列化带 3 FB + 5 连接的 DeviceModel，反序列化后验证 ──
    void testSerializeDeserializeWithFBsAndConnections();

    // ── 测试 3：完整往返 — 序列化 → 反序列化 → 序列化 → 字节级比较 ──
    void testFullRoundTripByteIdentical();

private:
    /// 创建带 2 个事件端口和 2 个数据端口的测试功能块
    static BasicFunctionBlock *createTestFB(const QString &name,
                                            QObject *parent = nullptr);
};

// ── 辅助 ──────────────────────────────────────────────────────

BasicFunctionBlock *TestFBNetworkSerializer::createTestFB(const QString &name,
                                                          QObject *parent)
{
    auto *fb = new BasicFunctionBlock(parent);
    fb->setName(name);

    EventPort ei, eo;
    ei.name = QStringLiteral("EI1"); ei.isInput = true;
    eo.name = QStringLiteral("EO1"); eo.isInput = false;
    fb->eventInputs.append(ei);
    fb->eventOutputs.append(eo);

    VariantDataPort di, dout;
    di.name = QStringLiteral("DI1"); di.isInput = true;
    dout.name = QStringLiteral("DO1"); dout.isInput = false;
    fb->dataInputs.append(di);
    fb->dataOutputs.append(dout);

    return fb;
}

// ── 测试 1 ────────────────────────────────────────────────────

void TestFBNetworkSerializer::testAddFBAndEventConnection()
{
    FBNetwork network;
    FBNetworkOps ops(&network);

    // 添加两个功能块
    auto *fb1 = createTestFB(QStringLiteral("FB_A"), &network);
    auto *fb2 = createTestFB(QStringLiteral("FB_B"), &network);

    QVERIFY(ops.addFunctionBlock(fb1));
    QVERIFY(ops.addFunctionBlock(fb2));

    // 重复名称应拒绝
    auto *fbDup = createTestFB(QStringLiteral("FB_A"), &network);
    QVERIFY(!ops.addFunctionBlock(fbDup));
    delete fbDup;

    // 查找
    QCOMPARE(ops.findFunctionBlock(QStringLiteral("FB_A")), fb1);
    QCOMPARE(ops.findFunctionBlock(QStringLiteral("FB_B")), fb2);
    QVERIFY(!ops.findFunctionBlock(QStringLiteral("FB_C")));

    // 添加事件连接 — 源端口 EO1（输出），目标端口 EI1（输入）
    QVERIFY(ops.addEventConnection(QStringLiteral("FB_A"), QStringLiteral("EO1"),
                                   QStringLiteral("FB_B"), QStringLiteral("EI1")));

    // 验证连接已添加
    QVERIFY(!ops.getAllConnections().isEmpty());
    bool found = false;
    for (const auto &ci : ops.getAllConnections()) {
        if (ci.sourceBlock == QStringLiteral("FB_A")
            && ci.sourcePort == QStringLiteral("EO1")
            && ci.targetBlock == QStringLiteral("FB_B")
            && ci.targetPort == QStringLiteral("EI1")
            && ci.isEvent) {
            found = true;
            break;
        }
    }
    QVERIFY(found);

    // 移除连接
    QVERIFY(ops.removeConnection(QStringLiteral("FB_A"), QStringLiteral("EO1"), true));
    // 确认已移除
    QCOMPARE(ops.getAllConnections().size(), 0);

    // 移除功能块（同时清理相关连接，此处无连接需清理）
    QVERIFY(ops.removeFunctionBlock(QStringLiteral("FB_A")));
    QVERIFY(!ops.findFunctionBlock(QStringLiteral("FB_A")));
    QVERIFY(ops.findFunctionBlock(QStringLiteral("FB_B")));
}

// ── 测试 2 ────────────────────────────────────────────────────

void TestFBNetworkSerializer::testSerializeDeserializeWithFBsAndConnections()
{
    // 构建 DeviceModel 带 1 个 Resource，含 3 FB + 5 连接
    DeviceModel device;
    device.setName(QStringLiteral("TestDevice"));
    device.setDeviceId(QStringLiteral("dev-001"));
    device.description = QStringLiteral("Test device for serialization");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("MainResource"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("TestNetwork"));

    // 创建 3 个功能块
    auto *fb1 = createTestFB(QStringLiteral("FB1"), net);
    auto *fb2 = createTestFB(QStringLiteral("FB2"), net);
    auto *fb3 = createTestFB(QStringLiteral("FB3"), net);
    net->functionBlocks.append(fb1);
    net->functionBlocks.append(fb2);
    net->functionBlocks.append(fb3);

    // 添加 3 个事件连接
    net->eventConnections.append(
        {QStringLiteral("FB1"), QStringLiteral("EO1"),
         QStringLiteral("FB2"), QStringLiteral("EI1")});
    net->eventConnections.append(
        {QStringLiteral("FB2"), QStringLiteral("EO1"),
         QStringLiteral("FB3"), QStringLiteral("EI1")});
    net->eventConnections.append(
        {QStringLiteral("FB1"), QStringLiteral("EO1"),
         QStringLiteral("FB3"), QStringLiteral("EI1")});

    // 添加 2 个数据连接
    net->dataConnections.append(
        {QStringLiteral("FB1"), QStringLiteral("DO1"),
         QStringLiteral("FB2"), QStringLiteral("DI1")});
    net->dataConnections.append(
        {QStringLiteral("FB2"), QStringLiteral("DO1"),
         QStringLiteral("FB3"), QStringLiteral("DI1")});

    // 序列化
    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    // 反序列化
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    // 验证顶层属性
    QCOMPARE(restored->name(), QStringLiteral("TestDevice"));
    QCOMPARE(restored->deviceId(), QStringLiteral("dev-001"));
    QCOMPARE(restored->description, QStringLiteral("Test device for serialization"));

    // 验证 Resource
    QCOMPARE(restored->resources.size(), 1);
    Resource *rRestored = restored->resources[0];
    QCOMPARE(rRestored->name(), QStringLiteral("MainResource"));

    // 验证 FBNetwork
    FBNetwork *netRestored = rRestored->fbNetwork();
    QVERIFY(netRestored != nullptr);
    QCOMPARE(netRestored->name(), QStringLiteral("TestNetwork"));

    // 验证 3 个功能块
    QCOMPARE(netRestored->functionBlocks.size(), 3);
    QStringList fbNames;
    for (auto *fb : netRestored->functionBlocks)
        fbNames.append(fb->name());
    QVERIFY(fbNames.contains(QStringLiteral("FB1")));
    QVERIFY(fbNames.contains(QStringLiteral("FB2")));
    QVERIFY(fbNames.contains(QStringLiteral("FB3")));

    // 验证 3 个事件连接
    QCOMPARE(netRestored->eventConnections.size(), 3);

    // 验证 2 个数据连接
    QCOMPARE(netRestored->dataConnections.size(), 2);

    // 验证连接内容
    QVERIFY(netRestored->dataConnections[0].sourceBlock == QStringLiteral("FB1")
            || netRestored->dataConnections[0].sourceBlock == QStringLiteral("FB2"));
    QVERIFY(netRestored->dataConnections[1].sourceBlock == QStringLiteral("FB1")
            || netRestored->dataConnections[1].sourceBlock == QStringLiteral("FB2"));

    delete restored;
}

// ── 测试 3 ────────────────────────────────────────────────────

void TestFBNetworkSerializer::testFullRoundTripByteIdentical()
{
    // 构建 DeviceModel
    DeviceModel device;
    device.setName(QStringLiteral("RoundTripDevice"));
    device.setDeviceId(QStringLiteral("rt-001"));
    device.description = QStringLiteral("Round-trip test");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("R1"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("Net1"));

    auto *fb1 = createTestFB(QStringLiteral("Src"), net);
    auto *fb2 = createTestFB(QStringLiteral("Dst"), net);
    net->functionBlocks.append(fb1);
    net->functionBlocks.append(fb2);

    net->eventConnections.append(
        {QStringLiteral("Src"), QStringLiteral("EO1"),
         QStringLiteral("Dst"), QStringLiteral("EI1")});
    net->dataConnections.append(
        {QStringLiteral("Src"), QStringLiteral("DO1"),
         QStringLiteral("Dst"), QStringLiteral("DI1")});

    // 第一次序列化
    QJsonDocument doc1 = Serializer::serialize(&device);
    QVERIFY(doc1.isObject());
    QByteArray json1 = doc1.toJson(QJsonDocument::Compact);
    QVERIFY(!json1.isEmpty());

    // 反序列化
    DeviceModel *restored = Serializer::deserialize(doc1);
    QVERIFY(restored != nullptr);

    // 第二次序列化
    QJsonDocument doc2 = Serializer::serialize(restored);
    QByteArray json2 = doc2.toJson(QJsonDocument::Compact);

    // 字节级一致性验证
    QCOMPARE(json1.size(), json2.size());
    QCOMPARE(json1, json2);

    delete restored;
}

QTEST_MAIN(TestFBNetworkSerializer)
#include "test_fbnetwork_serializer.moc"
