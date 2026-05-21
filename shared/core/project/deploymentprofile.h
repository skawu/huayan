#ifndef HUAYAN_CORE_PROJECT_DEPLOYMENTPROFILE_H
#define HUAYAN_CORE_PROJECT_DEPLOYMENTPROFILE_H

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

class DeploymentProfile
{
public:
    enum class Mode {
        Single,
        Separated,
        K3s
    };

    Mode mode = Mode::Single;
    QString mqttBroker;
    QString backendImage;
    QString dataDir;
    QString logDir;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static DeploymentProfile fromJson(const QJsonObject &json);
    static DeploymentProfile fromVariantMap(const QVariantMap &map);
    static QString modeToString(Mode mode);
    static Mode modeFromString(const QString &value);
};

#endif // HUAYAN_CORE_PROJECT_DEPLOYMENTPROFILE_H
