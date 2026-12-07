#include <QObject>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTemporaryFile>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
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
    void testSampleTickRecordsDataPoint();
    void testQueryHistoryByTimeRange();
    void testQueryLatestReturnsNPoints();
    void testRingBufferCapDropsOldest();
    void testFlushToDiskContinuesAfterRingBufferSaturation();
    void testClearHistory();
    void testClearAll();
    void testExportToCsv();
    void testNonNumericTagIgnored();
    void testMultipleTags();
    void testRemoveTrendConfig();
    void testQueryMultiHistory();
    void testUnconfiguredTagIgnored();
    void testSampleIntervalEnforced();
    void testPeriodicSamplingWithoutTagChange();

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tagService = nullptr;
    MemoryTrendService *m_service = nullptr;
};

// ═══════════════════════════════════════════════════════════════
//  Test Fixture
// ═══════════════════════════════════════════════════════════════

void TestMemoryTrendService::initTestCase()
{
    m_tagStore = new huayan::tagstore::InMemoryTagStore();
    m_tagService = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
    m_tagService->registerTag("trend.temp", "double");
    m_tagService->registerTag("trend.pressure", "double");
    m_tagService->registerTag("trend.flow", "double");

    m_service = new MemoryTrendService(m_tagService, this);
}

void TestMemoryTrendService::cleanupTestCase()
{
    delete m_tagService;
    delete m_tagStore;
    m_tagService = nullptr;
    m_tagStore = nullptr;
}

void TestMemoryTrendService::init()
{
    TrendConfig tempCfg;
    tempCfg.id = "cfg-temp";
    tempCfg.tagName = "trend.temp";
    tempCfg.sampleIntervalMs = 0; // 0 = always sample on each sampleTick
    tempCfg.maxSamples = 100;
    tempCfg.label = QStringLiteral("温度趋势");
    tempCfg.enabled = true;
    m_service->addTrendConfig(tempCfg);

    TrendConfig pressCfg;
    pressCfg.id = "cfg-pressure";
    pressCfg.tagName = "trend.pressure";
    pressCfg.sampleIntervalMs = 0;
    pressCfg.maxSamples = 50;
    pressCfg.enabled = true;
    m_service->addTrendConfig(pressCfg);

    // Set initial tag values so sampleTick has data to poll
    m_tagService->updateTagValue("trend.temp", 0.0);
    m_tagService->updateTagValue("trend.pressure", 0.0);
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

    // Buffer exists even before any sample tick
    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);
}

void TestMemoryTrendService::testSampleTickRecordsDataPoint()
{
    m_tagService->updateTagValue("trend.temp", 75.5);
    m_service->sampleTick();

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 1);
    QCOMPARE(points.first().tagName, QStringLiteral("trend.temp"));
    QCOMPARE(points.first().value, 75.5);
    QCOMPARE(points.first().quality, DataQuality::Good);
    QVERIFY(points.first().timestamp.isValid());
}

void TestMemoryTrendService::testQueryHistoryByTimeRange()
{
    const auto before = QDateTime::currentDateTime();
    m_tagService->updateTagValue("trend.temp", 50.0);
    m_service->sampleTick();
    m_tagService->updateTagValue("trend.temp", 60.0);
    m_service->sampleTick();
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
        m_service->sampleTick();
    }

    auto latest5 = m_service->queryLatest("trend.temp", 5);
    QCOMPARE(latest5.size(), 5);
    QCOMPARE(latest5.at(0).value, 5.0);
    QCOMPARE(latest5.at(4).value, 9.0);

    auto all = m_service->queryLatest("trend.temp", 100);
    QCOMPARE(all.size(), 10);
}

void TestMemoryTrendService::testRingBufferCapDropsOldest()
{
    const int maxSamples = 100;
    m_tagService->registerTag("trend.cap_test", "double");
    TrendConfig cfg;
    cfg.id = "cfg-cap-test";
    cfg.tagName = "trend.cap_test";
    cfg.sampleIntervalMs = 0;
    cfg.maxSamples = maxSamples;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    for (int i = 0; i < maxSamples + 50; ++i) {
        m_tagService->updateTagValue("trend.cap_test", static_cast<double>(i));
        m_service->sampleTick();
    }

    auto latestAll = m_service->queryLatest("trend.cap_test", maxSamples + 100);
    QCOMPARE(latestAll.size(), maxSamples);

    QCOMPARE(latestAll.first().value, 50.0);
    QCOMPARE(latestAll.last().value, maxSamples + 49.0);
}

// 回归：MemoryTrendService 也必须以绝对写入游标刷新；环形缓冲满员后
// data.size() 恒等于 maxSize，旧实现会永久停止增量落盘。
void TestMemoryTrendService::testFlushToDiskContinuesAfterRingBufferSaturation()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());
    m_service->setProjectDir(tmpDir.path());

    const QString tag = QStringLiteral("trend.sat");
    m_tagService->registerTag(tag, QStringLiteral("double"));
    const int maxSamples = 10;
    TrendConfig cfg;
    cfg.id = QStringLiteral("cfg-sat");
    cfg.tagName = tag;
    cfg.sampleIntervalMs = 0;
    cfg.maxSamples = maxSamples;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    const auto persistedLines = [&tmpDir, &tag]() {
        QFile file(tmpDir.filePath(QStringLiteral(".hy/history/%1.jsonl").arg(tag)));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        int count = 0;
        while (!in.atEnd()) {
            if (!in.readLine().trimmed().isEmpty()) ++count;
        }
        return count;
    };

    for (int i = 0; i < maxSamples; ++i) {
        m_tagService->updateTagValue(tag, static_cast<double>(i));
        m_service->sampleTick();
    }
    m_service->flushToDisk();
    QCOMPARE(persistedLines(), maxSamples);

    for (int i = maxSamples; i < maxSamples * 2; ++i) {
        m_tagService->updateTagValue(tag, static_cast<double>(i));
        m_service->sampleTick();
    }
    m_service->flushToDisk();
    QCOMPARE(persistedLines(), maxSamples * 2);
}

void TestMemoryTrendService::testClearHistory()
{
    m_tagService->updateTagValue("trend.temp", 100.0);
    m_service->sampleTick();

    QSignalSpy spy(m_service, &MemoryTrendService::historyCleared);

    m_service->clearHistory("trend.temp");
    QCOMPARE(spy.count(), 1);

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);

    m_service->clearHistory("nonexistent");
}

void TestMemoryTrendService::testClearAll()
{
    m_tagService->updateTagValue("trend.temp", 1.0);
    m_tagService->updateTagValue("trend.pressure", 2.0);
    m_service->sampleTick();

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
    m_service->sampleTick();
    m_tagService->updateTagValue("trend.temp", 60.0);
    m_service->sampleTick();

    const QString formulaTag = QStringLiteral("=SUM(1+1)");
    m_tagService->registerTag(formulaTag, QStringLiteral("double"));
    TrendConfig formulaCfg;
    formulaCfg.id = QStringLiteral("cfg-formula");
    formulaCfg.tagName = formulaTag;
    formulaCfg.sampleIntervalMs = 0;
    formulaCfg.maxSamples = 10;
    formulaCfg.enabled = true;
    m_service->addTrendConfig(formulaCfg);
    m_tagService->updateTagValue(formulaTag, -7.5);
    m_service->sampleTick();

    const auto before = QDateTime::currentDateTime().addDays(-1);
    const auto after = QDateTime::currentDateTime().addDays(1);

    bool ok = m_service->exportToCsv(tmpFile.fileName(),
        QStringList{"trend.temp", formulaTag}, before, after);
    QVERIFY(ok);

    tmpFile.seek(0);
    const auto content = tmpFile.readAll();
    QVERIFY(content.contains("timestamp,tagName,value,quality"));
    QVERIFY(content.contains("trend.temp,50"));
    QVERIFY(content.contains("trend.temp,60"));
    QVERIFY(content.contains("\"'=SUM(1+1)\""));
    QVERIFY(content.contains(",-7.5,"));

    bool failResult = m_service->exportToCsv(
        "/nonexistent/dir/out.csv", {"trend.temp"}, before, after);
    QVERIFY(!failResult);
}

void TestMemoryTrendService::testNonNumericTagIgnored()
{
    m_tagService->registerTag("trend.message", "string");

    TrendConfig cfg;
    cfg.id = "cfg-msg";
    cfg.tagName = "trend.message";
    cfg.maxSamples = 10;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    m_tagService->updateTagValue("trend.message", QVariant("hello"));
    m_service->sampleTick();

    auto points = m_service->queryLatest("trend.message", 10);
    QCOMPARE(points.size(), 0);
}

void TestMemoryTrendService::testMultipleTags()
{
    m_tagService->updateTagValue("trend.temp", 10.0);
    m_tagService->updateTagValue("trend.pressure", 20.0);
    m_tagService->updateTagValue("trend.flow", 30.0);
    m_service->sampleTick();

    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.pressure", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.flow", 10).size(), 0);
}

void TestMemoryTrendService::testRemoveTrendConfig()
{
    QCOMPARE(m_service->trendConfigs().size(), 2);

    m_tagService->updateTagValue("trend.temp", 42.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);

    m_service->removeTrendConfig("cfg-temp");
    QCOMPARE(m_service->trendConfigs().size(), 1);

    m_service->removeTrendConfig("nonexistent");
    QCOMPARE(m_service->trendConfigs().size(), 1);

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 1);
    QCOMPARE(points.first().value, 42.0);
}

void TestMemoryTrendService::testQueryMultiHistory()
{
    m_tagService->updateTagValue("trend.temp", 1.0);
    m_tagService->updateTagValue("trend.pressure", 2.0);
    m_service->sampleTick();

    const auto before = QDateTime::currentDateTime().addDays(-1);
    const auto after = QDateTime::currentDateTime().addDays(1);

    auto results = m_service->queryMultiHistory(
        {"trend.temp", "trend.pressure", "trend.flow"},
        before, after, SampleMode::Raw);

    QCOMPARE(results.size(), 2);
    QCOMPARE(results.value("trend.temp").size(), 1);
    QCOMPARE(results.value("trend.pressure").size(), 1);
    QVERIFY(!results.contains("trend.flow"));
}

void TestMemoryTrendService::testUnconfiguredTagIgnored()
{
    m_tagService->registerTag("unconfigured", "double");
    m_tagService->updateTagValue("unconfigured", 42.0);
    m_service->sampleTick();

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

    m_tagService->updateTagValue("trend.interval_test", 10.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.interval_test", 10).size(), 1);

    // Rapid sampleTicks should NOT produce new samples (500ms gate)
    m_tagService->updateTagValue("trend.interval_test", 10.0);
    m_service->sampleTick();
    m_service->sampleTick();
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.interval_test", 10).size(), 1);

    // Wait past interval
    QTest::qSleep(600);
    m_tagService->updateTagValue("trend.interval_test", 20.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.interval_test", 10).size(), 2);

    auto points = m_service->queryLatest("trend.interval_test", 100);
    QCOMPARE(points.at(0).value, 10.0);
    QCOMPARE(points.at(1).value, 20.0);
}

void TestMemoryTrendService::testPeriodicSamplingWithoutTagChange()
{
    // Prove that sampleTick() polls the current tag value even when no
    // tagValueChanged signal fires — this is the key requirement for stable
    // periodic sampling.
    m_tagService->registerTag("trend.periodic_test", "double");
    TrendConfig cfg;
    cfg.id = "cfg-periodic";
    cfg.tagName = "trend.periodic_test";
    cfg.sampleIntervalMs = 200;
    cfg.maxSamples = 100;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    // Set a value and sample once
    m_tagService->updateTagValue("trend.periodic_test", 100.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 1);

    // Rapid ticks without value change — interval gate should hold at 1
    m_service->sampleTick();
    m_service->sampleTick();
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 1);

    // Wait past interval and sample — should poll current value (100.0)
    // from ITagService without any updateTagValue call in between
    QTest::qSleep(300);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 2);

    auto points = m_service->queryLatest("trend.periodic_test", 10);
    QCOMPARE(points.at(1).value, 100.0);
    QCOMPARE(points.at(1).quality, DataQuality::Good);
}

QTEST_MAIN(TestMemoryTrendService)
#include "test_memorytrendservice.moc"
