#include "projectdocument.h"

QJsonObject ProjectDocument::toJson() const
{
    QJsonObject json;
    json["documentVersion"] = documentVersion;
    json["documentType"] = documentType;
    json["storageFormat"] = storageFormat;
    json["project"] = project.toJson();
    json["deploymentProfile"] = deploymentProfile.toJson();
    json["metadata"] = QJsonObject::fromVariantMap(metadata);
    if (!fbTypes.isEmpty())
        json["fbTypes"] = fbTypes;
    if (!deviceModel.isEmpty())
        json["deviceModel"] = deviceModel;
    return json;
}

QVariantMap ProjectDocument::toVariantMap() const
{
    return toJson().toVariantMap();
}

ProjectDocument ProjectDocument::fromJson(const QJsonObject &json)
{
    ProjectDocument document;
    document.documentVersion = json.value("documentVersion").toString("1.0.0");
    document.documentType = json.value("documentType").toString("huayan-project");
    document.storageFormat = json.value("storageFormat").toString("json");
    document.project = ProjectModel::fromJson(json.value("project").toObject());
    const QJsonValue deploymentValue = json.contains("deploymentProfile")
        ? json.value("deploymentProfile")
        : json.value("deployment");
    document.deploymentProfile = DeploymentProfile::fromJson(deploymentValue.toObject());
    document.metadata = json.value("metadata").toObject().toVariantMap();
    document.fbTypes = json.value("fbTypes").toObject();
    document.deviceModel = json.value("deviceModel").toObject();
    return document;
}

ProjectDocument ProjectDocument::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
