#include "projectmodel.h"

#include <QJsonArray>

QJsonObject ProjectModel::toJson() const
{
    QJsonObject json;
    json["schemaVersion"] = schemaVersion;
    json["projectId"] = projectId;
    json["name"] = name;
    json["entryPageId"] = entryPageId;

    QJsonObject resolution;
    resolution["width"] = designResolution.width();
    resolution["height"] = designResolution.height();
    json["designResolution"] = resolution;

    QJsonArray tagArray;
    for (const ProjectTagModel &tag : tags) {
        tagArray.append(tag.toJson());
    }
    json["tags"] = tagArray;

    QJsonArray pageArray;
    for (const PageModel &page : pages) {
        pageArray.append(page.toJson());
    }
    json["pages"] = pageArray;
    json["theme"] = QJsonObject::fromVariantMap(theme);
    return json;
}

QVariantMap ProjectModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

ProjectModel ProjectModel::fromJson(const QJsonObject &json)
{
    ProjectModel model;
    model.schemaVersion = json.value("schemaVersion").toString("1.0.0");
    model.projectId = json.value("projectId").toString();
    model.name = json.value("name").toString();
    model.entryPageId = json.value("entryPageId").toString();

    const QJsonObject resolution = json.value("designResolution").toObject();
    model.designResolution = QSize(
        resolution.value("width").toInt(),
        resolution.value("height").toInt()
    );

    const QJsonArray tagArray = json.value("tags").toArray();
    for (const QJsonValue &value : tagArray) {
        if (value.isObject()) {
            model.tags.append(ProjectTagModel::fromJson(value.toObject()));
        }
    }

    const QJsonArray pageArray = json.value("pages").toArray();
    for (const QJsonValue &value : pageArray) {
        if (value.isObject()) {
            model.pages.append(PageModel::fromJson(value.toObject()));
        }
    }

    model.theme = json.value("theme").toObject().toVariantMap();
    return model;
}

ProjectModel ProjectModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
