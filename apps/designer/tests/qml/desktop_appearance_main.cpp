// #81: formal-shell differential evidence, not a Windows/OS high-contrast claim.
#include "hydesignerappearance.h"
#include "projectdocumentcontroller.h"
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QSignalSpy>
#include <QQuickStyle>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QTemporaryDir>
#include <QFile>
#include <QTest>
#include <QSettings>
#include <QDir>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QColor>
#include <cmath>
#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Huayan Desktop Appearance Test"));
    app.setApplicationName(QStringLiteral("Isolated Designer Shell"));
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    int failures = 0;
    auto check = [&](bool ok, const char *message) { std::printf("%s: %s\n", ok ? "PASS" : "FAIL", message); if (!ok) ++failures; };
    auto verify = [&](bool ok, const char *message) { check(ok, message); return ok; };
    check(HyDesignerAppearance::resolveEffective("Light", true, true)=="HighContrast" &&
          HyDesignerAppearance::resolveEffective("Dark", true, false)=="HighContrast" &&
          HyDesignerAppearance::resolveEffective("System", true, false)=="HighContrast", "policy: high contrast overrides every desired mode");
    check(HyDesignerAppearance::resolveEffective("Light", false, true)=="Light" &&
          HyDesignerAppearance::resolveEffective("Dark", false, false)=="Dark" &&
          HyDesignerAppearance::resolveEffective("System", false, true)=="Dark" &&
          HyDesignerAppearance::resolveEffective("System", false, false)=="Light", "policy: release override restores desired, System follows platform palette");
    const QString sample = QStringLiteral(HUAYAN_SOURCE_ROOT) + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString copy = dir.filePath(QStringLiteral("designer-theme-copy.hy"));
    if (!verify(QFile::copy(sample, copy), "copy canonical engineering sample")) return 1;
    HyDesignerAppearance appearance(app);
    appearance.setDesired(QStringLiteral("Light"));
    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("designerAppearance"), &appearance);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (!verify(!engine.rootObjects().isEmpty(), "load formal qrc Designer application")) return 1;
    QObject *root = engine.rootObjects().first();
    auto *window = qobject_cast<QQuickWindow *>(root);
    if (!verify(window != nullptr, "real Qt window")) return 1;
    window->resize(1366,768); window->show();
    auto invoke = [](QObject *obj, const char *method, const QVariant &v) { return QMetaObject::invokeMethod(obj, method, Q_ARG(QVariant,v)); };
    check(invoke(root,"openProjectAt",QVariant(copy)), "open real sample");
    check(invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))), "open real canvas route");
    QTest::qWait(700);
    QObject *loader = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *canvas = loader ? loader->property("item").value<QObject *>() : nullptr;
    if (!verify(canvas != nullptr && root->property("projectReady").toBool(), "real project and canvas loaded")) return 1;
    const QVariantList widgets = canvas->property("canvasWidgets").toList(); int idx=-1;
    for (int i=0;i<widgets.size();++i) if (widgets[i].toMap().value("id")==QStringLiteral("metric-pressure")) {idx=i;break;}
    if (!verify(idx>=0,"sample stable object exists")) return 1;
    canvas->setProperty("selectedWidgetIndex",idx); QMetaObject::invokeMethod(canvas,"applyWidgetSelection"); QTest::qWait(80);
    // Optional visual evidence from the same production QQuickWindow, using
    // the real toolbar Reset command, not a synthetic canvas or project edit.
    const QString evidence=qEnvironmentVariable("HUAYAN_DESKTOP_EVIDENCE_DIR");
    if (!evidence.isEmpty()) {
        auto *toolbar=canvas->findChild<QObject *>(QStringLiteral("canvasToolbar"));
        check(toolbar && QMetaObject::invokeMethod(toolbar,"resetCanvasRequested"), "real toolbar Reset view command");
        QTest::qWait(150);
        check(canvas->property("canvasZoom").toInt()==100,"actual view reset to 100%");
        const QImage capture=window->grabWindow();
        check(!capture.isNull() && capture.save(QDir(evidence).filePath("light-100-percent.png")),"production 100% window capture");
        QMetaObject::invokeMethod(canvas,"fitCanvas"); QTest::qWait(100);
    }
    auto *label = root->findChild<QQuickItem *>(QStringLiteral("inspLabel"));
    if (!verify(label && label->isVisible(), "real Inspector editable control")) return 1;
    label->forceActiveFocus(); QTest::qWait(40);
    QTest::keyClick(window,Qt::Key_A,Qt::ControlModifier); QTest::keyClick(window,Qt::Key_Delete);
    for (QChar c : QStringLiteral("Pressure81")) QTest::keyClick(window,c.toLatin1());
    QTest::keyClick(window,Qt::Key_Return); QTest::qWait(80);
    check(root->property("projectDirty").toBool(),"actual Inspector keyboard edit marks project dirty");
    const QString selected = root->property("selectedObjectId").toString();
    const QVariant activeKey = root->property("activeSessionKey");
    const QVariant width = root->property("inspectorWidth"), contextWidth=root->property("contextTreeWidth");
    const QVariant zoom = canvas->property("canvasZoom");
    const QVariant before = label->property("text");
    label->forceActiveFocus(); QTest::qWait(30);
    check(window->activeFocusItem()==label, "Inspector focus before theme selection");
    const QColor light = root->property("color").value<QColor>();
    const QColor authoredPage = canvas->property("currentPageBackgroundColor").value<QColor>();
    check(authoredPage == QColor("#0b1220"), "authored page background projected from canonical sample");
    auto *darkAction = root->findChild<QObject *>(QStringLiteral("themeDark"));
    check(darkAction && QMetaObject::invokeMethod(darkAction,"triggered"), "formal View menu Dark command");
    QTest::qWait(120);
    const QColor dark = root->property("color").value<QColor>();
    check(appearance.desired()=="Dark" && appearance.effective()=="Dark" && light!=dark, "actual application and shell palette switched");
    check(canvas->property("currentPageBackgroundColor").value<QColor>()==authoredPage, "authored page remains unchanged in Dark");
    check(root->property("selectedObjectId").toString()==selected && root->property("activeSessionKey")==activeKey
          && root->property("projectDirty").toBool() && root->property("inspectorWidth")==width
          && root->property("contextTreeWidth")==contextWidth && canvas->property("canvasZoom")==zoom
          && label->property("text")==before && window->activeFocusItem()==label,
          "same dirty project, selected object, route, zoom, panels, edit and keyboard focus survive theme switch");
    QQmlComponent paletteProbe(&engine);
    paletteProbe.setData("import QtQuick\nimport Huayan.DesignSystem 1.0\nQtObject { property color fg: HyTokens.textPrimary; property color subtle: HyTokens.textSecondary; property color panel: HyTokens.surfacePanel; property color canvas: HyTokens.surfaceCanvas; property color border: HyTokens.borderStrong; property color focus: HyTokens.focusRingColor; property color good: HyTokens.stateGood; property color warn: HyTokens.stateWarning; property color critical: HyTokens.stateCritical; property color offline: HyTokens.stateOffline; property color sel: HyTokens.selectionText; property color selbg: HyTokens.selectionBackground }", QUrl());
    std::unique_ptr<QObject> probe(paletteProbe.create());
    if (!verify(probe != nullptr,"actual DesignSystem singleton palette probe")) return 1;
    auto luminance=[](QColor c) { auto f=[](qreal v){return v<=0.04045?v/12.92:std::pow((v+0.055)/1.055,2.4);};return 0.2126*f(c.redF())+0.7152*f(c.greenF())+0.0722*f(c.blueF());};
    auto contrast=[&](const char *fg,const char *bg,double threshold){ double a=luminance(probe->property(fg).value<QColor>()),b=luminance(probe->property(bg).value<QColor>());double ratio=(qMax(a,b)+.05)/(qMin(a,b)+.05);std::printf("%s %s/%s = %.8f >= %.1f\n",appearance.effective().toUtf8().constData(),fg,bg,ratio,threshold);check(ratio>=threshold,"unrounded actual role contrast");};
    auto checkPalette=[&](){contrast("fg","panel",4.5);contrast("subtle","canvas",4.5);contrast("border","panel",3);contrast("focus","panel",3);contrast("good","panel",4.5);contrast("warn","panel",4.5);contrast("critical","panel",4.5);contrast("offline","panel",4.5);contrast("sel","selbg",4.5);};
    checkPalette();
    { HyDesignerAppearance restored(app); check(restored.desired()=="Dark","application desired persisted independently of project"); }
    auto *lightAction=root->findChild<QObject *>(QStringLiteral("themeLight"));
    check(lightAction && QMetaObject::invokeMethod(lightAction,"triggered"),"formal View menu Light command");
    QTest::qWait(100);check(root->property("color").value<QColor>()==light && appearance.effective()=="Light","same shell returns to exact light palette");checkPalette();
    check(root->property("projectDirty").toBool() && root->property("selectedObjectId").toString()==selected,"project remains unchanged by preferences");
    check(canvas->property("currentPageBackgroundColor").value<QColor>()==authoredPage, "authored page remains unchanged on return to Light");
    // Actual Inspector rejects invalid typed numeric data visibly, recovers
    // through the same control, and the original binding survives real Save.
    auto findItem=[](auto &&self,QQuickItem *item,const QString &name)->QQuickItem*{
        if(item->objectName()==name) return item;
        for(auto *child:item->childItems()) if(auto *found=self(self,child,name)) return found;
        return nullptr;
    };
    auto findVisibleText=[](auto &&self,QQuickItem *item,const QString &value)->QQuickItem*{
        if(item->isVisible() && item->property("text").toString()==value) return item;
        for(auto *child:item->childItems()) if(auto *found=self(self,child,value)) return found;
        return nullptr;
    };
    auto *numeric=findItem(findItem,window->contentItem(),"inspProp_value");
    if (!verify(numeric && numeric->isVisible(),"real numeric asset Inspector field")) return 1;
    check(findVisibleText(findVisibleText,window->contentItem(),QStringLiteral("实时值 · 可绑定")),
          "actual bindable field semantics visible in Inspector");
    const QString oldValue=numeric->property("text").toString();
    numeric->forceActiveFocus(); QTest::qWait(20);
    QTest::keyClick(window,Qt::Key_A,Qt::ControlModifier); QTest::keyClick(window,Qt::Key_X); QTest::keyClick(window,Qt::Key_Return); QTest::qWait(60);
    check(numeric->property("text").toString()==oldValue &&
          findVisibleText(findVisibleText,window->contentItem(),QStringLiteral("! 不是有效数值")),
          "invalid numeric keyboard edit is rejected and visible error is presented");
    numeric->forceActiveFocus(); QTest::keyClick(window,Qt::Key_A,Qt::ControlModifier);
    QTest::keyClick(window,Qt::Key_2); QTest::keyClick(window,Qt::Key_Period); QTest::keyClick(window,Qt::Key_5);
    QTest::keyClick(window,Qt::Key_Return); QTest::qWait(80);
    check(numeric->property("text").toString()=="2.5" &&
          !findVisibleText(findVisibleText,window->contentItem(),QStringLiteral("! 不是有效数值")),
          "valid numeric keyboard edit clears visible error");
    // UI-level Save uses the production shortcut and authority, rather than touching JSON.
    QTest::keyClick(window,Qt::Key_S,Qt::ControlModifier); QTest::qWait(200);
    check(!root->property("projectDirty").toBool(),"real Save command clears dirty state");
    auto itemFromFile=[](const QString &path) {
        QFile file(path); if(!file.open(QIODevice::ReadOnly)) return QJsonObject{};
        const auto pages=QJsonDocument::fromJson(file.readAll()).object().value("content").toObject().value("presentation").toObject().value("pages").toArray();
        for(const auto &page:pages) for(const auto &item:page.toObject().value("items").toArray())
            if(item.toObject().value("id").toString()=="metric-pressure") return item.toObject();
        return QJsonObject{};
    };
    const QJsonObject saved=itemFromFile(copy), original=itemFromFile(sample);
    check(!saved.isEmpty() && saved.value("properties").toObject().value("value").toDouble()==2.5 &&
          saved.value("bindingModels").toArray()==original.value("bindingModels").toArray(),
          "actual saved asset numeric value and full original binding array preserved");
    check(invoke(root,"openProjectAt",QVariant(copy)) && invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),
          "reopen saved project via production shell");
    QTest::qWait(260);
    check(invoke(root,"selectWidgetById",QVariant(QStringLiteral("metric-pressure"))),"reselect same real object after reopen");
    QTest::qWait(80); numeric=findItem(findItem,window->contentItem(),"inspProp_value");
    check(numeric && numeric->property("text").toString()=="2.5" && !root->property("projectDirty").toBool(),
          "reopened object retains actual edited value and saved state");
    const QVariantList tags=root->property("projectTags").toList();
    if (!verify(tags.size()>=2,"sample contains two real point resources")) return 1;
    auto openTag=[&](const QVariant &t) {
        const QVariantMap tag=t.toMap();
        const QVariant name=tag.value("name");
        const QVariant id=tag.value("id",name);
        return QMetaObject::invokeMethod(root,"activateObjectTab",Q_ARG(QVariant,QVariant("point")),
               Q_ARG(QVariant,id),Q_ARG(QVariant,QVariant("tags")),Q_ARG(QVariant,name),Q_ARG(QVariant,QVariant("")));
    };
    check(openTag(tags[0]) && openTag(tags[1]), "activate two real point tabs");
    QTest::qWait(150);
    const QString current=root->property("activeSessionKey").toString();
    const int count=root->property("objectTabs").toList().size();
    auto *title=findItem(findItem,window->contentItem(),"editorTabTitle-"+current);
    auto *close=findItem(findItem,window->contentItem(),"editorTabClose-"+current);
    if(!verify(title && close && count>=2 && title!=close,"independent real title and Close controls exist")) return 1;
    title->forceActiveFocus(); QTest::qWait(30);
    QTest::keyClick(window,Qt::Key_Return); QTest::qWait(50);
    check(root->property("objectTabs").toList().size()==count,"Enter on focused title activates without closing");
    QTest::keyClick(window,Qt::Key_Tab); QTest::qWait(50);
    check(window->activeFocusItem()==close,"Tab moves to independent Close control");
    QTest::keyClick(window,Qt::Key_Space); QTest::qWait(100);
    check(root->property("objectTabs").toList().size()==count-1 && root->property("activeSessionKey").toString()!=current,
          "Space on Close removes only selected tab");
    auto *nextTitle=findItem(findItem,window->contentItem(),"editorTabTitle-"+root->property("activeSessionKey").toString());
    check(nextTitle && window->activeFocusItem()==nextTitle,"focus restored to authoritative successor title");
    // Synthetic platform-role injection checks actual singleton bindings and
    // real control combinations. It is not an OS/Windows high-contrast test.
    QQmlComponent hc(&engine);
    hc.setData(R"QML(import QtQuick
import Huayan.DesignSystem 1.0
Item {
    property var originalProvider: null
    property QtObject synthetic: QtObject {
        property string desired: "Light"
        property string effective: "HighContrast"
        property var systemColors: ({})
        property bool reducedMotion: true
        property real textScale: 1.0
        signal appearanceChanged()
    }
    function apply(colors) {
        synthetic.systemColors = colors
        const previous = HyTheme.attachAppearance(synthetic)
        if (!originalProvider) originalProvider = previous
        synthetic.appearanceChanged()
    }
    function restore() { HyTheme.attachAppearance(originalProvider) }
    property color brandFg: HyTokens.brandPrimary
    property color brandBg: HyTokens.brandSoft
    property color accentFg: HyTokens.textOnAccent
    property color accentBg: HyTokens.brandPrimary
    property color selectionFg: HyTokens.selectionText
    property color selectionBg: HyTokens.selectionBackground
    property alias secondary: secondary
    property alias ghost: ghost
    property alias primary: primaryButton
    property alias tool: tool
    property alias selectedTool: selectedTool
    property alias tab: selectedTab
    property alias list: selectedList
    property alias cell: selectedCell
    HyButton { id: secondary; variant: "secondary"; _keyHeld: true }
    HyButton { id: ghost; variant: "ghost"; _keyHeld: true }
    HyButton { id: primaryButton; variant: "primary"; _keyHeld: true }
    HyToolButton { id: tool; _keyHeld: true }
    HyToolButton { id: selectedTool; checkable: true; checked: true; _keyHeld: true }
    HyTabItem { id: selectedTab; selected: true; _keyHeld: true }
    HyListItemDelegate { id: selectedList; selected: true; _keyHeld: true; subtext: "detail" }
    HyTableCellDelegate { id: selectedCell; selected: true; _keyHeld: true }
})QML",QUrl());
    std::unique_ptr<QObject> hcProbe(hc.create());
    if (!verify(hcProbe != nullptr,"synthetic high-contrast provider and real controls loaded")) return 1;
    auto pairedContrast = [&](QObject *obj,const char *fg,const char *bg,const QString &name){
        const QColor f=obj->property(fg).value<QColor>(), b=obj->property(bg).value<QColor>();
        const double x=luminance(f), y=luminance(b), ratio=(qMax(x,y)+.05)/(qMin(x,y)+.05);
        std::printf("synthetic HC %s: %.8f\n",name.toUtf8().constData(),ratio);
        check(f.isValid() && b.isValid() && ratio>=4.5,"synthetic HC actual pair >=4.5");
    };
    check(invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),"actual canvas route for HC selected consumer checks");
    QTest::qWait(100);
    auto *navSurface=findItem(findItem,window->contentItem(),"activitySurface-screen");
    auto *navLabel=findItem(findItem,window->contentItem(),"activityLabel-screen");
    QObject *navGlyph=navSurface ? navSurface->findChild<QObject *>("activityGlyph-screen") : nullptr;
    auto *toolbarItem=findItem(findItem,window->contentItem(),"canvasToolbar");
    auto findActiveTool=[](auto &&self,QQuickItem *item)->QQuickItem*{
        if(item->property("activeTool").toBool() && item->isVisible()) return item;
        for(auto *child:item->childItems()) if(auto *found=self(self,child)) return found;
        return nullptr;
    };
    auto *activeTool=toolbarItem ? findActiveTool(findActiveTool,toolbarItem) : nullptr;
    auto *toolText=activeTool ? activeTool->property("contentItem").value<QQuickItem *>() : nullptr;
    auto *toolBg=activeTool ? activeTool->property("background").value<QQuickItem *>() : nullptr;
    check(navSurface && navLabel && navGlyph && toolText && toolBg,"actual selected workspace glyph/label and toolbar controls found");
    auto actualPair=[&](QObject *fg,const char *fgRole,QObject *bg,const char *bgRole,const char *description) {
        if (!fg || !bg) {check(false,description);return;}
        const QColor f=fg->property(fgRole).value<QColor>(), b=bg->property(bgRole).value<QColor>();
        const double x=luminance(f),y=luminance(b),ratio=(qMax(x,y)+.05)/(qMin(x,y)+.05);
        std::printf("synthetic HC actual %s: %.8f\n",description,ratio);
        check(f.isValid() && b.isValid() && ratio>=4.5,description);
    };
    const QList<QVariantMap> palettes{
        {{"window","#000000"},{"windowText","#FFFFFF"},{"base","#000000"},{"text","#FFFFFF"},
         {"button","#000000"},{"buttonText","#FFFFFF"},{"highlight","#FFFF00"},{"highlightedText","#000000"},
         {"disabledText","#A0A0A0"},{"disabledBase","#000000"}},
        {{"window","#FFFFFF"},{"windowText","#000000"},{"base","#FFFFFF"},{"text","#000000"},
         {"button","#FFFFFF"},{"buttonText","#000000"},{"highlight","#000080"},{"highlightedText","#FFFFFF"},
         {"disabledText","#606060"},{"disabledBase","#FFFFFF"}}
    };
    for(const QVariantMap &colors:palettes) {
        check(invoke(hcProbe.get(),"apply",QVariant(colors)),"inject explicit synthetic HC roles");
        QTest::qWait(20);
        pairedContrast(hcProbe.get(),"brandFg","brandBg","brand-soft");
        pairedContrast(hcProbe.get(),"accentFg","accentBg","primary accent");
        pairedContrast(hcProbe.get(),"selectionFg","selectionBg","native selection");
        actualPair(navLabel,"color",navSurface,"color","formal activity label / selected surface");
        actualPair(navGlyph,"strokeColor",navSurface,"color","formal activity vector / selected surface");
        actualPair(toolText,"color",toolBg,"color","formal canvas active tool label / selected surface");
        for(const char *role:{"secondary","ghost","primary","tool","selectedTool","tab","list","cell"}) {
            QObject *control=hcProbe->property(role).value<QObject *>();
            if (verify(control!=nullptr,"real HC control exists"))
                pairedContrast(control,"resolvedText","resolvedFill",QString::fromLatin1(role));
        }
    }
    check(QMetaObject::invokeMethod(hcProbe.get(),"restore"),"restore actual appearance provider after synthetic check");

    // ZT98: a real editing task, not a skin sample. Read information and
    // operate an existing thin status light and two independent pumps with
    // the actual window, then place a real installed tank on a separate copy.
    const auto readBytes=[](const QString &path){ QFile f(path); return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray(); };
    const auto canvasNow=[&]() -> QObject* {
        auto *host=root->findChild<QObject*>("pageHost");
        return host ? host->property("item").value<QObject*>() : nullptr;
    };
    const auto openCanvasCopy=[&](const QString &name,const QString &path) {
        const QString source=QStringLiteral(HUAYAN_SOURCE_ROOT)+"/examples/projects/"+name;
        if (!QFile::copy(source,path)) return false;
        if (!invoke(root,"openProjectAt",QVariant(path)) || !invoke(root,"activatePage",QVariant(QStringLiteral("canvas")))) return false;
        QTest::qWait(450);
        return root->property("currentProjectFilePath").toString()==path && root->property("projectReady").toBool();
    };
    const auto actualClick=[&](QQuickItem *item) {
        if (!item || !item->isVisible() || !item->isEnabled()) return false;
        const QPoint c=item->mapToScene(QPointF(item->width()/2,item->height()/2)).toPoint();
        if (!QRect(QPoint(0,0),window->size()).contains(c)) return false;
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,c);
        QTest::qWait(130);
        return true;
    };
    const auto selectActual=[&](const QString &id) {
        auto *card=findItem(findItem,window->contentItem(),"canvasWidget_"+id);
        return actualClick(card) && root->property("selectedObjectId").toString()==id;
    };
    const auto rectInWindow=[](QQuickItem *item) {return item ? item->mapRectToScene(QRectF(0,0,item->width(),item->height())):QRectF();};
    const auto stripContract=[&](const QString &expectedId,const QString &expectedType) {
        QObject *c=canvasNow();
        auto *strip=findItem(findItem,window->contentItem(),"canvasReadingStrip");
        auto *title=findItem(findItem,window->contentItem(),"canvasReadingTitle");
        auto *detail=findItem(findItem,window->contentItem(),"canvasReadingDetail");
        auto *binding=findItem(findItem,window->contentItem(),"canvasReadingBinding");
        auto *pin=findItem(findItem,window->contentItem(),"canvasReadingPin");
        auto *view=c ? c->property("canvasViewportItem").value<QQuickItem*>() : nullptr;
        auto *card=findItem(findItem,window->contentItem(),"canvasWidget_"+expectedId);
        if (!strip || !title || !detail || !binding || !pin || !view || !card) return false;
        const auto stripRect=rectInWindow(strip);
        const auto scale=title->mapToScene(QPointF(1,0))-title->mapToScene(QPointF(0,0));
        const bool text=title->property("text").toString().contains(expectedType)
            && detail->property("text").toString().contains(QStringLiteral("非现场"));
        const bool geometry=!stripRect.intersects(rectInWindow(view))
            && stripRect.adjusted(-1,-1,1,1).contains(rectInWindow(binding))
            && stripRect.adjusted(-1,-1,1,1).contains(rectInWindow(pin))
            && std::abs(scale.x()-1.0)<0.001;
        const auto font=detail->property("font").value<QFont>();
        return text && geometry && font.pixelSize()>=12 && binding->isEnabled() && pin->isEnabled();
    };
    const auto bodyFor=[&](const QString &id) -> QQuickItem* {
        auto *card=findItem(findItem,window->contentItem(),"canvasWidget_"+id);
        auto *host=card ? findItem(findItem,card,"industrialComponentHost") : nullptr;
        if (!host || !host->property("ready").toBool()) return nullptr;
        for(auto *child:host->childItems())
            if(auto *body=child->property("item").value<QQuickItem*>()) return body;
        return nullptr;
    };
    const auto bodyImage=[&](const QString &id) {
        auto *body=bodyFor(id);
        if (!body) return QImage();
        const auto grab=body->grabToImage(QSize(180,90));
        if (!grab) return QImage();
        if (grab->image().isNull()) {
            QSignalSpy ready(grab.data(),&QQuickItemGrabResult::ready);
            if (!ready.wait(2000) && grab->image().isNull()) return QImage();
        }
        return grab->image();
    };
    const QString zt98Evidence=qEnvironmentVariable("HUAYAN_CANVAS_READING_EVIDENCE_DIR");
    const auto snap=[&](const QString &name) {
        if (!zt98Evidence.isEmpty()) check(window->grabWindow().save(QDir(zt98Evidence).filePath(name+".png")),"ZT98 actual window capture");
    };
    window->resize(1920,1080);
    const QString dual=dir.filePath("zt98-dual.hy");
    if (!verify(openCanvasCopy("dual-pump-monitoring-canonical.hy",dual),"ZT98 open actual dual-pump engineering copy")) return 1;
    auto *readingCanvas=canvasNow();
    if (!verify(readingCanvas!=nullptr,"ZT98 real editing canvas loaded")) return 1;
    const auto cleanBytes=readBytes(dual);
    const auto cleanDocument=controller.editingDocument();
    appearance.setDesired(QStringLiteral("Light"));
    QTest::qWait(120);
    check(!findItem(findItem,window->contentItem(),"canvasReadingBinding")->isEnabled(),"ZT98 empty selection has no stale action");
    if (!verify(selectActual("status-motor"),"ZT98 actual pointer selects the thin status light")) return 1;
    check(stripContract("status-motor",QStringLiteral("状态指示灯")),"ZT98 fixed readable context outside viewport for 58px authored status light");
    auto *statusBody=bodyFor("status-motor");
    auto *stateText=statusBody ? findItem(findItem,statusBody,"statusLightStateText") : nullptr;
    check(stateText && stateText->isVisible() && !stateText->property("text").toString().isEmpty()
        && rectInWindow(statusBody).contains(rectInWindow(stateText)),"ZT98 real industrial status text is present inside unobstructed body");
    const int fit=readingCanvas->property("canvasZoom").toInt();
    const QImage statusLight=bodyImage("status-motor");
    check(!statusLight.isNull(),"ZT98 actual status asset body rendered");
    snap("dual-light-fit");
    appearance.setDesired(QStringLiteral("Dark")); QTest::qWait(150);
    const QImage statusDark=bodyImage("status-motor");
    check(stripContract("status-motor",QStringLiteral("状态指示灯")) && !statusDark.isNull() && statusDark==statusLight
        && readingCanvas->property("canvasZoom").toInt()==fit,"ZT98 dark editor context changes but authored status body and zoom are identical");
    snap("dual-dark-fit");
    const auto screenContrast=[&]() {
        auto *strip=findItem(findItem,window->contentItem(),"canvasReadingStrip");
        auto *title=findItem(findItem,window->contentItem(),"canvasReadingTitle");
        auto *detail=findItem(findItem,window->contentItem(),"canvasReadingDetail");
        actualPair(title,"color",strip,"color","ZT98 actual selected reading title / surface");
        actualPair(detail,"color",strip,"color","ZT98 actual reading detail / surface");
    };
    screenContrast();
    check(invoke(hcProbe.get(),"apply",QVariant(palettes.first())),"ZT98 synthetic HC applies to actual selected strip");
    QTest::qWait(60); screenContrast();
    check(stripContract("status-motor",QStringLiteral("状态指示灯")) && bodyImage("status-motor")==statusLight,
          "ZT98 synthetic HC preserves authored asset, geometry and readable context");
    snap("dual-synthetic-hc");
    check(QMetaObject::invokeMethod(hcProbe.get(),"restore"),"ZT98 restore actual theme; not Windows HC qualification");
    QTest::qWait(80);
    check(QMetaObject::invokeMethod(readingCanvas,"resetCanvas"),"ZT98 actual 100 percent view command");
    QTest::qWait(100);
    check(readingCanvas->property("canvasZoom").toInt()==100 && stripContract("status-motor",QStringLiteral("状态指示灯")),
          "ZT98 100 percent view keeps independent reading controls");
    snap("dual-dark-100");
    check(QMetaObject::invokeMethod(readingCanvas,"fitCanvas"),"ZT98 return to fit for actual second object");
    QTest::qWait(100);
    if (!verify(selectActual("pump-01"),"ZT98 actual first pump pointer selection")) return 1;
    const QImage pumpDark=bodyImage("pump-01");
    check(stripContract("pump-01",QStringLiteral("工业泵")) && !pumpDark.isNull(),"ZT98 first pump real asset and non-scaled context");
    appearance.setDesired(QStringLiteral("Light")); QTest::qWait(140);
    check(bodyImage("pump-01")==pumpDark,"ZT98 old pump authored body unchanged by app theme");
    if (!verify(selectActual("pump-02"),"ZT98 actual second independent pump pointer selection")) return 1;
    check(stripContract("pump-02",QStringLiteral("工业泵")),"ZT98 second pump shows own context without stale first identity");
    auto *pump1=findItem(findItem,window->contentItem(),"canvasWidget_pump-01");
    if (!verify(pump1!=nullptr,"ZT98 real focusable first pump")) return 1;
    pump1->forceActiveFocus(); QTest::keyClick(window,Qt::Key_Return); QTest::qWait(100);
    check(root->property("selectedObjectId").toString()=="pump-01","ZT98 keyboard Enter selects same engineering object context");
    check(controller.editingDocument()==cleanDocument && readBytes(dual)==cleanBytes && !root->property("projectDirty").toBool(),
          "ZT98 theme, zoom, focus and selection are read-only engineering operations");
    auto *bind=findItem(findItem,window->contentItem(),"canvasReadingBinding");
    check(actualClick(bind) && root->property("selectedObjectId").toString()=="pump-01"
        && (root->property("activeInspectorTab").toString()=="binding" || root->property("activePageId").toString()=="bindings"),
        "ZT98 actual readable binding command preserves explicit selected identity");
    check(invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),"ZT98 return to real canvas");
    QTest::qWait(140);
    if (!verify(selectActual("status-motor"),"ZT98 reselect status light for existing version operation")) return 1;
    auto *pin=findItem(findItem,window->contentItem(),"canvasReadingPin");
    check(actualClick(pin) && pin->property("text").toString()==QStringLiteral("解冻")
        && !canvasNow()->property("selectedWidget").toMap().value("inherit").toBool(),"ZT98 actual freeze applies only to the selected real instance");
    pin->forceActiveFocus(); QTest::keyClick(window,Qt::Key_Space); QTest::qWait(130);
    check(pin->property("text").toString()==QStringLiteral("冻结")
        && canvasNow()->property("selectedWidget").toMap().value("inherit").toBool(),"ZT98 keyboard Space unfreezes the same real instance");
    QVariant zt98Saved;
    if (!verify(QMetaObject::invokeMethod(root,"saveActivePage",Q_RETURN_ARG(QVariant,zt98Saved)) && zt98Saved.toBool(),"ZT98 save isolated copy after deliberate version actions")) return 1;

    const QString tank=dir.filePath("zt98-tank.hy");
    if (!verify(openCanvasCopy("tank-level-monitoring-canonical.hy",tank),"ZT98 actual separate non-pump engineering copy")) return 1;
    const QByteArray tankBytes=readBytes(tank);
    readingCanvas=canvasNow();
    QVariantMap installedTank;
    for(const QVariant &v:controller.assetCatalog().value("components").toList()){
        const auto m=v.toMap(); if(m.value("id").toString()=="component.industrial.tank"){installedTank=m;break;}
    }
    if (!verify(!installedTank.isEmpty(),"ZT98 real installed tank catalog identity")) return 1;
    installedTank.insert("fromAssetCatalog",true); installedTank.insert("catalogSource","installed");
    installedTank.insert("displayName",QStringLiteral("储罐98"));
    QVariant inserted;
    if (!verify(QMetaObject::invokeMethod(readingCanvas,"insertCanvasComponent",Q_RETURN_ARG(QVariant,inserted),
        Q_ARG(QVariant,QVariant(installedTank)),Q_ARG(QVariant,QVariant(1150)),Q_ARG(QVariant,QVariant(425))) && inserted.toBool(),
        "ZT98 place genuine installed industrial tank in isolated copy")) return 1;
    QTest::qWait(150);
    const QString tankId=readingCanvas->property("selectedWidget").toMap().value("id").toString();
    if (!verify(!tankId.isEmpty() && selectActual(tankId),"ZT98 actual pointer selects the new real tank")) return 1;
    const auto authoredTank=controller.editingDocument(); const QImage tankLight=bodyImage(tankId);
    check(stripContract(tankId,QStringLiteral("储罐")) && !tankLight.isNull(),"ZT98 genuine tank status and context visible");
    appearance.setDesired(QStringLiteral("Dark")); QTest::qWait(140);
    check(bodyImage(tankId)==tankLight && controller.editingDocument()==authoredTank && readBytes(tank)==tankBytes
        && root->property("projectDirty").toBool(),"ZT98 tank body, authored geometry and unsaved engineering change survive theme");
    snap("tank-dark-fit");
    window->resize(1280,720); QTest::qWait(140);
    check(stripContract(tankId,QStringLiteral("储罐")),"ZT98 1280 context actions remain wholly inside its non-overlay strip");
    snap("tank-dark-1280");
    window->resize(640,720); QTest::qWait(180);
    check(stripContract(tankId,QStringLiteral("储罐")),"ZT98 compact 640 context actions remain wholly inside its non-overlay strip");
    snap("tank-dark-640");
    auto *compactDetail=findItem(findItem,window->contentItem(),"canvasReadingDetail");
    if (!verify(compactDetail && compactDetail->property("activeFocusOnTab").toBool(),
            "ZT98 compact elided detail is keyboard-focusable, not a mouse-only tooltip")) return 1;
    compactDetail->forceActiveFocus(); QTest::qWait(100);
    check(window->activeFocusItem()==compactDetail && compactDetail->property("font").value<QFont>().underline(),
          "ZT98 actual keyboard focus visible on full-detail tooltip trigger");
    snap("tank-dark-640-detail");
    QTest::keyClick(window,Qt::Key_Tab); QTest::qWait(60);
    check(window->activeFocusItem()==findItem(findItem,window->contentItem(),"canvasReadingBinding"),
          "ZT98 Tab exits detail to real next binding command");
    return failures==0?0:1;
}
