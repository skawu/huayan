#include "deploymentprofile.h"

QJsonObject DeploymentProfile::toJson() const
{
    QJsonObject json;
    json["mode"] = modeToString(mode);
    json["mqtt_broker"] = mqttBroker;
    json["backend_image"] = backendImage;
    json["data_dir"] = dataDir;
    json["log_dir"] = logDir;
    return json;
}

QVariantMap DeploymentProfile::toVariantMap() const
{
    return toJson().toVariantMap();
}

DeploymentProfile DeploymentProfile::fromJson(const QJsonObject &json)
{
    DeploymentProfile profile;
    profile.mode = modeFromString(json.value("mode").toString(QStringLiteral("single")));
    profile.mqttBroker = json.value("mqtt_broker").toString(json.value("mqttBroker").toString());
    profile.backendImage = json.value("backend_image").toString(json.value("backendImage").toString());
    profile.dataDir = json.value("data_dir").toString(json.value("dataDir").toString());
    profile.logDir = json.value("log_dir").toString(json.value("logDir").toString());
    return profile;
}

DeploymentProfile DeploymentProfile::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}

QString DeploymentProfile::modeToString(Mode mode)
{
    switch (mode) {
    case Mode::Separated:
        return QStringLiteral("separated");
    case Mode::K3s:
        return QStringLiteral("k3s");
    case Mode::Single:
    default:
        return QStringLiteral("single");
    }
}

DeploymentProfile::Mode DeploymentProfile::modeFromString(const QString &value)
{
    const QString normalized = value.trimmed().toLower();
    if (normalized == QStringLiteral("separated")) {
        return Mode::Separated;
    }
    if (normalized == QStringLiteral("k3s")) {
        return Mode::K3s;
    }
    return Mode::Single;
}
