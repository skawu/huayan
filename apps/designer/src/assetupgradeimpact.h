#pragma once

#include "applicationdraftediting.h"
#include <huayan/application/assets/DesignerAssetCatalog.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <QMap>
#include <QSet>
#include <algorithm>

namespace huayan::designer::assetimpact {
using namespace huayan::domain::engineering;
using huayan::application::assets::DesignerAssetCatalogSnapshot;
using huayan::application::assets::DesignerComponentCatalogItem;
using ConflictKeys = std::set<std::pair<std::string, std::string>>;

// A version-impact report is a read-only observation of one canonical revision
// and one already verified package-directory snapshot. It is not an upgrade
// command, authorization, schema acceptance or a durable second asset lock.
inline QVariantMap analyze(const ProjectDocument &doc, const DesignerAssetCatalogSnapshot &catalog,
                           const ConflictKeys &conflicts, const QString &projectId,
                           const QString &revisionId, qint64 sequence,
                           const QString &assetId, const QString &from, const QString &to)
{
    const auto qs = [](const std::string &s) { return QString::fromStdString(s); };
    QVariantMap out{{"projectId", qs(doc.metadata.id.value)}, {"revisionId", qs(doc.revision.revisionId.value)},
                    {"revisionSequence", QVariant::fromValue<qlonglong>(doc.revision.sequence)},
                    {"assetId", assetId}, {"fromVersion", from}, {"toVersion", to},
                    {"readOnly", true}, {"upgradePerformed", false}, {"source",QStringLiteral("verified-installation")},
                    {"scope",QStringLiteral("saved-canonical-revision")}};
    QVariantList affected, risks, locks;
    const auto finish = [&](const char *status) {
        out.insert("status", QString::fromLatin1(status));
        out.insert("affectedInstances", affected);
        out.insert("externalLocks", locks);
        out.insert("risks", risks);
        return out;
    };
    const auto risk = [&](const char *code, const QString &detail) {
        risks.append(QVariantMap{{"code", QString::fromLatin1(code)}, {"identity", detail}});
    };
    if (!isValidProjectDocument(doc) || !isCanonicalId(doc.revision.revisionId.value) ||
        !isCanonicalId(projectId.toStdString()) || !isCanonicalId(revisionId.toStdString()) || sequence < 0 ||
        assetId.isEmpty() || !isExactObjectVersion(from.toStdString()) || !isExactObjectVersion(to.toStdString()))
        return finish("INVALID_REQUEST");
    const auto numericVersion = [](const QString &v) {
        QStringList result;
        for (auto part : v.split('.')) { while (part.size()>1 && part.startsWith('0')) part.remove(0,1); result.append(part); }
        return result;
    };
    if (from!=to) {
        const auto a=numericVersion(from), b=numericVersion(to); int order=0;
        for (qsizetype n=0;n<a.size()&&!order;++n) order=a[n].size()==b[n].size()?QString::compare(a[n],b[n]):a[n].size()<b[n].size()?-1:1;
        if (order>=0) return finish("INVALID_REQUEST");
    }
    if (projectId != qs(doc.metadata.id.value) || revisionId != qs(doc.revision.revisionId.value) || sequence != doc.revision.sequence)
        return finish("STALE_REVISION");

    // Do not equate human-readable builtin component IDs with the UUID external
    // ReferenceSpec identity. Only a real matching external lock is reported.
    bool hasExternalLock = false;
    for (const auto &ref : doc.references) {
        if (ref.scope != ReferenceScope::External || qs(ref.targetIdentity.value) != assetId) continue;
        if (hasExternalLock || (ref.targetKind!="component" && ref.targetKind!="component-asset") || !ref.versionRequirement.isExact() || qs(ref.versionRequirement.exactVersion) != from ||
            (!ref.resolvedVersion.empty() && qs(ref.resolvedVersion) != from)) {
            risk("EXTERNAL_LOCK_CONFLICT", assetId); return finish("IDENTITY_CONFLICT");
        }
        hasExternalLock = true;
        locks.append(QVariantMap{{"targetKind", qs(ref.targetKind)}, {"targetId", assetId}, {"version", from},
                                 {"dependencyRef", qs(ref.dependencyRef)}, {"integrity", qs(ref.integrity)}});
    }
    const auto resolve = [&](const QString &version, bool &conflict) -> const DesignerComponentCatalogItem* {
        if (conflicts.contains({assetId.toStdString(), version.toStdString()})) { conflict = true; return nullptr; }
        const DesignerComponentCatalogItem* found = nullptr;
        for (const auto &c : catalog.components) {
            if (qs(c.id) != assetId || qs(c.version) != version) continue;
            if (c.contentSha256.empty() || c.verifiedDefinitionJson.empty()) continue; // no bootstrap as authority
            if (found && found->contentSha256 != c.contentSha256) { conflict = true; return nullptr; }
            found = &c;
        }
        return found;
    };
    bool conflict = false;
    const auto *oldAsset = resolve(from, conflict), *newAsset = resolve(to, conflict);
    if (conflict) { risk("CATALOG_IDENTITY_CONFLICT", assetId); return finish("IDENTITY_CONFLICT"); }
    if (!oldAsset || !newAsset) {
        risk("ASSET_VERSION_NOT_AVAILABLE", !oldAsset ? from : to); return finish("MISSING_DEPENDENCY");
    }
    for (const auto &lock : locks) {
        const auto digest=lock.toMap().value("integrity").toString();
        if (!digest.isEmpty() && digest!=QStringLiteral("sha256:")+qs(oldAsset->contentSha256)) {
            risk("EXTERNAL_LOCK_INTEGRITY_UNVERIFIED",assetId); return finish("IDENTITY_CONFLICT");
        }
    }
    out.insert("oldDefinitionSha256", qs(oldAsset->contentSha256));
    out.insert("newDefinitionSha256", qs(newAsset->contentSha256));
    QJsonObject oldDefinition, newDefinition, presentation, objects, data, definitions;
    if (!objectdraft::parseSlot(oldAsset->verifiedDefinitionJson, &oldDefinition) ||
        !objectdraft::parseSlot(newAsset->verifiedDefinitionJson, &newDefinition) ||
        !objectdraft::parseSlot(doc.content.presentation, &presentation) ||
        !objectdraft::parseSlot(doc.content.objects, &objects) ||
        !objectdraft::parseSlot(doc.content.data, &data) ||
        !objectdraft::parseSlot(doc.content.definitions, &definitions)) return finish("INVALID_DOCUMENT");
    const auto exactDefinition = [&](const QJsonObject &d,const DesignerComponentCatalogItem &record) {
        return d.value("id").toString()==qs(record.id) && d.value("version").toString()==qs(record.version) &&
            d.value("type").toString()==qs(record.type) && d.value("designerEntryUri").toString()==qs(record.designerEntryUri) &&
            d.value("runtimeEntryUri").toString()==qs(record.runtimeEntryUri);
    };
    if(!exactDefinition(oldDefinition,*oldAsset)||!exactDefinition(newDefinition,*newAsset)) return finish("IDENTITY_CONFLICT");
    const auto validArray = [](const QJsonObject &o, const QString &key) { return !o.contains(key) || o.value(key).isArray(); };
    if (!validArray(presentation,"pages") || !validArray(objects,"instances") || !validArray(data,"objectMemberConnections") ||
        !validArray(definitions,"objectTypes")) return finish("INVALID_DOCUMENT");
    using Properties=QMap<QString,QJsonObject>;
    const auto indexCategory = [&](const QJsonObject &definition,const QString &key,Properties &index) {
        if (!validArray(definition,key)) return false;
        for (const auto &v : definition.value(key).toArray()) {
            const auto row=v.toObject(); const auto id=row.value("id").toString();
            if (!v.isObject() || id.isEmpty() || index.contains(id) || !row.value("valueType").isString()) return false;
            index.insert(id,row);
        }
        return true;
    };
    Properties oldEditable,newEditable,oldBindable,newBindable;
    const auto indexDefinition = [&](const QJsonObject &d,Properties &editable,Properties &bindable) {
        if(!indexCategory(d,"editableProperties",editable)||!indexCategory(d,"bindableProperties",bindable)) return false;
        for(auto it=editable.cbegin();it!=editable.cend();++it)
            if(bindable.contains(it.key())&&bindable.value(it.key()).value("valueType")!=it.value().value("valueType")) return false;
        return true;
    };
    if(!indexDefinition(oldDefinition,oldEditable,oldBindable)||!indexDefinition(newDefinition,newEditable,newBindable)) return finish("IDENTITY_CONFLICT");
    for (const auto &pair : {std::pair{oldAsset->type,newAsset->type}, std::pair{oldAsset->designerEntryUri,newAsset->designerEntryUri},
                             std::pair{oldAsset->runtimeEntryUri,newAsset->runtimeEntryUri}})
        if (pair.first != pair.second) risk("RENDERER_CONTRACT_CHANGED", assetId);
    const auto compareCategory=[&](const Properties &oldProps,const Properties &newProps,const QString &category) {
        for(auto it=oldProps.cbegin();it!=oldProps.cend();++it) {
            const auto identity=category+":"+it.key();
            if(!newProps.contains(it.key())) risk("PROPERTY_REMOVED",identity);
            else if(newProps.value(it.key()).value("valueType")!=it.value().value("valueType")) risk("PROPERTY_TYPE_CHANGED",identity);
            else if(newProps.value(it.key())!=it.value()) risk("PROPERTY_DEFINITION_CHANGED",identity);
        }
        for(auto it=newProps.cbegin();it!=newProps.cend();++it)
            if(!oldProps.contains(it.key())) risk("PROPERTY_ADDED",category+":"+it.key());
    };
    compareCategory(oldEditable,newEditable,"editable");
    compareCategory(oldBindable,newBindable,"bindable");
    const auto compatibleType=[](const Properties &oldProps,const Properties &newProps,const QString &id) {
        return oldProps.contains(id)&&newProps.contains(id)&&oldProps.value(id).value("valueType")==newProps.value(id).value("valueType");
    };
    if (from != to && oldAsset->contentSha256 != newAsset->contentSha256) risk("DEFINITION_CHANGED",assetId);
    const auto instances=objects.value("instances").toArray(), connections=data.value("objectMemberConnections").toArray(),
               types=definitions.value("objectTypes").toArray();
    const auto unique = [](const QJsonArray &rows, const QString &id, const QString &version, int &matches) {
        QJsonObject result; matches=0;
        if(id.isEmpty()) return result;
        for (const auto &v : rows) {
            auto r=v.toObject();
            if (r.value("id").toString()==id && (version.isEmpty() || r.value("version").toString()==version)) {
                ++matches; result=r;
            }
        }
        return result;
    };
    bool missing=false, identityConflict=false, hasImpactedMembers=false;
    QSet<QString> pageIds;
    std::map<std::pair<QString,QString>,QVariantMap> ordered;
    for (const auto &pv : presentation.value("pages").toArray()) {
        const auto page=pv.toObject(); const auto pid=page.value("id").toString();
        if (!pv.isObject() || pid.isEmpty() || pageIds.contains(pid) || !validArray(page,"items")) return finish("INVALID_DOCUMENT");
        pageIds.insert(pid); QSet<QString> itemIds;
        for (const auto &iv : page.value("items").toArray()) {
            const auto item=iv.toObject(); const auto iid=item.value("id").toString();
            if (!iv.isObject() || iid.isEmpty() || itemIds.contains(iid)) return finish("INVALID_DOCUMENT");
            itemIds.insert(iid);
            if (item.value("assetId").toString()!=assetId) continue;
            // Explicit installed lock only. Historical loose asset names are not
            // proof and cannot silently become locked instances.
            const auto pin=item.value("sourceVersion").toString();
            if (pin.isEmpty() || !item.value("fromAssetCatalog").isBool() || !item.value("fromAssetCatalog").toBool() ||
                item.value("assetSource").toString()!="installed") {
                risk("UNVERIFIED_INSTANCE_LOCK",iid); identityConflict=true; continue;
            }
            if (pin!=from) continue;
            const auto itemType=item.value("type").toString();
            if (itemType!=qs(oldAsset->type) || (item.contains("componentType") && item.value("componentType").toString()!=itemType) ||
                (item.contains("designerEntryUri") && item.value("designerEntryUri").toString()!=qs(oldAsset->designerEntryUri)) ||
                (item.contains("runtimeEntryUri") && item.value("runtimeEntryUri").toString()!=qs(oldAsset->runtimeEntryUri))) {
                risk("INSTANCE_TYPE_CONFLICT",iid); identityConflict=true; continue;
            }
            QVariantList members, bindings, overrides;
            if (item.contains("properties") && !item.value("properties").isObject()) return finish("INVALID_DOCUMENT");
            const auto properties=item.value("properties").toObject();
            for (auto it=properties.constBegin();it!=properties.constEnd();++it) {
                const auto key=it.key();
                const bool known=compatibleType(oldEditable,newEditable,key);
                overrides.append(QVariantMap{{"propertyId",key},{"compatiblePropertyType",known}});
                if (!known) risk("OVERRIDE_PROPERTY_REVIEW",iid+":"+key);
            }
            if (!validArray(item,"memberPresentationRefs") || !validArray(item,"bindingModels")) return finish("INVALID_DOCUMENT");
            QSet<QString> refIds;
            for (const auto &bv : item.value("bindingModels").toArray()) {
                const auto b=bv.toObject(); const auto prop=b.value("targetProperty").toString();
                if (!bv.isObject() || prop.isEmpty()) return finish("INVALID_DOCUMENT");
                const auto compatible=compatibleType(oldBindable,newBindable,prop);
                bindings.append(QVariantMap{{"bindingId",b.value("id").toString()}, {"targetProperty",prop},
                    {"sourceRef",b.value("sourceRef").toString()}, {"compatiblePropertyType",compatible}});
                if (!compatible) risk("BINDING_PROPERTY_REVIEW",iid+":"+prop);
            }
            for (const auto &rv : item.value("memberPresentationRefs").toArray()) {
                hasImpactedMembers=true;
                const auto ref=rv.toObject(); const auto rid=ref.value("id").toString(), cid=ref.value("connectionId").toString(),
                    oid=ref.value("objectInstanceId").toString(), mid=ref.value("memberId").toString(), prop=ref.value("targetProperty").toString();
                if (!rv.isObject() || !isCanonicalId(rid.toStdString()) || !isCanonicalId(cid.toStdString()) ||
                    !isCanonicalId(oid.toStdString()) || !isCanonicalId(mid.toStdString()) || prop.isEmpty() || refIds.contains(rid)) {
                    risk("MEMBER_IDENTITY_CONFLICT",iid); identityConflict=true; continue;
                }
                refIds.insert(rid); int cm=0, om=0, tm=0, mm=0;
                const auto connection=unique(connections,cid,{},cm), object=unique(instances,oid,{},om);
                const auto typeRef=object.value("typeRef").toObject(); const auto tv=typeRef.value("version").toString();
                const auto type=unique(types,typeRef.value("id").toString(),tv,tm);
                const auto member=unique(type.value("members").toArray(),mid,{},mm);
                int pm=0;
                const auto pointId=connection.value("source").toObject().value("pointId").toString();
                unique(data.value("tags").toArray(),pointId,{},pm);
                const auto target=connection.value("target").toObject();
                const bool exact=cm==1 && om==1 && tm==1 && mm==1 && pm==1 && isCanonicalId(typeRef.value("id").toString().toStdString()) && isExactObjectVersion(tv.toStdString()) && member.value("category").toString()=="measurement" &&
                    target.value("objectInstanceId").toString()==oid && target.value("memberId").toString()==mid && target.value("typeVersion").toString()==tv;
                if (!exact) {
                    if (cm>1 || om>1 || tm>1 || mm>1 || pm>1 || (cm==1 && om==1 && (target.value("objectInstanceId").toString()!=oid || target.value("memberId").toString()!=mid || target.value("typeVersion").toString()!=tv))) {
                        risk("MEMBER_IDENTITY_CONFLICT",rid); identityConflict=true;
                    } else { risk("MEMBER_DEPENDENCY_MISSING",rid); missing=true; }
                }
                const bool compatible=compatibleType(oldBindable,newBindable,prop);
                if (!compatible) risk("MEMBER_PROPERTY_REVIEW",rid);
                members.append(QVariantMap{{"referenceId",rid},{"connectionId",cid},{"objectInstanceId",oid},{"memberId",mid},
                    {"typeId",typeRef.value("id").toString()},{"typeVersion",tv},{"targetProperty",prop},
                    {"resolved",exact},{"compatiblePropertyType",compatible}});
            }
            ordered.emplace(std::make_pair(pid,iid), QVariantMap{{"pageId",pid},{"instanceId",iid},{"sourceVersion",from},
                {"memberReferences",members},{"bindings",bindings},{"overrideProperties",overrides}});
        }
    }
    for (const auto &[key,value] : ordered) affected.append(value);
    if (identityConflict) return finish("IDENTITY_CONFLICT");
    if (missing) return finish("MISSING_DEPENDENCY");
    if (hasImpactedMembers && !applicationdraft::validApplicationGraph(doc.content)) {
        risk("APPLICATION_GRAPH_INVALID",assetId); return finish("IDENTITY_CONFLICT");
    }
    if (affected.isEmpty() && !hasExternalLock) return finish("LOCK_NOT_FOUND");
    return finish(from==to ? "NO_CHANGE" : "IMPACT_AVAILABLE");
}
} // namespace huayan::designer::assetimpact
