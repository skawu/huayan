// #104: actual Designer editor, installed asset identities, persistent authored
// palette, and the production Runtime scene with a controlled direct-Tag seam.
// No field connection, published package, or Windows qualification is implied.
#include "hydesignerappearance.h"
#include "projectdocumentcontroller.h"
#include "core/metadata/componentmetadata.h"
#include "core/widgets/widgetfactory.h"
#include "core/widgets/widgetmetaregistry.h"
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickStyle>
#include <QSGRendererInterface>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlExpression>
#include <QTemporaryDir>
#include <QFile>
#include <QTest>
#include <QSignalSpy>
#include <QDir>
#include <QImage>
#include <QInputMethodEvent>
#include <QCoreApplication>
#include <QSettings>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <cstdio>
#include <memory>
namespace {
int failures=0;
bool check(bool ok,const char* message) { std::printf("%s: %s\n",ok?"PASS":"FAIL",message); std::fflush(stdout); if (!ok) ++failures; return ok; }
QQuickItem* findItem(QQuickItem* root,const QString& name) {
    if (!root) return nullptr;
    if (root->objectName()==name && root->isVisible()) return root;
    for(auto* child:root->childItems()) if(auto* hit=findItem(child,name)) return hit;
    return nullptr;
}
QObject* page(QObject* root) { auto* host=root->findChild<QObject*>("pageHost"); return host?host->property("item").value<QObject*>():nullptr; }
bool invoke1(QObject* o,const char* name,const QVariant& v){return o&&QMetaObject::invokeMethod(o,name,Q_ARG(QVariant,v));}
bool click(QQuickWindow* win,QQuickItem* item,QPointF local=QPointF(-1,-1)) {
    if (!item||!item->isVisible()||!item->isEnabled()) return false;
    if(local.x()<0) local=QPointF(item->width()/2,item->height()/2);
    const QPoint p=item->mapToScene(local).toPoint();
    if (!QRect(QPoint(0,0),win->size()).contains(p)) return false;
    QTest::mouseClick(win,Qt::LeftButton,Qt::NoModifier,p); QTest::qWait(140); return true;
}
bool typeText(QQuickWindow* win,QQuickItem* item,const QByteArray& text) {
    if (!item||!item->isVisible()||!item->isEnabled()) return false;
    item->forceActiveFocus(); QTest::keyClick(win,Qt::Key_A,Qt::ControlModifier);
    QTest::keyClick(win,Qt::Key_Delete);
    for(char c:text) QTest::keyEvent(QTest::Click, win, c, Qt::NoModifier, 10);
    return true;
}
QByteArray bytes(const QString& path){QFile f(path);return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();}
QImage captureBody(QQuickItem* item) {
    if(!item) return {};
    auto result=item->grabToImage(); if(!result) return {};
    if(result->image().isNull()) { QSignalSpy ready(result.data(),&QQuickItemGrabResult::ready); if(!ready.wait(2000)&&result->image().isNull()) return {}; }
    return result->image();
}
}
int main(int argc,char** argv) {
    QQuickStyle::setStyle(QStringLiteral("Basic")); QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc,argv); app.setOrganizationName(QStringLiteral("Huayan104")); app.setApplicationName(QStringLiteral("Modern asset test"));
    QTemporaryDir dir; if(!dir.isValid())return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat); QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
    const QString evidence=qEnvironmentVariable("HUAYAN_MODERN_PRESENTATION_EVIDENCE_DIR");
    auto snap=[&](QQuickWindow* window,const char* name){ if(!evidence.isEmpty()) check(window->grabWindow().save(QDir(evidence).filePath(QString::fromLatin1(name)+".png")),"real window evidence saved"); };
    ComponentMetadataRegistry::loadBuiltinAssetCatalog(); WidgetMetaRegistry::loadBuiltinAssetCatalog(); WidgetFactory factory;
    const auto metricMeta=factory.componentMetadata("IndustrialMetricReadout");
    const auto badgeMeta=factory.componentMetadata("IndustrialStateBadge");
    if(!check(metricMeta.value("runtimeEntry").toString()=="apps/common/qml/components/display/HyIndustrialMetricReadout.qml" && badgeMeta.value("runtimeEntry").toString()=="apps/common/qml/components/status/HyIndustrialStateBadge.qml","actual Runtime WidgetFactory resolves both bundled new types"))return 1;
    ProjectDocumentController controller; HyDesignerAppearance appearance(app); appearance.setDesired("Light");
    QQmlApplicationEngine engine; engine.addImportPath("qrc:/");
    engine.rootContext()->setContextProperty("projectDocumentController",&controller);
    engine.rootContext()->setContextProperty("designerAppearance",&appearance);
    engine.rootContext()->setContextProperty("widgetFactory",&factory);
    engine.load(QUrl("qrc:/apps/designer/qml/app/HyDesignerApp.qml"));
    if(!check(!engine.rootObjects().isEmpty(),"formal Designer shell loads"))return 1;
    auto* window=qobject_cast<QQuickWindow*>(engine.rootObjects().first()); if(!window)return 1;
    window->resize(1920,1080); window->show(); QTest::qWait(100);
    const QString project=dir.filePath("modern-presentation.hy");
    if(!check(QFile::copy(QStringLiteral(HUAYAN_SOURCE_ROOT)+"/examples/projects/dual-pump-monitoring-canonical.hy",project),"isolated real old engineering sample copied"))return 1;
    if(!check(invoke1(window,"openProjectAt",project)&&invoke1(window,"activatePage",QStringLiteral("canvas")),"actual old sample opened in formal canvas"))return 1;
    QTest::qWait(350);
    if(!check(window->property("projectReady").toBool(),"engineering session is ready"))return 1;
    const auto oldMetric=controller.editingItem("metric-pressure");
    const auto oldState=controller.editingItem("status-motor");
    const auto catalog=controller.assetCatalog().value("components").toList();
    const QString metricAsset="component.industrial.metric-readout",badgeAsset="component.industrial.state-badge";
    int metricCount=0,badgeCount=0;
    QVariantMap metricDefinition;
    for(const auto& v:catalog) { const auto d=v.toMap(); if(d.value("id").toString()==metricAsset){++metricCount;metricDefinition=d;} if(d.value("id").toString()==badgeAsset)++badgeCount; }
    if(!check(metricCount==1&&badgeCount==1&&!oldMetric.isEmpty()&&!oldState.isEmpty(),"both new assets uniquely coexist with old component identities"))return 1;
    // Search and click the production asset selector; use the actual armed canvas click.
    auto insert=[&](const QString& aid,const QString& chinese,const QByteArray& english,QPointF pos)->QString {
        if(!click(window,findItem(window->contentItem(),"contextView-assets")))return {};
        auto* searchBox=findItem(window->contentItem(),"assetPaletteSearch");
        if(!typeText(window,searchBox,english))return {};
        QTest::qWait(100);
        if(!check(findItem(window->contentItem(),"assetTreeRow-"+aid)!=nullptr,"asset searchable by ordinary English display name, not technical ID"))return {};
        if(!typeText(window,searchBox,QByteArray()))return {};
        QInputMethodEvent commit;commit.setCommitString(chinese);
        QCoreApplication::sendEvent(searchBox,&commit);QTest::qWait(100);
        if(!check(searchBox->property("text").toString()==chinese&&findItem(window->contentItem(),"assetTreeRow-"+aid)!=nullptr,"asset searchable by actual Chinese IME display name"))return {};
        snap(window,aid==metricAsset?"asset-library-metric":"asset-library-state");
        if(!click(window,findItem(window->contentItem(),"assetTreeRow-"+aid)))return {};
        auto* canvas=page(window); if(!canvas || canvas->property("armedAsset").isNull())return {};
        auto* drop=findItem(window->contentItem(),"canvasDropZone");
        if(!click(window,drop,pos))return {};
        const auto selected=page(window)->property("selectedWidget").toMap();
        if(selected.value("assetId").toString()!=aid)return {};
        return selected.value("id").toString();
    };
    const QString metricId=insert(metricAsset,QStringLiteral("指标读数"),"Metric Readout",QPointF(1510,145));
    if(!check(!metricId.isEmpty(),"actual asset search/row click and real canvas placement of modern metric"))return 1;
    const QString badgeId=insert(badgeAsset,QStringLiteral("状态徽标"),"State Badge",QPointF(445,806));
    if(!check(!badgeId.isEmpty()&&badgeId!=metricId,"actual asset search/row click and real canvas placement of modern state badge"))return 1;
    auto body=[&](const QString& id)->QQuickItem*{
        auto* card=findItem(window->contentItem(),"canvasWidget_"+id);
        auto* host=findItem(card,"industrialComponentHost");
        if(!host||!host->property("ready").toBool())return nullptr;
        for(auto* child:host->childItems())if(auto* item=child->property("item").value<QQuickItem*>())return item;
        return nullptr;
    };
    auto select=[&](const QString& id){return click(window,findItem(window->contentItem(),"canvasWidget_"+id))&&window->property("selectedObjectId").toString()==id;};
    if(!check(body(metricId)&&body(badgeId)&&body(metricId)->property("designPreview").toBool(),"actual modern renderer instances in formal Designer"))return 1;
    check(body(metricId)->property("displayedValue").toString()==QStringLiteral("—")&&body(metricId)->property("statusText").toString().contains(QStringLiteral("无观测")),"unconfigured metric has no invented sample");
    snap(window,"designer-graphite-default");
    auto changePalette=[&](const QString& id,int index,const QString& expected){
        if(!select(id))return false;
        auto* picker=findItem(window->contentItem(),"inspAppearancePalette");
        if(!picker||picker->property("count").toInt()!=3||!click(window,picker))return false;
        QTest::keyClick(window,Qt::Key_Home); for(int i=0;i<index;++i) QTest::keyClick(window,Qt::Key_Down);
        QTest::keyClick(window,Qt::Key_Return); QTest::qWait(200);
        return controller.editingItem(id).value("properties").toMap().value("appearancePalette").toString()==expected
            &&body(id)&&body(id)->property("appearancePalette").toString()==expected;
    };
    if(!check(changePalette(metricId,1,"light")&&changePalette(badgeId,2,"high-contrast"),"actual new-only Inspector palette controls persist distinct authored choices"))return 1;
    auto editText=[&](const QString& id,const QString& field,const QByteArray& value){
        if(!select(id))return false;
        auto* editor=findItem(window->contentItem(),"inspProp_"+field);
        if(!typeText(window,editor,value))return false;
        QTest::keyClick(window,Qt::Key_Return); QTest::qWait(140); return true;
    };
    if(!check(editText(metricId,"unit","kWh/t production")&&editText(metricId,"value","-12.3"),"actual Inspector configures long unit and negative design value"))return 1;
    if(!check(select(badgeId),"actual badge selected for semantic design controls"))return 1;
    auto* statePicker=findItem(window->contentItem(),"inspModernState-state");
    if(!check(statePicker&&statePicker->property("count").toInt()==8&&click(window,statePicker),"new badge design state uses visible Chinese semantic selector"))return 1;
    snap(window,"designer-state-options");
    QTest::keyClick(window,Qt::Key_Home);for(int i=0;i<3;++i)QTest::keyClick(window,Qt::Key_Down);QTest::keyClick(window,Qt::Key_Return);QTest::qWait(130);
    check(controller.editingItem(badgeId).value("properties").toMap().value("state")=="alarm","Chinese alarm / fault option persists canonical semantic state");
    auto* toggle=findItem(window->contentItem(),"inspProp_showLabel");
    check(toggle&&toggle->property("checked").toBool()&&click(window,toggle)&&!body(badgeId)->property("showLabel").toBool(),"actual label checkbox hides the authored label");
    toggle=findItem(window->contentItem(),"inspProp_showLabel");
    check(toggle&&click(window,toggle)&&body(badgeId)->property("showLabel").toBool(),"actual checkbox restores authored label");
    check(body(metricId)->property("displayedValue").toString()=="-12.3"&&body(metricId)->property("statusText").toString().contains(QStringLiteral("非现场")),"Designer negative value is explicitly non-field configuration");
    check(body(badgeId)->property("statusText").toString().contains(QStringLiteral("设计 · 告警"))&&body(badgeId)->property("stateGlyph").toString()=="!","Designer alarm combines text and distinct shape/glyph");
    const auto oldImage=captureBody(body("metric-pressure")),metricImage=captureBody(body(metricId)),badgeImage=captureBody(body(badgeId));
    const auto beforeTheme=controller.editingDocument();
    if(!evidence.isEmpty()) { check(metricImage.save(QDir(evidence).filePath("metric-authored-detail.png"))&&badgeImage.save(QDir(evidence).filePath("badge-authored-detail.png")),"actual rendered new body crops saved"); }
    snap(window,"designer-light-mixed-assets");
    appearance.setDesired(QStringLiteral("Dark")); QTest::qWait(150);
    check(!oldImage.isNull()&&!metricImage.isNull()&&!badgeImage.isNull()&&captureBody(body("metric-pressure"))==oldImage&&captureBody(body(metricId))==metricImage&&captureBody(body(badgeId))==badgeImage&&controller.editingDocument()==beforeTheme,"application Dark theme leaves old and new authored pixels and project facts unchanged");
    snap(window,"designer-dark-mixed-assets");
    auto* darkPicker=findItem(window->contentItem(),"inspModernState-state");
    check(darkPicker&&findItem(darkPicker,"modernChoiceIndicator")&&click(window,darkPicker),"dark theme native semantic combo has a theme-role disclosure indicator");
    snap(window,"designer-dark-state-options"); QTest::keyClick(window,Qt::Key_Escape); QTest::qWait(80);
    const auto beforeInvalid=controller.editingDocument();
    select(metricId); QMetaObject::invokeMethod(window,"applyInspectorEdit",Q_ARG(QVariant,QVariant("appearancePalette")),Q_ARG(QVariant,QVariant("invented")));
    QVariant denied; const auto target=window->property("bindingEditorTarget").toMap();
    check(QMetaObject::invokeMethod(window,"applyComponentDesignValue",Q_RETURN_ARG(QVariant,denied),Q_ARG(QVariant,target.value("key")),Q_ARG(QVariant,QVariant("appearancePalette")),Q_ARG(QVariant,QVariant("invented")))&&!denied.toBool()&&controller.editingDocument()==beforeInvalid,"both authoritative and compatibility palette writers reject invalid input without project write");
    // Add one controlled string Tag to this disposable project, not a data source or network connection.
    QVariant tagAdded;
    QVariantMap tag{{"name","zt104.state"},{"dataType","string"},{"description","隔离验收状态"}};
    check(QMetaObject::invokeMethod(window,"addProjectTag",Q_RETURN_ARG(QVariant,tagAdded),Q_ARG(QVariant,QVariant(tag)))&&tagAdded.toBool(),"actual authored test Tag created without field connection");
    auto bind=[&](const QString& id,const QString& prop,const QString& tagName){
        if(!invoke1(window,"activatePage",QStringLiteral("canvas")))return false;
        QTest::qWait(120);
        if(!select(id)){std::printf("BIND select fail id=%s active=%s selected=%s\n",qPrintable(id),qPrintable(window->property("activePageId").toString()),qPrintable(window->property("selectedObjectId").toString()));return false;}
        QVariant opened; if(!QMetaObject::invokeMethod(window,"openCanvasBindingEditor",Q_RETURN_ARG(QVariant,opened),Q_ARG(QVariant,QVariant(id)))||!opened.toBool()){std::printf("BIND open fail %s\n",qPrintable(window->property("statusMessage").toString()));return false;}
        QTest::qWait(160); auto* editor=page(window); if(!editor)return false;
        editor->setProperty("bindingProperty",prop); editor->setProperty("bindingTag",tagName); QTest::qWait(60);
        auto* apply=findItem(window->contentItem(),"applyBindingButton");
        std::printf("BIND ready=%d selected=%d prop=%s tag=%s button=%d enabled=%d options=%s\n",editor->property("bindingCommitReady").toBool(),editor->property("hasSelectedObject").toBool(),qPrintable(editor->property("bindingProperty").toString()),qPrintable(editor->property("bindingTag").toString()),apply!=nullptr,apply&&apply->isEnabled(),qPrintable(editor->property("bindingPropertyOptions").toStringList().join(",")));
        snap(window,"designer-binding");
        if(!apply||!apply->isEnabled()||!click(window,apply)||!editor->property("bindingFallbackError").toString().isEmpty()){std::printf("BIND apply fail %s status=%s\n",qPrintable(editor->property("bindingFallbackError").toString()),qPrintable(window->property("statusMessage").toString()));return false;}
        if(!invoke1(window,"activatePage",QStringLiteral("canvas")))return false; QTest::qWait(160); return true;
    };
    if(!check(bind(metricId,"value","pressure")&&bind(badgeId,"state","zt104.state"),"actual formal binding editors commit direct Tag targets"))return 1;
    QVariant saved; if(!check(QMetaObject::invokeMethod(window,"saveActivePage",Q_RETURN_ARG(QVariant,saved))&&saved.toBool(),"actual project saved through Shell"))return 1;
    const QString savedPath=window->property("currentProjectFilePath").toString();
    if(!check(!bytes(savedPath).isEmpty()&&invoke1(window,"openProjectAt",savedPath)&&invoke1(window,"activatePage",QStringLiteral("canvas")),"actual project reopened"))return 1;
    QTest::qWait(250);
    const auto newMetric=controller.editingItem(metricId),newBadge=controller.editingItem(badgeId);
    const auto oldMetricAfter=controller.editingItem("metric-pressure"),oldStateAfter=controller.editingItem("status-motor");
    check(newMetric.value("sourceVersion")=="0.1.0"&&newBadge.value("sourceVersion")=="0.1.0"
        &&newMetric.value("properties").toMap().value("appearancePalette")=="light"&&newBadge.value("properties").toMap().value("appearancePalette")=="high-contrast"
        &&newMetric.value("bindingModels").toList().size()==1&&newBadge.value("bindingModels").toList().size()==1
        &&oldMetricAfter.value("assetId")==oldMetric.value("assetId")&&oldMetricAfter.value("properties")==oldMetric.value("properties")
        &&oldStateAfter.value("assetId")==oldState.value("assetId")&&oldStateAfter.value("properties")==oldState.value("properties"),"reopen retains new pins, palettes and direct bindings, old authored visuals unchanged");
    snap(window,"designer-reopened");
    // Runtime receives the actual saved project projection. Only the data-source seam uses controlled values.
    QQmlEngine runtimeEngine;runtimeEngine.addImportPath("qrc:/"); runtimeEngine.rootContext()->setContextProperty("widgetFactory",&factory);
    QQmlComponent seam(&runtimeEngine);seam.setData(R"QML(import QtQuick
QtObject { property var samples: ({})
 signal tagValueChanged(string name, var value)
 signal tagRuntimeStateChanged(string name)
 function hasTag(name) {return Object.prototype.hasOwnProperty.call(samples,name)}
 function getTagValue(name) {return hasTag(name)?samples[name].value:undefined}
 function readTagValue(name,path,fallback) {return path==='value'&&hasTag(name)?samples[name].value:undefined}
 function getTagInfo(name) {return hasTag(name)?samples[name]:({})}
 function setSample(name, info) {var n=Object.assign({},samples); n[name]=info; samples=n; tagValueChanged(name,info.value);tagRuntimeStateChanged(name)}
})QML",QUrl("qrc:/tests/ControlledDirectTags.qml"));
    std::unique_ptr<QObject> source(seam.create());if(!check(source!=nullptr,"controlled direct-Tag source seam created")){std::printf("%s\n",qPrintable(seam.errorString()));return 1;}
    runtimeEngine.rootContext()->setContextProperty("runtimeDataBridge",source.get());
    QQmlComponent runtime(&runtimeEngine,QUrl("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml"));
    const QVariantMap reopenedDocument=controller.editingDocument();
    const QVariantMap runtimeInitial{{"projectDocument",reopenedDocument},{"width",2200},{"height",1080}};
    std::unique_ptr<QObject> sceneObject(runtime.createWithInitialProperties(runtimeInitial)); auto* scene=qobject_cast<QQuickItem*>(sceneObject.get());
    if(!check(scene!=nullptr,"formal production RuntimeScene loads")){std::printf("%s\n",qPrintable(runtime.errorString()));return 1;}
    QQuickWindow runtimeWindow; runtimeWindow.resize(2200,1080);scene->setParentItem(runtimeWindow.contentItem());scene->setWidth(2200);scene->setHeight(1080);runtimeWindow.show();
    QTest::qWait(200);
    std::printf("RUNTIME current=%s widgets=%d pages-in-document=%d visible=%d\n",qPrintable(scene->property("currentPageId").toString()),scene->property("widgetCount").toInt(),reopenedDocument.value("project").toMap().value("pages").toList().size(),scene->isVisible());
    snap(&runtimeWindow,"runtime-initial");
    auto* rm=findItem(runtimeWindow.contentItem(),metricId);auto* rb=findItem(runtimeWindow.contentItem(),badgeId);
    if(!check(rm&&rb&&rm->property("modernPresentationKind")=="metric-readout"&&rb->property("modernPresentationKind")=="state-badge","Runtime renders same persisted new assets (not mocked components)")){std::printf("Runtime item diagnostics: %s\n%s\n",QJsonDocument::fromVariant(newMetric).toJson(QJsonDocument::Compact).constData(),QJsonDocument::fromVariant(newBadge).toJson(QJsonDocument::Compact).constData());return 1;}
    check(rm->property("displayedValue")==QStringLiteral("—")&&!rm->property("trustedReading").toBool()&&!rm->property("designPreview").toBool(),"Runtime never-observed hides configured negative value (no fabricated field reading)");
    auto sample=[&](const QString& name,QVariant value,const QString& freshness,const QString& quality,const QString& conn){
        QVariantMap x{{"value",value},{"freshness",freshness},{"sampleQuality",quality},{"connectivity",conn}};
        bool ok=QMetaObject::invokeMethod(source.get(),"setSample",Q_ARG(QVariant,QVariant(name)),Q_ARG(QVariant,QVariant(x)));QTest::qWait(120);return ok;
    };
    check(sample("pressure",0.0,"fresh","good","connected")&&rm->property("displayedValue")=="0"&&rm->property("trustedReading").toBool(),"real Runtime scene direct Tag path presents genuine zero");
    check(sample("pressure",-12.3,"fresh","good","connected")&&rm->property("displayedValue")=="-12.3", "real Runtime scene direct Tag path presents negative value");
    check(sample("zt104.state","alarm","fresh","good","connected")&&rb->property("statusText")==QStringLiteral("告警")&&rb->property("stateGlyph")=="!","real Runtime scene direct state Tag shows explicit alarm and glyph");
    snap(&runtimeWindow,"runtime-controlled-live-values");
    check(sample("pressure",false,"fresh","good","connected")&&rm->property("displayedValue")==QStringLiteral("—"),"invalid boolean sample not coerced to measured zero");
    check(sample("pressure",-12.3,"stale","good","connected")&&rm->property("displayedValue")==QStringLiteral("—")&&rm->property("statusText").toString().contains(QStringLiteral("陈旧")),"stale value suppressed and status explicit");
    check(sample("zt104.state","normal","fresh","bad","connected")&&rb->property("statusText").toString().contains("BAD"),"bad quality cannot display normal state");
    snap(&runtimeWindow,"runtime-stale-bad");
    check(sample("zt104.state","unrecognized","fresh","good","connected")&&rb->property("stateGlyph")=="?"&&!rb->property("statusText").toString().contains(QStringLiteral("正常")),"unknown observed state is visibly unknown, never normal");
    // Explicit incompatible identity must yield visible rejection rather than lookup by alternate type.
    QVariantMap runtimeDoc=controller.editingDocument();auto prj=runtimeDoc.value("project").toMap();auto pages=prj.value("pages").toList();
    for(auto& pv:pages){auto pg=pv.toMap();auto rows=pg.value("items").toList();for(auto& row:rows){auto im=row.toMap();if(im.value("id")==metricId){im["assetId"]=badgeAsset;row=im;}}pg["items"]=rows;pv=pg;}prj["pages"]=pages;runtimeDoc["project"]=prj;
    std::unique_ptr<QObject> rejectedObject(runtime.createWithInitialProperties({{"projectDocument",runtimeDoc},{"width",2200},{"height",1080}}));
    auto* rejectedScene=qobject_cast<QQuickItem*>(rejectedObject.get());
    if(!check(rejectedScene!=nullptr,"independent Runtime scene initialized from incompatible document"))return 1;
    QQuickWindow rejectedWindow; rejectedWindow.resize(2200,1080);rejectedScene->setParentItem(rejectedWindow.contentItem());rejectedWindow.show(); QTest::qWait(200);
    snap(&rejectedWindow,"runtime-rejected-identity");
    check(!findItem(rejectedWindow.contentItem(),metricId)&&findItem(rejectedWindow.contentItem(),"modernAssetRejected-"+metricId),"Runtime rejects mismatched new asset identity visibly, no fallback or bindings");
    std::printf("MODERN-PRESENTATION %s (%d failures)\n",failures?"FAIL":"PASS",failures);return failures?1:0;
}
