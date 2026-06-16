#include "projectdocumentcontroller.h"
#include "core/metadata/componentmetadata.h"
#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"
#include "core/project/projectfilewriter.h"
#include "core/project/projectvalidator.h"
#include "core/project/projecttemplatefactory.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

ProjectDocumentController::ProjectDocumentController(QObject *parent)
    : QObject(parent)
{
}

QVariantMap ProjectDocumentController::newProject(const QString &templateKey)
{
    const auto document = ProjectTemplateFactory::create(templateKey);
    m_lastError.clear();
    return ProjectModel::toVariantMap(document);
}

QVariantMap ProjectDocumentController::loadProject(const QString &path)
{
    QString error;
    const auto document = ProjectFileReader::read(path, &error);
    if (!error.isEmpty()) {
        m_lastError = error;
        return {};
    }

    m_lastError.clear();
    return ProjectModel::toVariantMap(document);
}

bool ProjectDocumentController::saveProject(const QString &path, const QVariantMap &document)
{
    QString error;
    const auto projectDocument = ProjectModel::fromVariantMap(document, &error);
    if (!error.isEmpty()) {
        m_lastError = error;
        return false;
    }

    const auto result = ProjectValidator::validate(projectDocument);
    if (!result.ok) {
        m_lastError = result.message;
        return false;
    }

    if (!ProjectFileWriter::write(path, projectDocument, &error)) {
        m_lastError = error;
        return false;
    }

    m_lastError.clear();
    return true;
}

QString ProjectDocumentController::lastError() const
{
    return m_lastError;
}

QVariantMap ProjectDocumentController::componentMetadataFor(const QString &componentKind) const
{
    return ComponentMetadata::metadataFor(componentKind);
}
