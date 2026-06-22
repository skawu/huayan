#include "projectdocumentcontroller.h"
#include "core/metadata/componentmetadata.h"
#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"

#include <QDateTime>
#include <QSysInfo>
#include <QVariant>

ProjectDocumentController::ProjectDocumentController(QObject *parent)
    : QObject(parent) {}

bool ProjectDocumentController::saveProject(const QString &filePath, const QVariantMap &document) {
    ProjectDocument projectDocument;
    if (document.contains(QStringLiteral("project"))) {
        projectDocument = ProjectDocument::fromVariantMap(document);
    } else {
        projectDocument.project = ProjectModel::fromVariantMap(document);
    }

    QString errorMessage;
    if (!ProjectFileReader::writeProjectDocument(filePath, projectDocument, &errorMessage)) {
        setLastError(errorMessage);
        return false;
    }

    setLastError(QString());
    return true;
}

bool ProjectDocumentController::exportProject(const QString &filePath, const QVariantMap &document) {
    // ── Build the export document with export metadata ──
    QVariantMap exportDocument = document;

    // Ensure the export metadata block exists
    QVariantMap metadata = exportDocument.value(QStringLiteral("metadata")).toMap();

    // ── Export-specific metadata ──
    metadata.insert(QStringLiteral("exportTimestamp"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    metadata.insert(QStringLiteral("exportVersion"), QStringLiteral("V0.3.2.0"));
    metadata.insert(QStringLiteral("exportFormat"), QStringLiteral("hyr"));
    metadata.insert(QStringLiteral("exportDocumentType"), QStringLiteral("huayan-runtime-package"));

    // ── Target platform info ──
    metadata.insert(QStringLiteral("targetPlatform"), QSysInfo::prettyProductName());
    metadata.insert(QStringLiteral("targetArch"), QSysInfo::buildCpuArchitecture());
    metadata.insert(QStringLiteral("targetKernelType"), QSysInfo::kernelType());
    metadata.insert(QStringLiteral("targetKernelVersion"), QSysInfo::kernelVersion());

    // ── Set document type to export format ──
    exportDocument.insert(QStringLiteral("documentType"), QStringLiteral("huayan-export"));
    exportDocument.insert(QStringLiteral("metadata"), metadata);

    // ── Serialize and save through ProjectDocument ──
    ProjectDocument projectDocument;
    if (exportDocument.contains(QStringLiteral("project"))) {
        projectDocument = ProjectDocument::fromVariantMap(exportDocument);
    } else {
        projectDocument.project = ProjectModel::fromVariantMap(exportDocument);
    }

    // Persist export metadata that isn't part of the ProjectDocument struct
    projectDocument.documentType = metadata.value(QStringLiteral("exportDocumentType"), projectDocument.documentType).toString();
    projectDocument.metadata = metadata;

    QString errorMessage;
    if (!ProjectFileReader::writeProjectDocument(filePath, projectDocument, &errorMessage)) {
        setLastError(errorMessage);
        return false;
    }

    setLastError(QString());
    return true;
}

QVariantMap ProjectDocumentController::loadProject(const QString &filePath) {
    ProjectDocument document;
    QString errorMessage;
    if (ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage)) {
        setLastError(QString());
        return document.toVariantMap();
    }

    ProjectModel project;
    if (ProjectFileReader::readProject(filePath, &project, &errorMessage)) {
        document.project = project;
        setLastError(QString());
        return document.toVariantMap();
    }

    setLastError(errorMessage);
    return {};
}

QVariantList ProjectDocumentController::componentMetadataCatalog() const
{
    return ComponentMetadataRegistry::builtins().allMetadata();
}

QVariantMap ProjectDocumentController::componentMetadataFor(const QString &type) const
{
    const ComponentMetadataRegistry &registry = ComponentMetadataRegistry::builtins();
    if (!registry.contains(type)) {
        return {};
    }

    return registry.metadataFor(type).toVariantMap();
}

QString ProjectDocumentController::lastError() const {
    return m_lastError;
}

void ProjectDocumentController::setLastError(const QString &message) {
    if (m_lastError == message) {
        return;
    }

    m_lastError = message;
    emit lastErrorChanged();
}
