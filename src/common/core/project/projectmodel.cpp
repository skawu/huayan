#include "projectmodel.h"

#include "datasourcenode.h"

#include <QJsonArray>
#include <QJsonObject>

// #2751（D41）：告警模型已收敛到 huayan::runtime::alarm（原全局定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

namespace {
QString alarmConditionToString(AlarmCondition c)
{
    switch (c) {
    case AlarmCondition::GreaterThan:    return QStringLiteral(">");
    case AlarmCondition::LessThan:       return QStringLiteral("<");
    case AlarmCondition::GreaterOrEqual: return QStringLiteral(">=");
    case AlarmCondition::LessOrEqual:    return QStringLiteral("<=");
    case AlarmCondition::Equal:          return QStringLiteral("==");
    case AlarmCondition::NotEqual:       return QStringLiteral("!=");
    }
    return QStringLiteral(">");
}

AlarmCondition alarmConditionFromString(const QString &s)
{
    if (s == QStringLiteral("<"))  return AlarmCondition::LessThan;
    if (s == QStringLiteral(">=")) return AlarmCondition::GreaterOrEqual;
    if (s == QStringLiteral("<=")) return AlarmCondition::LessOrEqual;
    if (s == QStringLiteral("==")) return AlarmCondition::Equal;
    if (s == QStringLiteral("!=")) return AlarmCondition::NotEqual;
    return AlarmCondition::GreaterThan;
}

QString alarmPriorityToString(AlarmPriority p)
{
    switch (p) {
    case AlarmPriority::Low:      return QStringLiteral("low");
    case AlarmPriority::Medium:   return QStringLiteral("medium");
    case AlarmPriority::High:     return QStringLiteral("high");
    case AlarmPriority::Critical: return QStringLiteral("critical");
    }
    return QStringLiteral("medium");
}

AlarmPriority alarmPriorityFromString(const QString &s)
{
    if (s == QStringLiteral("low"))      return AlarmPriority::Low;
    if (s == QStringLiteral("high"))     return AlarmPriority::High;
    if (s == QStringLiteral("critical")) return AlarmPriority::Critical;
    return AlarmPriority::Medium;
}

QJsonObject alarmRuleToJson(const AlarmRule &rule)
{
    QJsonObject json;
    json[QStringLiteral("id")]        = rule.id;
    json[QStringLiteral("tagName")]   = rule.tagName;
    json[QStringLiteral("condition")] = alarmConditionToString(rule.condition);
    json[QStringLiteral("threshold")] = rule.threshold;
    json[QStringLiteral("priority")]  = alarmPriorityToString(rule.priority);
    json[QStringLiteral("message")]   = rule.message;
    json[QStringLiteral("enabled")]   = rule.enabled;
    json[QStringLiteral("hysteresis")]= rule.hysteresis;
    return json;
}

AlarmRule alarmRuleFromJson(const QJsonObject &json)
{
    AlarmRule rule;
    rule.id        = json.value(QStringLiteral("id")).toString();
    rule.tagName   = json.value(QStringLiteral("tagName")).toString();
    rule.condition = alarmConditionFromString(json.value(QStringLiteral("condition")).toString());
    rule.threshold = json.value(QStringLiteral("threshold")).toDouble(0.0);
    rule.priority  = alarmPriorityFromString(json.value(QStringLiteral("priority")).toString());
    rule.message   = json.value(QStringLiteral("message")).toString();
    rule.enabled   = json.value(QStringLiteral("enabled")).toBool(true);
    rule.hysteresis= json.value(QStringLiteral("hysteresis")).toDouble(0.0);
    return rule;
}

QJsonObject trendConfigToJson(const TrendConfig &cfg)
{
    QJsonObject json;
    json[QStringLiteral("id")]              = cfg.id;
    json[QStringLiteral("tagName")]         = cfg.tagName;
    json[QStringLiteral("label")]           = cfg.label;
    json[QStringLiteral("sampleIntervalMs")]= cfg.sampleIntervalMs;
    json[QStringLiteral("maxSamples")]      = cfg.maxSamples;
    json[QStringLiteral("color")]           = cfg.color;
    json[QStringLiteral("enabled")]         = cfg.enabled;
    json[QStringLiteral("unit")]            = cfg.unit;
    json[QStringLiteral("scaleMin")]        = cfg.scaleMin;
    json[QStringLiteral("scaleMax")]        = cfg.scaleMax;
    return json;
}

TrendConfig trendConfigFromJson(const QJsonObject &json)
{
    TrendConfig cfg;
    cfg.id               = json.value(QStringLiteral("id")).toString();
    cfg.tagName          = json.value(QStringLiteral("tagName")).toString();
    cfg.label            = json.value(QStringLiteral("label")).toString();
    cfg.sampleIntervalMs = json.value(QStringLiteral("sampleIntervalMs")).toInt(1000);
    cfg.maxSamples       = json.value(QStringLiteral("maxSamples")).toInt(3600);
    cfg.color            = json.value(QStringLiteral("color")).toString();
    cfg.enabled          = json.value(QStringLiteral("enabled")).toBool(true);
    cfg.unit             = json.value(QStringLiteral("unit")).toString();
    cfg.scaleMin         = json.value(QStringLiteral("scaleMin")).toDouble(0.0);
    cfg.scaleMax         = json.value(QStringLiteral("scaleMax")).toDouble(100.0);
    return cfg;
}
}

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

    QJsonArray alarmArray;
    for (const AlarmRule &rule : alarmRules) {
        alarmArray.append(alarmRuleToJson(rule));
    }
    json["alarmRules"] = alarmArray;

    QJsonArray trendArray;
    for (const TrendConfig &cfg : trendConfig) {
        trendArray.append(trendConfigToJson(cfg));
    }
    json["trendConfig"] = trendArray;

    QJsonArray dsArray;
    for (const DataSourceNode &ds : dataSources) {
        dsArray.append(ds.toJson());
    }
    json["dataSources"] = dsArray;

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

    const QJsonArray alarmArray = json.value(QStringLiteral("alarmRules")).toArray();
    for (const QJsonValue &value : alarmArray) {
        if (value.isObject()) {
            model.alarmRules.append(alarmRuleFromJson(value.toObject()));
        }
    }

    const QJsonArray trendArray = json.value(QStringLiteral("trendConfig")).toArray();
    for (const QJsonValue &value : trendArray) {
        if (value.isObject()) {
            model.trendConfig.append(trendConfigFromJson(value.toObject()));
        }
    }

    const QJsonArray dsArray = json.value(QStringLiteral("dataSources")).toArray();
    for (const QJsonValue &value : dsArray) {
        if (value.isObject()) {
            model.dataSources.append(DataSourceNode::fromJson(value.toObject()));
        }
    }

    model.theme = json.value("theme").toObject().toVariantMap();
    return model;
}

ProjectModel ProjectModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
