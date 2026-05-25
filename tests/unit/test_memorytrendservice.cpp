#include <QObject>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryFile>

#include "core/services/mocktagservice.h"
#include "core/services/impl/memorytrendservice.h"

class TestMemoryTrendService : public QObject
{
    Q_OBJECT

public:
    TestMemoryTrendService() = default;
    ~TestMemoryTrendService() override = default;

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void testAddTrendConfigCreatesBuffer();
    void testTagValueChangeRecordsDataPoint();
    void testQueryHistoryByTimeRange();
    void testQueryLatestReturnsNPoints();
    void testRingBufferCapDropsOldest();
    void testClearHistory();
    void testClearAll();
    void testExportToCsv();
    void testNonNumericTagIgnored();
    void testMultipleTags();
    void testRemoveTrendConfig();
    void testQueryMultiHistory();
    void testUnconfiguredTagIgnored();
    void testSampleIntervalEnforced();

private:
    MockTagService *m_tagService = nullptr;
    MemoryTrendService *m_service = nullptr;
};

// ═══════════════════════════════════════════════════════════════
//  Test Fixture
// ═══════════════════════════════════════════════════════════════

void TestMemoryTrendService::initTestCase()
{
    m_tagService = new MockTagService(this);
    // 注册测试 tag
    m_tagService->registerTag("trend.temp", "double");
    m_tagService->registerTag("trend.pressure", "double");
    m_tagService->registerTag("trend.flow", "double");

    m_service = new MemoryTrendService(m_tagService, this);
}

void TestMemoryTrendService::cleanupTestCase()
{
    // QTemporaryFile cleanup done by destructor
}

void TestMemoryTrendService::init()
{
    // 每个测试前添加趋势配置
    TrendConfig tempCfg;
    tempCfg.id = "cfg-temp";
    tempCfg.tagName = "trend.temp";
    tempCfg.sampleIntervalMs = 0;
    tempCfg.maxSamples = 100;
    tempCfg.label = "温度趋势";
    tempCfg.enabled = true;
    m_service->addTrendConfig(tempCfg);

    TrendConfig pressCfg;
    pressCfg.id = "cfg-pressure";
    pressCfg.tagName = "trend.pressure";
    pressCfg.sampleIntervalMs = 0;
    pressCfg.maxSamples = 50;
    m_service->addTrendConfig(pressCfg);
}

void TestMemoryTrendService::cleanup()
{
    m_service->clearAll();
}

// ═══════════════════════════════════════════════════════════════
//  Tests
// ═══════════════════════════════════════════════════════════════

void TestMemoryTrendService::testAddTrendConfigCreatesBuffer()
{
    QCOMPARE(m_service->trendConfigs().size(), 2);

    // 验证缓冲区存在（即使还未采样）
    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);
}

void TestMemoryTrendService::testTagValueChangeRecordsDataPoint()
{
    QSignalSpy spy(m_service, &MemoryTrendService::newDataPoint);

    m_tagService->updateTagValue("trend.temp", 75.5);
    QCOMPARE(spy.count(), 1);

    const auto point = spy.at(0).at(0).value<DataPoint>();
    QCOMPARE(point.tagName, QStringLiteral("trend.temp"));
    QCOMPARE(point.value, 75.5);
    QCOMPARE(point.quality, DataQuality::Good);
    QVERIFY(point.timestamp.isValid());
}

void TestMemoryTrendService::testQueryHistoryByTimeRange()
{
    const auto before = QDateTime::currentDateTime();
    m_tagService->updateTagValue("trend.temp", 50.0);
    m_tagService->updateTagValue("trend.temp", 60.0);
    const auto after = QDateTime::currentDateTime();

    auto all = m_service->queryHistory("trend.temp", before, after, SampleMode::Raw);
    QCOMPARE(all.size(), 2);

    auto partial = m_service->queryHistory(
        "trend.temp", before.addSecs(1), after, SampleMode::Raw);
    QVERIFY(partial.size() < 2);
}

void TestMemoryTrendService::testQueryLatestReturnsNPoints()
{
    for (int i = 0; i < 10; ++i) {
        m_tagService->updateTagValue("trend.temp", static_cast<double>(i));
    }

    auto latest5 = m_service->queryLatest("trend.temp", 5);
    QCOMPARE(latest5.size(), 5);
    // 最后 5 个值应为 5,6,7,8,9
    QCOMPARE(latest5.at(0).value, 5.0);
    QCOMPARE(latest5.at(4).value, 9.0);

    // 请求超出范围时返回全部
    auto all = m_service->queryLatest("trend.temp", 100);
    QCOMPARE(all.size(), 10);
}

void TestMemoryTrendService::testRingBufferCapDropsOldest()
{
    const int maxSamples = 100;
    // 使用独立 tag 避免 init() 中 cfg-pressure(maxSamples=50) 干扰
    m_tagService->registerTag("trend.cap_test", "double");
    TrendConfig cfg;
    cfg.id = "cfg-cap-test";
    cfg.tagName = "trend.cap_test";
    cfg.sampleIntervalMs = 0; // 0 = bypass interval gate, test ring buffer independently
    cfg.maxSamples = maxSamples;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    // 填充到超过上限
    for (int i = 0; i < maxSamples + 50; ++i) {
        m_tagService->updateTagValue("trend.cap_test", static_cast<double>(i));
    }

    auto latestAll = m_service->queryLatest("trend.cap_test", maxSamples + 100);
    QCOMPARE(latestAll.size(), maxSamples);

    // 验证最旧值已被丢弃（应当从 50 开始，不是 0）
    QCOMPARE(latestAll.first().value, 50.0);
    QCOMPARE(latestAll.last().value, maxSamples + 49.0);
}

void TestMemoryTrendService::testClearHistory()
{
    m_tagService->updateTagValue("trend.temp", 100.0);

    QSignalSpy spy(m_service, &MemoryTrendService::historyCleared);

    m_service->clearHistory("trend.temp");
    QCOMPARE(spy.count(), 1);

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);

    // 清除不存在的 tag 不应崩溃
    m_service->clearHistory("nonexistent");
}

void TestMemoryTrendService::testClearAll()
{
    m_tagService->updateTagValue("trend.temp", 1.0);
    m_tagService->updateTagValue("trend.pressure", 2.0);

    QCOMPARE(m_service->trendConfigs().size(), 2);
    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.pressure", 10).size(), 1);

    m_service->clearAll();

    QCOMPARE(m_service->trendConfigs().size(), 0);
    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 0);
    QCOMPARE(m_service->queryLatest("trend.pressure", 10).size(), 0);
}

void TestMemoryTrendService::testExportToCsv()
{
    QTemporaryFile tmpFile;
    QVERIFY(tmpFile.open());

    m_tagService->updateTagValue("trend.temp", 50.0);
    m_tagService->updateTagValue("trend.temp", 60.0);

    const auto before = QDateTime::currentDateTime().addDays(-1);
    const auto after = QDateTime::currentDateTime().addDays(1);

    bool ok = m_service->exportToCsv(tmpFile.fileName(),
        QStringList{"trend.temp"}, before, after);
    QVERIFY(ok);

    tmpFile.seek(0);
    const auto content = tmpFile.readAll();
    QVERIFY(content.contains("timestamp,tagName,value,quality"));
    QVERIFY(content.contains("trend.temp,50"));
    QVERIFY(content.contains("trend.temp,60"));

    // 不存在的文件路径应返回 false（不可写目录）
    bool failResult = m_service->exportToCsv(
        "/nonexistent/dir/out.csv", {"trend.temp"}, before, after);
    QVERIFY(!failResult);
}

void TestMemoryTrendService::testNonNumericTagIgnored()
{
    // 非 double 类型的 tag 不应导致崩溃
    m_tagService->registerTag("trend.message", "string");

    TrendConfig cfg;
    cfg.id = "cfg-msg";
    cfg.tagName = "trend.message";
    cfg.maxSamples = 10;
    m_service->addTrendConfig(cfg);

    // string 值无法转为 double → 应被忽略，不记录
    m_tagService->updateTagValue("trend.message", QVariant("hello"));

    auto points = m_service->queryLatest("trend.message", 10);
    QCOMPARE(points.size(), 0);
}

void TestMemoryTrendService::testMultipleTags()
{
    m_tagService->updateTagValue("trend.temp", 10.0);
    m_tagService->updateTagValue("trend.pressure", 20.0);
    m_tagService->updateTagValue("trend.flow", 30.0); // flow 没有配置趋势

    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.pressure", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.flow", 10).size(), 0); // 未配置
}

void TestMemoryTrendService::testRemoveTrendConfig()
{
    QCOMPARE(m_service->trendConfigs().size(), 2);

    // 先采样再移除配置，验证缓冲区数据保留
    m_tagService->updateTagValue("trend.temp", 42.0);
    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);

    m_service->removeTrendConfig("cfg-temp");
    QCOMPARE(m_service->trendConfigs().size(), 1);

    // 删除不存在的配置
    m_service->removeTrendConfig("nonexistent");
    QCOMPARE(m_service->trendConfigs().size(), 1);

    // 缓冲区数据在配置移除后仍保留
    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 1);
    QCOMPARE(points.first().value, 42.0);
}

void TestMemoryTrendService::testQueryMultiHistory()
{
    m_tagService->updateTagValue("trend.temp", 1.0);
    m_tagService->updateTagValue("trend.pressure", 2.0);

    const auto before = QDateTime::currentDateTime().addDays(-1);
    const auto after = QDateTime::currentDateTime().addDays(1);

    auto results = m_service->queryMultiHistory(
        {"trend.temp", "trend.pressure", "trend.flow"},
        before, after, SampleMode::Raw);

    QCOMPARE(results.size(), 2); // flow 未配置，不应包含
    QCOMPARE(results.value("trend.temp").size(), 1);
    QCOMPARE(results.value("trend.pressure").size(), 1);
    QVERIFY(!results.contains("trend.flow"));
}

void TestMemoryTrendService::testUnconfiguredTagIgnored()
{
    // 未通过 addTrendConfig 注册的 tag 应被忽略
    m_tagService->registerTag("unconfigured", "double");
    m_tagService->updateTagValue("unconfigured", 42.0);

    auto points = m_service->queryLatest("unconfigured", 10);
    QCOMPARE(points.size(), 0);
}

void TestMemoryTrendService::testSampleIntervalEnforced()
{
    m_tagService->registerTag("trend.interval_test", "double");
    TrendConfig cfg;
    cfg.id = "cfg-interval-test";
    cfg.tagName = "trend.interval_test";
    cfg.sampleIntervalMs = 500;
    cfg.maxSamples = 100;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    QSignalSpy spy(m_service, &MemoryTrendService::newDataPoint);

    m_tagService->updateTagValue("trend.interval_test", 10.0);
    QCOMPARE(spy.count(), 1);

    m_tagService->updateTagValue("trend.interval_test", 20.0);
    QCOMPARE(spy.count(), 1);

    QTest::qSleep(600);

    m_tagService->updateTagValue("trend.interval_test", 30.0);
    QCOMPARE(spy.count(), 2);

    auto points = m_service->queryLatest("trend.interval_test", 100);
    QCOMPARE(points.size(), 2);
    QCOMPARE(points.at(0).value, 10.0);
    QCOMPARE(points.at(1).value, 30.0);
}

QTEST_MAIN(TestMemoryTrendService)
#include "test_memorytrendservice.moc"
