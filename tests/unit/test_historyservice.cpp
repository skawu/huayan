#include <QObject>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QTextStream>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/impl/historyservice.h"

/// @brief HistoryService 单元测试
///
/// 覆盖以下功能：
/// - IHistoryService 全接口契约（与 MemoryTrendService 一致的 15 个基础测试）
/// - 环形缓冲区 FIFO 与容量限制
/// - 定时采样与采样间隔门控
/// - 时间范围查询、最近 N 点查询、批量查询
/// - 趋势配置管理（增删查）
/// - CSV 导出
/// - 非数值 tag 过滤
/// - 降采样聚合（Average / Min / Max / Last）
/// - 采样频率配置（Raw / Sec1 / Sec5 / Min1）
/// - JSON Lines 文件持久化后端（JsonlFileBackend）
/// - 延迟写入（flushToDisk 定时刷新）
/// - 即时写入（writeOnSample = true）
/// - 持久化数据加载（loadFromDisk）
///
class TestHistoryService : public QObject
{
    Q_OBJECT

public:
    TestHistoryService() = default;
    ~TestHistoryService() override = default;

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    // ── 基础 IHistoryService 契约（与 MemoryTrendService 一致） ──
    void testAddTrendConfigCreatesBuffer();
    void testSampleTickRecordsDataPoint();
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
    void testPeriodicSamplingWithoutTagChange();

    // ── HistoryService 特有功能 ────────────────────────────
    void testSetSamplingFrequency();
    void testAggregateSamplesAverage();
    void testAggregateSamplesMinMax();
    void testAggregateSamplesLast();
    void testEmptyAggregation();
    void testFileBackendInitCreatesDir();
    void testFileBackendAppendAndLoad();
    void testFileBackendRemove();
    void testFileBackendRemoveAll();
    void testFileBackendLoadMaxEntries();
    void testFileBackendCorruptedLine();
    void testSetProjectDirEnablesPersistence();
    void testFlushToDiskWritesPending();
    void testFlushToDiskContinuesAfterRingBufferSaturation();
    void testWriteOnSampleImmediateFlush();
    void testLoadFromDiskRestoresData();
    void testClearHistoryRemovesFile();
    void testClearAllRemovesAllFiles();
    void testSetBackendNullptrDisablesPersistence();
    void testAppendBatchMultiplePoints();

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tagService = nullptr;
    HistoryService *m_service = nullptr;
};

// ═══════════════════════════════════════════════════════════════
//  Test Fixture
// ═══════════════════════════════════════════════════════════════

void TestHistoryService::initTestCase()
{
    m_tagStore = new huayan::tagstore::InMemoryTagStore();
    m_tagService = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
    m_tagService->registerTag("trend.temp", "double");
    m_tagService->registerTag("trend.pressure", "double");
    m_tagService->registerTag("trend.flow", "double");

    m_service = new HistoryService(m_tagService, this);
}

void TestHistoryService::cleanupTestCase()
{
    delete m_tagService;
    delete m_tagStore;
    m_tagService = nullptr;
    m_tagStore = nullptr;
}

void TestHistoryService::init()
{
    TrendConfig tempCfg;
    tempCfg.id = "cfg-temp";
    tempCfg.tagName = "trend.temp";
    tempCfg.sampleIntervalMs = 0;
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

    m_tagService->updateTagValue("trend.temp", 0.0);
    m_tagService->updateTagValue("trend.pressure", 0.0);
}

void TestHistoryService::cleanup()
{
    m_service->clearAll();
}

// ═══════════════════════════════════════════════════════════════
//  基础 IHistoryService 契约测试
// ═══════════════════════════════════════════════════════════════

void TestHistoryService::testAddTrendConfigCreatesBuffer()
{
    QCOMPARE(m_service->trendConfigs().size(), 2);

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);
}

void TestHistoryService::testSampleTickRecordsDataPoint()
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

void TestHistoryService::testQueryHistoryByTimeRange()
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

void TestHistoryService::testQueryLatestReturnsNPoints()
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

void TestHistoryService::testRingBufferCapDropsOldest()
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

void TestHistoryService::testClearHistory()
{
    m_tagService->updateTagValue("trend.temp", 100.0);
    m_service->sampleTick();

    QSignalSpy spy(m_service, &HistoryService::historyCleared);
    m_service->clearHistory("trend.temp");
    QCOMPARE(spy.count(), 1);

    auto points = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(points.size(), 0);

    m_service->clearHistory("nonexistent");
}

void TestHistoryService::testClearAll()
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

void TestHistoryService::testExportToCsv()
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

void TestHistoryService::testNonNumericTagIgnored()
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

void TestHistoryService::testMultipleTags()
{
    m_tagService->updateTagValue("trend.temp", 10.0);
    m_tagService->updateTagValue("trend.pressure", 20.0);
    m_tagService->updateTagValue("trend.flow", 30.0);
    m_service->sampleTick();

    QCOMPARE(m_service->queryLatest("trend.temp", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.pressure", 10).size(), 1);
    QCOMPARE(m_service->queryLatest("trend.flow", 10).size(), 0);
}

void TestHistoryService::testRemoveTrendConfig()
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

void TestHistoryService::testQueryMultiHistory()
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

void TestHistoryService::testUnconfiguredTagIgnored()
{
    m_tagService->registerTag("unconfigured", "double");
    m_tagService->updateTagValue("unconfigured", 42.0);
    m_service->sampleTick();

    auto points = m_service->queryLatest("unconfigured", 10);
    QCOMPARE(points.size(), 0);
}

void TestHistoryService::testSampleIntervalEnforced()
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

    m_tagService->updateTagValue("trend.interval_test", 10.0);
    m_service->sampleTick();
    m_service->sampleTick();
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.interval_test", 10).size(), 1);

    QTest::qSleep(600);
    m_tagService->updateTagValue("trend.interval_test", 20.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.interval_test", 10).size(), 2);

    auto points = m_service->queryLatest("trend.interval_test", 100);
    QCOMPARE(points.at(0).value, 10.0);
    QCOMPARE(points.at(1).value, 20.0);
}

void TestHistoryService::testPeriodicSamplingWithoutTagChange()
{
    m_tagService->registerTag("trend.periodic_test", "double");
    TrendConfig cfg;
    cfg.id = "cfg-periodic";
    cfg.tagName = "trend.periodic_test";
    cfg.sampleIntervalMs = 200;
    cfg.maxSamples = 100;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    m_tagService->updateTagValue("trend.periodic_test", 100.0);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 1);

    m_service->sampleTick();
    m_service->sampleTick();
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 1);

    QTest::qSleep(300);
    m_service->sampleTick();
    QCOMPARE(m_service->queryLatest("trend.periodic_test", 10).size(), 2);

    auto points = m_service->queryLatest("trend.periodic_test", 10);
    QCOMPARE(points.at(1).value, 100.0);
    QCOMPARE(points.at(1).quality, DataQuality::Good);
}

// ═══════════════════════════════════════════════════════════════
//  HistoryService 特有功能测试
// ═══════════════════════════════════════════════════════════════

void TestHistoryService::testSetSamplingFrequency()
{
    QCOMPARE(m_service->samplingFrequency(), SamplingFrequency::Raw);

    m_service->setSamplingFrequency(SamplingFrequency::Sec1);
    QCOMPARE(m_service->samplingFrequency(), SamplingFrequency::Sec1);

    m_service->setSamplingFrequency(SamplingFrequency::Sec5);
    QCOMPARE(m_service->samplingFrequency(), SamplingFrequency::Sec5);

    m_service->setSamplingFrequency(SamplingFrequency::Min1);
    QCOMPARE(m_service->samplingFrequency(), SamplingFrequency::Min1);

    m_service->setSamplingFrequency(SamplingFrequency::Raw);
}

void TestHistoryService::testAggregateSamplesAverage()
{
    m_service->setSamplingFrequency(SamplingFrequency::Sec1);

    const qint64 base = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    for (int i = 0; i < 5; ++i) {
        m_tagService->updateTagValue("trend.temp", static_cast<double>(10 + i * 5));
        m_service->sampleTick();
    }

    const auto start = QDateTime::fromMSecsSinceEpoch(base - 1000);
    const auto end = QDateTime::fromMSecsSinceEpoch(base + 5000);

    auto avgResult = m_service->queryHistory("trend.temp", start, end, SampleMode::Average);
    QVERIFY(avgResult.size() >= 1);
    QVERIFY(avgResult.size() <= 5);

    m_service->setSamplingFrequency(SamplingFrequency::Raw);
}

void TestHistoryService::testAggregateSamplesMinMax()
{
    m_service->setSamplingFrequency(SamplingFrequency::Sec1);

    const qint64 base = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    for (int i = 0; i < 5; ++i) {
        m_tagService->updateTagValue("trend.temp", static_cast<double>(100 + i * 10));
        m_service->sampleTick();
    }

    const auto start = QDateTime::fromMSecsSinceEpoch(base - 1000);
    const auto end = QDateTime::fromMSecsSinceEpoch(base + 5000);

    auto minResult = m_service->queryHistory("trend.temp", start, end, SampleMode::Min);
    auto maxResult = m_service->queryHistory("trend.temp", start, end, SampleMode::Max);
    QCOMPARE(minResult.size(), maxResult.size());

    m_service->setSamplingFrequency(SamplingFrequency::Raw);
}

void TestHistoryService::testAggregateSamplesLast()
{
    m_service->setSamplingFrequency(SamplingFrequency::Sec1);

    const qint64 base = QDateTime::currentMSecsSinceEpoch() / 1000 * 1000;
    for (int i = 0; i < 5; ++i) {
        m_tagService->updateTagValue("trend.temp", static_cast<double>(50 + i));
        m_service->sampleTick();
    }

    const auto start = QDateTime::fromMSecsSinceEpoch(base - 1000);
    const auto end = QDateTime::fromMSecsSinceEpoch(base + 5000);

    auto lastResult = m_service->queryHistory("trend.temp", start, end, SampleMode::Last);
    QVERIFY(lastResult.size() >= 1);

    m_service->setSamplingFrequency(SamplingFrequency::Raw);
}

void TestHistoryService::testEmptyAggregation()
{
    m_service->setSamplingFrequency(SamplingFrequency::Sec1);

    const auto start = QDateTime::currentDateTime().addDays(-1);
    const auto end = QDateTime::currentDateTime().addDays(1);

    auto result = m_service->queryHistory("trend.temp", start, end, SampleMode::Average);
    QCOMPARE(result.size(), 0);

    m_service->setSamplingFrequency(SamplingFrequency::Raw);
}

// ── 文件持久化后端 ──────────────────────────────────────────

void TestHistoryService::testFileBackendInitCreatesDir()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    QVERIFY(QDir(historyDir).exists());
}

void TestHistoryService::testFileBackendAppendAndLoad()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    DataPoint point;
    point.timestamp = QDateTime::currentDateTime();
    point.tagName = "sensor.temp";
    point.value = 25.5;
    point.quality = DataQuality::Good;

    backend.append("sensor.temp", point);

    auto loaded = backend.load("sensor.temp", 100);
    QCOMPARE(loaded.size(), 1);
    QCOMPARE(loaded.first().tagName, QStringLiteral("sensor.temp"));
    QCOMPARE(loaded.first().value, 25.5);
    QCOMPARE(loaded.first().quality, DataQuality::Good);
}

void TestHistoryService::testFileBackendRemove()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    DataPoint point;
    point.timestamp = QDateTime::currentDateTime();
    point.tagName = "sensor.temp";
    point.value = 30.0;
    point.quality = DataQuality::Good;
    backend.append("sensor.temp", point);
    QCOMPARE(backend.load("sensor.temp", 100).size(), 1);

    backend.remove("sensor.temp");
    QCOMPARE(backend.load("sensor.temp", 100).size(), 0);
}

void TestHistoryService::testFileBackendRemoveAll()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    DataPoint point;
    point.timestamp = QDateTime::currentDateTime();
    point.value = 1.0;
    point.quality = DataQuality::Good;

    point.tagName = "tag.a";
    backend.append("tag.a", point);
    point.tagName = "tag.b";
    backend.append("tag.b", point);

    QCOMPARE(backend.load("tag.a", 100).size(), 1);
    QCOMPARE(backend.load("tag.b", 100).size(), 1);

    backend.removeAll();
    QCOMPARE(backend.load("tag.a", 100).size(), 0);
    QCOMPARE(backend.load("tag.b", 100).size(), 0);
}

void TestHistoryService::testFileBackendLoadMaxEntries()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    for (int i = 0; i < 50; ++i) {
        DataPoint point;
        point.timestamp = QDateTime::currentDateTime().addSecs(i);
        point.tagName = "sensor.temp";
        point.value = static_cast<double>(i);
        point.quality = DataQuality::Good;
        backend.append("sensor.temp", point);
    }

    auto loaded = backend.load("sensor.temp", 10);
    QCOMPARE(loaded.size(), 10);
    QCOMPARE(loaded.first().value, 40.0);
    QCOMPARE(loaded.last().value, 49.0);
}

void TestHistoryService::testFileBackendCorruptedLine()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    DataPoint point;
    point.timestamp = QDateTime::currentDateTime();
    point.tagName = "sensor.temp";
    point.value = 42.0;
    point.quality = DataQuality::Good;
    backend.append("sensor.temp", point);

    QFile file(historyDir + "/sensor.temp.jsonl");
    QVERIFY(file.open(QIODevice::Append | QIODevice::Text));
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QStringLiteral("not valid json") << Qt::endl;
    file.close();

    auto loaded = backend.load("sensor.temp", 100);
    QCOMPARE(loaded.size(), 1);
    QCOMPARE(loaded.first().value, 42.0);
}

// ── HistoryService 持久化集成 ───────────────────────────────

void TestHistoryService::testAppendBatchMultiplePoints()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    const QString historyDir = tmpDir.filePath(".hy/history");
    JsonlFileBackend backend(historyDir);
    backend.init();

    QList<DataPoint> batch;
    for (int i = 0; i < 5; ++i) {
        DataPoint dp;
        dp.timestamp = QDateTime::currentDateTime().addSecs(i);
        dp.tagName = "sensor.temp";
        dp.value = static_cast<double>(i * 10);
        dp.quality = DataQuality::Good;
        batch.append(dp);
    }

    backend.appendBatch("sensor.temp", batch);

    auto loaded = backend.load("sensor.temp", 100);
    QCOMPARE(loaded.size(), 5);
    QCOMPARE(loaded.first().value, 0.0);
    QCOMPARE(loaded.last().value, 40.0);
}

void TestHistoryService::testSetProjectDirEnablesPersistence()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());
    QVERIFY(QDir(tmpDir.filePath(".hy/history")).exists());

    m_tagService->updateTagValue("trend.temp", 88.0);
    m_service->sampleTick();
    m_service->flushToDisk();

    const QString filePath = tmpDir.filePath(".hy/history/trend.temp.jsonl");
    QVERIFY(QFile::exists(filePath));

    QFile file(filePath);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const auto content = file.readAll();
    QVERIFY(content.contains("88"));
    file.close();
}

void TestHistoryService::testFlushToDiskWritesPending()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());

    for (int i = 0; i < 3; ++i) {
        m_tagService->updateTagValue("trend.temp", static_cast<double>(100 + i));
        m_service->sampleTick();
    }

    m_service->flushToDisk();

    const QString filePath = tmpDir.filePath(".hy/history/trend.temp.jsonl");
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    int lineCount = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (!line.isEmpty()) ++lineCount;
    }
    file.close();
    QCOMPARE(lineCount, 3);
}

void TestHistoryService::testWriteOnSampleImmediateFlush()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setWriteOnSample(true);
    m_service->setProjectDir(tmpDir.path());

    m_tagService->updateTagValue("trend.temp", 55.5);
    m_service->sampleTick();

    const QString filePath = tmpDir.filePath(".hy/history/trend.temp.jsonl");
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const auto content = file.readAll();
    QVERIFY(content.contains("55.5"));
    file.close();
}

void TestHistoryService::testLoadFromDiskRestoresData()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());

    m_tagService->updateTagValue("trend.temp", 77.0);
    m_service->sampleTick();
    m_service->flushToDisk();

    // Destroy the writer service (simulating app restart)
    delete m_service;

    // Create a fresh service and load from disk
    m_service = new HistoryService(m_tagService, this);
    TrendConfig cfg;
    cfg.id = "cfg-temp-restore";
    cfg.tagName = "trend.temp";
    cfg.maxSamples = 100;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);
    m_service->setProjectDir(tmpDir.path());

    auto restored = m_service->queryLatest("trend.temp", 10);
    QCOMPARE(restored.size(), 1);
    QCOMPARE(restored.first().value, 77.0);

    // Re-init fixture for subsequent tests
    m_tagService->updateTagValue("trend.temp", 0.0);
    m_tagService->updateTagValue("trend.pressure", 0.0);
}

void TestHistoryService::testClearHistoryRemovesFile()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());

    m_tagService->updateTagValue("trend.temp", 66.0);
    m_service->sampleTick();
    m_service->flushToDisk();

    const QString filePath = tmpDir.filePath(".hy/history/trend.temp.jsonl");
    QVERIFY(QFile::exists(filePath));

    m_service->clearHistory("trend.temp");
    QVERIFY(!QFile::exists(filePath));
}

void TestHistoryService::testClearAllRemovesAllFiles()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());

    m_tagService->registerTag("extra.tag", "double");
    TrendConfig extraCfg;
    extraCfg.id = "cfg-extra";
    extraCfg.tagName = "extra.tag";
    extraCfg.maxSamples = 10;
    extraCfg.enabled = true;
    m_service->addTrendConfig(extraCfg);

    m_tagService->updateTagValue("trend.temp", 10.0);
    m_tagService->updateTagValue("trend.pressure", 20.0);
    m_tagService->updateTagValue("extra.tag", 30.0);
    m_service->sampleTick();
    m_service->flushToDisk();

    QDir historyDir(tmpDir.filePath(".hy/history"));
    QCOMPARE(historyDir.entryList({"*.jsonl"}, QDir::Files).size(), 3);

    m_service->clearAll();
    QCOMPARE(historyDir.entryList({"*.jsonl"}, QDir::Files).size(), 0);
}

void TestHistoryService::testSetBackendNullptrDisablesPersistence()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());
    QVERIFY(QDir(tmpDir.filePath(".hy/history")).exists());

    m_service->setBackend(nullptr);

    m_tagService->updateTagValue("trend.temp", 99.0);
    m_service->sampleTick();
    m_service->flushToDisk();

    const QString filePath = tmpDir.filePath(".hy/history/trend.temp.jsonl");
    QVERIFY(!QFile::exists(filePath));
}

/// 回归（#2716 / TD-11）：环形缓冲区满员后，增量落盘必须继续。
///
/// 旧实现以 `buf.data.size()` 作"绝对游标"并写成 `m_pendingWrites[tag] = size`，
/// 判据为 `if (currentSize <= flushedCount) continue;`。RingBuffer 满员后
/// `size()` 恒等于 `maxSize`，`flushedCount` 也被写成 `maxSize` ⇒ 判据永久成立
/// ⇒ 触发一次后**历史数据永久不再落盘**（曲线永久停写）。
void TestHistoryService::testFlushToDiskContinuesAfterRingBufferSaturation()
{
    QTemporaryDir tmpDir;
    QVERIFY(tmpDir.isValid());

    m_service->setProjectDir(tmpDir.path());

    m_tagService->registerTag("trend.sat", "double");

    const int maxSamples = 10;
    TrendConfig cfg;
    cfg.id = "cfg-sat";
    cfg.tagName = "trend.sat";
    cfg.sampleIntervalMs = 0;
    cfg.maxSamples = maxSamples;
    cfg.enabled = true;
    m_service->addTrendConfig(cfg);

    auto persistedLines = [&tmpDir](const QString &tagName) {
        QFile file(tmpDir.filePath(QStringLiteral(".hy/history/%1.jsonl").arg(tagName)));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return 0;
        }
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        int lineCount = 0;
        while (!in.atEnd()) {
            if (!in.readLine().trimmed().isEmpty()) {
                ++lineCount;
            }
        }
        return lineCount;
    };

    // 第一轮：恰好写满环形缓冲区后落盘
    for (int i = 0; i < maxSamples; ++i) {
        m_tagService->updateTagValue("trend.sat", static_cast<double>(i));
        m_service->sampleTick();
    }
    m_service->flushToDisk();
    QCOMPARE(persistedLines("trend.sat"), maxSamples);

    // 第二轮：缓冲区已满（每次 append 触发 removeFirst 淘汰）后继续采样并落盘
    for (int i = maxSamples; i < maxSamples * 2; ++i) {
        m_tagService->updateTagValue("trend.sat", static_cast<double>(i));
        m_service->sampleTick();
    }
    m_service->flushToDisk();

    // 缺陷回归：旧实现在此处恒为 maxSamples（永久停写）
    QCOMPARE(persistedLines("trend.sat"), maxSamples * 2);
}

QTEST_MAIN(TestHistoryService)
#include "test_historyservice.moc"
