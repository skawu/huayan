#include "projectfilereader.h"

#include "datasourcenode.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>

// #2751（D41）：告警模型已收敛到 huayan::runtime::alarm（原全局定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

namespace {
void assignError(QString *errorMessage, const QString &message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
}

QStringList validateAlarmRules(const QList<AlarmRule> &rules)
{
    QStringList errors;
    for (int i = 0; i < rules.size(); ++i) {
        const auto &r = rules[i];
        if (r.id.isEmpty()) {
            errors.append(QStringLiteral("alarmRules[%1]: missing id").arg(i));
        }
        if (r.tagName.isEmpty()) {
            errors.append(QStringLiteral("alarmRules[%1]: missing tagName").arg(i));
        }
        if (r.hysteresis < 0) {
            errors.append(QStringLiteral("alarmRules[%1]: hysteresis cannot be negative").arg(i));
        }
    }
    return errors;
}

QStringList validateTrendConfigs(const QList<TrendConfig> &configs)
{
    QStringList errors;
    for (int i = 0; i < configs.size(); ++i) {
        const auto &c = configs[i];
        if (c.id.isEmpty()) {
            errors.append(QStringLiteral("trendConfig[%1]: missing id").arg(i));
        }
        if (c.tagName.isEmpty()) {
            errors.append(QStringLiteral("trendConfig[%1]: missing tagName").arg(i));
        }
        if (c.sampleIntervalMs < 100) {
            errors.append(QStringLiteral("trendConfig[%1]: sampleIntervalMs=%2 is too low (minimum 100)")
                          .arg(i).arg(c.sampleIntervalMs));
        }
        if (c.maxSamples < 10) {
            errors.append(QStringLiteral("trendConfig[%1]: maxSamples=%2 is too low (minimum 10)")
                          .arg(i).arg(c.maxSamples));
        }
    }
    return errors;
}

/// @brief MQTT 数据源结构完整性检查
///
/// 验证 MQTT 数据源的配置字段完整性，包括必填项和结构约束。
/// 不验证：运行时连通性、消息质量、断线重连行为或实际 MQTT Broker 可达性。
QStringList validateMqttDataSources(const QList<DataSourceNode> &nodes)
{
    QStringList errors;
    for (int i = 0; i < nodes.size(); ++i) {
        const auto &ds = nodes[i];
        if (ds.id.isEmpty()) {
            errors.append(QStringLiteral("dataSources[%1]: missing id").arg(i));
        }
        if (ds.type != QStringLiteral("mqtt")) {
            continue;
        }
        const QVariantMap cfg = ds.config;
        if (cfg.value(QStringLiteral("brokerUrl")).toString().isEmpty()) {
            errors.append(QStringLiteral("dataSources[%1]: MQTT config missing brokerUrl").arg(i));
        }
        if (ds.tagMappings.isEmpty()) {
            errors.append(QStringLiteral("dataSources[%1]: MQTT data source has no tagMappings").arg(i));
        }
        for (int j = 0; j < ds.tagMappings.size(); ++j) {
            const QVariantMap mapping = ds.tagMappings[j].toMap();
            if (mapping.value(QStringLiteral("tagName")).toString().isEmpty()) {
                errors.append(QStringLiteral("dataSources[%1].tagMappings[%2]: missing tagName").arg(i).arg(j));
            }
            if (mapping.value(QStringLiteral("topic")).toString().isEmpty()) {
                errors.append(QStringLiteral("dataSources[%1].tagMappings[%2]: missing topic").arg(i).arg(j));
            }
        }
    }
    return errors;
}
} // namespace

bool ProjectFileReader::readProject(const QString &filePath, ProjectModel *project, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    if (!project) {
        assignError(errorMessage, QStringLiteral("No project output target provided."));
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for reading."));
        return false;
    }

    const QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    if (!json.isObject()) {
        assignError(errorMessage, QStringLiteral("The project file is not a valid JSON object."));
        return false;
    }

    *project = ProjectModel::fromJson(json.object());

    const QStringList ruleErrors = validateAlarmRules(project->alarmRules);
    if (!ruleErrors.isEmpty()) {
        assignError(errorMessage, ruleErrors.join(QStringLiteral("; ")));
        return false;
    }

    const QStringList trendErrors = validateTrendConfigs(project->trendConfig);
    if (!trendErrors.isEmpty()) {
        assignError(errorMessage, trendErrors.join(QStringLiteral("; ")));
        return false;
    }

    const QStringList mqttErrors = validateMqttDataSources(project->dataSources);
    if (!mqttErrors.isEmpty()) {
        assignError(errorMessage, mqttErrors.join(QStringLiteral("; ")));
        return false;
    }

    assignError(errorMessage, QString());
    return true;
}

bool ProjectFileReader::readProjectDocument(const QString &filePath, ProjectDocument *document, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    if (!document) {
        assignError(errorMessage, QStringLiteral("No project document output target provided."));
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for reading."));
        return false;
    }

    const QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    if (!json.isObject()) {
        assignError(errorMessage, QStringLiteral("The project file is not a valid JSON object."));
        return false;
    }

    const QJsonObject rootObject = json.object();
    if (rootObject.contains(QStringLiteral("project"))) {
        *document = ProjectDocument::fromJson(rootObject);
    } else {
        document->project = ProjectModel::fromJson(rootObject);
    }

    // ── Minimal schema validation ──
    const QString &sv = document->project.schemaVersion;
    if (sv.isEmpty()) {
        assignError(errorMessage, QStringLiteral("Missing or empty schemaVersion."));
        return false;
    }

    const QString &pid = document->project.projectId;
    if (pid.isEmpty()) {
        assignError(errorMessage, QStringLiteral("Missing or empty projectId."));
        return false;
    }

    const QStringList ruleErrors = validateAlarmRules(document->project.alarmRules);
    if (!ruleErrors.isEmpty()) {
        assignError(errorMessage, ruleErrors.join(QStringLiteral("; ")));
        return false;
    }

    const QStringList trendErrors = validateTrendConfigs(document->project.trendConfig);
    if (!trendErrors.isEmpty()) {
        assignError(errorMessage, trendErrors.join(QStringLiteral("; ")));
        return false;
    }

    const QStringList mqttErrors = validateMqttDataSources(document->project.dataSources);
    if (!mqttErrors.isEmpty()) {
        assignError(errorMessage, mqttErrors.join(QStringLiteral("; ")));
        return false;
    }

    assignError(errorMessage, QString());
    return true;
}

bool ProjectFileReader::writeProject(const QString &filePath, const ProjectModel &project, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    QFile file(filePath);
    QFileInfo info(file);
    if (!info.dir().exists() && !info.dir().mkpath(QStringLiteral("."))) {
        assignError(errorMessage, QStringLiteral("Failed to create the target directory."));
        return false;
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for writing."));
        return false;
    }

    const QJsonDocument json(project.toJson());
    if (file.write(json.toJson(QJsonDocument::Indented)) < 0) {
        assignError(errorMessage, QStringLiteral("Failed to write the project file."));
        return false;
    }

    assignError(errorMessage, QString());
    return true;
}

bool ProjectFileReader::writeProjectDocument(const QString &filePath, const ProjectDocument &document, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    QFile file(filePath);
    QFileInfo info(file);
    if (!info.dir().exists() && !info.dir().mkpath(QStringLiteral("."))) {
        assignError(errorMessage, QStringLiteral("Failed to create the target directory."));
        return false;
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for writing."));
        return false;
    }

    const QJsonDocument json(document.toJson());
    if (file.write(json.toJson(QJsonDocument::Indented)) < 0) {
        assignError(errorMessage, QStringLiteral("Failed to write the project document file."));
        return false;
    }

    assignError(errorMessage, QString());
    return true;
}
