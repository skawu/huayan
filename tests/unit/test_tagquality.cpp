#include <QSignalSpy>
#include <QTest>

#include "core/services/tagquality.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"

class TestTagQuality : public QObject
{
    Q_OBJECT

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tagService = nullptr;

private slots:
    void initTestCase()
    {
        m_tagStore = new huayan::tagstore::InMemoryTagStore();
        m_tagService = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
        m_tagService->registerTag("test.temp", "double");
        m_tagService->registerTag("test.pressure", "double");
    }

    void cleanupTestCase()
    {
        m_tagService = nullptr;
    }

    void testInitialQualityIsUnknown()
    {
        QCOMPARE(m_tagService->getTagQuality("test.temp"),
                 QString::number(static_cast<int>(TagQuality::Unknown)));
        const QVariantMap state = m_tagService->getTagCurrentState("test.temp");
        QCOMPARE(state.value("sampleQuality").toString(), QStringLiteral("unknown"));
        QCOMPARE(state.value("freshness").toString(), QStringLiteral("never-observed"));
        QCOMPARE(state.value("connectivity").toString(), QStringLiteral("unknown"));
    }

    void testUpdateValueSetsGoodSampleAndFreshness()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);
        m_tagService->updateTagValue("test.temp", 25.5);
        QCOMPARE(m_tagService->getTagQuality("test.temp"),
                 QString::number(static_cast<int>(TagQuality::Good)));
        const QVariantMap state = m_tagService->getTagCurrentState("test.temp");
        QCOMPARE(state.value("sampleQuality").toString(), QStringLiteral("good"));
        QCOMPARE(state.value("freshness").toString(), QStringLiteral("fresh"));
        QVERIFY(qualitySpy.count() >= 1);
    }

    void testLegacyPresentationTransitionsRemainAvailable()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);
        QVERIFY(m_tagService->updateTagQuality("test.pressure", TagQuality::Stale));
        QCOMPARE(m_tagService->getTagQuality("test.pressure"),
                 QString::number(static_cast<int>(TagQuality::Stale)));
        const QVariantMap state = m_tagService->getTagCurrentState("test.pressure");
        QCOMPARE(state.value("sampleQuality").toString(), QStringLiteral("unknown"));
        QCOMPARE(state.value("freshness").toString(), QStringLiteral("stale"));
        QVERIFY(qualitySpy.count() >= 1);
    }

    void testStringConversions()
    {
        QCOMPARE(sampleQualityToString(SampleQuality::Good), QStringLiteral("good"));
        QCOMPARE(sampleQualityToString(SampleQuality::Uncertain), QStringLiteral("uncertain"));
        QCOMPARE(sampleQualityToString(SampleQuality::Bad), QStringLiteral("bad"));
        QCOMPARE(sampleQualityToString(SampleQuality::Unknown), QStringLiteral("unknown"));
        QCOMPARE(tagFreshnessToString(TagFreshness::NeverObserved), QStringLiteral("never-observed"));
        QCOMPARE(tagFreshnessToString(TagFreshness::Fresh), QStringLiteral("fresh"));
        QCOMPARE(tagFreshnessToString(TagFreshness::Stale), QStringLiteral("stale"));
        QCOMPARE(tagConnectivityToString(TagConnectivity::Connected), QStringLiteral("connected"));
        QCOMPARE(tagConnectivityToString(TagConnectivity::Disconnected), QStringLiteral("disconnected"));

        QCOMPARE(tagQualityToString(TagQuality::Good), QStringLiteral("good"));
        QCOMPARE(tagQualityToString(TagQuality::Bad), QStringLiteral("bad"));
        QCOMPARE(tagQualityToString(TagQuality::Stale), QStringLiteral("stale"));
        QCOMPARE(tagQualityToString(TagQuality::Unknown), QStringLiteral("unknown"));
        QCOMPARE(tagQualityToString(TagQuality::Disconnected), QStringLiteral("disconnected"));
    }

    void testDataQualityPreservesUncertain()
    {
        QCOMPARE(dataQualityToSampleQuality(DataQuality::Good), SampleQuality::Good);
        QCOMPARE(dataQualityToSampleQuality(DataQuality::Bad), SampleQuality::Bad);
        QCOMPARE(dataQualityToSampleQuality(DataQuality::Uncertain), SampleQuality::Uncertain);

        // Legacy projection is intentionally lossy but must never encode
        // Uncertain as temporal Stale.
        QCOMPARE(dataQualityToTagQuality(DataQuality::Uncertain), TagQuality::Unknown);
        QVERIFY(dataQualityToTagQuality(DataQuality::Uncertain) != TagQuality::Stale);
    }

    void testPresentationProjectionKeepsAxesIndependent()
    {
        QCOMPARE(presentationTagQuality(SampleQuality::Good,
                                        TagFreshness::Fresh,
                                        TagConnectivity::Connected),
                 TagQuality::Good);
        QCOMPARE(presentationTagQuality(SampleQuality::Uncertain,
                                        TagFreshness::Fresh,
                                        TagConnectivity::Connected),
                 TagQuality::Unknown);
        QCOMPARE(presentationTagQuality(SampleQuality::Good,
                                        TagFreshness::Stale,
                                        TagConnectivity::Connected),
                 TagQuality::Stale);
        QCOMPARE(presentationTagQuality(SampleQuality::Good,
                                        TagFreshness::Fresh,
                                        TagConnectivity::Disconnected),
                 TagQuality::Disconnected);
    }

    void testGetTagInfoIncludesCanonicalAxes()
    {
        m_tagService->updateTagValue("test.pressure", 101.3);
        // 适配器与 StaticTagService 对齐:getTagInfo 暴露数值 quality + qualityString;
        // 三个 canonical 轴(sampleQuality/freshness/connectivity)由 getTagCurrentState
        // 暴露(RuntimeDataBridge 消费的正是 getTagCurrentState)。
        const QVariantMap info = m_tagService->getTagInfo("test.pressure");
        QCOMPARE(info.value("quality").toInt(), static_cast<int>(TagQuality::Good));
        QCOMPARE(info.value("qualityString").toString(), QStringLiteral("good"));

        const QVariantMap state = m_tagService->getTagCurrentState("test.pressure");
        QCOMPARE(state.value("sampleQuality").toString(), QStringLiteral("good"));
        QCOMPARE(state.value("freshness").toString(), QStringLiteral("fresh"));
        QVERIFY(state.contains("connectivity"));
    }

    void testQualityForNonexistentTag()
    {
        QCOMPARE(m_tagService->getTagQuality("nonexistent"), QString());
        QVERIFY(!m_tagService->updateTagQuality("nonexistent", TagQuality::Good));
        QVERIFY(!m_tagService->updateTagFreshness("nonexistent", TagFreshness::Stale));
        QVERIFY(!m_tagService->updateTagConnectivity("nonexistent", TagConnectivity::Disconnected));
    }

    void testCanonicalLegacyProjectionStillAvailable()
    {
        huayan::tagstore::InMemoryTagStore store;
        TagServiceAdapter service(store, store, nullptr);
        QVERIFY(service.registerTag(QStringLiteral("propagation.test"), QStringLiteral("double")));
        QCOMPARE(service.getTagQuality(QStringLiteral("propagation.test")),
                 QString::number(static_cast<int>(TagQuality::Unknown)));
        service.updateTagValue(QStringLiteral("propagation.test"), 100.0);
        QCOMPARE(service.getTagQuality(QStringLiteral("propagation.test")),
                 QString::number(static_cast<int>(TagQuality::Good)));
    }

    void testTagQualityEventStructure()
    {
        TagQualityEvent event;
        event.tagName = QStringLiteral("test.event");
        event.oldQuality = TagQuality::Unknown;
        event.newQuality = TagQuality::Good;
        event.source = QStringLiteral("modbus");
        QCOMPARE(event.tagName, QStringLiteral("test.event"));
        QCOMPARE(event.oldQuality, TagQuality::Unknown);
        QCOMPARE(event.newQuality, TagQuality::Good);
        QCOMPARE(event.source, QStringLiteral("modbus"));
    }
};

QTEST_MAIN(TestTagQuality)
#include "test_tagquality.moc"
