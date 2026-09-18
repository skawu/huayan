#ifndef HUAYAN_CORE_PROJECT_PROJECTMODEL_H
#define HUAYAN_CORE_PROJECT_PROJECTMODEL_H

#include "datasourcenode.h"
#include "pagemodel.h"
#include "projecttagmodel.h"
#include "../services/ialarmservice.h"
#include "../services/ihistoryservice.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QSize>
#include <QVariantMap>

class ProjectModel
{
public:
    QString schemaVersion = "1.0.0";
    QString projectId;
    QString name;
    QString entryPageId;
    QSize designResolution;
    QList<ProjectTagModel> tags;
    QList<PageModel> pages;
    QVariantMap theme;
    QList<huayan::runtime::alarm::AlarmRule> alarmRules;
    QList<TrendConfig> trendConfig;
    QList<DataSourceNode> dataSources;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ProjectModel fromJson(const QJsonObject &json);
    static ProjectModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_PROJECTMODEL_H
