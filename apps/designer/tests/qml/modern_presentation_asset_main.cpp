// #104 recovered asset qualification: actual canonical Controller, shared
// Designer renderer and production RuntimeScene; no legacy shell, no publishing.
#include "engineering_helpers.h"
#include "hydesignerappearance.h"
#include "core/metadata/componentmetadata.h"
#include "core/widgets/widgetfactory.h"
#include "core/widgets/widgetmetaregistry.h"
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickStyle>
#include <QQmlComponent>
#include <QSignalSpy>
#include <QImage>
#include <QSettings>
#include <memory>

namespace {
bool check(bool ok,const char* msg){eng::check(ok,msg);return ok;}
QQuickItem* findItem(QQuickItem* root,const QString& name) {
    if (!root) return nullptr;
    if (root->objectName()==name && root->isVisible()) return root;
    for(auto* child:root->childItems()) if(auto* hit=findItem(child,name)) return hit;
    return nullptr;
}
QQuickItem* findAny(QQuickItem* root,const QString& name) {
    if (!root) return nullptr;
    if (root->objectName()==name) return root;
    for(auto* child:root->childItems()) if(auto* hit=findAny(child,name)) return hit;
    return nullptr;
}
QQuickItem* authoredBody(QQuickItem* root,const QString& id) {
    auto* card=findAny(root,"canvasWidget_"+id);
    auto* host=findAny(card,"industrialComponentHost");
    if(!host||!host->property("ready").toBool())return nullptr;
    for(auto* child:host->childItems())if(auto* item=child->property("item").value<QQuickItem*>())return item;
    return nullptr;
}
QImage captureBody(QQuickItem* item) {
    if(!item) return {};
    auto result=item->grabToImage(); if(!result) return {};
    if(result->image().isNull()) {
        QSignalSpy ready(result.data(),&QQuickItemGrabResult::ready);
        if(!ready.wait(2000)&&result->image().isNull()) return {};
    }
    return result->image();
}
QVariantMap definition(ProjectDocumentController& c,const QString& id){
    QVariantMap result; int matches=0;
    for (const auto& v:c.assetCatalog().value("components").toList()) if(v.toMap().value("id")==id){result=v.toMap();++matches;}
    return matches==1 ? result : QVariantMap{};
}
QVariantMap graphic(const QVariantMap& d,const QString& id,int x,int y,const QVariantMap& props,
                    const QVariantList& bindings={}){
    return {{"id",id},{"type",d.value("type")},{"componentType",d.value("type")},{"assetId",d.value("id")},
        {"sourceVersion",d.value("version")},{"assetSource","installed"},{"fromAssetCatalog",true},{"inherit",false},
        {"designerEntryUri",d.value("designerEntryUri")},{"runtimeEntryUri",d.value("runtimeEntryUri")},
        {"x",x},{"y",y},{"width",d.value("defaultWidth")},{"height",d.value("defaultHeight")},
        {"properties",props},{"bindingModels",bindings},{"bindings",QVariantList{}}};
}
QVariantMap binding(const QString& id,const QString& tag,const QString& target,const QString& type){
    return {{"id",id},{"enabled",true},{"sourceType","tag"},{"sourceRef",tag},{"sourcePath","value"},
        {"targetProperty",target},{"transformExpression",QString{}},{"options",QVariantMap{{"valueType",type}}}};
}
QVariantMap itemById(const ProjectDocumentController& c,const QString& id){return c.editingItem(id);}
bool call1(QObject* o,const char* name,const QVariant& arg) {
    QVariant ret;
    return QMetaObject::invokeMethod(o,name,Q_RETURN_ARG(QVariant,ret),Q_ARG(QVariant,arg)) && ret.toBool();
}
}
int main(int argc,char** argv) {
    QQuickStyle::setStyle(QStringLiteral("Basic")); QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc,argv); app.setOrganizationName(QStringLiteral("Huayan104")); app.setApplicationName(QStringLiteral("Asset qualification"));
    QTemporaryDir dir; if(!dir.isValid())return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat); QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
    ComponentMetadataRegistry::loadBuiltinAssetCatalog(); WidgetMetaRegistry::loadBuiltinAssetCatalog(); WidgetFactory factory;
    ProjectDocumentController controller; HyDesignerAppearance appearance(app); appearance.setDesired("Light");
    const QString oldMetricId="component.industrial.metric-card",oldStateId="component.industrial.status-light";
    const QString metricAsset="component.industrial.metric-readout",badgeAsset="component.industrial.state-badge";
    const auto oldMetricDef=definition(controller,oldMetricId),oldStateDef=definition(controller,oldStateId);
    const auto metricDef=definition(controller,metricAsset),badgeDef=definition(controller,badgeAsset);
    if(!check(!oldMetricDef.isEmpty()&&!oldStateDef.isEmpty()&&!metricDef.isEmpty()&&!badgeDef.isEmpty()
              &&metricDef.value("type")=="IndustrialMetricReadout"&&badgeDef.value("type")=="IndustrialStateBadge"
              &&metricDef.value("version")=="0.1.0"&&badgeDef.value("version")=="0.1.0",
              "actual installed asset catalog resolves unique old and new types"))return 1;
    check(factory.componentMetadata("IndustrialMetricReadout").value("runtimeEntry")=="apps/common/qml/components/display/HyIndustrialMetricReadout.qml"
        &&factory.componentMetadata("IndustrialStateBadge").value("runtimeEntry")=="apps/common/qml/components/status/HyIndustrialStateBadge.qml",
        "actual Runtime registry resolves immutable bundled new definitions");
    const auto project=controller.createProject("104 asset qualification","","designer");
    const auto pid=project.value("projectId").toString(); const QString pageId="page-104";
    const QString oldMetric="old-metric",oldState="old-state",metricId="metric-new",badgeId="badge-new";
    auto old1=graphic(oldMetricDef,oldMetric,50,50,{{"title","old metric"},{"unit","m/s"},{"value",7.1}});
    old1.insert("unknownExtension104",QVariantMap{{"opaque","preserve"}});
    const auto old2=graphic(oldStateDef,oldState,50,220,{{"label","old status"},{"state","unknown"}});
    const QVariantMap page{{"id",pageId},{"title","104"},{"width",1280},{"height",720},
                          {"background",QVariantMap{{"color","#0b1220"}}},{"items",QVariantList{old1,old2}}};
    const QVariantMap seed{{"project",QVariantMap{{"projectId",pid},{"name","104 asset qualification"},{"status","Draft"},
                                                                 {"entryPageId",pageId},{"pages",QVariantList{page}}}}};
    if(!check(!pid.isEmpty()&&controller.beginEditing(seed),"real Controller begins authored old same-page project"))return 1;
    const auto path=dir.filePath("104-assets.hy");
    if(!check(controller.saveEditingProject(path),"real canonical old baseline save"))return 1;
    if(!check(controller.beginEditing(controller.loadProject(path)),"real old canonical baseline reopen"))return 1;
    const auto beforeOld1=itemById(controller,oldMetric),beforeOld2=itemById(controller,oldState);
    if(!check(controller.addEditingTagDraft("zt104.speed","double","m/s","isolated readout",controller.editingRevision()).value("id").isValid()
            &&controller.addEditingTagDraft("zt104.state","string","","isolated state",controller.editingRevision()).value("id").isValid(),
            "actual legal engineering Tag identities created, no field connection"))return 1;
    const auto metric=graphic(metricDef,metricId,380,50,{{"title","速度"},{"unit","m/s"},{"appearancePalette","graphite"},{"value",-12.3}},
                              {binding("binding-104-metric","zt104.speed","value","double")});
    const auto badge=graphic(badgeDef,badgeId,380,220,{{"label","设备状态"},{"appearancePalette","high-contrast"},{"state","alarm"},{"showLabel",true}},
                             {binding("binding-104-state","zt104.state","state","string")});
    const int rev=controller.editingRevision();
    const auto receipt=controller.commitEditingCanvasItems(pageId,{QVariantMap{{"id",oldMetric}},QVariantMap{{"id",oldState}},metric,badge},rev);
    if(!check(!receipt.isEmpty()&&controller.editingRevision()==rev+1,"actual Controller adds new assets in one explicit page commit"))return 1;
    if(!check(controller.saveEditingProject(path)&&controller.beginEditing(controller.loadProject(path)),"same actual project saved and reopened"))return 1;
    const auto newMetric=itemById(controller,metricId),newBadge=itemById(controller,badgeId);
    check(itemById(controller,oldMetric)==beforeOld1&&itemById(controller,oldState)==beforeOld2,
        "both old persisted assets, unknown extension and authored facts entirely preserved");
    check(newMetric.value("sourceVersion")=="0.1.0"&&newBadge.value("sourceVersion")=="0.1.0"
        &&newMetric.value("properties").toMap().value("appearancePalette")=="graphite"
        &&newBadge.value("properties").toMap().value("appearancePalette")=="high-contrast"
        &&newMetric.value("bindingModels").toList().size()==1&&newBadge.value("bindingModels").toList().size()==1,
        "new locked asset identity palettes and direct bindingModels survive save/reopen");
    // Real shared canvas renderer only. No old shell/navigation or old UI tests.
    QQmlEngine design;design.addImportPath("qrc:/");
    design.rootContext()->setContextProperty("projectDocumentController",&controller);
    design.rootContext()->setContextProperty("designerAppearance",&appearance);
    design.rootContext()->setContextProperty("widgetFactory",&factory);
    QQmlComponent harness(&design);
    harness.setData(R"QML(import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/designer/qml/components" as Components
import "qrc:/apps/common/qml/components/presentation/HyModernPresentation.js" as Policy
Item {
    property var actualProject: projectDocumentController.editingDocument.project
    property var currentLock: Policy.legacySessionLock(actualProject, projectDocumentController.editingSessionGeneration, null)
    property bool guardProof: currentLock.locked && Policy.legacySessionLock({pages:[]},projectDocumentController.editingSessionGeneration,currentLock.generation).locked
        && !Policy.legacySessionLock({pages:[]},projectDocumentController.editingSessionGeneration+1,currentLock.generation).locked
    property alias canvas: surface
    property int diagnosticWrites: 0
    Connections { target: diagnosticSurface; function onAssetResolutionDiagnosticsChanged() { diagnosticWrites++ } }
    function modernDiagnosticProof(item) {
        const good = Object.assign({}, item, {id:"diagnostic-only-probe"})
        const invalid = Object.assign({}, good, {sourceVersion:"99.0.0"})
        const good1 = diagnosticSurface.resolveAssetInstance(good)
        const first = diagnosticWrites
        const good2 = diagnosticSurface.resolveAssetInstance(good)
        if (!good1.designer || good1.designer !== good2.designer || diagnosticWrites !== first) return false
        const bad1 = diagnosticSurface.resolveAssetInstance(invalid)
        const second = diagnosticWrites
        const bad2 = diagnosticSurface.resolveAssetInstance(invalid)
        if (bad1.designer || !bad1.error || bad1.error !== bad2.error || diagnosticWrites !== second) return false
        const validAgain = diagnosticSurface.resolveAssetInstance(good)
        const third = diagnosticWrites
        return !!validAgain.designer && third === second+1 && !!diagnosticSurface.resolveAssetInstance(good).designer && diagnosticWrites === third
    }
    Component.onCompleted: HyTheme.attachAppearance(designerAppearance)
    Components.HyCanvasPanel { id: diagnosticSurface; visible:false; enabled:false; hasProject:false }
    Components.HyCanvasPanel { id: surface; objectName: "renderer-only"; anchors.fill: parent; enabled: false; toolboxOpen: false; hasProject: true; simulationPreviewEnabled: true }
})QML",QUrl("qrc:/tests/ModernAssetRendererQualification.qml"));
    std::unique_ptr<QObject> object(harness.create()); auto* view=qobject_cast<QQuickItem*>(object.get());
    if(!check(view!=nullptr,"actual Designer canvas renderer-only harness loads")){std::printf("%s\n",qPrintable(harness.errorString()));return 1;}
    check(view->property("guardProof").toBool(),"shared legacy-session lock sees actual Controller modern page, remains locked after removal, and releases on new session");
    auto* canvas=findAny(view,"renderer-only"); if(!canvas)return 1;
    canvas->setProperty("projectId",pid); canvas->setProperty("projectSourcePath",path);
    canvas->setProperty("currentPageWidth",1280);canvas->setProperty("currentPageHeight",720);
    QQuickWindow designWindow; designWindow.resize(1440,900);view->setParentItem(designWindow.contentItem());view->setWidth(1440);view->setHeight(900);designWindow.show();
    if(!check(call1(canvas,"adoptEditingPages",0),"actual shared renderer adopts authority page"))return 1;
    QTest::qWait(250);
    auto* dcMetric=findItem(view,"industrialMetricReadout"), *dcBadge=findItem(view,"industrialStateBadge");
    auto* oldVisual=authoredBody(view,oldMetric), *oldStateVisual=authoredBody(view,oldState);
    if(!check(dcMetric&&dcBadge&&oldVisual&&oldStateVisual&&authoredBody(view,metricId)&&authoredBody(view,badgeId)&&dcMetric->property("designPreview").toBool()&&dcBadge->property("designPreview").toBool(),
            "actual new and old renderers coexist and design preview qualified"))return 1;
    check(dcMetric->property("displayedValue")=="-12.3"&&dcMetric->property("statusText").toString().contains(QStringLiteral("非现场"))
        &&dcBadge->property("statusText").toString().contains(QStringLiteral("设计 · 告警"))&&dcBadge->property("stateGlyph")=="!",
        "authored design value and state distinct from observation");
    const auto oldImage=captureBody(oldVisual), oldStateImage=captureBody(oldStateVisual), mImage=captureBody(dcMetric), bImage=captureBody(dcBadge);
    const auto beforeTheme=controller.editingDocument(); appearance.setDesired("Dark"); QTest::qWait(200);
    check(!oldImage.isNull()&&captureBody(authoredBody(view,oldMetric))==oldImage,"desktop theme preserves authored old metric body pixels");
    check(!oldStateImage.isNull()&&captureBody(authoredBody(view,oldState))==oldStateImage,"desktop theme preserves authored old state body pixels");
    check(!mImage.isNull()&&captureBody(findItem(view,"industrialMetricReadout"))==mImage,"desktop theme preserves authored new metric body pixels");
    check(!bImage.isNull()&&captureBody(findItem(view,"industrialStateBadge"))==bImage,"desktop theme preserves authored new badge body pixels");
    check(controller.editingDocument()==beforeTheme,"desktop theme leaves actual canonical facts unchanged");
    check(call1(view,"modernDiagnosticProof",newMetric)&&controller.editingDocument()==beforeTheme,
          "actual modern locked identity valid and wrong-version resolution deterministic, duplicate diagnostic facts never rewritten");
    const QString evidence=qEnvironmentVariable("HUAYAN_104_EVIDENCE");
    if(!evidence.isEmpty()){
        check(mImage.save(evidence+"/104-metric-designer.png")&&bImage.save(evidence+"/104-badge-designer.png"),
            "actual rendered new Designer asset evidence");
    }
    // Actual production RuntimeScene receives the exact reopened project.
    // Only its input-data seam is controlled: no device, endpoint or publisher.
    QQmlEngine runtimeEngine;runtimeEngine.addImportPath("qrc:/");runtimeEngine.rootContext()->setContextProperty("widgetFactory",&factory);
    QQmlComponent seam(&runtimeEngine);seam.setData(R"QML(import QtQuick
QtObject { property var samples: ({})
 signal tagValueChanged(string name, var value)
 signal tagRuntimeStateChanged(string name)
 function hasTag(name) {return Object.prototype.hasOwnProperty.call(samples,name)}
 function getTagValue(name) {return hasTag(name)?samples[name].value:undefined}
 function readTagValue(name,path,fallback) {return path==='value'&&hasTag(name)?samples[name].value:undefined}
 function getTagInfo(name) {return hasTag(name)?samples[name]:({})}
 function setSample(name,info) {var n=Object.assign({},samples);n[name]=info;samples=n;tagValueChanged(name,info.value);tagRuntimeStateChanged(name)}
})QML",QUrl("qrc:/tests/Controlled104Tags.qml"));
    std::unique_ptr<QObject> source(seam.create());if(!check(source!=nullptr,"controlled direct-Tag seam available"))return 1;
    runtimeEngine.rootContext()->setContextProperty("runtimeDataBridge",source.get());
    runtimeEngine.rootContext()->setContextProperty("runtimeMockTagBackendActive",false);
    QQmlComponent runtime(&runtimeEngine,QUrl("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml"));
    const auto reopened=controller.editingDocument();
    const QVariantMap runtimeInitial{{"projectDocument",reopened},{"width",1280},{"height",720}};
    std::unique_ptr<QObject> sceneObject(runtime.createWithInitialProperties(runtimeInitial));auto* scene=qobject_cast<QQuickItem*>(sceneObject.get());
    if(!check(scene!=nullptr,"actual production RuntimeScene loads")){std::printf("%s\n",qPrintable(runtime.errorString()));return 1;}
    QQuickWindow runtimeWindow;runtimeWindow.resize(1280,720);scene->setParentItem(runtimeWindow.contentItem());scene->setWidth(1280);scene->setHeight(720);runtimeWindow.show();QTest::qWait(230);
    auto* rm=findItem(runtimeWindow.contentItem(),metricId);auto* rb=findItem(runtimeWindow.contentItem(),badgeId);
    if(!check(rm&&rb&&rm->property("modernPresentationKind")=="metric-readout"&&rb->property("modernPresentationKind")=="state-badge",
       "actual Runtime renders both same persisted new assets"))return 1;
    check(rm->property("displayedValue")==QStringLiteral("—")&&!rm->property("trustedReading").toBool()&&!rm->property("designPreview").toBool(),
        "Runtime never-observed suppresses authored design value");
    auto sample=[&](const QString& name,QVariant value,const QString& fresh,const QString& quality,const QString& conn,
                    const QString& origin=QStringLiteral("mqtt"), const QString& observation=QStringLiteral("observed"), QVariant seq=qulonglong(17)){
        QVariantMap x{{"value",value},{"freshness",fresh},{"sampleQuality",quality},{"connectivity",conn},
                      {"source",origin},{"observation",observation},{"sequence",seq}};
        bool ok=QMetaObject::invokeMethod(source.get(),"setSample",Q_ARG(QVariant,QVariant(name)),Q_ARG(QVariant,QVariant(x)));
        QTest::qWait(70);return ok;
    };
    check(sample("zt104.speed",0.0,"fresh","good","connected")&&rm->property("displayedValue")=="0"&&rm->property("trustedReading").toBool(),
        "actual Runtime direct Tag genuine zero");
    check(sample("zt104.speed",-12.3,"fresh","good","connected")&&rm->property("displayedValue")=="-12.3",
        "actual Runtime direct Tag negative reading");
    check(sample("zt104.state","alarm","fresh","good","connected")&&rb->property("statusText")==QStringLiteral("通信观测 · 告警")&&rb->property("stateGlyph")=="!"&&rb->property("trustedReading").toBool(),
        "actual Runtime string alarm and glyph");
    if(!evidence.isEmpty())check(runtimeWindow.grabWindow().save(evidence+"/104-runtime-controlled.png"),"Runtime output evidence from controlled samples");
    check(sample("zt104.speed",false,"fresh","good","connected")&&rm->property("displayedValue")==QStringLiteral("—"),"boolean not coerced to numeric zero");
    check(sample("zt104.speed","0","fresh","good","connected")&&rm->property("displayedValue")==QStringLiteral("—"),"string not coerced to numeric zero");
    check(sample("zt104.state",false,"fresh","good","connected")&&rb->property("stateGlyph")!="✓"
          &&!rb->property("statusText").toString().contains(QStringLiteral("停止")),"boolean not coerced to state");
    check(sample("zt104.speed",-12.3,"stale","good","connected")&&rm->property("displayedValue")==QStringLiteral("—")
          &&rm->property("statusText").toString().contains(QStringLiteral("陈旧")),"stale observation withheld");
    check(sample("zt104.speed",10.0,"fresh","good","disconnected")&&rm->property("displayedValue")==QStringLiteral("—"),"disconnected observation withheld");
    check(sample("zt104.state","normal","fresh","bad","connected")&&rb->property("statusText").toString().contains("BAD"),"bad quality cannot display normal state");
    check(sample("zt104.state","unrecognized","fresh","good","connected")&&rb->property("stateGlyph")=="?"
          &&!rb->property("statusText").toString().contains(QStringLiteral("正常")),"unknown state remains unknown");
    check(sample("zt104.speed",42.0,"fresh","good","connected","mock")&&rm->property("displayedValue")=="42"
          &&rm->property("tagObservationOrigin")=="simulation"&&!rm->property("trustedReading").toBool()
          &&rm->property("statusText").toString().contains(QStringLiteral("仿真·非现场")),"production-style mock source may display explicitly simulated number but never trusted");
    check(sample("zt104.state","normal","fresh","good","connected","simulation")&&rb->property("stateGlyph")=="✓"
          &&!rb->property("trustedReading").toBool()&&rb->property("statusText")==QStringLiteral("仿真·非现场 · 正常"),"simulated normal glyph carries explicit non-field provenance");
    if(!evidence.isEmpty())check(runtimeWindow.grabWindow().save(evidence+"/104-runtime-simulated.png"),"actual simulated Runtime visual evidence");
    check(sample("zt104.speed",42.0,"stale","good","connected","mock")&&rm->property("displayedValue")==QStringLiteral("—")
          &&rm->property("statusText").toString().contains(QStringLiteral("仿真·非现场"))&&rm->property("statusText").toString().contains(QStringLiteral("陈旧")),"stale simulated observation cannot display value; retains origin");
    check(sample("zt104.state","normal","fresh","bad","connected","mock")&&rb->property("stateGlyph")!="✓"
          &&rb->property("statusText").toString().contains(QStringLiteral("仿真·非现场"))&&rb->property("statusText").toString().contains("BAD"),"simulated BAD does not display normal");
    check(sample("zt104.speed",55.0,"fresh","good","connected","unidentified")&&rm->property("displayedValue")==QStringLiteral("—")
          &&rm->property("statusText").toString().contains(QStringLiteral("来源未确认"))&&!rm->property("trustedReading").toBool(),"unknown source cannot display observed numeric value despite Good axes");
    check(sample("zt104.state","normal","fresh","good","connected","")&&rb->property("stateGlyph")=="?"
          &&rb->property("statusText").toString().contains(QStringLiteral("来源未确认")),"missing source cannot present apparently normal state");
    check(sample("zt104.speed",55.0,"fresh","good","connected","static")&&rm->property("displayedValue")==QStringLiteral("—")
          &&rm->property("statusText").toString().contains(QStringLiteral("无观测")),"static value not an observed communication measurement");
    check(sample("zt104.speed",55.0,"fresh","good","connected","mqtt","never-observed",qulonglong(0))&&rm->property("displayedValue")==QStringLiteral("—"),"never-observed zero sequence cannot qualify MQTT value");
    check(sample("zt104.speed",55.0,"fresh","good","connected","mqtt","observed",0)&&rm->property("displayedValue")==QStringLiteral("—"),"observed label with zero sequence cannot qualify MQTT value");
    check(sample("zt104.speed",55.0,"fresh","good","connected","mqtt","observed",1.5)&&rm->property("displayedValue")==QStringLiteral("—"),"noninteger receipt sequence cannot qualify MQTT value");
    check(sample("zt104.speed",44.0,"fresh","good","connected","mqtt")&&rm->property("displayedValue")=="44"&&rm->property("trustedReading").toBool()
          &&rm->property("statusText").toString().contains(QStringLiteral("通信观测")),"source switches back to confirmed MQTT observations with no sticky simulated label");
    check(sample("zt104.state","normal","fresh","good","connected","mqtt")&&rb->property("trustedReading").toBool(),"state source switches to communication observation");
    runtimeEngine.rootContext()->setContextProperty("runtimeMockTagBackendActive",true);QTest::qWait(50);
    check(rm->property("tagObservationOrigin")=="simulation"&&rb->property("tagObservationOrigin")=="simulation"
          &&!rm->property("trustedReading").toBool()&&!rb->property("trustedReading").toBool()
          &&rm->property("displayedValue")=="44"&&rb->property("statusText").toString().contains(QStringLiteral("仿真·非现场")),"native global mock selection overrides even apparently observed MQTT source");
    runtimeEngine.rootContext()->setContextProperty("runtimeMockTagBackendActive",false);QTest::qWait(50);
    check(rm->property("trustedReading").toBool()&&rb->property("trustedReading").toBool(),"native mock clears and current canonical communication sources are reclassified");
    // One actual RuntimeScene containing independent malformed candidate rows.
    QVariantMap rejected=reopened;auto prj=rejected.value("project").toMap();auto pages=prj.value("pages").toList();
    auto pg=pages.first().toMap();auto rows=pg.value("items").toList();QStringList rejectedIds;
    auto failCase=[&](const QString& suffix,QVariantMap patch){
        auto v=newMetric;for(auto i=patch.cbegin();i!=patch.cend();++i)v.insert(i.key(),i.value());
        const QString id="reject-"+suffix;v["id"]=id;v["x"]=50+(rejectedIds.size()%3)*320;v["y"]=390+(rejectedIds.size()/3)*130;
        rows.append(v);rejectedIds.append(id);
    };
    auto omitted=newMetric; omitted["id"]="runtime-implicit-pin"; omitted.remove("sourceVersion");
    omitted["x"]=950;omitted["y"]=200;rows.append(omitted);
    failCase("id",{{"assetId",badgeAsset}});failCase("version",{{"sourceVersion","9.0.0"}});
    auto model=newMetric.value("bindingModels").toList().first().toMap();
    auto bad=model;bad["sourceType"]="expression";failCase("source",{{"bindingModels",QVariantList{bad}}});
    bad=model;bad["transformExpression"]="value + 1";failCase("expression",{{"bindingModels",QVariantList{bad}}});
    bad=model;bad["options"]=QVariantMap{{"valueType","double"},{"fallback",0}};failCase("fallback",{{"bindingModels",QVariantList{bad}}});
    bad=model;bad["fallbackValue"]=0;failCase("top-fallback",{{"bindingModels",QVariantList{bad}}});
    bad=model;bad["fallback"]=QVariant{};failCase("top-null-fallback",{{"bindingModels",QVariantList{bad}}});
    failCase("null-model",{{"bindingModels",QVariantList{QVariant{}}}});
    failCase("mirror-type",{{"bindings",QVariantMap{{"value",QVariantMap{{"sourceRef","zt104.speed"},{"valueType","string"}}}}}});
    bad=model;bad["enabled"]=false;
    failCase("disabled-legacy",{{"bindingModels",QVariantList{bad}},{"bindings",QVariantMap{{"value","zt104.speed"}}}});
    auto disabled=newMetric;disabled["id"]="disabled-structured";disabled["x"]=950;disabled["y"]=50;
    disabled["bindingModels"]=QVariantList{bad};disabled["bindings"]=QVariantList{};rows.append(disabled);
    failCase("member",{{"memberPresentationRefs",QVariantList{QVariantMap{{"id","illegal-member"}}}}});
    failCase("action",{{"actions",QVariantList{QVariantMap{{"id","illegal-action"}}}}});
    failCase("shape",{{"bindingModels",QVariantMap{{"length",0}}}});
    auto forged=newMetric.value("properties").toMap();forged["tagQuality"]=0;
    failCase("property",{{"properties",forged}});
    forged=newMetric.value("properties").toMap();forged["tagObservationOrigin"]="communication";
    failCase("forged-origin",{{"properties",forged}});
    auto multi=newMetric;multi["id"]="modern-multi";multi["x"]=950;multi["y"]=320;
    auto multiBindings=multi.value("bindingModels").toList();multiBindings.append(binding("binding-104-multi-state","zt104.state","status","string"));
    multi["bindingModels"]=multiBindings;rows.append(multi);
    pg["items"]=rows;pages[0]=pg;prj["pages"]=pages;rejected["project"]=prj;
    std::unique_ptr<QObject> badSceneObject(runtime.createWithInitialProperties({{"projectDocument",rejected},{"width",1280},{"height",720}}));
    auto* badScene=qobject_cast<QQuickItem*>(badSceneObject.get());
    if(!check(badScene!=nullptr,"actual Runtime negative scene initialized"))return 1;
    QQuickWindow badWindow;badWindow.resize(1280,720);badScene->setParentItem(badWindow.contentItem());badWindow.show();QTest::qWait(230);
    for(const auto& id:rejectedIds)
        check(!findItem(badWindow.contentItem(),id)&&findAny(badWindow.contentItem(),"modernAssetRejected-"+id),qPrintable("visibly rejected "+id+"; no alternate renderer"));
    auto* implicitPin=findItem(badWindow.contentItem(),"runtime-implicit-pin");
    check(implicitPin&&implicitPin->property("modernPresentationKind")=="metric-readout","Runtime omission resolves only exact immutable registered type, asset ID and entry");
    auto* inactive=findItem(badWindow.contentItem(),"disabled-structured");
    check(inactive&&inactive->property("displayedValue")==QStringLiteral("—")
          &&!inactive->property("trustedReading").toBool(),"valid disabled structured model cannot activate legacy source");
    auto* multiItem=findItem(badWindow.contentItem(),"modern-multi");
    if(!check(multiItem&&multiItem->property("trustedReading").toBool(),"multiple confirmed MQTT Tags qualify communication reading"))return 1;
    check(sample("zt104.state","normal","fresh","good","connected","mock")&&multiItem->property("tagObservationOrigin")=="simulation"
          &&multiItem->property("displayedValue")=="44"&&!multiItem->property("trustedReading").toBool(),"mixed communication+mock is conservatively labelled simulation, never trusted");
    check(sample("zt104.speed",44.0,"fresh","good","connected","unidentified")&&multiItem->property("tagObservationOrigin")=="simulation-unverified"
          &&multiItem->property("displayedValue")==QStringLiteral("—")&&multiItem->property("statusText").toString().contains(QStringLiteral("仿真·非现场")),"mixed mock+unknown hides numeric state and retains explicit simulated provenance");
    check(sample("zt104.state","normal","fresh","good","connected","mqtt")&&multiItem->property("tagObservationOrigin")=="unknown"
          &&multiItem->property("displayedValue")==QStringLiteral("—"),"one unknown source cannot be upgraded by second confirmed communication source");
    check(controller.editingDocument()==reopened,"Runtime tests do not mutate canonical authority");
    return eng::g_failures?1:0;
}
