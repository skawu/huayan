#include "ProjectValidator.h"

#include <QSet>

// #2751（D41）：告警模型已收敛到 huayan::runtime::alarm（原全局定义）。
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
using huayan::runtime::alarm::AlarmState;

namespace {

void addError(ValidationResult &r, const QString &section, const QString &field, const QString &msg)
{
    r.entries.append({ValidationEntry::Error, section, field, msg});
}

void addWarning(ValidationResult &r, const QString &section, const QString &field, const QString &msg)
{
    r.entries.append({ValidationEntry::Warning, section, field, msg});
}

void addInfo(ValidationResult &r, const QString &section, const QString &field, const QString &msg)
{
    r.entries.append({ValidationEntry::Info, section, field, msg});
}

}

// ── ValidationResult ──

bool ValidationResult::hasErrors() const
{
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Error)
            return true;
    }
    return false;
}

bool ValidationResult::hasWarnings() const
{
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Warning)
            return true;
    }
    return false;
}

QStringList ValidationResult::errorMessages() const
{
    QStringList out;
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Error)
            out.append(QStringLiteral("[%1] %2: %3").arg(e.section, e.field, e.message));
    }
    return out;
}

QStringList ValidationResult::warningMessages() const
{
    QStringList out;
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Warning)
            out.append(QStringLiteral("[%1] %2: %3").arg(e.section, e.field, e.message));
    }
    return out;
}

QStringList ValidationResult::infoMessages() const
{
    QStringList out;
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Info)
            out.append(QStringLiteral("[%1] %2: %3").arg(e.section, e.field, e.message));
    }
    return out;
}

QString ValidationResult::summary() const
{
    int errs = 0, warns = 0, infos = 0;
    for (const auto &e : entries) {
        if (e.severity == ValidationEntry::Error) ++errs;
        else if (e.severity == ValidationEntry::Warning) ++warns;
        else ++infos;
    }
    return QStringLiteral("Validation: %1 errors, %2 warnings, %3 infos")
        .arg(errs).arg(warns).arg(infos);
}

// ── Allowed lists ──

QStringList ProjectValidator::allowedTagDataTypes()
{
    return {QStringLiteral("double"), QStringLiteral("string"),
            QStringLiteral("bool"), QStringLiteral("array"), QStringLiteral("object")};
}

QStringList ProjectValidator::allowedActionTypes()
{
    return {QStringLiteral("writeTag"), QStringLiteral("switchPage")};
}

QStringList ProjectValidator::allowedDataSourceTypes()
{
    return {QStringLiteral("mock"), QStringLiteral("static"), QStringLiteral("modbusTcp"),
            QStringLiteral("modbusRtu"), QStringLiteral("mqtt"), QStringLiteral("opcua")};
}

// ── Top-level validators ──

ValidationResult ProjectValidator::validate(const ProjectModel &project)
{
    ValidationResult r;

    if (project.schemaVersion.isEmpty()) {
        addError(r, QStringLiteral("project"), QStringLiteral("schemaVersion"),
                 QStringLiteral("schemaVersion is empty"));
    }
    if (project.projectId.isEmpty()) {
        addError(r, QStringLiteral("project"), QStringLiteral("projectId"),
                 QStringLiteral("projectId is empty"));
    }
    if (project.name.isEmpty()) {
        addWarning(r, QStringLiteral("project"), QStringLiteral("name"),
                   QStringLiteral("project name is empty"));
    }
    if (project.entryPageId.isEmpty()) {
        addWarning(r, QStringLiteral("project"), QStringLiteral("entryPageId"),
                   QStringLiteral("entryPageId is empty — no default page"));
    }
    if (project.designResolution.width() <= 0 || project.designResolution.height() <= 0) {
        addError(r, QStringLiteral("project"), QStringLiteral("designResolution"),
                 QStringLiteral("designResolution must have positive width and height"));
    }

    // Delegate to section validators
    const auto tagResult = validateTags(project.tags);
    r.entries.append(tagResult.entries);

    const auto pageResult = validatePages(project.pages);
    r.entries.append(pageResult.entries);

    const auto alarmResult = validateAlarmRules(project.alarmRules);
    r.entries.append(alarmResult.entries);

    const auto trendResult = validateTrendConfigs(project.trendConfig);
    r.entries.append(trendResult.entries);

    const auto dsResult = validateDataSources(project.dataSources);
    r.entries.append(dsResult.entries);

    // Cross-section: verify entryPageId references an existing page
    if (!project.entryPageId.isEmpty() && !project.pages.isEmpty()) {
        bool found = false;
        for (const auto &page : project.pages) {
            if (page.id == project.entryPageId) {
                found = true;
                break;
            }
        }
        if (!found) {
            addWarning(r, QStringLiteral("project"), QStringLiteral("entryPageId"),
                       QStringLiteral("entryPageId '%1' does not match any page id")
                       .arg(project.entryPageId));
        }
    }

    // Cross-section: binding sourceRefs reference existing tags
    QSet<QString> tagNames;
    for (const auto &tag : project.tags) {
        tagNames.insert(tag.name);
    }
    for (const auto &page : project.pages) {
        for (const auto &item : page.items) {
            for (const auto &binding : item.bindingModels) {
                if (!binding.sourceRef.isEmpty() && !tagNames.contains(binding.sourceRef)) {
                    addWarning(r, QStringLiteral("bindings"), binding.id,
                               QStringLiteral("binding sourceRef '%1' does not match any tag name")
                               .arg(binding.sourceRef));
                }
            }
            for (const auto &action : item.actionModels) {
                const QString tagRef = action.parameters.value(QStringLiteral("tag")).toString();
                if (!tagRef.isEmpty() && !tagNames.contains(tagRef)) {
                    addWarning(r, QStringLiteral("actions"), action.id,
                               QStringLiteral("action tag parameter '%1' does not match any tag name")
                               .arg(tagRef));
                }
            }
        }
    }

    return r;
}

ValidationResult ProjectValidator::validateDocument(const ProjectDocument &document)
{
    ValidationResult r;

    // Metadata section
    if (document.documentVersion.isEmpty()) {
        addWarning(r, QStringLiteral("metadata"), QStringLiteral("documentVersion"),
                   QStringLiteral("document version is empty"));
    }
    if (document.documentType.isEmpty()) {
        addWarning(r, QStringLiteral("metadata"), QStringLiteral("documentType"),
                   QStringLiteral("document type is empty"));
    }

    // Delegate to project validator
    const auto projectResult = validate(document.project);
    r.entries.append(projectResult.entries);

    return r;
}

// ── Section validators ──

ValidationResult ProjectValidator::validateTags(const QList<ProjectTagModel> &tags)
{
    ValidationResult r;
    const auto allowedTypes = allowedTagDataTypes();
    const auto allowedSet = QSet<QString>(allowedTypes.begin(), allowedTypes.end());

    for (int i = 0; i < tags.size(); ++i) {
        const auto &tag = tags[i];
        const QString idx = QStringLiteral("tags[%1]").arg(i);

        if (tag.name.isEmpty()) {
            addError(r, QStringLiteral("tags"), idx,
                     QStringLiteral("tag name is empty"));
        }
        if (!allowedSet.contains(tag.dataType)) {
            addWarning(r, QStringLiteral("tags"), idx,
                       QStringLiteral("tag '%1' has unrecognized dataType '%2'")
                       .arg(tag.name, tag.dataType));
        }
    }

    // Check for duplicate tag names
    QSet<QString> names;
    for (int i = 0; i < tags.size(); ++i) {
        if (tags[i].name.isEmpty()) continue;
        if (names.contains(tags[i].name)) {
            addError(r, QStringLiteral("tags"), QStringLiteral("tags[%1].name").arg(i),
                     QStringLiteral("duplicate tag name '%1'").arg(tags[i].name));
        }
        names.insert(tags[i].name);
    }

    return r;
}

ValidationResult ProjectValidator::validatePages(const QList<PageModel> &pages)
{
    ValidationResult r;
    if (pages.isEmpty()) {
        addError(r, QStringLiteral("pages"), QStringLiteral("count"),
                 QStringLiteral("project has no pages"));
    }

    for (int i = 0; i < pages.size(); ++i) {
        auto pageResult = validatePage(pages[i]);
        for (auto &entry : pageResult.entries) {
            entry.section = QStringLiteral("pages[%1]").arg(i);
        }
        r.entries.append(pageResult.entries);
    }

    // Check for duplicate page ids
    QSet<QString> ids;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages[i].id.isEmpty()) continue;
        if (ids.contains(pages[i].id)) {
            addError(r, QStringLiteral("pages"), QStringLiteral("pages[%1].id").arg(i),
                     QStringLiteral("duplicate page id '%1'").arg(pages[i].id));
        }
        ids.insert(pages[i].id);
    }

    return r;
}

ValidationResult ProjectValidator::validatePage(const PageModel &page)
{
    ValidationResult r;

    if (page.id.isEmpty()) {
        addError(r, QStringLiteral("page"), QStringLiteral("id"),
                 QStringLiteral("page id is empty"));
    }
    if (page.width <= 0 || page.height <= 0) {
        addError(r, QStringLiteral("page"), QStringLiteral("dimensions"),
                 QStringLiteral("page dimensions (%1x%2) must be positive")
                 .arg(page.width).arg(page.height));
    }

    // Validate items
    for (int i = 0; i < page.items.size(); ++i) {
        const auto &item = page.items[i];
        const QString itemIdx = QStringLiteral("items[%1]").arg(i);

        if (item.id.isEmpty()) {
            addError(r, QStringLiteral("items"), itemIdx,
                     QStringLiteral("item id is empty"));
        }
        if (item.type.isEmpty()) {
            addError(r, QStringLiteral("items"), itemIdx,
                     QStringLiteral("item type is empty"));
        }
        if (item.width <= 0.0 || item.height <= 0.0) {
            addError(r, QStringLiteral("items"), itemIdx,
                     QStringLiteral("item dimensions (%1x%2) must be positive")
                     .arg(item.width).arg(item.height));
        }

        // Validate bindings on item
        for (int j = 0; j < item.bindingModels.size(); ++j) {
            const auto &b = item.bindingModels[j];
            const QString bindIdx = QStringLiteral("%1.bindings[%2]").arg(itemIdx).arg(j);

            if (b.id.isEmpty()) {
                addWarning(r, QStringLiteral("bindings"), bindIdx,
                           QStringLiteral("binding id is empty"));
            }
            if (b.sourceType.isEmpty()) {
                addError(r, QStringLiteral("bindings"), bindIdx,
                         QStringLiteral("binding sourceType is empty"));
            }
            if (b.sourceRef.isEmpty()) {
                addError(r, QStringLiteral("bindings"), bindIdx,
                         QStringLiteral("binding sourceRef is empty — no tag reference"));
            }
            if (b.targetProperty.isEmpty()) {
                addError(r, QStringLiteral("bindings"), bindIdx,
                         QStringLiteral("binding targetProperty is empty"));
            }
        }

        // Validate actions on item
        for (int j = 0; j < item.actionModels.size(); ++j) {
            const auto &a = item.actionModels[j];
            const QString actIdx = QStringLiteral("%1.actions[%2]").arg(itemIdx).arg(j);

            if (a.id.isEmpty()) {
                addWarning(r, QStringLiteral("actions"), actIdx,
                           QStringLiteral("action id is empty"));
            }
            if (a.trigger.isEmpty()) {
                addWarning(r, QStringLiteral("actions"), actIdx,
                           QStringLiteral("action trigger is empty"));
            }
            if (!allowedActionTypes().contains(a.type)) {
                addError(r, QStringLiteral("actions"), actIdx,
                         QStringLiteral("action type '%1' is not recognized")
                         .arg(a.type));
            }
            if (a.type == QStringLiteral("writeTag")) {
                const QString tagParam = a.parameters.value(QStringLiteral("tag")).toString();
                if (tagParam.isEmpty()) {
                    addError(r, QStringLiteral("actions"), actIdx,
                             QStringLiteral("writeTag action missing 'tag' parameter"));
                }
            }
            if (a.type == QStringLiteral("switchPage")) {
                const QString pageParam = a.parameters.value(QStringLiteral("pageId")).toString();
                if (pageParam.isEmpty()) {
                    addError(r, QStringLiteral("actions"), actIdx,
                             QStringLiteral("switchPage action missing 'pageId' parameter"));
                }
            }
        }
    }

    return r;
}

ValidationResult ProjectValidator::validateAlarmRules(const QList<AlarmRule> &rules)
{
    ValidationResult r;

    for (int i = 0; i < rules.size(); ++i) {
        const auto &rule = rules[i];
        const QString idx = QStringLiteral("alarmRules[%1]").arg(i);

        if (rule.id.isEmpty()) {
            addError(r, QStringLiteral("alarmRules"), idx,
                     QStringLiteral("rule id is empty"));
        }
        if (rule.tagName.isEmpty()) {
            addError(r, QStringLiteral("alarmRules"), idx,
                     QStringLiteral("rule tagName is empty"));
        }
        if (rule.hysteresis < 0.0) {
            addError(r, QStringLiteral("alarmRules"), idx,
                     QStringLiteral("hysteresis (%1) cannot be negative").arg(rule.hysteresis));
        }
    }

    return r;
}

ValidationResult ProjectValidator::validateTrendConfigs(const QList<TrendConfig> &configs)
{
    ValidationResult r;

    for (int i = 0; i < configs.size(); ++i) {
        const auto &c = configs[i];
        const QString idx = QStringLiteral("trendConfig[%1]").arg(i);

        if (c.id.isEmpty()) {
            addError(r, QStringLiteral("trendConfig"), idx,
                     QStringLiteral("config id is empty"));
        }
        if (c.tagName.isEmpty()) {
            addError(r, QStringLiteral("trendConfig"), idx,
                     QStringLiteral("config tagName is empty"));
        }
        if (c.sampleIntervalMs < 100) {
            addError(r, QStringLiteral("trendConfig"), idx,
                     QStringLiteral("sampleIntervalMs=%1 is too low (minimum 100)")
                     .arg(c.sampleIntervalMs));
        }
        if (c.maxSamples < 10) {
            addError(r, QStringLiteral("trendConfig"), idx,
                     QStringLiteral("maxSamples=%1 is too low (minimum 10)")
                     .arg(c.maxSamples));
        }
    }

    return r;
}

ValidationResult ProjectValidator::validateDataSources(const QList<DataSourceNode> &nodes)
{
    ValidationResult r;

    const auto validTypes = allowedDataSourceTypes();
    const auto allowedSet = QSet<QString>(validTypes.begin(), validTypes.end());

    for (int i = 0; i < nodes.size(); ++i) {
        const auto &ds = nodes[i];
        const QString idx = QStringLiteral("dataSources[%1]").arg(i);

        if (ds.id.isEmpty()) {
            addError(r, QStringLiteral("dataSources"), idx,
                     QStringLiteral("data source id is empty"));
        }
        if (!allowedSet.contains(ds.type)) {
            addError(r, QStringLiteral("dataSources"), idx,
                     QStringLiteral("data source type '%1' is not recognized").arg(ds.type));
        }

        // MQTT-specific validation
        if (ds.type == QStringLiteral("mqtt")) {
            const QString brokerUrl = ds.config.value(QStringLiteral("brokerUrl")).toString();
            if (brokerUrl.isEmpty()) {
                addError(r, QStringLiteral("dataSources"), idx,
                         QStringLiteral("MQTT data source missing brokerUrl"));
            }
            if (ds.tagMappings.isEmpty()) {
                addWarning(r, QStringLiteral("dataSources"), idx,
                           QStringLiteral("MQTT data source has no tagMappings"));
            }
            for (int j = 0; j < ds.tagMappings.size(); ++j) {
                const QVariantMap mapping = ds.tagMappings[j].toMap();
                if (mapping.value(QStringLiteral("tagName")).toString().isEmpty()) {
                    addError(r, QStringLiteral("dataSources"), idx,
                             QStringLiteral("tagMappings[%1]: missing tagName").arg(j));
                }
                if (mapping.value(QStringLiteral("topic")).toString().isEmpty()) {
                    addError(r, QStringLiteral("dataSources"), idx,
                             QStringLiteral("tagMappings[%1]: missing topic").arg(j));
                }
            }
        }
    }

    return r;
}
