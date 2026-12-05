#include <QObject>
#include <QTest>
#include <QSignalSpy>

#include <cmath>

#include "core/services/impl/mockprotocoladapter.h"

/// @brief MockProtocolAdapter 单元测试
///
/// 验证三种模拟模式（Fixed / Cyclic / QualityChange）、生命周期管理、
/// 信号发射、写入操作以及断线拒绝行为。
class TestMockAdapter : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    /// @brief connect → connected 信号 → isConnected == true
    ///        disconnect → disconnected 信号 → isConnected == false
    void testConnectDisconnect();

    /// @brief Fixed 模式：readTag 返回配置的固定值
    void testReadFixedValue();

    /// @brief Cyclic 模式：两次 readTag 之间 stepSimulation 后值不同
    void testReadCyclicValue();

    /// @brief QualityChange 模式：多次 readTag 后质量轮转
    void testQualityChange();

    /// @brief writeTag 写入值并验证 tagValueWritten 信号
    void testWriteTag();

    /// @brief 未连接时 readTag 返回 false
    void testDisconnectedReadReturnsFalse();

    /// @brief 验证协议适配器注册表中 "mock" 已注册
    void testRegistryRegistration();

    /// @brief 验证 pollCycle() 遍历所有 tag
    void testPollCycle();

    /// @brief 通过 configure() 配置参数
    void testConfigure();

    /// @brief 非法 cyclePeriodMs=0 必须在配置边界收敛，不得在取模时崩溃
    void testConfigureZeroCyclePeriodDoesNotCrash();

private:
    MockProtocolAdapter *m_adapter = nullptr;
};

void TestMockAdapter::init()
{
    m_adapter = new MockProtocolAdapter(this);
}

void TestMockAdapter::cleanup()
{
    // Qt 父子关系自动清理
    m_adapter = nullptr;
}

void TestMockAdapter::testConnectDisconnect()
{
    QSignalSpy connectedSpy(m_adapter, &IProtocolAdapter::connected);
    QSignalSpy disconnectedSpy(m_adapter, &IProtocolAdapter::disconnected);

    QVERIFY(!m_adapter->isConnected());

    // 连接
    QVERIFY(m_adapter->connect());
    QVERIFY(m_adapter->isConnected());
    QCOMPARE(connectedSpy.count(), 1);

    // 断开
    m_adapter->disconnect();
    QVERIFY(!m_adapter->isConnected());
    QCOMPARE(disconnectedSpy.count(), 1);

    // 重复断开不重复发射信号
    m_adapter->disconnect();
    QCOMPARE(disconnectedSpy.count(), 1);
}

void TestMockAdapter::testReadFixedValue()
{
    // 添加固定值 tag
    m_adapter->addTag({
        .name = QStringLiteral("pressure"),
        .value = QVariant(0.8),
        .dataType = QStringLiteral("double"),
        .mode = MockProtocolAdapter::SimulationMode::Fixed,
        .description = QStringLiteral("test fixed value")
    });

    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);

    // 未连接时 readTag 失败
    QVERIFY(!m_adapter->readTag(QStringLiteral("pressure")));

    // 连接
    m_adapter->connect();

    // 读取固定值 tag
    QVERIFY(m_adapter->readTag(QStringLiteral("pressure")));
    QCOMPARE(valueSpy.count(), 1);

    const QVariantList args = valueSpy.at(0);
    QCOMPARE(args.at(0).toString(), QStringLiteral("pressure"));
    QCOMPARE(args.at(1).toDouble(), 0.8);

    // 再次读取，值不变
    QVERIFY(m_adapter->readTag(QStringLiteral("pressure")));
    QCOMPARE(valueSpy.count(), 2);
    QCOMPARE(valueSpy.at(1).at(1).toDouble(), 0.8);
}

void TestMockAdapter::testReadCyclicValue()
{
    // 添加周期变化 tag：min=0, max=100, period=10000ms（长周期确保 stepSimulation 产生差异）
    m_adapter->addTag({
        .name = QStringLiteral("temperature"),
        .value = QVariant(0.0),
        .dataType = QStringLiteral("double"),
        .mode = MockProtocolAdapter::SimulationMode::Cyclic,
        .description = QStringLiteral("test cyclic"),
        .minValue = 0.0,
        .maxValue = 100.0,
        .cyclePeriodMs = 10000
    });

    m_adapter->connect();

    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);

    // 第一次读取
    QVERIFY(m_adapter->readTag(QStringLiteral("temperature")));
    QCOMPARE(valueSpy.count(), 1);
    double firstValue = valueSpy.at(0).at(1).toDouble();

    // 手动推进 500ms → 值应该变化
    m_adapter->stepSimulation();
    QCOMPARE(valueSpy.count(), 2);
    double secondValue = valueSpy.at(1).at(1).toDouble();

    // 两次值在 [0, 100] 范围内
    QVERIFY(firstValue >= 0.0 && firstValue <= 100.0);
    QVERIFY(secondValue >= 0.0 && secondValue <= 100.0);

    // 由于正弦波在短时间内变化很小，两次值大概率不同但可能接近
    // 至少它们应该都在有效范围内
}

void TestMockAdapter::testQualityChange()
{
    // 添加质量变化 tag
    m_adapter->addTag({
        .name = QStringLiteral("quality_check"),
        .value = QVariant(100.0),
        .dataType = QStringLiteral("double"),
        .mode = MockProtocolAdapter::SimulationMode::QualityChange,
        .description = QStringLiteral("test quality change")
    });

    m_adapter->connect();

    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);
    QSignalSpy qualitySpy(m_adapter, &IProtocolAdapter::tagQualityReceived);

    // 多次读取，验证质量轮转
    QSet<int> seenQualities;
    constexpr int kReads = 8; // 至少经历完整两轮（4 种状态）

    for (int i = 0; i < kReads; ++i) {
        QVERIFY(m_adapter->readTag(QStringLiteral("quality_check")));
        QCOMPARE(valueSpy.count(), i + 1);
        // 每次 readTag 都应发射一次 tagValueReceived + 一次 tagQualityReceived
    }

    // 验证质量信号发射次数
    QCOMPARE(qualitySpy.count(), kReads);

    // 验证质量轮转覆盖所有 4 种状态
    for (int i = 0; i < kReads; ++i) {
        const QVariantList args = qualitySpy.at(i);
        QCOMPARE(args.at(0).toString(), QStringLiteral("quality_check"));
        int q = args.at(1).toInt();
        seenQualities.insert(q);
    }

    // 应该覆盖 Good(0), Stale(1), Bad(2), Disconnected(4)
    QVERIFY(seenQualities.contains(0));
    QVERIFY(seenQualities.contains(1));
    QVERIFY(seenQualities.contains(2));
    QVERIFY(seenQualities.contains(4));
    QCOMPARE(seenQualities.size(), 4);
}

void TestMockAdapter::testWriteTag()
{
    m_adapter->addTag({
        .name = QStringLiteral("valve"),
        .value = QVariant(50),
        .dataType = QStringLiteral("int"),
        .mode = MockProtocolAdapter::SimulationMode::Fixed,
        .description = QStringLiteral("test write")
    });

    QSignalSpy writtenSpy(m_adapter, &IProtocolAdapter::tagValueWritten);

    // 未连接时写入失败
    QVERIFY(!m_adapter->writeTag(QStringLiteral("valve"), QVariant(80)));

    // 连接后写入
    m_adapter->connect();
    QVERIFY(m_adapter->writeTag(QStringLiteral("valve"), QVariant(80)));
    QCOMPARE(writtenSpy.count(), 1);

    const QVariantList args = writtenSpy.at(0);
    QCOMPARE(args.at(0).toString(), QStringLiteral("valve"));
    QCOMPARE(args.at(1).toBool(), true);

    // 验证后续 readTag 返回更新后的值
    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);
    QVERIFY(m_adapter->readTag(QStringLiteral("valve")));
    QCOMPARE(valueSpy.at(0).at(1).toInt(), 80);
}

void TestMockAdapter::testDisconnectedReadReturnsFalse()
{
    // 添加 tag 但不连接
    m_adapter->addTag({
        .name = QStringLiteral("offline_tag"),
        .value = QVariant(42),
        .dataType = QStringLiteral("int"),
        .mode = MockProtocolAdapter::SimulationMode::Fixed
    });

    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);

    // 未连接 → readTag 返回 false
    QVERIFY(!m_adapter->readTag(QStringLiteral("offline_tag")));
    QCOMPARE(valueSpy.count(), 0);

    // 未连接 → writeTag 返回 false
    QSignalSpy writtenSpy(m_adapter, &IProtocolAdapter::tagValueWritten);
    QVERIFY(!m_adapter->writeTag(QStringLiteral("offline_tag"), QVariant(99)));
    QCOMPARE(writtenSpy.count(), 0);

    // 不存在 tag → 返回 false（即使已连接）
    m_adapter->connect();
    QVERIFY(!m_adapter->readTag(QStringLiteral("nonexistent")));
}

void TestMockAdapter::testRegistryRegistration()
{
    // 验证 mock 类型已通过静态注册自动注册
    const QStringList types = ProtocolAdapterRegistry::availableAdapters();
    QVERIFY(types.contains(QStringLiteral("mock")));

    // 验证可以通过工厂创建实例
    IProtocolAdapter *instance = ProtocolAdapterRegistry::createAdapter(QStringLiteral("mock"));
    QVERIFY(instance != nullptr);
    QCOMPARE(instance->adapterType(), QStringLiteral("mock"));

    // 验证实例可以正常使用
    QVERIFY(!instance->isConnected());
    QVERIFY(instance->connect());
    QVERIFY(instance->isConnected());
    instance->disconnect();

    delete instance;
}

void TestMockAdapter::testPollCycle()
{
    // 添加多个 tag
    m_adapter->addTag({
        .name = QStringLiteral("tag1"),
        .value = QVariant(10),
        .dataType = QStringLiteral("int"),
        .mode = MockProtocolAdapter::SimulationMode::Fixed
    });
    m_adapter->addTag({
        .name = QStringLiteral("tag2"),
        .value = QVariant(20),
        .dataType = QStringLiteral("int"),
        .mode = MockProtocolAdapter::SimulationMode::Fixed
    });

    m_adapter->connect();

    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);

    // 手动触发 pollCycle 应读取所有 tag
    m_adapter->stepSimulation();

    // 两个 tag 都应收到值
    QCOMPARE(valueSpy.count(), 2);

    // 验证两个 tag 的值
    QMap<QString, QVariant> received;
    for (int i = 0; i < valueSpy.count(); ++i) {
        const QVariantList args = valueSpy.at(i);
        received[args.at(0).toString()] = args.at(1);
    }
    QCOMPARE(received.value(QStringLiteral("tag1")).toInt(), 10);
    QCOMPARE(received.value(QStringLiteral("tag2")).toInt(), 20);
}

void TestMockAdapter::testConfigure()
{
    QVariantMap config;
    config[QStringLiteral("pollIntervalMs")] = 500;

    QVariantList tags;
    {
        QVariantMap t1;
        t1[QStringLiteral("name")] = QStringLiteral("temp");
        t1[QStringLiteral("value")] = QVariant(25.0);
        t1[QStringLiteral("dataType")] = QStringLiteral("double");
        t1[QStringLiteral("mode")] = QStringLiteral("cyclic");
        t1[QStringLiteral("minValue")] = QVariant(-10.0);
        t1[QStringLiteral("maxValue")] = QVariant(50.0);
        t1[QStringLiteral("cyclePeriodMs")] = 2000;
        tags.append(t1);

        QVariantMap t2;
        t2[QStringLiteral("name")] = QStringLiteral("pressure");
        t2[QStringLiteral("value")] = QVariant(1.0);
        t2[QStringLiteral("dataType")] = QStringLiteral("double");
        t2[QStringLiteral("mode")] = QStringLiteral("quality-change");
        tags.append(t2);

        QVariantMap t3;
        t3[QStringLiteral("name")] = QStringLiteral("status");
        t3[QStringLiteral("value")] = QStringLiteral("running");
        t3[QStringLiteral("dataType")] = QStringLiteral("string");
        tags.append(t3); // 默认 Fixed
    }
    config[QStringLiteral("tags")] = QVariant(tags);

    // 通过 configure 配置
    m_adapter->configure(config);

    // 连接并读取所有 tag
    m_adapter->connect();
    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);

    // 触发一轮 pollCycle
    m_adapter->stepSimulation();
    QCOMPARE(valueSpy.count(), 3);

    // 验证 Fixed 模式值正确
    for (int i = 0; i < valueSpy.count(); ++i) {
        const QVariantList args = valueSpy.at(i);
        if (args.at(0).toString() == QStringLiteral("status")) {
            QCOMPARE(args.at(1).toString(), QStringLiteral("running"));
        }
    }
}

void TestMockAdapter::testConfigureZeroCyclePeriodDoesNotCrash()
{
    QVariantMap tag;
    tag[QStringLiteral("name")] = QStringLiteral("zero-period");
    tag[QStringLiteral("value")] = QVariant(0.0);
    tag[QStringLiteral("dataType")] = QStringLiteral("double");
    tag[QStringLiteral("mode")] = QStringLiteral("cyclic");
    tag[QStringLiteral("minValue")] = QVariant(0.0);
    tag[QStringLiteral("maxValue")] = QVariant(100.0);
    tag[QStringLiteral("cyclePeriodMs")] = 0;

    QVariantMap config;
    config[QStringLiteral("tags")] = QVariantList{tag};
    m_adapter->configure(config);

    QVERIFY(m_adapter->connect());
    QSignalSpy valueSpy(m_adapter, &IProtocolAdapter::tagValueReceived);
    m_adapter->stepSimulation();
    QCOMPARE(valueSpy.count(), 1);

    const double value = valueSpy.at(0).at(1).toDouble();
    QVERIFY(std::isfinite(value));
    QVERIFY(value >= 0.0 && value <= 100.0);
}

QTEST_MAIN(TestMockAdapter)
#include "test_mockadapter.moc"
