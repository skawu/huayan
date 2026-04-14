#include "projectdocumentcontroller.h"
#include "core/metadata/componentmetadata.h"
#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"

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
