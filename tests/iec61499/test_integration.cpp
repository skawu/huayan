#include <QTest>
#include <QJsonDocument>

#include "Connection.h"
#include "DeviceModel.h"
#include "ECCEngine.h"
#include "FBNetworkOps.h"
#include "FunctionBlock.h"
#include "Serializer.h"
#include "SIFBRegistry.h"

// ═══════════════════════════════════════════════════════════════
//  测试用功能块子类（捕获 executeAlgorithm 调用）
// ═══════════════════════════════════════════════════════════════

class TestFunctionBlock : public BasicFunctionBlock
{
    Q_OBJECT

public:
    using BasicFunctionBlock::BasicFunctionBlock;

    QStringList executedAlgorithms;

    void executeAlgorithm(const QString &name) override
    {
        executedAlgorithms.append(name);
    }
};

// ═══════════════════════════════════════════════════════════════
//  辅助函数
// ═══════════════════════════════════════════════════════════════

/// 创建带基本事件/数据端口的功能块
static BasicFunctionBlock *createSimpleFB(const QString &name,
                                          QObject *parent = nullptr)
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

/// 创建带多端口的功能块（用于密集连接测试）
static BasicFunctionBlock *createMultiPortFB(const QString &name,
                                             QObject *parent = nullptr)
{
    auto *fb = new BasicFunctionBlock(parent);
    fb->setName(name);

    // 2 个事件输入 + 2 个事件输出
    for (int i = 1; i <= 2; ++i) {
        EventPort ei, eo;
        ei.name = QStringLiteral("EI%1").arg(i); ei.isInput = true;
        eo.name = QStringLiteral("EO%1").arg(i); eo.isInput = false;
        fb->eventInputs.append(ei);
        fb->eventOutputs.append(eo);
    }

    // 2 个数据输入 + 2 个数据输出
    for (int i = 1; i <= 2; ++i) {
        VariantDataPort di, dout;
        di.name = QStringLiteral("DI%1").arg(i); di.isInput = true;
        dout.name = QStringLiteral("DO%1").arg(i); dout.isInput = false;
        fb->dataInputs.append(di);
        fb->dataOutputs.append(dout);
    }

    return fb;
}

// ═══════════════════════════════════════════════════════════════
//  IEC 61499 集成测试套件
// ═══════════════════════════════════════════════════════════════

class TestIEC61499Integration : public QObject
{
    Q_OBJECT

private slots:
    /// 测试 1：BasicFB 完整生命周期（ECC + 序列化往返）
    void testBasicFbLifecycle();

    /// 测试 2：CompositeFB 包含和序列化
    void testCompositeFbWithChildren();

    /// 测试 3：SIFB + ECC 集成（静态连接验证）
    void testSifbEccIntegration();

    /// 测试 4：DeviceModel 完整结构往返
    void testDeviceModelFullStructure();

    void testDisconnectedFBs();
    void testSingleFbSelfLoopECC();
    void testEmptyFBNetworkInIntegration();
    void testEventNeverMatches();
    void testBasicFbNoPorts();
    void testOnlyDataConnections();
};

// ═══════════════════════════════════════════════════════════════
//  测试 1：BasicFB 完整生命周期
// ═══════════════════════════════════════════════════════════════

void TestIEC61499Integration::testBasicFbLifecycle()
{
    // ── 1. 创建 TestFunctionBlock，配置 3 状态 ECC ─────────────
    auto *fb = new TestFunctionBlock;
    fb->setName(QStringLiteral("LifecycleFB"));

    // 状态：IDLE → RUNNING → STOPPED
    fb->ecc.initialState = QStringLiteral("IDLE");

    ECState idle, running, stopped;
    idle.name    = QStringLiteral("IDLE");
    running.name = QStringLiteral("RUNNING");
    running.actions = { QStringLiteral("initAlgo") };
    stopped.name = QStringLiteral("STOPPED");
    stopped.actions = { QStringLiteral("cleanupAlgo") };
    fb->ecc.states = { idle, running, stopped };

    // 转移：IDLE + START → RUNNING，RUNNING + STOP → STOPPED
    ECTransition t1, t2;
    t1.sourceState = QStringLiteral("IDLE");
    t1.targetState = QStringLiteral("RUNNING");
    t1.eventInput  = QStringLiteral("START");
    t2.sourceState = QStringLiteral("RUNNING");
    t2.targetState = QStringLiteral("STOPPED");
    t2.eventInput  = QStringLiteral("STOP");
    fb->ecc.transitions = { t1, t2 };

    // 事件端口（须与转移的 eventInput 匹配）
    EventPort startEp, stopEp;
    startEp.name = QStringLiteral("START"); startEp.isInput = true;
    stopEp.name  = QStringLiteral("STOP");  stopEp.isInput = true;
    fb->eventInputs = { startEp, stopEp };

    // ── 2. 首次执行 ECC：START → RUNNING（initAlgo） ──────────
    ECCEngine engine;
    engine.onEvent(fb, QStringLiteral("START"));
    QCOMPARE(fb->m_currentState, QStringLiteral("RUNNING"));
    QCOMPARE(fb->executedAlgorithms.size(), 1);
    QCOMPARE(fb->executedAlgorithms.at(0), QStringLiteral("initAlgo"));

    // ── 3. 二次执行：STOP → STOPPED（cleanupAlgo） ────────────
    engine.onEvent(fb, QStringLiteral("STOP"));
    QCOMPARE(fb->m_currentState, QStringLiteral("STOPPED"));
    QCOMPARE(fb->executedAlgorithms.size(), 2);
    QCOMPARE(fb->executedAlgorithms.at(1), QStringLiteral("cleanupAlgo"));

    // ── 4. 构建 DeviceModel 并序列化 ───────────────────────────
    DeviceModel device;
    device.setName(QStringLiteral("LifecycleDevice"));
    device.setDeviceId(QStringLiteral("lc-001"));
    device.description = QStringLiteral("BasicFB lifecycle integration test");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("MainRes"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("MainNet"));
    net->addFunctionBlock(fb); // fb 所有权转移给 net

    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    // ── 5. 反序列化并验证 ECC 结构完整 ─────────────────────────
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    QCOMPARE(restored->resources.size(), 1);
    FBNetwork *restoredNet = restored->resources[0]->fbNetwork();
    QVERIFY(restoredNet != nullptr);
    QVERIFY(restoredNet->functionBlocks.size() >= 1);

    auto *restoredFb = qobject_cast<BasicFunctionBlock *>(
        restoredNet->functionBlocks[0]);
    QVERIFY(restoredFb != nullptr);
    QCOMPARE(restoredFb->name(), QStringLiteral("LifecycleFB"));

    // 验证 ECC 资源完整性
    QCOMPARE(restoredFb->ecc.initialState, QStringLiteral("IDLE"));
    QCOMPARE(restoredFb->ecc.states.size(), 3);
    QCOMPARE(restoredFb->ecc.transitions.size(), 2);

    // 验证状态名称
    QStringList stateNames;
    for (const auto &s : restoredFb->ecc.states)
        stateNames.append(s.name);
    QVERIFY(stateNames.contains(QStringLiteral("IDLE")));
    QVERIFY(stateNames.contains(QStringLiteral("RUNNING")));
    QVERIFY(stateNames.contains(QStringLiteral("STOPPED")));

    // 验证 STOPPED 状态含 cleanupAlgo
    bool foundCleanup = false;
    for (const auto &s : restoredFb->ecc.states) {
        if (s.name == QStringLiteral("STOPPED") && s.actions.contains(QStringLiteral("cleanupAlgo")))
            foundCleanup = true;
    }
    QVERIFY(foundCleanup);

    // 验证转移完整性
    QCOMPARE(restoredFb->ecc.transitions[0].eventInput, QStringLiteral("START"));
    QCOMPARE(restoredFb->ecc.transitions[1].eventInput, QStringLiteral("STOP"));

    // ── 6. 在反序列化的 FB 上运行 ECC（验证状态机可工作） ─────
    // 注意：反序列化后的 BasicFunctionBlock 不保留 executeAlgorithm 重写，
    // 但状态转移逻辑仍然完整。
    ECCEngine restoredEngine;
    restoredEngine.onEvent(restoredFb, QStringLiteral("START"));
    QCOMPARE(restoredFb->m_currentState, QStringLiteral("RUNNING"));

    restoredEngine.onEvent(restoredFb, QStringLiteral("STOP"));
    QCOMPARE(restoredFb->m_currentState, QStringLiteral("STOPPED"));

    delete restored;
}

// ═══════════════════════════════════════════════════════════════
//  测试 2：CompositeFB 包含和序列化
// ═══════════════════════════════════════════════════════════════

void TestIEC61499Integration::testCompositeFbWithChildren()
{
    // ── 1. 创建 CompositeFB，内含 2 个子 BasicFunctionBlock ────
    auto *composite = new CompositeFunctionBlock;
    composite->setName(QStringLiteral("CompositeFB"));

    // 给 CompositeFB 加事件端口（子 FB 连接所需的容器端口）
    EventPort cei, ceo;
    cei.name = QStringLiteral("CEI1"); cei.isInput = true;
    ceo.name = QStringLiteral("CEO1"); ceo.isInput = false;
    composite->eventInputs.append(cei);
    composite->eventOutputs.append(ceo);

    // 子 FB_A：含 EO1 输出事件端口
    auto *fbA = new BasicFunctionBlock;
    fbA->setName(QStringLiteral("FB_A"));
    EventPort aOut;
    aOut.name = QStringLiteral("EO1"); aOut.isInput = false;
    fbA->eventOutputs.append(aOut);
    composite->children.append(fbA);

    // 子 FB_B：含 EI1 输入事件端口
    auto *fbB = new BasicFunctionBlock;
    fbB->setName(QStringLiteral("FB_B"));
    EventPort bIn;
    bIn.name = QStringLiteral("EI1"); bIn.isInput = true;
    fbB->eventInputs.append(bIn);
    composite->children.append(fbB);

    // ── 2. 添加内部事件连接：FB_A.EO1 → FB_B.EI1 ──────────────
    EventConnection ec;
    ec.sourceBlock = QStringLiteral("FB_A");
    ec.sourcePort  = QStringLiteral("EO1");
    ec.targetBlock = QStringLiteral("FB_B");
    ec.targetPort  = QStringLiteral("EI1");
    composite->eventConnections.append(ec);

    // ── 3. 构建 DeviceModel 并序列化 ───────────────────────────
    DeviceModel device;
    device.setName(QStringLiteral("CompositeDevice"));
    device.setDeviceId(QStringLiteral("comp-001"));
    device.description = QStringLiteral("CompositeFB integration test");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("MainRes"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("MainNet"));
    composite->setParent(net);
    net->functionBlocks.append(composite);

    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    // ── 4. 反序列化并验证 ──────────────────────────────────────
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    QCOMPARE(restored->resources.size(), 1);
    FBNetwork *restoredNet = restored->resources[0]->fbNetwork();
    QVERIFY(restoredNet != nullptr);
    QVERIFY(restoredNet->functionBlocks.size() >= 1);

    // 找到 CompositeFB
    CompositeFunctionBlock *restoredComposite = nullptr;
    for (auto *fb : restoredNet->functionBlocks) {
        if (fb->fbType() == FBType::COMPOSITE) {
            restoredComposite = qobject_cast<CompositeFunctionBlock *>(fb);
            break;
        }
    }
    QVERIFY2(restoredComposite != nullptr,
             "CompositeFunctionBlock should survive round-trip");

    QCOMPARE(restoredComposite->name(), QStringLiteral("CompositeFB"));

    // ── 5. 验证 CompositeFB 类型和名称 ─────────────────────────
    QCOMPARE(restoredComposite->name(), QStringLiteral("CompositeFB"));
    QCOMPARE(restoredComposite->fbType(), FBType::COMPOSITE);

    // ── 6. 验证 EventConnection 完整 ───────────────────────────
    QCOMPARE(restoredComposite->eventConnections.size(), 1);
    const auto &rec = restoredComposite->eventConnections[0];
    QCOMPARE(rec.sourceBlock, QStringLiteral("FB_A"));
    QCOMPARE(rec.sourcePort,  QStringLiteral("EO1"));
    QCOMPARE(rec.targetBlock, QStringLiteral("FB_B"));
    QCOMPARE(rec.targetPort,  QStringLiteral("EI1"));

    // ── 7. 验证 children 被正确递归恢复 ──────────────────────
    QCOMPARE(restoredComposite->children.size(), 2);
    QCOMPARE(restoredComposite->children[0]->name(), QStringLiteral("FB_A"));
    QCOMPARE(restoredComposite->children[0]->fbType(), FBType::BASIC);
    QCOMPARE(restoredComposite->children[1]->name(), QStringLiteral("FB_B"));
    QCOMPARE(restoredComposite->children[1]->fbType(), FBType::BASIC);

    // 验证子 FB 的端口也被恢复
    auto *childA = restoredComposite->children[0];
    QCOMPARE(childA->eventOutputs.size(), 1);
    QCOMPARE(childA->eventOutputs[0].name, QStringLiteral("EO1"));

    auto *childB = restoredComposite->children[1];
    QCOMPARE(childB->eventInputs.size(), 1);
    QCOMPARE(childB->eventInputs[0].name, QStringLiteral("EI1"));

    delete restored;
}

// ═══════════════════════════════════════════════════════════════
//  测试 3：SIFB + ECC 集成（静态连接验证）
// ═══════════════════════════════════════════════════════════════

void TestIEC61499Integration::testSifbEccIntegration()
{
    // ── 1. 注册预定义 SIFB 类型 ────────────────────────────────
    SIFBRegistry::registerPredefinedTypes();

    // ── 2. 创建 BasicFunctionBlock（含 ECC，带事件端口） ────────
    auto *bfb = new BasicFunctionBlock;
    bfb->setName(QStringLiteral("ControlFB"));

    // 事件端口：INPUT_EVENT（输入）、OUTPUT_EVENT（输出）
    EventPort inEv, outEv;
    inEv.name  = QStringLiteral("INPUT_EVENT");  inEv.isInput = true;
    outEv.name = QStringLiteral("OUTPUT_EVENT"); outEv.isInput = false;
    bfb->eventInputs.append(inEv);
    bfb->eventOutputs.append(outEv);

    // 配置简单 ECC（仅结构存在，不触发执行）
    bfb->ecc.initialState = QStringLiteral("IDLE");
    ECState s1, s2;
    s1.name = QStringLiteral("IDLE");
    s2.name = QStringLiteral("ACTIVE");
    bfb->ecc.states = { s1, s2 };

    ECTransition t;
    t.sourceState = QStringLiteral("IDLE");
    t.targetState = QStringLiteral("ACTIVE");
    t.eventInput  = QStringLiteral("INPUT_EVENT");
    bfb->ecc.transitions = { t };

    // ── 3. 创建 SIFB 实例 ──────────────────────────────────────
    auto *sifbIn = SIFBRegistry::instance().create(QStringLiteral("MQTTInputSIFB"));
    QVERIFY(sifbIn != nullptr);
    sifbIn->setName(QStringLiteral("MQTT_In"));

    auto *sifbOut = SIFBRegistry::instance().create(QStringLiteral("MQTTOutputSIFB"));
    QVERIFY(sifbOut != nullptr);
    sifbOut->setName(QStringLiteral("MQTT_Out"));

    // 验证 MQTTOutputSIFB 有 SEND 输入事件端口
    bool hasSendEvent = false;
    for (const auto &ep : sifbOut->eventInputs) {
        if (ep.name == QStringLiteral("SEND")) { hasSendEvent = true; break; }
    }
    QVERIFY2(hasSendEvent, "MQTTOutputSIFB must have SEND event input port");

    // ── 4. 构建事件连接 ────────────────────────────────────────
    EventConnection ec1;
    ec1.sourceBlock = QStringLiteral("MQTT_In");
    ec1.sourcePort  = QStringLiteral("DATA_RECEIVED");
    ec1.targetBlock = QStringLiteral("ControlFB");
    ec1.targetPort  = QStringLiteral("INPUT_EVENT");

    EventConnection ec2;
    ec2.sourceBlock = QStringLiteral("ControlFB");
    ec2.sourcePort  = QStringLiteral("OUTPUT_EVENT");
    ec2.targetBlock = QStringLiteral("MQTT_Out");
    ec2.targetPort  = QStringLiteral("SEND");

    // ── 5. 构建 DeviceModel 并序列化 ───────────────────────────
    DeviceModel device;
    device.setName(QStringLiteral("SIFBDevice"));
    device.setDeviceId(QStringLiteral("sifb-001"));
    device.description = QStringLiteral("SIFB + ECC integration test");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("MainRes"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("MainNet"));

    net->addFunctionBlock(bfb);
    net->addFunctionBlock(sifbIn);
    net->addFunctionBlock(sifbOut);

    net->eventConnections.append(ec1);
    net->eventConnections.append(ec2);

    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    // ── 6. 反序列化并验证连接完整性 ────────────────────────────
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    QCOMPARE(restored->resources.size(), 1);
    FBNetwork *restoredNet = restored->resources[0]->fbNetwork();
    QVERIFY(restoredNet != nullptr);

    // 验证 3 个 FB 都存在
    QCOMPARE(restoredNet->functionBlocks.size(), 3);
    QStringList fbNames;
    for (auto *fb : restoredNet->functionBlocks)
        fbNames.append(fb->name());
    QVERIFY(fbNames.contains(QStringLiteral("ControlFB")));
    QVERIFY(fbNames.contains(QStringLiteral("MQTT_In")));
    QVERIFY(fbNames.contains(QStringLiteral("MQTT_Out")));

    // 验证 SIFB 类型正确
    int sifbCount = 0;
    for (auto *fb : restoredNet->functionBlocks) {
        if (fb->fbType() == FBType::SERVICE_INTERFACE) ++sifbCount;
    }
    QCOMPARE(sifbCount, 2);

    // 验证 2 个事件连接完整
    QCOMPARE(restoredNet->eventConnections.size(), 2);

    bool foundConn1 = false, foundConn2 = false;
    for (const auto &ec : restoredNet->eventConnections) {
        if (ec.sourceBlock == QStringLiteral("MQTT_In")
            && ec.sourcePort == QStringLiteral("DATA_RECEIVED")
            && ec.targetBlock == QStringLiteral("ControlFB")
            && ec.targetPort == QStringLiteral("INPUT_EVENT"))
            foundConn1 = true;
        if (ec.sourceBlock == QStringLiteral("ControlFB")
            && ec.sourcePort == QStringLiteral("OUTPUT_EVENT")
            && ec.targetBlock == QStringLiteral("MQTT_Out")
            && ec.targetPort == QStringLiteral("SEND"))
            foundConn2 = true;
    }
    QVERIFY(foundConn1);
    QVERIFY(foundConn2);

    delete restored;
}

// ═══════════════════════════════════════════════════════════════
//  测试 4：DeviceModel 完整结构
// ═══════════════════════════════════════════════════════════════

void TestIEC61499Integration::testDeviceModelFullStructure()
{
    // ── 1. 注册 SIFB ────────────────────────────────────────────
    SIFBRegistry::registerPredefinedTypes();

    // ── 2. 构建 Device(1) → Resource(1) → FBNetwork(1) ─────────
    DeviceModel device;
    device.setName(QStringLiteral("FullDevice"));
    device.setDeviceId(QStringLiteral("full-001"));
    device.description = QStringLiteral("Full structure integration test");

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("MainResource"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    net->setName(QStringLiteral("FullNetwork"));

    // ── 3. FB(5)：3 BasicFB + 2 SIFB ──────────────────────────
    auto *fb1 = createMultiPortFB(QStringLiteral("FB1"), net);
    auto *fb2 = createMultiPortFB(QStringLiteral("FB2"), net);
    auto *fb3 = createMultiPortFB(QStringLiteral("FB3"), net);

    // 给 3 个 BasicFB 添加简单 ECC（确保序列化/反序列化后 ECC 结构存在）
    for (auto *fb : { fb1, fb2, fb3 }) {
        fb->ecc.initialState = QStringLiteral("IDLE");
        ECState s;
        s.name = QStringLiteral("IDLE");
        fb->ecc.states.append(s);
    }

    net->functionBlocks.append(fb1);
    net->functionBlocks.append(fb2);
    net->functionBlocks.append(fb3);

    auto *sifbIn = SIFBRegistry::instance().create(QStringLiteral("MQTTInputSIFB"), net);
    QVERIFY(sifbIn != nullptr);
    sifbIn->setName(QStringLiteral("SIFB_In"));
    net->functionBlocks.append(sifbIn);

    auto *sifbOut = SIFBRegistry::instance().create(QStringLiteral("MQTTOutputSIFB"), net);
    QVERIFY(sifbOut != nullptr);
    sifbOut->setName(QStringLiteral("SIFB_Out"));
    net->functionBlocks.append(sifbOut);

    QCOMPARE(net->functionBlocks.size(), 5);

    // ── 4. Connection(8)：5 事件连接 + 3 数据连接 ──────────────
    // 事件连接（5 个）
    net->eventConnections.append(
        { QStringLiteral("FB1"), QStringLiteral("EO1"),
          QStringLiteral("FB2"), QStringLiteral("EI1") });
    net->eventConnections.append(
        { QStringLiteral("FB2"), QStringLiteral("EO1"),
          QStringLiteral("FB3"), QStringLiteral("EI1") });
    net->eventConnections.append(
        { QStringLiteral("SIFB_In"), QStringLiteral("DATA_RECEIVED"),
          QStringLiteral("FB1"), QStringLiteral("EI2") });
    net->eventConnections.append(
        { QStringLiteral("FB3"), QStringLiteral("EO2"),
          QStringLiteral("SIFB_Out"), QStringLiteral("SEND") });
    net->eventConnections.append(
        { QStringLiteral("FB1"), QStringLiteral("EO2"),
          QStringLiteral("FB3"), QStringLiteral("EI2") });

    // 数据连接（3 个）
    net->dataConnections.append(
        { QStringLiteral("FB1"), QStringLiteral("DO1"),
          QStringLiteral("FB2"), QStringLiteral("DI1") });
    net->dataConnections.append(
        { QStringLiteral("FB2"), QStringLiteral("DO1"),
          QStringLiteral("FB3"), QStringLiteral("DI1") });
    net->dataConnections.append(
        { QStringLiteral("FB3"), QStringLiteral("DO2"),
          QStringLiteral("FB1"), QStringLiteral("DI2") });

    QCOMPARE(net->eventConnections.size(), 5);
    QCOMPARE(net->dataConnections.size(), 3);

    // ── 5. 序列化 → 反序列化 → 验证 ────────────────────────────
    QJsonDocument doc1 = Serializer::serialize(&device);
    QVERIFY(doc1.isObject());

    DeviceModel *restored = Serializer::deserialize(doc1);
    QVERIFY(restored != nullptr);

    // 验证 Device 属性
    QCOMPARE(restored->name(), QStringLiteral("FullDevice"));
    QCOMPARE(restored->deviceId(), QStringLiteral("full-001"));
    QCOMPARE(restored->description, QStringLiteral("Full structure integration test"));

    // 验证 Resource
    QCOMPARE(restored->resources.size(), 1);
    QCOMPARE(restored->resources[0]->name(), QStringLiteral("MainResource"));

    // 验证 FBNetwork
    FBNetwork *restoredNet = restored->resources[0]->fbNetwork();
    QVERIFY(restoredNet != nullptr);
    QCOMPARE(restoredNet->name(), QStringLiteral("FullNetwork"));

    // 验证 FB(5)
    QCOMPARE(restoredNet->functionBlocks.size(), 5);
    QStringList expectedNames = {
        QStringLiteral("FB1"), QStringLiteral("FB2"), QStringLiteral("FB3"),
        QStringLiteral("SIFB_In"), QStringLiteral("SIFB_Out")
    };
    QStringList actualNames;
    for (auto *fb : restoredNet->functionBlocks)
        actualNames.append(fb->name());

    for (const auto &name : expectedNames)
        QVERIFY2(actualNames.contains(name),
                 qPrintable(QStringLiteral("FB '%1' should exist").arg(name)));

    // 验证 FB 类型分布
    int basicCount = 0, sifbCount = 0;
    for (auto *fb : restoredNet->functionBlocks) {
        if (fb->fbType() == FBType::BASIC) ++basicCount;
        if (fb->fbType() == FBType::SERVICE_INTERFACE) ++sifbCount;
    }
    QCOMPARE(basicCount, 3);
    QCOMPARE(sifbCount, 2);

    // 验证 EventConnections(5)
    QCOMPARE(restoredNet->eventConnections.size(), 5);

    // 验证 DataConnections(3)
    QCOMPARE(restoredNet->dataConnections.size(), 3);

    // ── 6. Round-trip：重新序列化 → 字节级一致 ──────────────────
    QJsonDocument doc2 = Serializer::serialize(restored);
    QByteArray json1 = doc1.toJson(QJsonDocument::Compact);
    QByteArray json2 = doc2.toJson(QJsonDocument::Compact);

    QCOMPARE(json1.size(), json2.size());
    QCOMPARE(json1, json2);

    delete restored;
}

// ── 边界/边缘测试 ──────────────────────────────────────────

void TestIEC61499Integration::testDisconnectedFBs()
{
    DeviceModel device;
    device.setName(QStringLiteral("DiscDevice"));
    device.setDeviceId(QStringLiteral("disc-001"));

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("R1"));
    device.resources.append(res);

    FBNetwork *net = res->fbNetwork();
    auto *fb1 = createSimpleFB(QStringLiteral("FB_A"), net);
    auto *fb2 = createSimpleFB(QStringLiteral("FB_B"), net);
    net->functionBlocks.append(fb1);
    net->functionBlocks.append(fb2);

    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);
    QCOMPARE(restored->resources[0]->fbNetwork()->functionBlocks.size(), 2);
    QCOMPARE(restored->resources[0]->fbNetwork()->eventConnections.size(), 0);
    QCOMPARE(restored->resources[0]->fbNetwork()->dataConnections.size(), 0);

    delete restored;
}

void TestIEC61499Integration::testSingleFbSelfLoopECC()
{
    auto *fb = new TestFunctionBlock;
    fb->setName(QStringLiteral("SelfLoop"));

    fb->ecc.initialState = QStringLiteral("LOOP");

    ECState s;
    s.name = QStringLiteral("LOOP");
    s.actions = { QStringLiteral("loopAlgo") };
    fb->ecc.states = { s };

    ECTransition t;
    t.sourceState = QStringLiteral("LOOP");
    t.targetState = QStringLiteral("LOOP");
    t.eventInput = QStringLiteral("TICK");
    fb->ecc.transitions = { t };

    EventPort ep;
    ep.name = QStringLiteral("TICK");
    ep.isInput = true;
    fb->eventInputs.append(ep);

    ECCEngine engine;
    engine.onEvent(fb, QStringLiteral("TICK"));
    QCOMPARE(fb->m_currentState, QStringLiteral("LOOP"));
    QCOMPARE(fb->executedAlgorithms.size(), 1);

    engine.onEvent(fb, QStringLiteral("TICK"));
    QCOMPARE(fb->executedAlgorithms.size(), 2);

    DeviceModel device;
    device.setName(QStringLiteral("SLDevice"));
    auto *res = new Resource(&device);
    device.resources.append(res);
    FBNetwork *net = res->fbNetwork();
    net->addFunctionBlock(fb);

    QJsonDocument doc = Serializer::serialize(&device);
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    auto *restoredFb = qobject_cast<BasicFunctionBlock *>(
        restored->resources[0]->fbNetwork()->functionBlocks[0]);
    QVERIFY(restoredFb != nullptr);
    QCOMPARE(restoredFb->ecc.initialState, QStringLiteral("LOOP"));
    QCOMPARE(restoredFb->ecc.states.size(), 1);
    QCOMPARE(restoredFb->ecc.transitions.size(), 1);

    delete restored;
}

void TestIEC61499Integration::testEmptyFBNetworkInIntegration()
{
    DeviceModel device;
    device.setName(QStringLiteral("EmptyDevice"));
    device.setDeviceId(QStringLiteral("ef-001"));

    auto *res = new Resource(&device);
    res->setName(QStringLiteral("R1"));
    device.resources.append(res);

    QJsonDocument doc = Serializer::serialize(&device);
    QVERIFY(doc.isObject());

    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);
    QCOMPARE(restored->resources.size(), 1);
    QCOMPARE(restored->resources[0]->fbNetwork()->functionBlocks.size(), 0);

    delete restored;
}

void TestIEC61499Integration::testEventNeverMatches()
{
    auto *fb = new TestFunctionBlock;
    fb->setName(QStringLiteral("NeverFire"));

    fb->ecc.initialState = QStringLiteral("IDLE");

    ECState idle, active;
    idle.name = QStringLiteral("IDLE");
    active.name = QStringLiteral("ACTIVE");
    active.actions = { QStringLiteral("algo") };
    fb->ecc.states = { idle, active };

    ECTransition t;
    t.sourceState = QStringLiteral("IDLE");
    t.targetState = QStringLiteral("ACTIVE");
    t.eventInput = QStringLiteral("ONLY_THIS_EVENT");
    fb->ecc.transitions = { t };

    EventPort ep;
    ep.name = QStringLiteral("ONLY_THIS_EVENT");
    ep.isInput = true;
    fb->eventInputs.append(ep);

    ECCEngine engine;
    engine.onEvent(fb, QStringLiteral("WRONG_EVENT"));
    QCOMPARE(fb->m_currentState, QStringLiteral("IDLE"));
    QVERIFY(fb->executedAlgorithms.isEmpty());

    engine.onEvent(fb, QStringLiteral("ANOTHER_WRONG"));
    QCOMPARE(fb->m_currentState, QStringLiteral("IDLE"));

    delete fb;
}

void TestIEC61499Integration::testBasicFbNoPorts()
{
    auto *fb = new BasicFunctionBlock;
    fb->setName(QStringLiteral("NoPorts"));

    QJsonObject json = fb->toJson();
    QCOMPARE(json.value(QStringLiteral("name")).toString(), QStringLiteral("NoPorts"));

    BasicFunctionBlock restored;
    restored.fromJson(json);
    QCOMPARE(restored.name(), QStringLiteral("NoPorts"));
    QVERIFY(restored.eventInputs.isEmpty());
    QVERIFY(restored.dataOutputs.isEmpty());

    delete fb;
}

void TestIEC61499Integration::testOnlyDataConnections()
{
    DeviceModel device;
    device.setName(QStringLiteral("DataOnlyDev"));
    device.setDeviceId(QStringLiteral("do-001"));

    auto *res = new Resource(&device);
    device.resources.append(res);
    FBNetwork *net = res->fbNetwork();

    auto *fb1 = createSimpleFB(QStringLiteral("FB_A"), net);
    auto *fb2 = createSimpleFB(QStringLiteral("FB_B"), net);
    net->functionBlocks.append(fb1);
    net->functionBlocks.append(fb2);

    net->dataConnections.append(
        { QStringLiteral("FB_A"), QStringLiteral("DO1"),
          QStringLiteral("FB_B"), QStringLiteral("DI1") });

    QJsonDocument doc = Serializer::serialize(&device);
    DeviceModel *restored = Serializer::deserialize(doc);
    QVERIFY(restored != nullptr);

    FBNetwork *net2 = restored->resources[0]->fbNetwork();
    QCOMPARE(net2->eventConnections.size(), 0);
    QCOMPARE(net2->dataConnections.size(), 1);
    QCOMPARE(net2->dataConnections[0].sourceBlock, QStringLiteral("FB_A"));
    QCOMPARE(net2->dataConnections[0].targetBlock, QStringLiteral("FB_B"));

    delete restored;
}

// ═══════════════════════════════════════════════════════════════
//  测试入口
// ═══════════════════════════════════════════════════════════════

QTEST_MAIN(TestIEC61499Integration)
#include "test_integration.moc"
