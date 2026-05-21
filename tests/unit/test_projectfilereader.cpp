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

private slots:
    void readProjectDocumentWrapper()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("wrapped.hy"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "documentVersion": "1.1.0",
            "documentType": "huayan-project",
            "storageFormat": "json",
            "metadata": { "source": "unit-test" },
            "deploymentProfile": {
                "mode": "separated",
                "mqtt_broker": "mqtt://localhost:1883",
                "backend_image": "huayan/runtime-backend:v0.1",
                "data_dir": "data",
                "log_dir": "logs"
            },
            "project": {
                "schemaVersion": "1.1",
                "projectId": "reader-test",
                "name": "Reader Test",
                "entryPageId": "main",
                "designResolution": { "width": 1280, "height": 720 },
                "tags": [
                    { "name": "line.speed", "dataType": "double", "value": 42.5 }
                ],
                "pages": [
                    { "id": "main", "title": "Main", "width": 1280, "height": 720, "items": [] }
                ]
            }
        })");
        file.close();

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

    void readLegacyProjectAsDocument()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("legacy.huayan.json"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "schemaVersion": "1.0",
            "projectId": "legacy-project",
            "name": "Legacy Project",
            "entryPageId": "overview",
            "designResolution": { "width": 1024, "height": 768 },
            "tags": [],
            "pages": [
                { "id": "overview", "title": "Overview", "width": 1024, "height": 768, "items": [] }
            ]
        })");
        file.close();

        ProjectDocument document;
        QString errorMessage;
        QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
                 qPrintable(errorMessage));
        QCOMPARE(document.documentType, QStringLiteral("huayan-project"));
        QCOMPARE(document.project.projectId, QStringLiteral("legacy-project"));
        QCOMPARE(document.deploymentProfile.mode, DeploymentProfile::Mode::Single);
        QCOMPARE(document.project.pages.first().id, QStringLiteral("overview"));
    }

    void readDeploymentAliasAsDocument()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("deployment-alias.hy"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "documentVersion": "1.1.0",
            "documentType": "huayan-project",
            "storageFormat": "json",
            "deployment": {
                "mode": "k3s",
                "mqtt_broker": "mqtt://broker:1883",
                "backend_image": "huayan/backend:test",
                "data_dir": "/var/lib/huayan",
                "log_dir": "/var/log/huayan"
            },
            "project": {
                "schemaVersion": "1.1",
                "projectId": "deployment-alias",
                "name": "Deployment Alias",
                "entryPageId": "main",
                "designResolution": { "width": 1280, "height": 720 },
                "tags": [],
                "pages": []
            }
        })");
        file.close();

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

    void writeAndReadProjectDocumentRoundTrip()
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

    void invalidInputReportsError()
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
};

QTEST_MAIN(TestProjectFileReader)

#include "test_projectfilereader.moc"
