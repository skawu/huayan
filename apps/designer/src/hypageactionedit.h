// Narrow Designer page-navigation draft edit. Existing Runtime action schemas
// stay authoritative: actionModels when populated, otherwise legacy actions.
#pragma once

#include <QMetaType>
#include <QSet>
#include <QString>
#include <QUuid>
#include <QVariant>

namespace huayan::designer::pageaction {

inline QString actionType(const QVariantMap &a)
{
    return a.value("type", a.value("actionType")).toString();
}

inline bool isNavigation(const QVariantMap &a)
{
    const QString type = actionType(a);
    return type == "switchPage" || type == "navigate";
}

inline bool enabled(const QVariantMap &a)
{
    if (!a.contains("enabled")) return true;
    const QVariant value = a.value("enabled");
    return value.metaType().id() == QMetaType::Bool && value.toBool();
}

// Match the production ActionExecutor's normalizedParams target precedence:
// nonempty params, otherwise parameters, then missing keys from the spec.
// The execution target is the first nonempty pageId/page/targetPageId/pageName.
inline QString effectivePageId(const QVariantMap &spec)
{
    auto params = spec.value("params").toMap();
    if (params.isEmpty()) params = spec.value("parameters").toMap();
    for (const auto *key : {"pageId", "page", "targetPageId", "pageName"}) {
        const QString id = params.value(key, spec.value(key)).toString();
        if (!id.isEmpty()) return id;
    }
    return {};
}

inline QString pageId(const QVariantMap &a, bool structured)
{
    if (!structured) return effectivePageId(a);
    // Runtime flattens canonical actionModels.parameters before registration,
    // and resolves the structured targetRef alias before invoking ActionExecutor.
    auto spec = a.value("parameters").toMap();
    const QString ref = a.value("targetRef").toString().isEmpty()
        ? spec.value("targetRef").toString() : a.value("targetRef").toString();
    if (!ref.isEmpty() && spec.value("tag").toString().isEmpty()
        && spec.value("pageId").toString().isEmpty()
        && spec.value("property").toString().isEmpty())
        spec["pageId"] = ref;
    return effectivePageId(spec);
}

inline void replacePageTarget(QVariantMap &spec, const QString &target)
{
    // Write the canonical key in exactly the container Runtime will use.
    // Keep all other fields and the inactive parameter map intact. A top-level
    // canonical key preserves the existing simple legacy/QML dispatch path.
    const QString container = !spec.value("params").toMap().isEmpty()
        ? QStringLiteral("params") : QStringLiteral("parameters");
    auto params = spec.value(container).toMap();
    auto setTarget = [&](QVariantMap &map) {
        map["pageId"] = target;
        for (const auto *alias : {"page", "targetPageId", "pageName", "targetRef"})
            map.remove(alias);
    };
    if (!params.isEmpty()) {
        setTarget(params);
        spec[container] = params;
    }
    setTarget(spec);
}

inline bool legacySpec(const QVariant &raw, QVariantMap &spec)
{
    if (raw.metaType().id() == QMetaType::QVariantMap) {
        spec = raw.toMap();
        return true;
    }
    if (raw.metaType().id() == QMetaType::QVariantList) {
        const auto list = raw.toList();
        if (list.size() == 1 && list.first().metaType().id() == QMetaType::QVariantMap) {
            spec = list.first().toMap();
            return true;
        }
    }
    return false; // ambiguous event flow is outside this editor
}

inline QStringList navigationTriggers(const QString &componentType, const QVariantMap &metadataActions)
{
    // The existing V1 action-entry component exposes actionTriggered() from
    // its real Runtime click handler. Several historical metadata types list
    // descriptive triggers without QML signals; do not offer those dead ends.
    // A new explicit switchPage overrides the metadata default action type,
    // but edit() below prevents overwriting any pre-existing control action.
    if (componentType == "IndustrialActionEntry" && metadataActions.contains("actionTriggered"))
        return {QStringLiteral("actionTriggered")};
    return {};
}

struct Selection {
    int page = -1;
    int item = -1;
};

inline Selection selectItem(const QVariantList &pages, const QString &objectId,
                            const QString &ownerPageId = {})
{
    Selection result;
    if (objectId.isEmpty()) return {};
    int pageMatches = 0;
    for (int p = 0; p < pages.size(); ++p) {
        const auto page = pages[p].toMap();
        if (!ownerPageId.isEmpty() && page.value("id").toString() != ownerPageId) continue;
        if (!ownerPageId.isEmpty()) ++pageMatches;
        const auto items = page.value("items").toList();
        for (int i = 0; i < items.size(); ++i) {
            if (items[i].toMap().value("id").toString() != objectId) continue;
            if (result.page >= 0) return {};
            result = {p, i};
        }
    }
    if (!ownerPageId.isEmpty() && pageMatches != 1) return {};
    return result;
}

inline bool uniquePage(const QVariantList &pages, const QString &id)
{
    if (id.isEmpty()) return false;
    int matches = 0;
    for (const auto &page : pages)
        if (page.toMap().value("id").toString() == id) ++matches;
    return matches == 1;
}

// Only one navigation action for a trigger is editable here. Other event flows
// (including writeTag/setProperty) are read-only and never rewritten.
inline bool edit(QVariantMap &item, const QString &trigger, const QString &target,
                 bool remove, QString &error)
{
    const QVariant modelField = item.value("actionModels");
    const QVariant legacyField = item.value("actions");
    if ((modelField.isValid() && modelField.metaType().id() != QMetaType::QVariantList)
            || (legacyField.isValid() && legacyField.metaType().id() != QMetaType::QVariantMap)) {
        error = QStringLiteral("动作数据格式无效，拒绝编辑");
        return false;
    }
    QVariantList models = modelField.toList();
    QVariantMap legacy = legacyField.toMap();
    const bool structured = !models.isEmpty() || legacy.isEmpty();
    int index = -1;
    for (int i = 0; i < models.size(); ++i) {
        if (models[i].toMap().value("trigger").toString() != trigger) continue;
        if (index >= 0) {
            error = QStringLiteral("同一触发器有多个动作，拒绝覆盖组合事件");
            return false;
        }
        index = i;
    }
    const bool legacyPresent = legacy.contains(trigger);
    QVariantMap previousLegacy;
    if (legacyPresent && (!legacySpec(legacy.value(trigger), previousLegacy)
                          || !isNavigation(previousLegacy) || !enabled(previousLegacy))) {
        error = QStringLiteral("该触发器含非跳转或多动作配置，拒绝覆盖");
        return false;
    }
    if (index >= 0 && (!isNavigation(models[index].toMap()) || !enabled(models[index].toMap()))) {
        error = QStringLiteral("该触发器含非跳转或已停用动作，拒绝覆盖");
        return false;
    }
    if (remove && ((structured && index < 0) || (!structured && !legacyPresent))) {
        error = QStringLiteral("未找到可删除的页面跳转动作");
        return false;
    }
    // A legacy-only configuration must not acquire a nonempty structured
    // list, which would silently hide its other existing Runtime actions.
    if (structured) {
        if (remove) {
            models.removeAt(index);
            if (legacyPresent) legacy.remove(trigger);
            if (models.isEmpty() && !legacy.isEmpty()) {
                error = QStringLiteral("删除会重新激活旧事件配置，需先处理原事件流");
                return false;
            }
        } else {
            QVariantMap next = index >= 0 ? models[index].toMap() : QVariantMap{};
            if (index < 0) {
                next["id"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
                next["trigger"] = trigger;
                next["enabled"] = true;
            }
            next["type"] = QStringLiteral("switchPage");
            QVariantMap params = next.value("parameters").toMap();
            replacePageTarget(params, target);
            next["parameters"] = params;
            next.remove("targetRef");
            next.remove("pageId");
            if (index >= 0) models[index] = next;
            else models.append(next);
        }
        item["actionModels"] = models;
    }
    if (!structured || legacyPresent) {
        if (remove) {
            legacy.remove(trigger);
        } else {
            QVariantMap next = previousLegacy;
            next["type"] = QStringLiteral("switchPage");
            replacePageTarget(next, target);
            const QVariant raw = legacy.value(trigger);
            if (raw.metaType().id() == QMetaType::QVariantList)
                legacy[trigger] = QVariantList{next};
            else
                legacy[trigger] = next;
        }
        item["actions"] = legacy;
    }
    return true;
}
} // namespace huayan::designer::pageaction
