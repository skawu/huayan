#ifndef HUAYAN_CORE_PROJECT_PROJECTFILEREADER_H
#define HUAYAN_CORE_PROJECT_PROJECTFILEREADER_H

#include "projectdocument.h"
#include "projectmodel.h"

#include <QString>

class ProjectFileReader
{
public:
    static bool readProject(const QString &filePath, ProjectModel *project, QString *errorMessage = nullptr);
    static bool writeProject(const QString &filePath, const ProjectModel &project, QString *errorMessage = nullptr);
    static bool readProjectDocument(const QString &filePath, ProjectDocument *document, QString *errorMessage = nullptr);
    static bool writeProjectDocument(const QString &filePath, const ProjectDocument &document, QString *errorMessage = nullptr);
};

#endif // HUAYAN_CORE_PROJECT_PROJECTFILEREADER_H
