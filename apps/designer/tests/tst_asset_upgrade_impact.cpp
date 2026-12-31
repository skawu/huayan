// ZT-123 actual canonical ProjectDocument + verified installed catalog. All
// candidate assets/engineering records below live in disposable test directories.
#include "assetupgradeimpact.h"
#include "hydesignerassetpackagecatalog.h"
#include "projectdocumentcontroller.h"
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/engineering/AssetRepository.h>
#include "../../../services/hy-service-engineering-asset/src/AssetServiceImpl.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QFileInfo>
#include <cstdio>

namespace {
using namespace huayan::designer::assetimpact;
namespace objectdraft=huayan::designer::objectdraft;
using namespace huayan::domain::engineering;
using Repo=huayan::infrastructure::engineering::ProjectRepository;
using AssetRepo=huayan::infrastructure::engineering::AssetRepository;
int failures=0;
void check(bool ok,const char *message) { std::printf("%s: %s\n",ok?"PASS":"FAIL",message); if(!ok)++failures; }
QByteArray read(const QString& p) { QFile f(p); return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray{}; }
bool write(const QString&p,const QByteArray&b){QFile f(p);return f.open(QIODevice::WriteOnly)&&f.write(b)==b.size();}
std::string json(const QJsonObject&o){return QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString();}
QString status(const QVariantMap&r){return r.value("status").toString();}
QString sourceRoot(){return QStringLiteral(HUAYAN_SOURCE_ROOT);}
const QString metric="component.industrial.metric-card", label="component.industrial.labeled-value";
const QString originalPackage=sourceRoot()+"/assets/primitives/industrial-assets";
std::optional<DesignerAssetCatalogSnapshot> candidatePackage(const QString &root, bool conflict=false, bool categoryConflict=false)
{
    QDir().mkpath(root+"/components");QDir().mkpath(root+"/schemas/assets");
    QFile::copy(sourceRoot()+"/schemas/assets/component.schema.json",root+"/schemas/assets/component.schema.json");
    QJsonObject catalog=QJsonDocument::fromJson(read(originalPackage+"/catalog.json")).object();
    QJsonArray resources,components;
    for(const auto &name:{QStringLiteral("metric-card"),QStringLiteral("labeled-value")}) {
        const auto relative="components/component.industrial-"+name+".json";
        auto definition=QJsonDocument::fromJson(read(originalPackage+"/"+relative)).object();
        definition.insert("version","0.1.1");
        if(name=="metric-card") {
            auto props=definition.value("bindableProperties").toArray(); auto property=props.at(0).toObject();
            property.insert("valueType","string"); props[0]=property;
            // Same property ID/type moves from editable to bindable; it no
            // longer authorizes an existing saved editable override.
            auto editable=definition.value("editableProperties").toArray();const auto title=editable.at(0).toObject();editable.removeAt(0);props.append(title);
            if(categoryConflict){auto invalid=property;invalid.insert("valueType","double");editable.append(invalid);}
            definition.insert("editableProperties",editable);definition.insert("bindableProperties",props);
        }
        if(conflict)definition.insert("description","different candidate content");
        const auto raw=QJsonDocument(definition).toJson(QJsonDocument::Compact);
        if(!write(root+"/"+relative,raw))return std::nullopt;
        components.append(relative);
        resources.append(QJsonObject{{"path",relative},{"kind","component"},{"bytes",double(raw.size())},
            {"sha256",QString::fromLatin1(QCryptographicHash::hash(raw,QCryptographicHash::Sha256).toHex())}});
    }
    catalog.insert("version","0.1.1");catalog.insert("components",components);catalog.insert("resources",resources);
    catalog.insert("kits",QJsonArray{});catalog.insert("templates",QJsonArray{});
    if(!write(root+"/catalog.json",QJsonDocument(catalog).toJson()))return std::nullopt;
    return huayan::designer::assets::makeDesignerAssetCatalogSnapshotFromPackage(root);
}
}
int main(int argc,char**argv)
{
    QCoreApplication app(argc,argv);
    // Child is launched from an isolated executable/install root. Thus the
    // public production method discovers actual verified package directories,
    // never a mocked or caller-injected catalog.
    if(app.arguments().size()==6 && app.arguments().at(1)=="--installed-probe") {
        const auto args=app.arguments(); ProjectDocumentController controller;
        const auto before=read(args.at(2));
        const auto report=controller.analyzeAssetUpgradeImpact(args.at(2),args.at(3),args.at(4),args.at(5).toLongLong(),metric,"0.1.0","0.1.1");
        check(status(report)=="IMPACT_AVAILABLE"&&report.value("affectedInstances").toList().size()==2&&read(args.at(2))==before&&!controller.hasEditingSession(),"actual installed Controller positive impact reads same canonical source only");
        return failures?1:0;
    }
    QTemporaryDir temp;
    if(!temp.isValid())return 1;
    qputenv("HUAYAN_HOME_DIR",temp.path().toUtf8());
    const auto source=sourceRoot()+"/examples/projects/dual-pump-monitoring-canonical.hy";
    const auto originalBytes=read(source);
    auto doc=Repo::readDocumentFromPath(std::filesystem::path(source.toStdU16String()));
    auto old=huayan::designer::assets::makeDesignerAssetCatalogSnapshotFromPackage(originalPackage);
    auto newer=candidatePackage(temp.filePath("candidate"));
    auto contradictory=candidatePackage(temp.filePath("conflict"),true);
    auto categoryConflict=candidatePackage(temp.filePath("category-conflict"),false,true);
    check(doc&&old&&newer&&contradictory&&categoryConflict&&newer->components.size()==2,"actual canonical reader and two verified candidate asset definitions");
    if(!doc||!old||!newer||!contradictory||!categoryConflict)return 1;
    // The product sample includes explicit member references and instance overrides,
    // but historical loose catalog references are not locked. Pin only the two
    // test asset types in a disposable canonical copy, never change the sample.
    QJsonObject pres;objectdraft::parseSlot(doc->content.presentation,&pres);
    auto pages=pres.value("pages").toArray();auto page=pages.at(0).toObject();auto items=page.value("items").toArray();
    for(qsizetype i=0;i<items.size();++i){auto item=items.at(i).toObject();const auto id=item.value("assetId").toString();
        if(id==metric||id==label){
            const auto c=std::find_if(old->components.begin(),old->components.end(),[&](const auto&v){return QString::fromStdString(v.id)==id;});
            if(c==old->components.end())return 1;
            item.insert("fromAssetCatalog",true);item.insert("assetSource","installed");item.insert("sourceVersion","0.1.0");
            item.insert("componentType",QString::fromStdString(c->type));item.insert("designerEntryUri",QString::fromStdString(c->designerEntryUri));item.insert("runtimeEntryUri",QString::fromStdString(c->runtimeEntryUri));items[i]=item;
        }}
    page.insert("items",items);pages[0]=page;pres.insert("pages",pages);doc->content.presentation=json(pres);
    const auto path=temp.filePath("locked.hy");
    check(Repo::commitDocumentToPath(*doc,std::filesystem::path(path.toStdU16String()))==huayan::application::engineering::ProjectWriteOutcome::Committed,"real temporary canonical baseline committed by existing authority");
    doc=Repo::readDocumentFromPath(std::filesystem::path(path.toStdU16String()));if(!doc)return 1;
    const auto before=read(path);const auto baseline=Repo::serializeProject(*doc);
    DesignerAssetCatalogSnapshot verified=*old;
    verified.components.insert(verified.components.end(),newer->components.begin(),newer->components.end());
    const auto pid=QString::fromStdString(doc->metadata.id.value),rid=QString::fromStdString(doc->revision.revisionId.value);
    const qint64 rev=doc->revision.sequence;
    const auto run=[&](const QString&id,const QString&v,const DesignerAssetCatalogSnapshot&catalog){
        return analyze(*doc,catalog,{},pid,rid,rev,id,"0.1.0",v);
    };
    const auto result=run(metric,"0.1.1",verified);const auto impacted=result.value("affectedInstances").toList();
    check(status(result)=="IMPACT_AVAILABLE"&&impacted.size()==2&&result.value("source")=="verified-installation","exact lock upgrade reports two affected metric instances, not other asset classes");
    bool stable=false, propertyRisk=false;
    for(const auto &v:impacted){const auto row=v.toMap();if(row.value("instanceId")!="metric-pressure")continue;
        const auto members=row.value("memberReferences").toList();if(members.size()!=1)continue;const auto m=members.at(0).toMap();
        stable=m.value("objectInstanceId")=="4e855ceb-9031-4928-8ddb-009d6b63a4f1" && m.value("memberId")=="718e7f11-a1c5-4740-a750-29c9441d2fcd" &&
            m.value("connectionId")=="2862404e-d6a6-4e08-aef2-8dfa669ec929" && m.value("typeVersion")=="1.0.0" && m.value("resolved").toBool();
        propertyRisk=!m.value("compatiblePropertyType").toBool();}
    check(stable&&propertyRisk,"real stable member, instance, connection and version retained; changed property type risk visible");
    bool titleOverrideRejected=false, editableRemoved=false, bindableAdded=false;
    for(const auto &v:impacted)for(const auto &r:v.toMap().value("overrideProperties").toList()){
        const auto p=r.toMap();if(p.value("propertyId")=="title"&&!p.value("compatiblePropertyType").toBool())titleOverrideRejected=true;}
    for(const auto &v:result.value("risks").toList()){
        const auto r=v.toMap();editableRemoved|=r.value("code")=="PROPERTY_REMOVED"&&r.value("identity")=="editable:title";
        bindableAdded|=r.value("code")=="PROPERTY_ADDED"&&r.value("identity")=="bindable:title";}
    check(titleOverrideRejected&&editableRemoved&&bindableAdded,"same ID/type moved to bindable cannot authorize saved editable override; category delta visible");
    DesignerAssetCatalogSnapshot categoryBad=*old;categoryBad.components.insert(categoryBad.components.end(),categoryConflict->components.begin(),categoryConflict->components.end());
    check(status(run(metric,"0.1.1",categoryBad))=="IDENTITY_CONFLICT","same ID across editable and bindable with conflicting types rejected");
    const auto other=run(label,"0.1.1",verified);
    check(status(other)=="IMPACT_AVAILABLE"&&other.value("affectedInstances").toList().size()==2,"second real asset type independently identified");
    check(run(metric,"0.1.1",verified)==result,"repeated analysis returns deterministic same report");
    check(status(run(metric,"0.1.0",verified))=="NO_CHANGE","same exact version no change");
    check(status(run(metric,"0.1.2",verified))=="MISSING_DEPENDENCY","unavailable proposed version does not choose latest");
    check(status(run(metric,"0.0.9",verified))=="INVALID_REQUEST","downgrade is not an upgrade request");
    check(status(analyze(*doc,verified,{},pid,rid,rev-1,metric,"0.1.0","0.1.1"))=="STALE_REVISION","stale revision refused without mutation");
    auto conflictCatalog=verified;conflictCatalog.components.insert(conflictCatalog.components.end(),contradictory->components.begin(),contradictory->components.end());
    check(status(run(metric,"0.1.1",conflictCatalog))=="IDENTITY_CONFLICT","two verified same id/version distinct content rejected");
    auto missing=*doc;QJsonObject data;objectdraft::parseSlot(missing.content.data,&data);data.insert("objectMemberConnections",QJsonArray{});missing.content.data=json(data);
    check(status(analyze(missing,verified,{},pid,rid,rev,metric,"0.1.0","0.1.1"))=="MISSING_DEPENDENCY","missing actual member connection refused");
    ProjectDocumentController controller;
    const auto sessionBefore=controller.editingDocument();const auto sessionRev=controller.editingRevision();
    check(status(controller.analyzeAssetUpgradeImpact(path,pid,rid,rev-1,metric,"0.1.0","0.1.1"))=="STALE_REVISION" &&
        controller.editingDocument()==sessionBefore&&controller.editingRevision()==sessionRev,"actual Controller read-only path checks canonical revision without touching editing authority");
    check(read(path)==before&&read(source)==originalBytes&&Repo::serializeProject(*doc)==baseline,"all positive/negative reports preserve real canonical bytes, parameter overrides and relations");
    const auto stage=temp.filePath("probe-install");QDir().mkpath(stage+"/bin");QDir().mkpath(stage+"/assets/primitives");QDir().mkpath(stage+"/schemas/assets");
    const auto exe=QCoreApplication::applicationFilePath();const auto copied=stage+"/bin/"+QFileInfo(exe).fileName();
    bool staged=QFile::copy(exe,copied)&&QFile::setPermissions(copied,QFile::permissions(exe));
    try {
        const auto copyTree=[](const QString &a,const QString &b) {std::filesystem::copy(std::filesystem::path(a.toStdU16String()),std::filesystem::path(b.toStdU16String()),std::filesystem::copy_options::recursive);};
        copyTree(originalPackage,stage+"/assets/primitives/old");copyTree(temp.filePath("candidate"),stage+"/assets/primitives/new");
        for(const auto &schema:{QStringLiteral("component"),QStringLiteral("kit"),QStringLiteral("template")})
            staged=QFile::copy(sourceRoot()+"/schemas/assets/"+schema+".schema.json",stage+"/schemas/assets/"+schema+".schema.json")&&staged;
    }catch(const std::exception&){staged=false;}
    QProcess probe;auto env=QProcessEnvironment::systemEnvironment();env.insert("PATH",QFileInfo(exe).absolutePath()+QDir::listSeparator()+env.value("PATH"));probe.setProcessEnvironment(env);
    if(staged){probe.start(copied,{"--installed-probe",path,pid,rid,QString::number(rev)});const bool ended=probe.waitForFinished(15000);const auto output=probe.readAllStandardOutput()+probe.readAllStandardError();std::printf("%s",output.constData());
        check(ended&&probe.exitStatus()==QProcess::NormalExit&&probe.exitCode()==0,"production Controller positive path via isolated actual installation catalog");}
    else check(false,"isolated installation fixture staged");
    // AC04: actual legal record lifecycle. Historical draft -> updated draft ->
    // released current. No new draft after release, no invented historical state.
    auto store=std::make_unique<AssetRepo>(std::filesystem::path(temp.filePath("repo").toStdU16String()));auto *records=store.get();
    huayan::service::engineeringasset::AssetServiceImpl service(std::move(store));
    const auto draft=service.createAsset("test reviewed asset","component-asset","{\"value\":1}","test");
    const auto updated=service.updateAsset(draft.assetId,draft.assetVersion,"{\"value\":2}","test","legal draft edit");
    const auto released=service.releaseAsset(updated.assetId,updated.assetVersion,"test");
    const auto oldPath=temp.filePath("repo/assets/"+QString::fromStdString(draft.assetId)+"/versions/"+QString::fromStdString(draft.assetVersion)+".json");
    const auto newPath=temp.filePath("repo/assets/"+QString::fromStdString(released.assetId)+"/versions/"+QString::fromStdString(released.assetVersion)+".json");
    const auto oldBytes=read(oldPath),newBytes=read(newPath);
    const auto record=records->inspectAssetVersions(draft.assetId,draft.assetVersion,released.assetVersion);
    check(record.status=="IMPACT_AVAILABLE"&&record.oldRecord&&record.proposedRecord&&record.oldRecord->status=="draft"&&record.proposedRecord->status=="released"&&record.payloadChanged,"real historical draft and released version records differ without pretending both are installed");
    check(records->inspectAssetVersions(draft.assetId,released.assetVersion,released.assetVersion).status=="NO_CHANGE","exact same record no change");
    check(records->inspectAssetVersions(draft.assetId,released.assetVersion,draft.assetVersion).status=="INVALID_REQUEST","reverse historical version is not a legal upgrade proposal");
    check(records->inspectAssetVersions(draft.assetId,draft.assetVersion,"9.0.0").status=="MISSING_DEPENDENCY","missing exact history does not use current record");
    check(records->inspectAssetVersions("../escape",draft.assetVersion,released.assetVersion).status=="INVALID_REQUEST","invalid repository identity rejected before read");
    bool denied=false;try{service.updateAsset(released.assetId,released.assetVersion,"{}","test","not allowed");}catch(const std::exception&){denied=true;}
    check(denied&&read(oldPath)==oldBytes&&read(newPath)==newBytes,"released asset cannot create new draft; read-only record analysis leaves history unchanged");
    // A deliberately incomplete draft record exercises the read-only closure;
    // it is not published or represented as physical package evidence.
    EngineeringAsset incomplete;incomplete.assetId="fixture-missing";incomplete.assetName="missing";incomplete.assetType="component-asset";incomplete.assetVersion="1.0.0";
    incomplete.dependencies.push_back({"asset","unknown","1.0.0",true});const auto incompleteCreated=records->createAsset(incomplete);
    check(records->inspectAssetVersions(incompleteCreated.assetId,"1.0.0","1.0.0").status=="MISSING_DEPENDENCY","missing pinned record dependency rejected even on no-change request");
    return failures?1:0;
}
