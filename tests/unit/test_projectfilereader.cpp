#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"

class TestProjectFileReader : public QObject
{
    Q_OBJECT

private:
    QString testDataDir() const
    {
        return QStringLiteral(TESTDATA_DIR);
    }

    void copyTestData(const QString &srcName, const QString &dstPath) const
    {
        const QString srcPath = testDataDir() + QStringLiteral("/") + srcName;
        QVERIFY2(QFile::copy(srcPath, dstPath),
                 qPrintable(QStringLiteral("Cannot copy test data: %1 -> %2").arg(srcPath, dstPath)));
    }

private slots:
    void readProjectDocumentWrapper();
    void readLegacyProjectAsDocument();
    void readDeploymentAliasAsDocument();
    void writeAndReadProjectDocumentRoundTrip();
    void invalidInputReportsError();
    void missingRequiredFieldReportsError();
    void testMissingSchemaVersionReportsError();
    void testMissingProjectIdReportsError();
    void testValidMinimalProjectPasses();
    void testMqttDataSourceValid();
    void testMqttDataSourceMissingBrokerUrl();
    void testMqttDataSourceMissingTagName();
};

void TestProjectFileReader::readProjectDocumentWrapper()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString filePath = dir.filePath(QStringLiteral("wrapped.hy"));
    copyTestData(QStringLiteral("wrapped_document.json"), filePath);

    ProjectDocument document;
    QString errorMessage;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(document.documentVersion, QStringLiteral("1.1.0"));
    QCOMPARE(document.project.projectId, QStringLiteral("reader-test"));
    QCOMPARE(document.deploymentProfile.mode, DeploymentProfile::Mode::Separated);
    QCOMPARE(document.deploymentProfile.mqttBroker, QStringLiteral("mqtt://localhost:1883"));
    QCOMPARE(document.deploymentProfile.backendImage, QStringLiteral("huayan/runtime-backend:v0.1"));
    QCOMPARE(document.deploymentProfile.dataDir, QStringLiteral("data"));
    QCOMPARE(document.deploymentProfile.logDir, QStringLiteral("logs"));
    QCOMPARE(document.project.tags.size(), 1);
    QCOMPARE(document.project.pages.size(), 1);
    QCOMPARE(document.metadata.value(QStringLiteral("source")).toString(), QStringLiteral("unit-test"));
    QVERIFY(errorMessage.isEmpty());
}

void TestProjectFileReader::readLegacyProjectAsDocument()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString filePath = dir.filePath(QStringLiteral("legacy.huayan.json"));
    copyTestData(QStringLiteral("legacy_project.json"), filePath);

    ProjectDocument document;
    QString errorMessage;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(document.documentType, QStringLiteral("huayan-project"));
    QCOMPARE(document.project.projectId, QStringLiteral("legacy-project"));
    QCOMPARE(document.deploymentProfile.mode, DeploymentProfile::Mode::Single);
    QCOMPARE(document.project.pages.first().id, QStringLiteral("overview"));
}

void TestProjectFileReader::readDeploymentAliasAsDocument()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString filePath = dir.filePath(QStringLiteral("deployment-alias.hy"));
    copyTestData(QStringLiteral("deployment_alias.json"), filePath);

    ProjectDocument document;
    QString errorMessage;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(document.deploymentProfile.mode, DeploymentProfile::Mode::K3s);
    QCOMPARE(document.deploymentProfile.mqttBroker, QStringLiteral("mqtt://broker:1883"));
    QCOMPARE(document.deploymentProfile.backendImage, QStringLiteral("huayan/backend:test"));
    QCOMPARE(document.deploymentProfile.dataDir, QStringLiteral("/var/lib/huayan"));
    QCOMPARE(document.deploymentProfile.logDir, QStringLiteral("/var/log/huayan"));
}

void TestProjectFileReader::writeAndReadProjectDocumentRoundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    ProjectDocument source;
    source.documentVersion = QStringLiteral("1.1.0");
    source.metadata.insert(QStringLiteral("author"), QStringLiteral("ctest"));
    source.deploymentProfile.mode = DeploymentProfile::Mode::Single;
    source.deploymentProfile.mqttBroker = QStringLiteral("mqtt://localhost:1883");
    source.deploymentProfile.backendImage = QStringLiteral("huayan/runtime-backend:v0.1");
    source.deploymentProfile.dataDir = QStringLiteral("data");
    source.deploymentProfile.logDir = QStringLiteral("logs");
    source.project.projectId = QStringLiteral("roundtrip");
    source.project.name = QStringLiteral("Round Trip");
    source.project.entryPageId = QStringLiteral("page-1");
    source.project.designResolution = QSize(800, 600);

    PageModel page;
    page.id = QStringLiteral("page-1");
    page.title = QStringLiteral("Page 1");
    page.width = 800;
    page.height = 600;
    source.project.pages.append(page);

    ProjectTagModel tag;
    tag.name = QStringLiteral("pump.state");
    tag.dataType = QStringLiteral("string");
    tag.value = QStringLiteral("running");
    source.project.tags.append(tag);

    const QString filePath = dir.filePath(QStringLiteral("nested/output.hy"));
    QString errorMessage;
    QVERIFY2(ProjectFileReader::writeProjectDocument(filePath, source, &errorMessage),
             qPrintable(errorMessage));

    QFile writtenFile(filePath);
    QVERIFY(writtenFile.open(QIODevice::ReadOnly));
    const QJsonObject writtenRoot = QJsonDocument::fromJson(writtenFile.readAll()).object();
    const QJsonObject writtenDeployment = writtenRoot.value(QStringLiteral("deploymentProfile")).toObject();
    QVERIFY(writtenDeployment.contains(QStringLiteral("mqtt_broker")));
    QVERIFY(writtenDeployment.contains(QStringLiteral("backend_image")));
    QVERIFY(writtenDeployment.contains(QStringLiteral("data_dir")));
    QVERIFY(writtenDeployment.contains(QStringLiteral("log_dir")));

    ProjectDocument loaded;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &loaded, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(loaded.project.projectId, source.project.projectId);
    QCOMPARE(loaded.deploymentProfile.mode, DeploymentProfile::Mode::Single);
    QCOMPARE(loaded.deploymentProfile.mqttBroker, source.deploymentProfile.mqttBroker);
    QCOMPARE(loaded.deploymentProfile.backendImage, source.deploymentProfile.backendImage);
    QCOMPARE(loaded.deploymentProfile.dataDir, source.deploymentProfile.dataDir);
    QCOMPARE(loaded.deploymentProfile.logDir, source.deploymentProfile.logDir);
    QCOMPARE(loaded.project.pages.size(), 1);
    QCOMPARE(loaded.project.tags.first().value.toString(), QStringLiteral("running"));
}

void TestProjectFileReader::invalidInputReportsError()
{
    ProjectDocument document;
    QString errorMessage;
    QVERIFY(!ProjectFileReader::readProjectDocument(QString(), &document, &errorMessage));
    QVERIFY(errorMessage.contains(QStringLiteral("No file path")));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("invalid.hy"));
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("[1, 2, 3]");
    file.close();

    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage));
    QVERIFY(errorMessage.contains(QStringLiteral("valid JSON object")));
}

void TestProjectFileReader::missingRequiredFieldReportsError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("missing.hy"));
    QFile file(filePath);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("{}");
    file.close();

    ProjectDocument document;
    QString errorMessage;
    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage));
    QVERIFY(!errorMessage.isEmpty());
}

void TestProjectFileReader::testMissingSchemaVersionReportsError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("empty-schema.hy"));
    copyTestData(QStringLiteral("empty_schema.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &doc, &error));
    QVERIFY(error.contains(QStringLiteral("schemaVersion")));
}

void TestProjectFileReader::testMissingProjectIdReportsError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("no-id.hy"));
    copyTestData(QStringLiteral("no_project_id.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &doc, &error));
    QVERIFY(error.contains(QStringLiteral("projectId")));
}

void TestProjectFileReader::testValidMinimalProjectPasses()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("valid.hy"));
    copyTestData(QStringLiteral("valid_minimal.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY(ProjectFileReader::readProjectDocument(filePath, &doc, &error));
    QCOMPARE(doc.project.projectId, QStringLiteral("valid-test"));
}

void TestProjectFileReader::testMqttDataSourceValid()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("mqtt_valid.hy"));
    copyTestData(QStringLiteral("mqtt_ds_valid.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &doc, &error),
             qPrintable(error));
    QCOMPARE(doc.project.projectId, QStringLiteral("mqtt-ds-test"));
    QCOMPARE(doc.project.dataSources.size(), 1);
    QCOMPARE(doc.project.dataSources[0].type, QStringLiteral("mqtt"));
}

void TestProjectFileReader::testMqttDataSourceMissingBrokerUrl()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("mqtt_broken.hy"));
    copyTestData(QStringLiteral("mqtt_ds_broken.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &doc, &error));
    QVERIFY(error.contains(QStringLiteral("brokerUrl")));
}

void TestProjectFileReader::testMqttDataSourceMissingTagName()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = dir.filePath(QStringLiteral("mqtt_broken.hy"));
    copyTestData(QStringLiteral("mqtt_ds_broken.json"), filePath);

    ProjectDocument doc;
    QString error;
    QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &doc, &error));
    QVERIFY(error.contains(QStringLiteral("brokerUrl")));
}

QTEST_MAIN(TestProjectFileReader)
#include "test_projectfilereader.moc"
