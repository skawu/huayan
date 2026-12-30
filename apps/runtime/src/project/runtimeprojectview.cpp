#include "runtimeprojectview.h"

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QVariant>

namespace huayan::runtime {

namespace {

constexpr const char* kViewAuthority =
    "derived-view:huayan::domain::engineering::ProjectDocument";

/// canonical slot 的 opaque JSON 文本 → Qt 值域（视图投影；不改写、不重编码）。
/// 空文本 / 非对象 / 非法 JSON ⇒ 不产生任何键（不猜测、不回落 legacy）。
void mergeSlot(QVariantMap& view, const std::string& slotJson,
               std::initializer_list<const char*> keys)
{
    if (slotJson.empty()) {
        return;
    }
    const QByteArray raw(slotJson.data(), static_cast<int>(slotJson.size()));
    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject()) {
        return;
    }
    const QJsonObject obj = doc.object();
    for (const char* key : keys) {
        const auto it = obj.constFind(QString::fromUtf8(key));
        if (it != obj.constEnd()) {
            view.insert(QString::fromUtf8(key), it->toVariant());
        }
    }
}

// This is a read-only, page-local view of the EXISTING Designer persistence
// contract (source item.connections). It is not data-source connectivity or
// an execution/control graph. Never manufacture absent endpoints or media.
bool validIdentity(const QJsonValue& value)
{
    return value.isString() && !value.toString().trimmed().isEmpty()
        && !value.toString().contains(QChar(u'\0'));
}

QVariantList processTopology(const QJsonArray& pages)
{
    QVariantList result;
    QHash<QString, int> pageCounts;
    for (const auto& value : pages) {
        const auto id = value.toObject().value(QStringLiteral("id"));
        if (validIdentity(id)) ++pageCounts[id.toString()];
    }
    const QSet<QString> ports{QStringLiteral("in"), QStringLiteral("out"),
        QStringLiteral("left"), QStringLiteral("right"), QStringLiteral("top"),
        QStringLiteral("bottom")};
    const QSet<QString> media{QStringLiteral("water"), QStringLiteral("air"),
        QStringLiteral("oil")};

    for (const auto& pageValue : pages) {
        const auto page = pageValue.toObject();
        const auto pageId = page.value(QStringLiteral("id"));
        const auto items = page.value(QStringLiteral("items")).toArray();
        QHash<QString, int> itemCounts;
        for (const auto& value : items) {
            const auto id = value.toObject().value(QStringLiteral("id"));
            if (validIdentity(id)) ++itemCounts[id.toString()];
        }
        QSet<QString> connectionIds;
        QVariantList edges, diagnostics;
        int declaredCount = 0;
        auto reject = [&](const QString& code, const QString& owner, const QString& edge) {
            diagnostics.append(QVariantMap{{QStringLiteral("code"), code},
                {QStringLiteral("ownerId"), owner}, {QStringLiteral("connectionId"), edge}});
        };
        for (const auto& itemValue : items) {
            const auto item = itemValue.toObject();
            if (!item.contains(QStringLiteral("connections"))) continue;
            const auto connections = item.value(QStringLiteral("connections"));
            const auto ownerValue = item.value(QStringLiteral("id"));
            const QString owner = ownerValue.toString();
            if (!connections.isArray()) {
                ++declaredCount;
                reject(QStringLiteral("CONNECTIONS_NOT_ARRAY"), owner, {});
                continue;
            }
            for (const auto& connectionValue : connections.toArray()) {
                ++declaredCount;
                const auto edge = connectionValue.toObject();
                const auto id = edge.value(QStringLiteral("id"));
                const auto from = edge.value(QStringLiteral("fromId"));
                const auto to = edge.value(QStringLiteral("toId"));
                const auto fromPort = edge.value(QStringLiteral("fromPort"));
                const auto toPort = edge.value(QStringLiteral("toPort"));
                const auto medium = edge.value(QStringLiteral("medium"));
                const auto kind = edge.value(QStringLiteral("kind"));
                auto invalid = [&](const QString& code) { reject(code, owner, id.toString()); };
                if (!connectionValue.isObject() || !validIdentity(id)) {
                    invalid(QStringLiteral("CONNECTION_ID_INVALID")); continue;
                }
                if (connectionIds.contains(id.toString())) {
                    invalid(QStringLiteral("CONNECTION_ID_DUPLICATE")); continue;
                }
                connectionIds.insert(id.toString());
                if (!validIdentity(ownerValue) || !validIdentity(from) || !validIdentity(to)
                    || from.toString() != owner || from == to
                    || itemCounts.value(from.toString()) != 1 || itemCounts.value(to.toString()) != 1) {
                    invalid(QStringLiteral("CONNECTION_ENDPOINT_INVALID")); continue;
                }
                if (!kind.isString() || kind.toString() != QStringLiteral("process")) {
                    invalid(QStringLiteral("CONNECTION_KIND_UNSUPPORTED")); continue;
                }
                if (!fromPort.isString() || !toPort.isString()
                    || !ports.contains(fromPort.toString()) || !ports.contains(toPort.toString())) {
                    invalid(QStringLiteral("CONNECTION_PORT_UNSUPPORTED")); continue;
                }
                if (!medium.isString() || !media.contains(medium.toString())) {
                    invalid(QStringLiteral("CONNECTION_MEDIUM_UNSUPPORTED")); continue;
                }
                // Retain the exact supported fields; other project data is not
                // normalized or rewritten. A rejected page is all-or-nothing.
                edges.append(QVariantMap{{QStringLiteral("id"), id.toString()},
                    {QStringLiteral("fromId"), from.toString()},
                    {QStringLiteral("toId"), to.toString()},
                    {QStringLiteral("fromPort"), fromPort.toString()},
                    {QStringLiteral("toPort"), toPort.toString()},
                    {QStringLiteral("medium"), medium.toString()},
                    {QStringLiteral("kind"), kind.toString()}});
            }
        }
        if (declaredCount == 0) continue;
        if (!validIdentity(pageId) || pageCounts.value(pageId.toString()) != 1)
            reject(QStringLiteral("CONNECTION_PAGE_ID_INVALID"), {}, {});
        if (!diagnostics.isEmpty()) edges.clear();
        result.append(QVariantMap{{QStringLiteral("pageId"), pageId.toString()},
            {QStringLiteral("declaredCount"), declaredCount},
            {QStringLiteral("edges"), edges}, {QStringLiteral("diagnostics"), diagnostics}});
    }
    return result;
}

}  // namespace

const char* runtimeProjectViewAuthorityToken() noexcept
{
    return kViewAuthority;
}

QVariantMap runtimeProjectView(const huayan::domain::engineering::ProjectDocument& doc)
{
    QVariantMap view;
    view.insert(QStringLiteral("schemaVersion"),
                QString::fromStdString(doc.schemaVersion));
    view.insert(QStringLiteral("projectId"),
                QString::fromStdString(doc.metadata.id.value));
    view.insert(QStringLiteral("name"),
                QString::fromStdString(doc.metadata.name));
    view.insert(QStringLiteral("description"),
                QString::fromStdString(doc.metadata.description));
    view.insert(QStringLiteral("viewAuthority"),
                QString::fromUtf8(kViewAuthority));

    mergeSlot(view, doc.content.presentation,
              {"entryPageId", "designResolution", "pages", "theme"});
    const auto topology = processTopology(
        QJsonValue::fromVariant(view.value(QStringLiteral("pages"))).toArray());
    if (!topology.isEmpty()) view.insert(QStringLiteral("processTopology"), topology);
    mergeSlot(view, doc.content.data, {"tags", "dataSources"});
    // `trendConfig` 为 canonical 落点；`trendConfigs` 仅作历史别名兼容读取（只读视图）。
    mergeSlot(view, doc.content.monitoring, {"alarmRules", "trendConfig", "trendConfigs"});
    return view;
}

}  // namespace huayan::runtime
