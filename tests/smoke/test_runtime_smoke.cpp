#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projecttagmodel.h"
#include "core/services/itagservice.h"
#include "core/services/statictagservice.h"
#include "core/services/runtimedatabridge.h"

class TestRuntimeSmoke : public QObject
{
    Q_OBJECT

private:
    void addRequiredFields(QJsonObject &root, const QString &id) const
    {
        root[QStringLiteral("schemaVersion")] = QStringLiteral("1.1");
        root[QStringLiteral("projectId")] = id;
        root[QStringLiteral("name")] = QStringLiteral("Smoke Test");
        root[QStringLiteral("entryPageId")] = QStringLiteral("main");
        root[QStringLiteral("tags")] = QJsonArray();
        root[QStringLiteral("pages")] = QJsonArray();
    }

    bool writeProject(const QString &path, const QJsonObject &root) const
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        file.write(QJsonDocument(root).toJson());
        file.close();
        return true;
    }

private slots:
    void initTestCase();
    void testLoadMinimalProject();
    void testLoadV01MinimalRuntimeProject();
    void testTagMetadataReadable();
    void testRuntimeDataBridgeWithStaticTags();
    void cleanupTestCase();
};

void TestRuntimeSmoke::initTestCase()
{
    // Placeholder for any global init
}

void TestRuntimeSmoke::testLoadMinimalProject()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QJsonObject root;
    root[QStringLiteral("schemaVersion")] = QStringLiteral("1.1");
    root[QStringLiteral("projectId")] = QStringLiteral("smoke-minimal");
    root[QStringLiteral("name")] = QStringLiteral("Smoke Minimal");
    root[QStringLiteral("entryPageId")] = QStringLiteral("main");

    QJsonArray tags;
    QJsonObject tag;
    tag[QStringLiteral("name")] = QStringLiteral("temperature");
    tag[QStringLiteral("dataType")] = QStringLiteral("double");
    tag[QStringLiteral("value")] = 23.5;
    tags.append(tag);

    tag[QStringLiteral("name")] = QStringLiteral("pressure");
    tag[QStringLiteral("dataType")] = QStringLiteral("double");
    tag[QStringLiteral("value")] = 0.8;
    tags.append(tag);

    tag[QStringLiteral("name")] = QStringLiteral("motor_status");
    tag[QStringLiteral("dataType")] = QStringLiteral("string");
    tag[QStringLiteral("value")] = QStringLiteral("running");
    tags.append(tag);

    root[QStringLiteral("tags")] = tags;

    QJsonArray pages;
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("main");
    page[QStringLiteral("title")] = QStringLiteral("Main");
    page[QStringLiteral("width")] = 1280;
    page[QStringLiteral("height")] = 720;
    page[QStringLiteral("items")] = QJsonArray();
    pages.append(page);
    root[QStringLiteral("pages")] = pages;

    root[QStringLiteral("designResolution")] = QJsonObject{
        {QStringLiteral("width"), 1280},
        {QStringLiteral("height"), 720}
    };

    const QString filePath = dir.filePath(QStringLiteral("smoke.hy"));
    QVERIFY(writeProject(filePath, root));

    // Load via ProjectFileReader
    ProjectDocument doc;
    QString error;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &doc, &error),
             qPrintable(error));

    QCOMPARE(doc.project.projectId, QStringLiteral("smoke-minimal"));
    QCOMPARE(doc.project.tags.size(), 3);
    QCOMPARE(doc.project.tags[0].name, QStringLiteral("temperature"));
    QCOMPARE(doc.project.tags[0].value.toDouble(), 23.5);
    QCOMPARE(doc.project.tags[1].name, QStringLiteral("pressure"));
    QCOMPARE(doc.project.tags[1].value.toDouble(), 0.8);
    QCOMPARE(doc.project.tags[2].name, QStringLiteral("motor_status"));
    QCOMPARE(doc.project.tags[2].value.toString(), QStringLiteral("running"));
    QCOMPARE(doc.project.pages.size(), 1);
}

void TestRuntimeSmoke::testLoadV01MinimalRuntimeProject()
{
    const QString projectPath = QStringLiteral(HUAYAN_SOURCE_DIR)
        + QStringLiteral("/examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy");

    QVERIFY2(QFile::exists(projectPath),
             qPrintable(QStringLiteral("Project file not found: ") + projectPath));

    ProjectDocument doc;
    QString error;
    QVERIFY2(ProjectFileReader::readProjectDocument(projectPath, &doc, &error),
             qPrintable(error));

    QCOMPARE(doc.project.projectId, QStringLiteral("minimal-runtime-project"));
    QCOMPARE(doc.project.name, QStringLiteral("V0.1 Minimal Runtime Project"));
    QCOMPARE(doc.project.entryPageId, QStringLiteral("page-overview"));

    // Verify all 6 tags are present
    auto findTag = [&](const QString &name) -> const ProjectTagModel* {
        for (const auto &t : doc.project.tags)
            if (t.name == name) return &t;
        return nullptr;
    };

    const auto *temp = findTag(QStringLiteral("temperature"));
    QVERIFY(temp != nullptr);
    QCOMPARE(temp->dataType, QStringLiteral("double"));

    const auto *pressure = findTag(QStringLiteral("pressure"));
    QVERIFY(pressure != nullptr);
    QCOMPARE(pressure->dataType, QStringLiteral("double"));

    const auto *motor = findTag(QStringLiteral("motor_status"));
    QVERIFY(motor != nullptr);
    QCOMPARE(motor->dataType, QStringLiteral("string"));

    QVERIFY(findTag(QStringLiteral("flow_rate")) != nullptr);
    QVERIFY(findTag(QStringLiteral("vibration")) != nullptr);
    QVERIFY(findTag(QStringLiteral("power_consumption")) != nullptr);

    // Verify 1 page with 6 items
    QCOMPARE(doc.project.pages.size(), 1);
    QCOMPARE(doc.project.pages[0].id, QStringLiteral("page-overview"));
    QCOMPARE(doc.project.pages[0].items.size(), 6);
}

void TestRuntimeSmoke::testTagMetadataReadable()
{
    StaticTagService tagService;
    QVERIFY(tagService.registerTag(QStringLiteral("temperature"), QStringLiteral("double")));
    QVERIFY(tagService.registerTag(QStringLiteral("pressure"), QStringLiteral("double")));
    QVERIFY(tagService.registerTag(QStringLiteral("motor_status"), QStringLiteral("string")));

    tagService.updateTagValue(QStringLiteral("temperature"), 23.5);
    tagService.updateTagValue(QStringLiteral("pressure"), 0.8);
    tagService.updateTagValue(QStringLiteral("motor_status"), QStringLiteral("running"));

    // Verify tag metadata is accessible
    QCOMPARE(tagService.getTagValue(QStringLiteral("temperature")).toDouble(), 23.5);
    QCOMPARE(tagService.getTagValue(QStringLiteral("pressure")).toDouble(), 0.8);
    QCOMPARE(tagService.getTagValue(QStringLiteral("motor_status")).toString(), QStringLiteral("running"));

    // Verify quality is Good after update
    QCOMPARE(tagService.getTagQuality(QStringLiteral("temperature")),
             QString::number(static_cast<int>(TagQuality::Good)));
    QCOMPARE(tagService.getTagQuality(QStringLiteral("pressure")),
             QString::number(static_cast<int>(TagQuality::Good)));
    QCOMPARE(tagService.getTagQuality(QStringLiteral("motor_status")),
             QString::number(static_cast<int>(TagQuality::Good)));

    // Verify getTagInfo returns metadata
    QVariantMap info = tagService.getTagInfo(QStringLiteral("temperature"));
    QVERIFY(info.contains(QStringLiteral("name")));
    QVERIFY(info.contains(QStringLiteral("value")));
    QVERIFY(info.contains(QStringLiteral("quality")));
    QVERIFY(info.contains(QStringLiteral("dataType")));
    QCOMPARE(info.value(QStringLiteral("name")).toString(), QStringLiteral("temperature"));
    QCOMPARE(info.value(QStringLiteral("dataType")).toString(), QStringLiteral("double"));
}

void TestRuntimeSmoke::testRuntimeDataBridgeWithStaticTags()
{
    StaticTagService tagService;
    QVERIFY(tagService.registerTag(QStringLiteral("sensor.temp"), QStringLiteral("double")));
    QVERIFY(tagService.registerTag(QStringLiteral("sensor.pressure"), QStringLiteral("double")));

    RuntimeDataBridge bridge(&tagService);

    // Bridge should expose registered tags
    QVERIFY(bridge.hasTag(QStringLiteral("sensor.temp")));
    QVERIFY(bridge.hasTag(QStringLiteral("sensor.pressure")));
    QVERIFY(!bridge.hasTag(QStringLiteral("nonexistent")));

    // Update tag value through service
    tagService.updateTagValue(QStringLiteral("sensor.temp"), 42.0);
    QCOMPARE(bridge.getTagValue(QStringLiteral("sensor.temp")).toDouble(), 42.0);

    // Update with quality
    tagService.updateTagValueWithQuality(QStringLiteral("sensor.pressure"), 100.0, TagQuality::Good);
    QCOMPARE(bridge.getTagValue(QStringLiteral("sensor.pressure")).toDouble(), 100.0);

    // Verify snapshot
    QVariantMap snapshot = bridge.snapshot();
    QVERIFY(snapshot.contains(QStringLiteral("sensor.temp")));
    QVERIFY(snapshot.contains(QStringLiteral("sensor.pressure")));
}

void TestRuntimeSmoke::cleanupTestCase()
{
    // Placeholder for cleanup
}

QTEST_MAIN(TestRuntimeSmoke)
#include "test_runtime_smoke.moc"
