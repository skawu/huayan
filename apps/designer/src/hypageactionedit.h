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
    return a.value("enabled", true).toBool();
}

inline QString pageId(const QVariantMap &a)
{
    const auto params = a.value("parameters").toMap();
    return params.value("pageId", a.value("pageId", a.value("targetRef"))).toString();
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

inline Selection selectItem(const QVariantList &pages, const QString &objectId)
{
    Selection result;
    if (objectId.isEmpty()) return {};
    for (int p = 0; p < pages.size(); ++p) {
        const auto page = pages[p].toMap();
        const auto items = page.value("items").toList();
        for (int i = 0; i < items.size(); ++i) {
            if (items[i].toMap().value("id").toString() != objectId) continue;
            if (result.page >= 0) return {};
            result = {p, i};
        }
    }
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
            params["pageId"] = target;
            params.remove("pageName");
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
            next["pageId"] = target;
            next.remove("targetRef");
            next.remove("pageName");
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
