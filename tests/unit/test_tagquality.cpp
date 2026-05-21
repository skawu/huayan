#include <QSignalSpy>
#include <QTest>

#include "core/services/tagquality.h"
#include "core/services/mocktagservice.h"
#include "core/services/statictagservice.h"

class TestTagQuality : public QObject
{
    Q_OBJECT

private:
    MockTagService *m_tagService = nullptr;

private slots:
    void initTestCase()
    {
        m_tagService = new MockTagService(this);
        m_tagService->registerTag("test.temp", "double");
        m_tagService->registerTag("test.pressure", "double");
    }

    void cleanupTestCase()
    {
        m_tagService = nullptr;
    }

    void testInitialQualityIsUnknown()
    {
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("unknown"));
    }

    void testUpdateValueSetsGoodQuality()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        m_tagService->updateTagValue("test.temp", 25.5);

        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        // 首次更新 should emit quality change from unknown -> good
        QVERIFY(qualitySpy.count() >= 1);
    }

    void testUpdateValueWithQuality()
    {
        m_tagService->updateTagValue("test.temp", 30.0);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        // 更新相同质量不触发信号
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);
        m_tagService->updateTagValue("test.temp", 30.0);
        QCOMPARE(qualitySpy.count(), 0);
    }

    void testUpdateTagQualityDirectly()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        bool ok = m_tagService->updateTagQuality("test.pressure", TagQuality::Stale);
        QVERIFY(ok);
        QCOMPARE(m_tagService->getTagQuality("test.pressure"), QStringLiteral("stale"));
        QCOMPARE(qualitySpy.count(), 1);

        // 再次设为相同值不触发信号
        ok = m_tagService->updateTagQuality("test.pressure", TagQuality::Stale);
        QVERIFY(ok);
        QCOMPARE(qualitySpy.count(), 1);
    }

    void testQualityStateTransitions()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        // Good -> Bad
        m_tagService->updateTagValueWithQuality("test.temp", 30.0, TagQuality::Bad);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("bad"));

        // Bad -> Disconnected
        m_tagService->updateTagQuality("test.temp", TagQuality::Disconnected);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("disconnected"));

        // Disconnected -> Good
        m_tagService->updateTagValueWithQuality("test.temp", 30.0, TagQuality::Good);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        QVERIFY(qualitySpy.count() >= 3);
    }

    void testStringConversions()
    {
        QCOMPARE(tagQualityToString(TagQuality::Good), QStringLiteral("good"));
        QCOMPARE(tagQualityToString(TagQuality::Bad), QStringLiteral("bad"));
        QCOMPARE(tagQualityToString(TagQuality::Stale), QStringLiteral("stale"));
        QCOMPARE(tagQualityToString(TagQuality::Unknown), QStringLiteral("unknown"));
        QCOMPARE(tagQualityToString(TagQuality::Disconnected), QStringLiteral("disconnected"));

        QCOMPARE(tagQualityFromString("good"), TagQuality::Good);
        QCOMPARE(tagQualityFromString("bad"), TagQuality::Bad);
        QCOMPARE(tagQualityFromString("stale"), TagQuality::Stale);
        QCOMPARE(tagQualityFromString("unknown"), TagQuality::Unknown);
        QCOMPARE(tagQualityFromString("disconnected"), TagQuality::Disconnected);
        QCOMPARE(tagQualityFromString("invalid"), TagQuality::Unknown);
    }

    void testGetTagInfoIncludesQuality()
    {
        m_tagService->updateTagValue("test.pressure", 101.3);
        QVariantMap info = m_tagService->getTagInfo("test.pressure");

        QVERIFY(info.contains("quality"));
        QCOMPARE(info.value("quality").toString(), QStringLiteral("good"));
    }

    void testQualityForNonexistentTag()
    {
        QCOMPARE(m_tagService->getTagQuality("nonexistent"), QString());
        bool ok = m_tagService->updateTagQuality("nonexistent", TagQuality::Good);
        QVERIFY(!ok);
    }


    void testDataQualityToTagQualityMapping()
    {
        // DataQuality::Good → TagQuality::Good
        QCOMPARE(dataQualityToTagQuality(DataQuality::Good), TagQuality::Good);
        QCOMPARE(dataQualityToInt(DataQuality::Good), static_cast<int>(TagQuality::Good));

        // DataQuality::Bad → TagQuality::Bad
        QCOMPARE(dataQualityToTagQuality(DataQuality::Bad), TagQuality::Bad);
        QCOMPARE(dataQualityToInt(DataQuality::Bad), static_cast<int>(TagQuality::Bad));

        // DataQuality::Uncertain → TagQuality::Stale
        QCOMPARE(dataQualityToTagQuality(DataQuality::Uncertain), TagQuality::Stale);
        QCOMPARE(dataQualityToInt(DataQuality::Uncertain), static_cast<int>(TagQuality::Stale));
    }

    void testDataQualityConversionRoundTrip()
    {
        // DataQuality → TagQuality → toString consistency
        QCOMPARE(tagQualityToString(dataQualityToTagQuality(DataQuality::Good)), QStringLiteral("good"));
        QCOMPARE(tagQualityToString(dataQualityToTagQuality(DataQuality::Bad)), QStringLiteral("bad"));
        QCOMPARE(tagQualityToString(dataQualityToTagQuality(DataQuality::Uncertain)), QStringLiteral("stale"));
    }

    void testQualityPropagationViaStaticTagService()
    {
        StaticTagService service;
        service.registerTag(QStringLiteral("propagation.test"), QStringLiteral("double"));

        // 初始状态：Unknown
        QCOMPARE(service.getTagQuality(QStringLiteral("propagation.test")),
                 QString::number(static_cast<int>(TagQuality::Unknown)));

        // 正常更新 → Good
        QSignalSpy qualitySpy(&service, &ITagService::tagQualityChanged);
        service.updateTagValue(QStringLiteral("propagation.test"), 100.0);
        QCOMPARE(service.getTagQuality(QStringLiteral("propagation.test")),
                 QString::number(static_cast<int>(TagQuality::Good)));

        // 直接设置质量 → Stale
        service.updateTagQuality(QStringLiteral("propagation.test"), TagQuality::Stale);
        QCOMPARE(service.getTagQuality(QStringLiteral("propagation.test")),
                 QString::number(static_cast<int>(TagQuality::Stale)));

        // getTagInfo 包含质量
        QVariantMap info = service.getTagInfo(QStringLiteral("propagation.test"));
        QVERIFY(info.contains(QStringLiteral("quality")));
        QCOMPARE(info.value(QStringLiteral("quality")).toInt(), static_cast<int>(TagQuality::Stale));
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
