#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <QTest>

#include "core/services/statictagservice.h"
#include "core/services/tagquality.h"

class TestStaticTagService : public QObject
{
    Q_OBJECT

private slots:
    void registerAndUpdateTypedTags()
    {
        StaticTagService service;
        QSignalSpy addedSpy(&service, &StaticTagService::tagAdded);
        QSignalSpy changedSpy(&service, &StaticTagService::tagValueChanged);

        QVERIFY(service.registerTag(QStringLiteral("line.speed"), QStringLiteral("double")));
        QVERIFY(service.registerTag(QStringLiteral("line.running"), QStringLiteral("bool")));
        QVERIFY(!service.registerTag(QStringLiteral("line.speed"), QStringLiteral("double")));

        QVERIFY(service.updateTagValue(QStringLiteral("line.speed"), QStringLiteral("87.5")));
        QVERIFY(service.updateTagValue(QStringLiteral("line.running"), 1));

        QCOMPARE(service.getTagValue(QStringLiteral("line.speed")).toDouble(), 87.5);
        QCOMPARE(service.getTagValue(QStringLiteral("line.running")).toBool(), true);
        QCOMPARE(addedSpy.count(), 2);
        QVERIFY(changedSpy.count() >= 4);

        const QVariantMap info = service.getTagInfo(QStringLiteral("line.speed"));
        QCOMPARE(info.value(QStringLiteral("name")).toString(), QStringLiteral("line.speed"));
        QCOMPARE(info.value(QStringLiteral("dataType")).toString(), QStringLiteral("double"));
    }

    void loadVariantListSupportsObjectsAndArrays()
    {
        StaticTagService service;
        QVariantList rows;
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("overview.title")},
            {QStringLiteral("dataType"), QStringLiteral("string")},
            {QStringLiteral("value"), QStringLiteral("Line Overview")},
            {QStringLiteral("description"), QStringLiteral("title")}
        });
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("alarm.rows")},
            {QStringLiteral("dataType"), QStringLiteral("array")},
            {QStringLiteral("value"), QVariantList{QStringLiteral("A1"), QStringLiteral("A2")}}
        });
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("line.payload")},
            {QStringLiteral("dataType"), QStringLiteral("object")},
            {QStringLiteral("value"), QVariantMap{{QStringLiteral("state"), QStringLiteral("normal")}}}
        });

        QString errorMessage;
        QVERIFY2(service.loadFromVariantList(rows, &errorMessage), qPrintable(errorMessage));
        QCOMPARE(service.getAllTags().size(), 3);
        QCOMPARE(service.getTagValue(QStringLiteral("overview.title")).toString(), QStringLiteral("Line Overview"));
        QCOMPARE(service.getTagValue(QStringLiteral("alarm.rows")).toList().size(), 2);
        QCOMPARE(service.getTagValue(QStringLiteral("line.payload")).toMap().value(QStringLiteral("state")).toString(),
                 QStringLiteral("normal"));
    }

    void loadFromFileAndReload()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString filePath = dir.filePath(QStringLiteral("tags.json"));

        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "tags": [
                { "name": "pump.value", "dataType": "int", "value": 12 },
                { "name": "pump.status", "dataType": "string", "value": "idle" }
            ]
        })");
        file.close();

        StaticTagService service;
        QString errorMessage;
        QVERIFY2(service.loadFromFile(filePath, &errorMessage), qPrintable(errorMessage));
        QCOMPARE(service.sourcePath(), filePath);
        QCOMPARE(service.getTagValue(QStringLiteral("pump.value")).toInt(), 12);

        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "tags": [
                { "name": "pump.value", "dataType": "int", "value": 24 }
            ]
        })");
        file.close();

        QVERIFY(service.reload());
        QCOMPARE(service.getTagValue(QStringLiteral("pump.value")).toInt(), 24);
        QVERIFY(!service.hasTag(QStringLiteral("pump.status")));
    }

    void rejectsInvalidSources()
    {
        StaticTagService service;
        QString errorMessage;

        QVERIFY(!service.loadFromVariantList({QVariantMap{{QStringLiteral("dataType"), QStringLiteral("double")}}},
                                             &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("missing a valid name")));

        QVERIFY(!service.loadFromVariantList({
            QVariantMap{{QStringLiteral("name"), QStringLiteral("dup")}},
            QVariantMap{{QStringLiteral("name"), QStringLiteral("dup")}}
        }, &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("Duplicate")));

        QVERIFY(!service.loadFromFile(QStringLiteral("does-not-exist.json"), &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("does not exist")));
    }

    void rejectsUnknownDataTypeInRegister()
    {
        StaticTagService service;
        QVERIFY(!service.registerTag(QStringLiteral("test.tag"), QStringLiteral("unknown_type")));
        QVERIFY(!service.hasTag(QStringLiteral("test.tag")));
    }

    void rejectsUnknownDataTypeInLoad()
    {
        StaticTagService service;
        QString errorMessage;
        QVariantList rows;
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("bad.tag")},
            {QStringLiteral("dataType"), QStringLiteral("nonexistent")}
        });
        QVERIFY(!service.loadFromVariantList(rows, &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("unknown")));
    }

    void duplicateTagReportsSpecificName()
    {
        StaticTagService service;
        QString errorMessage;
        QVariantList rows;
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("conflict.tag")},
            {QStringLiteral("dataType"), QStringLiteral("double")}
        });
        rows.append(QVariantMap{
            {QStringLiteral("name"), QStringLiteral("conflict.tag")},
            {QStringLiteral("dataType"), QStringLiteral("string")}
        });
        QVERIFY(!service.loadFromVariantList(rows, &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("conflict.tag")));
    }

    void supportsStatusDataType()
    {
        StaticTagService service;
        QVERIFY(service.registerTag(QStringLiteral("machine.state"), QStringLiteral("status")));
        QVERIFY(service.updateTagValue(QStringLiteral("machine.state"), QStringLiteral("running")));
        QCOMPARE(service.getTagValue(QStringLiteral("machine.state")).toString(), QStringLiteral("running"));

        const QVariantMap info = service.getTagInfo(QStringLiteral("machine.state"));
        QCOMPARE(info.value(QStringLiteral("dataType")).toString(), QStringLiteral("status"));

        StaticTagService service2;
        QVERIFY(service2.registerTag(QStringLiteral("new.machine"), QStringLiteral("status")));
        QCOMPARE(service2.getTagValue(QStringLiteral("new.machine")).toString(), QStringLiteral("unknown"));
    }

    void dataTypeWhitelistIncludesExpectedTypes()
    {
        const QStringList types = StaticTagService::allowedDataTypes();
        QVERIFY(types.contains(QStringLiteral("number")));
        QVERIFY(types.contains(QStringLiteral("double")));
        QVERIFY(types.contains(QStringLiteral("int")));
        QVERIFY(types.contains(QStringLiteral("bool")));
        QVERIFY(types.contains(QStringLiteral("string")));
        QVERIFY(types.contains(QStringLiteral("array")));
        QVERIFY(types.contains(QStringLiteral("object")));
        QVERIFY(types.contains(QStringLiteral("status")));
    }

    // ── Quality 测试 ──────────────────────────────────────────

    void testUpdateTagQualityThenGetTagInfo()
    {
        StaticTagService service;
        service.registerTag(QStringLiteral("quality.test"), QStringLiteral("double"));
        service.updateTagValue(QStringLiteral("quality.test"), 42.0);

        // 初始 quality 应为 Unknown
        QVariantMap info = service.getTagInfo(QStringLiteral("quality.test"));
        QVERIFY(info.contains(QStringLiteral("quality")));
        // 写入质量
        service.updateTagQuality(QStringLiteral("quality.test"), TagQuality::Bad);
        info = service.getTagInfo(QStringLiteral("quality.test"));
        QCOMPARE(info.value(QStringLiteral("quality")).toInt(), static_cast<int>(TagQuality::Bad));
    }

    void testUpdateTagValueWithQualityReadsValueAndQuality()
    {
        StaticTagService service;
        service.registerTag(QStringLiteral("quality.both"), QStringLiteral("double"));

        service.updateTagValueWithQuality(QStringLiteral("quality.both"), QVariant(99.9), TagQuality::Good);
        QCOMPARE(service.getTagValue(QStringLiteral("quality.both")).toDouble(), 99.9);
        QCOMPARE(service.getTagQuality(QStringLiteral("quality.both")), QString::number(static_cast<int>(TagQuality::Good)));
    }

    void tagValueMetadataTracksTimestampQualitySourceAndSequence()
    {
        StaticTagService service;
        QVERIFY(service.registerTag(QStringLiteral("metadata.speed"), QStringLiteral("double")));

        QVariantMap info = service.getTagInfo(QStringLiteral("metadata.speed"));
        QVERIFY(info.contains(QStringLiteral("timestamp")));
        QCOMPARE(info.value(QStringLiteral("qualityState")).toString(), QStringLiteral("unknown"));
        QCOMPARE(info.value(QStringLiteral("source")).toString(), QStringLiteral("static"));
        QCOMPARE(info.value(QStringLiteral("sequence")).toULongLong(), 0ULL);

        QVERIFY(service.updateTagValueWithQuality(QStringLiteral("metadata.speed"), 12.5, TagQuality::Good));
        info = service.getTagInfo(QStringLiteral("metadata.speed"));
        QCOMPARE(info.value(QStringLiteral("value")).toDouble(), 12.5);
        QCOMPARE(info.value(QStringLiteral("qualityString")).toString(), QStringLiteral("good"));
        QCOMPARE(info.value(QStringLiteral("qualityState")).toString(), QStringLiteral("fresh"));
        QCOMPARE(info.value(QStringLiteral("stale")).toBool(), false);
        QCOMPARE(info.value(QStringLiteral("offline")).toBool(), false);
        QCOMPARE(info.value(QStringLiteral("sequence")).toULongLong(), 1ULL);

        QVERIFY(service.updateTagQuality(QStringLiteral("metadata.speed"), TagQuality::Stale));
        info = service.getTagInfo(QStringLiteral("metadata.speed"));
        QCOMPARE(info.value(QStringLiteral("qualityString")).toString(), QStringLiteral("stale"));
        QCOMPARE(info.value(QStringLiteral("qualityState")).toString(), QStringLiteral("stale"));
        QCOMPARE(info.value(QStringLiteral("stale")).toBool(), true);
        QCOMPARE(info.value(QStringLiteral("sequence")).toULongLong(), 2ULL);

        QVERIFY(service.updateTagQuality(QStringLiteral("metadata.speed"), TagQuality::Disconnected));
        info = service.getTagInfo(QStringLiteral("metadata.speed"));
        QCOMPARE(info.value(QStringLiteral("qualityState")).toString(), QStringLiteral("offline"));
        QCOMPARE(info.value(QStringLiteral("offline")).toBool(), true);
    }

    void canonicalFirstBadSampleKeepsDiagnosisWithoutFabricatingValue()
    {
        StaticTagService service;
        const QString tag = QStringLiteral("pump.pressure");
        QVERIFY(service.registerTag(tag, QStringLiteral("double")));
        QSignalSpy canonicalEvents(&service, &StaticTagService::tagRuntimeStateChanged);

        QVERIFY(service.updateTagConnectivity(tag, TagConnectivity::Connected));
        QVERIFY(service.updateRuntimeSample(tag, 9000.0, SampleQuality::Bad,
                                            0, QStringLiteral("mqtt")));
        const QVariantMap firstBad = service.getTagCurrentState(tag);
        QCOMPARE(firstBad.value(QStringLiteral("observation")).toString(),
                 QStringLiteral("observed"));
        QCOMPARE(firstBad.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(firstBad.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QCOMPARE(firstBad.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QVERIFY(firstBad.value(QStringLiteral("value")).toDouble() != 9000.0);
        QVERIFY(canonicalEvents.count() >= 2);

        // Uncertain carries a new accepted value; it is not temporal staleness.
        QVERIFY(service.updateRuntimeSample(tag, 12.5, SampleQuality::Uncertain,
                                            0, QStringLiteral("mqtt")));
        const QVariantMap uncertain = service.getTagCurrentState(tag);
        QCOMPARE(uncertain.value(QStringLiteral("value")).toDouble(), 12.5);
        QCOMPARE(uncertain.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        QCOMPARE(uncertain.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));

        QVERIFY(service.updateTagFreshness(tag, TagFreshness::Stale));
        const QVariantMap expired = service.getTagCurrentState(tag);
        QCOMPARE(expired.value(QStringLiteral("value")).toDouble(), 12.5);
        QCOMPARE(expired.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        QCOMPARE(expired.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QVERIFY(!service.updateTagFreshness(tag, TagFreshness::Fresh));

        // Reconnect alone is insufficient to clear an expired value.
        QVERIFY(service.updateTagConnectivity(tag, TagConnectivity::Disconnected));
        QVERIFY(service.updateTagConnectivity(tag, TagConnectivity::Connected));
        QCOMPARE(service.getTagCurrentState(tag)
                     .value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));

        QVERIFY(service.updateRuntimeSample(tag, 13.0, SampleQuality::Good,
                                            0, QStringLiteral("mqtt")));
        QCOMPARE(service.getTagCurrentState(tag)
                     .value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        QCOMPARE(service.getTagCurrentState(tag)
                     .value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
    }

    void loadVariantListKeepsNumericQualityMetadata()
    {
        StaticTagService sourceService;
        QVERIFY(sourceService.registerTag(QStringLiteral("metadata.reload"), QStringLiteral("double")));
        QVERIFY(sourceService.updateTagValueWithQuality(QStringLiteral("metadata.reload"), 12.5, TagQuality::Stale));

        const QVariantMap savedInfo = sourceService.getTagInfo(QStringLiteral("metadata.reload"));
        StaticTagService reloadedService;
        QString errorMessage;
        QVERIFY2(reloadedService.loadFromVariantList({savedInfo}, &errorMessage), qPrintable(errorMessage));

        const QVariantMap reloadedInfo = reloadedService.getTagInfo(QStringLiteral("metadata.reload"));
        QCOMPARE(reloadedInfo.value(QStringLiteral("quality")).toInt(), static_cast<int>(TagQuality::Stale));
        QCOMPARE(reloadedInfo.value(QStringLiteral("qualityString")).toString(), QStringLiteral("stale"));
        QCOMPARE(reloadedInfo.value(QStringLiteral("qualityState")).toString(), QStringLiteral("stale"));
        QCOMPARE(reloadedInfo.value(QStringLiteral("stale")).toBool(), true);
    }
};

QTEST_MAIN(TestStaticTagService)

#include "test_statictagservice.moc"
