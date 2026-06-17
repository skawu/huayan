#ifndef HUAYAN_CORE_PROJECT_PROJECTDOCUMENT_H
#define HUAYAN_CORE_PROJECT_PROJECTDOCUMENT_H

#include "deploymentprofile.h"
#include "projectmodel.h"

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

class ProjectDocument
{
public:
    QString documentVersion = "1.0.0";
    QString documentType = "huayan-project";
    QString storageFormat = "json";
    ProjectModel project;
    DeploymentProfile deploymentProfile;
    QVariantMap metadata;
    QJsonObject fbTypes;
    QJsonObject deviceModel;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ProjectDocument fromJson(const QJsonObject &json);
    static ProjectDocument fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_PROJECTDOCUMENT_H
