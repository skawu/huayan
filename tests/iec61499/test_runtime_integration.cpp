#include <QTest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSignalSpy>

#include "DeviceModel.h"
#include "FunctionBlock.h"
#include "Serializer.h"
#include "SIFBRegistry.h"

#include <core/project/projectdocument.h>
#include <core/project/projectmodel.h>
#include <core/iec61499/IEC61499RuntimeManager.h>

// ═══════════════════════════════════════════════════════════════
//  TestFB — 测试用 BasicFunctionBlock 子类
//
//  重写 executeAlgorithm：当 ECC 触发状态转移时，
//  根据 outputEvents 映射表自动触发对应的输出事件。
// ═══════════════════════════════════════════════════════════════

class TestFB : public BasicFunctionBlock
{
    Q_OBJECT
public:
    using BasicFunctionBlock::BasicFunctionBlock;

    /// @brief 状态 → 输出事件名 映射表
    /// 当 ECC 转移到某个状态时，自动触发对应的输出事件
    QMap<QString, QString> outputEvents;

    void executeAlgorithm(const QString &name) override
    {
        Q_UNUSED(name);
        auto it = outputEvents.constFind(currentState_);
        if (it != outputEvents.constEnd() && !it->isEmpty())
            triggerOutputEvent(*it);
    }
};

// ═══════════════════════════════════════════════════════════════
//  IEC 61499 Runtime Manager Integration Test Suite (T4 + T7)
//
//  T4 测试场景：
//    a. Load ProjectDocument WITH DeviceModel → 初始化成功
//    b. Load ProjectDocument WITHOUT DeviceModel → 静默跳过
//    c. Send event to registered block → ECCEngine 处理
//    d. Send event to unknown block name → 静默忽略
//
//  T7 测试场景（跨块事件路由、数据传播、周期检测）：
//    e. Event chain: blockA → blockB receives event
//    f. Data propagation: blockA dataOutput → blockB dataInput
//    g. Cycle detection: A→B→A loop triggers guard
//    h. Periodic timer: TICK events dispatched on start
// ═══════════════════════════════════════════════════════════════

class TestRuntimeIntegration : public QObject
{
    Q_OBJECT

private:
    static ProjectModel createMinimalProjectModel()
    {
        ProjectModel m;
        m.schemaVersion = QStringLiteral("1.0.0");
        m.projectId = QStringLiteral("runtime-integration-test");
        m.name = QStringLiteral("Runtime Integration Test Project");
        return m;
    }

    static DeviceModel *createTestDevice(QObject *parent = nullptr)
    {
        auto *device = new DeviceModel(parent);
        device->setName(QStringLiteral("RuntimeTestDevice"));
        device->setDeviceId(QStringLiteral("rt-001"));

        auto *res = new Resource(device);
        res->setName(QStringLiteral("MainRes"));
        device->resources.append(res);

        FBNetwork *net = res->fbNetwork();
        net->setName(QStringLiteral("MainNet"));

        auto *fb = new BasicFunctionBlock(net);
        fb->setName(QStringLiteral("TestFB"));

        EventPort ei;
        ei.name = QStringLiteral("EI1");
        ei.isInput = true;
        fb->eventInputs.append(ei);

        fb->ecc.initialState = QStringLiteral("IDLE");

        ECState idle, running;
        idle.name = QStringLiteral("IDLE");
        running.name = QStringLiteral("RUNNING");
        fb->ecc.states = { idle, running };

        ECTransition t1;
        t1.sourceState = QStringLiteral("IDLE");
        t1.targetState = QStringLiteral("RUNNING");
        t1.eventInput = QStringLiteral("EI1");
        fb->ecc.transitions = { t1 };

        net->addFunctionBlock(fb);

        return device;
    }

    /// @brief 创建双块设备用于事件链测试
    ///
    /// BlockA: IDLE + EI1 → RUNNING, 输出 EO1
    /// BlockB: IDLE + EI1 → ACTIVE
    /// EventConnection: A:EO1 → B:EI1
    static DeviceModel *createChainDevice(QObject *parent = nullptr)
    {
        auto *device = new DeviceModel(parent);
        device->setName(QStringLiteral("ChainDevice"));

        auto *res = new Resource(device);
        res->setName(QStringLiteral("MainRes"));
        device->resources.append(res);

        FBNetwork *net = res->fbNetwork();
        net->setName(QStringLiteral("MainNet"));

        // ── BlockA ─────────────────────────────────────────
        auto *blockA = new TestFB(net);
        blockA->setName(QStringLiteral("BlockA"));

        EventPort aEI1;
        aEI1.name = QStringLiteral("EI1");
        aEI1.isInput = true;
        blockA->eventInputs.append(aEI1);

        EventPort aEO1;
        aEO1.name = QStringLiteral("EO1");
        aEO1.isInput = false;
        blockA->eventOutputs.append(aEO1);

        blockA->ecc.initialState = QStringLiteral("IDLE");
        ECState aIdle, aRun;
        aIdle.name = QStringLiteral("IDLE");
        aRun.name = QStringLiteral("RUNNING");
        aRun.actions = { QStringLiteral("ALG") };
        blockA->ecc.states = { aIdle, aRun };
        ECTransition aT1;
        aT1.sourceState = QStringLiteral("IDLE");
        aT1.targetState = QStringLiteral("RUNNING");
        aT1.eventInput = QStringLiteral("EI1");
        blockA->ecc.transitions = { aT1 };
        blockA->outputEvents[QStringLiteral("RUNNING")] = QStringLiteral("EO1");

        net->addFunctionBlock(blockA);

        // ── BlockB ─────────────────────────────────────────
        auto *blockB = new TestFB(net);
        blockB->setName(QStringLiteral("BlockB"));

        EventPort bEI1;
        bEI1.name = QStringLiteral("EI1");
        bEI1.isInput = true;
        blockB->eventInputs.append(bEI1);

        blockB->ecc.initialState = QStringLiteral("IDLE");
        ECState bIdle, bActive;
        bIdle.name = QStringLiteral("IDLE");
        bActive.name = QStringLiteral("ACTIVE");
        blockB->ecc.states = { bIdle, bActive };
        ECTransition bT1;
        bT1.sourceState = QStringLiteral("IDLE");
        bT1.targetState = QStringLiteral("ACTIVE");
        bT1.eventInput = QStringLiteral("EI1");
        blockB->ecc.transitions = { bT1 };

        net->addFunctionBlock(blockB);

        // ── EventConnection: A:EO1 → B:EI1 ─────────────────
        EventConnection ec;
        ec.sourceBlock = QStringLiteral("BlockA");
        ec.sourcePort = QStringLiteral("EO1");
        ec.targetBlock = QStringLiteral("BlockB");
        ec.targetPort = QStringLiteral("EI1");
        net->eventConnections.append(ec);

        return device;
    }

    /// @brief 创建数据传播测试设备
    ///
    /// BlockA: dataOutput "OUT1"
    /// BlockB: dataInput "IN1"
    /// DataConnection: A:OUT1 → B:IN1
    static DeviceModel *createDataDevice(QObject *parent = nullptr)
    {
        auto *device = new DeviceModel(parent);
        device->setName(QStringLiteral("DataDevice"));

        auto *res = new Resource(device);
        res->setName(QStringLiteral("MainRes"));
        device->resources.append(res);

        FBNetwork *net = res->fbNetwork();
        net->setName(QStringLiteral("MainNet"));

        auto *blockA = new BasicFunctionBlock(net);
        blockA->setName(QStringLiteral("BlockA"));
        VariantDataPort aOut;
        aOut.name = QStringLiteral("OUT1");
        aOut.isInput = false;
        aOut.value = 0;
        blockA->dataOutputs.append(aOut);
        net->addFunctionBlock(blockA);

        auto *blockB = new BasicFunctionBlock(net);
        blockB->setName(QStringLiteral("BlockB"));
        VariantDataPort bIn;
        bIn.name = QStringLiteral("IN1");
        bIn.isInput = true;
        bIn.value = QVariant();
        blockB->dataInputs.append(bIn);
        net->addFunctionBlock(blockB);

        DataConnection dc;
        dc.sourceBlock = QStringLiteral("BlockA");
        dc.sourcePort = QStringLiteral("OUT1");
        dc.targetBlock = QStringLiteral("BlockB");
        dc.targetPort = QStringLiteral("IN1");
        net->dataConnections.append(dc);

        return device;
    }

    /// @brief 创建周期检测测试设备
    ///
    /// BlockA: IDLE+RUNNING→EO1, IDLE + EI1 → RUNNING
    /// BlockB: IDLE+RUNNING→EO1, IDLE + EI1 → RUNNING
    /// EventConnection: A:EO1 → B:EI1, B:EO1 → A:EI1 → 形成环
    static DeviceModel *createCycleDevice(QObject *parent = nullptr)
    {
        auto *device = new DeviceModel(parent);
        device->setName(QStringLiteral("CycleDevice"));

        auto *res = new Resource(device);
        res->setName(QStringLiteral("MainRes"));
        device->resources.append(res);

        FBNetwork *net = res->fbNetwork();
        net->setName(QStringLiteral("MainNet"));

        // ── BlockA ─────────────────────────────────────────
        auto *blockA = new TestFB(net);
        blockA->setName(QStringLiteral("BlockA"));

        EventPort aEI1;
        aEI1.name = QStringLiteral("EI1");
        aEI1.isInput = true;
        blockA->eventInputs.append(aEI1);

        EventPort aEO1;
        aEO1.name = QStringLiteral("EO1");
        aEO1.isInput = false;
        blockA->eventOutputs.append(aEO1);

        blockA->ecc.initialState = QStringLiteral("IDLE");
        ECState aIdle, aRun;
        aIdle.name = QStringLiteral("IDLE");
        aRun.name = QStringLiteral("RUNNING");
        aRun.actions = { QStringLiteral("ALG") };
        blockA->ecc.states = { aIdle, aRun };
        ECTransition aT1;
        aT1.sourceState = QStringLiteral("IDLE");
        aT1.targetState = QStringLiteral("RUNNING");
        aT1.eventInput = QStringLiteral("EI1");
        blockA->ecc.transitions = { aT1 };
        blockA->outputEvents[QStringLiteral("RUNNING")] = QStringLiteral("EO1");

        net->addFunctionBlock(blockA);

        // ── BlockB ─────────────────────────────────────────
        auto *blockB = new TestFB(net);
        blockB->setName(QStringLiteral("BlockB"));

        EventPort bEI1;
        bEI1.name = QStringLiteral("EI1");
        bEI1.isInput = true;
        blockB->eventInputs.append(bEI1);

        EventPort bEO1;
        bEO1.name = QStringLiteral("EO1");
        bEO1.isInput = false;
        blockB->eventOutputs.append(bEO1);

        blockB->ecc.initialState = QStringLiteral("IDLE");
        ECState bIdle, bRun;
        bIdle.name = QStringLiteral("IDLE");
        bRun.name = QStringLiteral("RUNNING");
        bRun.actions = { QStringLiteral("ALG") };
        blockB->ecc.states = { bIdle, bRun };
        ECTransition bT1;
        bT1.sourceState = QStringLiteral("IDLE");
        bT1.targetState = QStringLiteral("RUNNING");
        bT1.eventInput = QStringLiteral("EI1");
        blockB->ecc.transitions = { bT1 };
        blockB->outputEvents[QStringLiteral("RUNNING")] = QStringLiteral("EO1");

        net->addFunctionBlock(blockB);

        // ── 双向连接形成环 ────────────────────────────────
        EventConnection a2b;
        a2b.sourceBlock = QStringLiteral("BlockA");
        a2b.sourcePort = QStringLiteral("EO1");
        a2b.targetBlock = QStringLiteral("BlockB");
        a2b.targetPort = QStringLiteral("EI1");
        net->eventConnections.append(a2b);

        EventConnection b2a;
        b2a.sourceBlock = QStringLiteral("BlockB");
        b2a.sourcePort = QStringLiteral("EO1");
        b2a.targetBlock = QStringLiteral("BlockA");
        b2a.targetPort = QStringLiteral("EI1");
        net->eventConnections.append(b2a);

        return device;
    }

private slots:
    // ── T4 原有测试 ────────────────────────────────────────
    void testLoadWithDeviceModel();
    void testLoadWithoutDeviceModel();
    void testSendEventToRegisteredBlock();
    void testSendEventToUnknownBlock();

    // ── T7 新增测试 ────────────────────────────────────────
    void testEventChainRouting();
    void testDataPropagation();
    void testCycleDetection();
    void testPeriodicTimerEvents();
};

// ═══════════════════════════════════════════════════════════════
//  T4 原有测试
// ═══════════════════════════════════════════════════════════════

void TestRuntimeIntegration::testLoadWithDeviceModel()
{
    DeviceModel *device = createTestDevice();
    QVERIFY(device != nullptr);

    const QJsonDocument serialized = Serializer::serialize(device);
    QVERIFY(serialized.isObject());
    QVERIFY(serialized.object().contains(QStringLiteral("name")));
    QCOMPARE(serialized.object().value(QStringLiteral("name")).toString(),
             QStringLiteral("RuntimeTestDevice"));

    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = serialized.object();

    IEC61499RuntimeManager manager;
    QSignalSpy loadedSpy(&manager, &IEC61499RuntimeManager::deviceLoaded);

    bool result = manager.loadFromProject(doc);

    QVERIFY(result);
    QVERIFY(manager.deviceModel() != nullptr);
    QCOMPARE(manager.deviceModel()->name(), QStringLiteral("RuntimeTestDevice"));
    QCOMPARE(manager.deviceModel()->deviceId(), QStringLiteral("rt-001"));

    QCOMPARE(loadedSpy.count(), 1);
    QCOMPARE(loadedSpy.at(0).at(0).toBool(), true);

    DeviceModel *loaded = manager.deviceModel();
    QCOMPARE(loaded->resources.size(), 1);
    QCOMPARE(loaded->resources[0]->name(), QStringLiteral("MainRes"));
    FBNetwork *net = loaded->resources[0]->fbNetwork();
    QVERIFY(net != nullptr);
    QCOMPARE(net->name(), QStringLiteral("MainNet"));
    QCOMPARE(net->functionBlocks.size(), 1);
    QCOMPARE(net->functionBlocks[0]->name(), QStringLiteral("TestFB"));

    delete device;
}

void TestRuntimeIntegration::testLoadWithoutDeviceModel()
{
    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    QVERIFY(doc.deviceModel.isEmpty());

    IEC61499RuntimeManager manager;
    QSignalSpy loadedSpy(&manager, &IEC61499RuntimeManager::deviceLoaded);

    bool result = manager.loadFromProject(doc);

    QVERIFY(result);
    QVERIFY(manager.deviceModel() != nullptr);
    QVERIFY(manager.deviceModel()->resources.isEmpty());
    QCOMPARE(manager.deviceModel()->name(), QStringLiteral("Device"));

    QCOMPARE(loadedSpy.count(), 1);
    QCOMPARE(loadedSpy.at(0).at(0).toBool(), true);
}

void TestRuntimeIntegration::testSendEventToRegisteredBlock()
{
    DeviceModel *device = createTestDevice();
    QVERIFY(device != nullptr);

    const QJsonDocument serialized = Serializer::serialize(device);

    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = serialized.object();

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromProject(doc);
    QVERIFY(loadResult);
    QVERIFY(manager.deviceModel() != nullptr);

    DeviceModel *loaded = manager.deviceModel();
    FBNetwork *net = loaded->resources[0]->fbNetwork();
    auto *testFb = qobject_cast<BasicFunctionBlock *>(net->functionBlocks[0]);
    QVERIFY(testFb != nullptr);
    QCOMPARE(testFb->name(), QStringLiteral("TestFB"));

    QSignalSpy eventSpy(&manager, &IEC61499RuntimeManager::blockEvent);

    manager.sendEvent(QStringLiteral("TestFB"), QStringLiteral("EI1"));

    QCOMPARE(testFb->currentState_, QStringLiteral("RUNNING"));

    QCOMPARE(eventSpy.count(), 1);
    QCOMPARE(eventSpy.at(0).at(0).toString(), QStringLiteral("TestFB"));
    QCOMPARE(eventSpy.at(0).at(1).toString(), QStringLiteral("EI1"));

    delete device;
}

void TestRuntimeIntegration::testSendEventToUnknownBlock()
{
    DeviceModel *device = createTestDevice();
    QVERIFY(device != nullptr);

    const QJsonDocument serialized = Serializer::serialize(device);

    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = serialized.object();

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromProject(doc);
    QVERIFY(loadResult);

    QSignalSpy eventSpy(&manager, &IEC61499RuntimeManager::blockEvent);

    manager.sendEvent(QStringLiteral("NonExistentBlock"), QStringLiteral("EI1"));

    QCOMPARE(eventSpy.count(), 0);

    DeviceModel *loaded = manager.deviceModel();
    auto *net = loaded->resources[0]->fbNetwork();
    auto *testFb = qobject_cast<BasicFunctionBlock *>(net->functionBlocks[0]);
    QVERIFY(testFb != nullptr);
    QVERIFY(testFb->currentState_.isEmpty()
            || testFb->currentState_ == QStringLiteral("IDLE"));

    delete device;
}

// ═══════════════════════════════════════════════════════════════
//  T7 新增测试
// ═══════════════════════════════════════════════════════════════

void TestRuntimeIntegration::testEventChainRouting()
{
    DeviceModel *device = createChainDevice();
    QVERIFY(device != nullptr);

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromDeviceModel(device);
    QVERIFY(loadResult);

    // 获取 BlockA 和 BlockB 的指针用于状态验证
    DeviceModel *loaded = manager.deviceModel();
    FBNetwork *net = loaded->resources[0]->fbNetwork();

    auto *blockA = qobject_cast<TestFB *>(net->functionBlocks[0]);
    auto *blockB = qobject_cast<TestFB *>(net->functionBlocks[1]);
    QVERIFY(blockA != nullptr);
    QVERIFY(blockB != nullptr);
    QCOMPARE(blockA->name(), QStringLiteral("BlockA"));
    QCOMPARE(blockB->name(), QStringLiteral("BlockB"));

    // 验证 eventConnection 已加载
    QCOMPARE(net->eventConnections.size(), 1);
    QCOMPARE(net->eventConnections[0].sourceBlock, QStringLiteral("BlockA"));
    QCOMPARE(net->eventConnections[0].targetBlock, QStringLiteral("BlockB"));

    QSignalSpy eventSpy(&manager, &IEC61499RuntimeManager::blockEvent);

    // 向 BlockA 发送事件，ECC 处理 → 状态转移到 RUNNING → 触发 EO1
    // → RuntimeManager 通过 eventConnection 路由到 BlockB:EI1
    // → BlockB 状态转移到 ACTIVE
    manager.sendEvent(QStringLiteral("BlockA"), QStringLiteral("EI1"));

    // 验证 BlockA 状态
    QCOMPARE(blockA->currentState_, QStringLiteral("RUNNING"));

    // 验证 BlockB 通过跨块路由收到了事件
    QCOMPARE(blockB->currentState_, QStringLiteral("ACTIVE"));

    // 验证 blockEvent 信号：BlockB 先触发（路由在返回前），BlockA 后触发
    QCOMPARE(eventSpy.count(), 2);
    QCOMPARE(eventSpy.at(0).at(0).toString(), QStringLiteral("BlockB"));
    QCOMPARE(eventSpy.at(0).at(1).toString(), QStringLiteral("EI1"));
    QCOMPARE(eventSpy.at(1).at(0).toString(), QStringLiteral("BlockA"));
    QCOMPARE(eventSpy.at(1).at(1).toString(), QStringLiteral("EI1"));
}

void TestRuntimeIntegration::testDataPropagation()
{
    DeviceModel *device = createDataDevice();
    QVERIFY(device != nullptr);

    const QJsonDocument serialized = Serializer::serialize(device);

    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = serialized.object();

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromProject(doc);
    QVERIFY(loadResult);

    // 获取块指针
    DeviceModel *loaded = manager.deviceModel();
    FBNetwork *net = loaded->resources[0]->fbNetwork();

    auto *blockA = qobject_cast<BasicFunctionBlock *>(net->functionBlocks[0]);
    auto *blockB = qobject_cast<BasicFunctionBlock *>(net->functionBlocks[1]);
    QVERIFY(blockA != nullptr);
    QVERIFY(blockB != nullptr);

    // 验证 dataConnection 已加载
    QCOMPARE(net->dataConnections.size(), 1);
    QCOMPARE(net->dataConnections[0].sourceBlock, QStringLiteral("BlockA"));
    QCOMPARE(net->dataConnections[0].sourcePort, QStringLiteral("OUT1"));
    QCOMPARE(net->dataConnections[0].targetBlock, QStringLiteral("BlockB"));
    QCOMPARE(net->dataConnections[0].targetPort, QStringLiteral("IN1"));

    // 验证初始值
    QVERIFY(!blockB->dataInputs[0].value.isValid()
            || blockB->dataInputs[0].value.toInt() == 0);

    // 设置 BlockA 的数据输出 → 应通过 dataConnection 传播到 BlockB
    blockA->setDataOutput(QStringLiteral("OUT1"), 42);

    // 验证 BlockB 的数据输入已更新
    QVERIFY(blockB->dataInputs[0].value.isValid());
    QCOMPARE(blockB->dataInputs[0].value.toInt(), 42);

    // 再次更新
    blockA->setDataOutput(QStringLiteral("OUT1"), QStringLiteral("hello"));
    QCOMPARE(blockB->dataInputs[0].value.toString(), QStringLiteral("hello"));

    delete device;
}

void TestRuntimeIntegration::testCycleDetection()
{
    DeviceModel *device = createCycleDevice();
    QVERIFY(device != nullptr);

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromDeviceModel(device);
    QVERIFY(loadResult);

    DeviceModel *loaded = manager.deviceModel();
    FBNetwork *net = loaded->resources[0]->fbNetwork();

    auto *blockA = qobject_cast<TestFB *>(net->functionBlocks[0]);
    auto *blockB = qobject_cast<TestFB *>(net->functionBlocks[1]);
    QVERIFY(blockA != nullptr);
    QVERIFY(blockB != nullptr);

    QCOMPARE(net->eventConnections.size(), 2);

    // 触发事件链：A → B → A（应被周期检测拦截）
    //   1. sendEvent("BlockA", "EI1") → A: IDLE→RUNNING, 输出 EO1
    //   2. A:EO1 → B:EI1 → B: IDLE→RUNNING, 输出 EO1
    //   3. B:EO1 → A:EI1 → visited.contains("A:EI1") → 周期检测，跳过
    manager.sendEvent(QStringLiteral("BlockA"), QStringLiteral("EI1"));

    // BlockA 到达 RUNNING（第一次正常转移）
    QCOMPARE(blockA->currentState_, QStringLiteral("RUNNING"));

    // BlockB 到达 RUNNING（通过跨块路由）
    QCOMPARE(blockB->currentState_, QStringLiteral("RUNNING"));

    // BlockA 仍是 RUNNING（未因第二次 EI1 再次转移，
    // 因为 visited 集合拦截了 A:EI1 的二次访问）
    QCOMPARE(blockA->currentState_, QStringLiteral("RUNNING"));
}

void TestRuntimeIntegration::testPeriodicTimerEvents()
{
    DeviceModel *device = createTestDevice();
    QVERIFY(device != nullptr);

    const QJsonDocument serialized = Serializer::serialize(device);

    ProjectDocument doc;
    doc.project = createMinimalProjectModel();
    doc.deviceModel = serialized.object();

    IEC61499RuntimeManager manager;
    bool loadResult = manager.loadFromProject(doc);
    QVERIFY(loadResult);

    QSignalSpy eventSpy(&manager, &IEC61499RuntimeManager::blockEvent);

    // 设置 10ms 周期以便快速测试
    manager.setCycleInterval(10);

    // 启动定时器
    manager.start();

    // 等待至少一个周期
    QTest::qWait(50);

    // 停止定时器
    manager.stop();

    // 验证至少发送了 TICK 事件
    QVERIFY(eventSpy.count() > 0);

    // 验证事件名为 TICK
    bool foundTick = false;
    for (int i = 0; i < eventSpy.count(); ++i) {
        const QString evt = eventSpy.at(i).at(1).toString();
        if (evt == QStringLiteral("TICK")) {
            foundTick = true;
            break;
        }
    }
    QVERIFY(foundTick);

    delete device;
}

QTEST_MAIN(TestRuntimeIntegration)
#include "test_runtime_integration.moc"
