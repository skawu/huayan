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
    check(findVisibleText(findVisibleText,window->contentItem(),QStringLiteral("数值 · 可绑定")),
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

    // ZT101: real engineering actions distinguish author values, binding
    // source, fallback and unavailable observation. Do not substitute a
    // sample binding for the actual selected project's canonical one.
    window->resize(1920,1080); QTest::qWait(150);
    const auto zt101Snap=[&](const QString &name) {
        const QString dirPath=qEnvironmentVariable("HUAYAN_PROPERTY_SOURCE_EVIDENCE_DIR");
        if (!dirPath.isEmpty()) check(window->grabWindow().save(QDir(dirPath).filePath(name+".png")),"ZT101 actual formal window capture");
    };
    const auto writeText=[&](QQuickItem *field,const QString &value) {
        if (!field || !field->isEnabled()) return false;
        field->forceActiveFocus(); QTest::qWait(40);
        QTest::keyClick(window,Qt::Key_A,Qt::ControlModifier);
        QTest::keyClick(window,Qt::Key_Delete);
        for (QChar c:value) {
            if (c=='.') QTest::keyClick(window,Qt::Key_Period);
            else QTest::keyClick(window,c.toLatin1());
        }
        QTest::keyClick(window,Qt::Key_Return); QTest::qWait(160);
        return true;
    };
    const auto countNamed=[](auto &&self,QQuickItem *item,const QString &name)->int {
        int n=item->objectName()==name && item->isVisible() ? 1 : 0;
        for(auto *child:item->childItems()) n+=self(self,child,name);
        return n;
    };
    const auto selectCombo=[&](QQuickItem *combo,int index) {
        if (!combo || !combo->isEnabled() || index<0 || index>=combo->property("count").toInt()) return false;
        const int beforeIndex=combo->property("currentIndex").toInt();
        if (beforeIndex==index) return true; // already selected by the actual form
        combo->forceActiveFocus(); QTest::qWait(40);
        const int distance=index-beforeIndex;
        for (int i=0;i<std::abs(distance);++i)
            QTest::keyClick(window,distance>0?Qt::Key_Down:Qt::Key_Up);
        QTest::qWait(100);
        std::printf("ZT101 Combo %s before=%d wanted=%d actual=%d text=%s\n",
            combo->objectName().toUtf8().constData(),beforeIndex,index,combo->property("currentIndex").toInt(),
            combo->property("currentText").toString().toUtf8().constData());
        return combo->property("currentIndex").toInt()==index;
    };
    const auto pressButton=[&](QQuickItem *button) {
        if (!button || !button->isVisible() || !button->isEnabled()) return false;
        button->forceActiveFocus(); QTest::qWait(30); QTest::keyClick(window,Qt::Key_Space); QTest::qWait(160);
        return true;
    };
    const auto activePageItem=[&]() -> QQuickItem* {
        const auto *host=root->findChild<QObject*>("pageHost");
        return host ? host->property("item").value<QQuickItem*>() : nullptr;
    };
    const auto sourceText=[&](const QString &property) {
        auto *label=findItem(findItem,window->contentItem(),"inspSource_"+property);
        return label ? label->property("text").toString() : QString();
    };
    // The previous test has a real, unsaved nonpump asset; retain this
    // engineering copy for a later genuine binding with no fallback.
    if (!verify(actualClick(findItem(findItem,window->contentItem(),"topbar-save")) && !root->property("projectDirty").toBool(),
        "ZT101 saves the existing isolated tank copy before changing project")) return 1;
    const QString propCopy=dir.filePath("zt101-dual.hy");
    if (!verify(openCanvasCopy("dual-pump-monitoring-canonical.hy",propCopy),"ZT101 open genuine dual-pump authored engineering copy")) return 1;
    appearance.setDesired(QStringLiteral("Light"));
    root->setProperty("activeInspectorTab","properties");
    QTest::qWait(150);
    if (!verify(selectActual("status-motor"),"ZT101 select genuine status light by actual pointer")) return 1;
    check(countNamed(countNamed,window->contentItem(),"inspProp_label")==1
        && countNamed(countNamed,window->contentItem(),"inspProp_showLabel")==1,
        "ZT101 overlapping editable/bindable declarations render exactly one control each");
    auto *header=findItem(findItem,window->contentItem(),"inspDesignSourceHeader");
    check(header && header->property("text").toString().contains(QStringLiteral("现场观测：—"))
        && sourceText("state").contains("motor_status") && sourceText("state").contains("value"),
        "ZT101 real existing Tag/path distinguished from unobserved site");
    zt101Snap("status-one-property");
    const QVariantMap beforeStatus=controller.editingItem("status-motor");
    auto *showLabel=findItem(findItem,window->contentItem(),"inspProp_showLabel");
    if (!verify(showLabel && showLabel->property("checked").toBool(),"ZT101 actual typed bool editor presents configured true")) return 1;
    check(actualClick(showLabel),"ZT101 actual pointer toggles one bool design editor");
    const QVariantMap toggled=controller.editingItem("status-motor");
    check(!toggled.value("properties").toMap().value("showLabel").toBool()
        && toggled.value("properties").toMap().value("showLabel").userType()==QMetaType::Bool
        && toggled.value("bindingModels")==beforeStatus.value("bindingModels")
        && root->property("activePageId").toString()=="canvas","ZT101 bool stored once, no route change or source mutation");
    auto *labelEdit=findItem(findItem,window->contentItem(),"inspProp_label");
    check(writeText(labelEdit,QStringLiteral("Label101")),"ZT101 actual keyboard edits asset label");
    const auto editedStatus=controller.editingItem("status-motor");
    check(editedStatus.value("properties").toMap().value("label").toString()=="Label101"
        && editedStatus.value("label")==beforeStatus.value("label")
        && editedStatus.value("bindingModels")==beforeStatus.value("bindingModels"),
        "ZT101 label is the asset design property, not the widget name or binding");
    // Two independent same-type pumps and a member-referenced reading:
    // display the established typed false fallback and the unobserved member
    // source without treating either as the current field observation.
    if (!verify(selectActual("pump-01"),"ZT101 actual first pump selection")) return 1;
    check(sourceText("hasAlarm").contains("false") && sourceText("hasAlarm").contains(QStringLiteral("布尔")),
          "ZT101 existing boolean false fallback is a configured value, not empty");
    if (!verify(selectActual("metric-pressure"),"ZT101 actual member-referenced metric selection")) return 1;
    check(sourceText("value").contains(QStringLiteral("成员：")) && !sourceText("value").contains(QStringLiteral("未绑定"))
        && findItem(findItem,window->contentItem(),"canvasReadingDetail")->property("text").toString().contains(QStringLiteral("成员引用"))
        && !findItem(findItem,window->contentItem(),"canvasReadingDetail")->property("text").toString().contains(QStringLiteral("未绑定")),
          "ZT101 actual member source aligns Inspector and canvas reading, not misidentified as unbound");
    zt101Snap("member-source");
    const QVariantMap pressureBefore=controller.editingItem("metric-pressure");
    if (!verify(selectActual("metric-flow"),"ZT101 actual other metric selection")) return 1;
    check(countNamed(countNamed,window->contentItem(),"inspProp_value")==1
        && sourceText("value").contains("flow_rate") && sourceText("value").contains("86.5"),
        "ZT101 other object has its own Tag and configured fallback");
    const QVariantMap flowBefore=controller.editingItem("metric-flow");
    auto *valueEdit=findItem(findItem,window->contentItem(),"inspProp_value");
    check(writeText(valueEdit,"42.75"),"ZT101 actual numeric design edit");
    check(controller.editingItem("metric-flow").value("properties").toMap().value("value").toDouble()==42.75
        && controller.editingItem("metric-flow").value("bindingModels")==flowBefore.value("bindingModels")
        && controller.editingItem("metric-pressure")==pressureBefore,
        "ZT101 numeric design value changes only selected metric, leaves existing source/fallback and other metric");
    zt101Snap("tag-source-design-value");
    check(actualClick(findItem(findItem,window->contentItem(),"canvasReadingBinding"))
        && root->property("activeInspectorTab").toString()=="binding",
        "ZT101 actual colocated binding action reaches existing Inspector editor");
    if (!verify(actualClick(findItem(findItem,window->contentItem(),"openSelectedBindingEditor"))
        && root->property("activePageId").toString()=="bindings", "ZT101 one explicit jump to complex binding editor")) return 1;
    auto *p15=activePageItem();
    if (!verify(p15 && p15->property("bindingWidgetId").toString()=="metric-flow","ZT101 same canonical binding target after jump")) return 1;
    check(p15->property("bindingProperty").toString()=="value"
        && p15->property("bindingTag").toString()=="flow_rate"
        && p15->property("bindingFallback").toString()=="86.5",
        "ZT101 entering existing property hydrates its real source and fallback, not first project Tag");
    zt101Snap("binding-existing-source");
    auto propertyOptions=p15->property("bindingPropertyOptions").toStringList();
    if(propertyOptions.isEmpty()) for(const QVariant &p:p15->property("bindingPropertyOptions").toList()) propertyOptions<<p.toString();
    auto *combo=findItem(findItem,p15,"bindingPropertyCombo");
    std::printf("ZT101 property options=%s current=%s count=%d\n",propertyOptions.join(",").toUtf8().constData(),
        p15->property("bindingProperty").toString().toUtf8().constData(),combo?combo->property("count").toInt():-1);
    if (!verify(propertyOptions.contains("status") && selectCombo(combo,propertyOptions.indexOf("status"))
        && p15->property("bindingProperty").toString()=="status"
        && selectCombo(combo,propertyOptions.indexOf("value")) && p15->property("bindingProperty").toString()=="value"
        && combo->property("displayText").toString()==QStringLiteral("数值")
        && p15->property("bindingTag").toString()=="flow_rate"
        && p15->property("bindingFallback").toString()=="86.5",
        "ZT101 actual property chooser switches and restores stable value identity while displaying business name")) {
        zt101Snap("property-selection-fail");
        return 1;
    }
    auto *tagsCombo=findItem(findItem,p15,"bindingTagCombo");
    const auto filtered=p15->property("filteredTags").toList();
    int flowIndex=-1;
    for(int i=0;i<filtered.size();++i)
        if(filtered.at(i).toString()=="flow_rate" || filtered.at(i).toMap().value("name").toString()=="flow_rate") flowIndex=i;
    if (!verify(selectCombo(tagsCombo,flowIndex) && p15->property("bindingTag").toString()=="flow_rate",
        "ZT101 actual Tag chooser selects the existing source")) return 1;
    auto *typeCombo=findItem(findItem,p15,"bindingFallbackTypeCombo");
    if (!verify(selectCombo(typeCombo,1),"ZT101 actual typed numeric fallback selector")) return 1;
    auto *fb=findItem(findItem,p15,"bindingFallbackField");
    const auto trySwitch=[&](Qt::Key key) {
        combo->forceActiveFocus(); QTest::keyClick(window,key); QTest::qWait(150);
        return !p15->property("pendingPropertyChange").toString().isEmpty();
    };
    check(writeText(fb,"bad") && trySwitch(Qt::Key_Down)
        && p15->property("bindingProperty").toString()=="value"
        && p15->property("pendingPropertyChange").toString()=="status",
        "ZT101 switching an edited property asks instead of carrying a stale draft");
    check(pressButton(findItem(findItem,p15,"applyAndSwitchBindingProperty"))
        && p15->property("bindingProperty").toString()=="value"
        && p15->property("pendingPropertyChange").toString()=="status"
        && !p15->property("bindingFallbackError").toString().isEmpty(),
        "ZT101 invalid fallback cannot apply or switch property");
    check(pressButton(findItem(findItem,p15,"cancelBindingPropertyChange"))
        && p15->property("pendingPropertyChange").toString().isEmpty()
        && p15->property("bindingFallback").toString()=="bad",
        "ZT101 cancel keeps the current unapplied draft");
    check(writeText(fb,"0") && trySwitch(Qt::Key_Down),
        "ZT101 edit zero then request another property with explicit choice");
    const auto visibleInViewport=[&](QQuickItem *item,QQuickItem *viewport) {
        if(!item || !viewport || !item->isVisible()) return false;
        const QPointF pos=item->mapToItem(viewport,QPointF(0,0));
        return pos.x() >= -1 && pos.y() >= -1
            && pos.x()+item->width() <= viewport->width()+1
            && pos.y()+item->height() <= viewport->height()+1;
    };
    auto *bindingViewport=findItem(findItem,p15,"bindingEditorScroll");
    auto *bindingCard=findItem(findItem,p15,"bindingConfigurationCard");
    auto *applyChoice=findItem(findItem,p15,"applyAndSwitchBindingProperty");
    auto *discardChoice=findItem(findItem,p15,"discardAndSwitchBindingProperty");
    auto *cancelChoice=findItem(findItem,p15,"cancelBindingPropertyChange");
    check(applyChoice && discardChoice && cancelChoice
        && applyChoice->property("variant").toString()=="primary"
        && discardChoice->property("variant").toString()=="secondary"
        && cancelChoice->property("variant").toString()=="ghost",
        "ZT101 desktop pending choices express distinct primary/secondary/cancel hierarchy");
    for(int width:{1920,1280,640}) {
        window->resize(width,width==1920?1080:width==1280?768:600); QTest::qWait(180);
        applyChoice->forceActiveFocus(); QTest::qWait(120);
        check(bindingCard && bindingCard->width() <= 761 && visibleInViewport(applyChoice,bindingViewport)
            && applyChoice->property("showsFocusRing").toBool(),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" readable form with actual focused primary visible").toUtf8().constData());
        zt101Snap("pending-"+QString::number(width));
        QTest::keyClick(window,Qt::Key_Tab); QTest::qWait(120);
        check(discardChoice->hasActiveFocus() && visibleInViewport(discardChoice,bindingViewport),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" real Tab reaches visible discard").toUtf8().constData());
        QTest::keyClick(window,Qt::Key_Tab); QTest::qWait(120);
        check(cancelChoice->hasActiveFocus() && visibleInViewport(cancelChoice,bindingViewport),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" real Tab reaches visible cancel").toUtf8().constData());
        auto *clearControl=findItem(findItem,p15,"clearFallbackButton");
        auto *submitControl=findItem(findItem,p15,"applyBindingButton");
        auto *memberControl=findItem(findItem,p15,"applyMemberBindingButton");
        clearControl->forceActiveFocus(); QTest::qWait(120);
        const QPointF clearInCard=clearControl->mapToItem(bindingCard,QPointF());
        check(visibleInViewport(clearControl,bindingViewport) && clearInCard.y()+clearControl->height()<=bindingCard->height(),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" clear fallback no longer clipped by fixed card").toUtf8().constData());
        submitControl->forceActiveFocus(); QTest::qWait(120);
        check(visibleInViewport(submitControl,bindingViewport),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" submit actual focused and visible").toUtf8().constData());
        zt101Snap("submit-"+QString::number(width));
        auto *memberChoice=findItem(findItem,p15,"bindingMemberChoice");
        if (p15->property("selectedMemberConnectionId").toString().isEmpty()) {
            check(memberChoice && memberChoice->property("displayText").toString().contains(QStringLiteral("请选择")),
                "ZT101 member selection has honest unselected placeholder");
            const int memberIndex=memberChoice->property("currentIndex").toInt();
            check(selectCombo(memberChoice,memberIndex==0?1:0)
                && !p15->property("selectedMemberConnectionId").toString().isEmpty(),
                "ZT101 actual keyboard selects measurement member without applying");
        }
        memberControl->forceActiveFocus();QTest::qWait(120);
        check(memberControl->isEnabled() && memberControl->hasActiveFocus()
            && visibleInViewport(memberControl,bindingViewport),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" selected member action visible and focused").toUtf8().constData());
        zt101Snap("member-action-"+QString::number(width));
        const QPointF memberInCard=memberControl->mapToItem(bindingCard,QPointF());
        check(memberInCard.x()>=0 && memberInCard.x()+memberControl->width()<=bindingCard->width()
            && memberInCard.y()+memberControl->height()<=bindingCard->height(),
            (QStringLiteral("ZT101 desktop width ")+QString::number(width)+" member action inside content-height card").toUtf8().constData());
    }
    window->resize(1920,1080); QTest::qWait(180);
    applyChoice->forceActiveFocus();QTest::qWait(120);
    zt101Snap("pending-property-choice");
    check(pressButton(findItem(findItem,p15,"applyAndSwitchBindingProperty"))
        && p15->property("bindingProperty").toString()=="status",
        "ZT101 valid zero applied to original value before switching");
    check(writeText(fb,"notapplied") && trySwitch(Qt::Key_Up)
        && pressButton(findItem(findItem,p15,"discardAndSwitchBindingProperty"))
        && p15->property("bindingProperty").toString()=="value"
        && p15->property("bindingFallback").toString()=="0",
        "ZT101 discard changes only the unapplied second property form, preserves configured zero");
    const auto bindingList=p15->property("bindingList").toList();
    bool statusCreated=false;
    for(const auto& row:bindingList)
        if(row.toMap().value("propertyName").toString()=="status") statusCreated=true;
    check(!statusCreated,"ZT101 discarded unbound status draft has no authority write");
    // The actual selected value remains hydrated after switching.

    auto *fbReading=findItem(findItem,p15,"bindingFallbackReading");
    check(fbReading && fbReading->property("text").toString().contains(QStringLiteral("0（数值）"))
        && !fbReading->property("text").toString().contains(QStringLiteral("未配置")),
        "ZT101 zero is visible as configured numeric fallback");
    zt101Snap("fallback-zero");
    check(pressButton(findItem(findItem,p15,"clearFallbackButton"))
        && fbReading->property("text").toString().contains(QStringLiteral("本次清空")),
        "ZT101 clear is explicit unapplied operation");
    check(pressButton(findItem(findItem,p15,"applyBindingButton"))
        && fbReading->property("text").toString().contains(QStringLiteral("已清空（无回退）")),
        "ZT101 committed cleared sentinel differs from unconfigured and zero");
    zt101Snap("fallback-cleared");
    check(selectCombo(typeCombo,1) && writeText(fb,"0")
        && pressButton(findItem(findItem,p15,"applyBindingButton")),"ZT101 restore numeric zero via same editor for persistence check");
    if (!verify(actualClick(findItem(findItem,p15,"returnToSelectedBindingCanvas")),"ZT101 actual return-to-original-widget command")) return 1;
    QTest::qWait(450);
    check(root->property("activePageId").toString()=="canvas" && root->property("selectedObjectId").toString()=="metric-flow",
        "ZT101 return restores the same selected stable object rather than another metric");
    check(sourceText("value").contains(QStringLiteral("0（数值）")),"ZT101 original Inspector immediately shows new canonical fallback projection");
    check(actualClick(findItem(findItem,window->contentItem(),"topbar-save")) && !root->property("projectDirty").toBool(),
          "ZT101 actual save commits the intended engineering copy");
    check(invoke(root,"openProjectAt",QVariant(propCopy)) && invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),
        "ZT101 reopen same saved engineering copy");
    QTest::qWait(450);
    if (!verify(selectActual("metric-flow"),"ZT101 actual reselect persistent metric")) return 1;
    check(controller.editingItem("metric-flow").value("properties").toMap().value("value").toDouble()==42.75
        && sourceText("value").contains(QStringLiteral("0（数值）"))
        && controller.editingItem("metric-pressure").value("properties")==pressureBefore.value("properties"),
        "ZT101 re-open retains selected static value/zero fallback and independent member metric");
    // Switch modes through the actual global command. No observed sample is
    // inferred, and no project changes arise from presentation preference.
    auto *mode=findItem(findItem,window->contentItem(),"topbar-simulationMode");
    const auto beforeMode=readBytes(propCopy);
    check(mode && mode->property("text").toString().contains(QStringLiteral("预览：")) && actualClick(mode)
        && !root->property("projectDirty").toBool() && readBytes(propCopy)==beforeMode,
        "ZT101 explicit mode switch does not mutate engineering or create observed data");
    check(findItem(findItem,window->contentItem(),"inspDesignSourceHeader")->property("text").toString().contains(QStringLiteral("现场观测：—")),
        "ZT101 offline and simulated design modes retain unavailable observation");
    zt101Snap("no-field-observation");
    // Reuse the saved non-pump copy and verify distinct genuine new tank;
    // no new source is fabricated to demonstrate a missing fallback.
    check(invoke(root,"openProjectAt",QVariant(tank)) && invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),
        "ZT101 actual reopen non-pump copy");
    QTest::qWait(400);
    if (!verify(selectActual(tankId),"ZT101 actual reselect the saved non-pump object")) return 1;
    if (root->property("activeInspectorTab").toString()!="properties") {
        auto *propertiesTab=findVisibleText(findVisibleText,window->contentItem(),QStringLiteral("属性"));
        check(actualClick(propertiesTab),"ZT101 actual properties tab opens non-pump Inspector");
    }
    check(countNamed(countNamed,window->contentItem(),"inspProp_level")==1
        && sourceText("level").contains(QStringLiteral("未绑定")),
        "ZT101 new real tank level has one editor, an unbound source and no fabricated fallback");
    zt101Snap("tank-unbound");
    check(actualClick(findItem(findItem,window->contentItem(),"canvasReadingBinding")),
        "ZT101 real non-pump binding action after save/reopen");
    if (!verify(actualClick(findItem(findItem,window->contentItem(),"openSelectedBindingEditor"))
        && root->property("activePageId").toString()=="bindings","ZT101 non-pump explicit logical editor")) return 1;
    p15=activePageItem();
    if (!verify(p15 && p15->property("bindingWidgetId").toString()==tankId,
        "ZT101 exact non-pump object identity after jump")) return 1;
    auto tankOptions=p15->property("bindingPropertyOptions").toStringList();
    if(tankOptions.isEmpty()) for(const QVariant &p:p15->property("bindingPropertyOptions").toList()) tankOptions<<p.toString();
    if (!verify(tankOptions.contains("level") && selectCombo(findItem(findItem,p15,"bindingPropertyCombo"),tankOptions.indexOf("level")),
        "ZT101 reopened installed asset has actual declared level property, not transient stale allowlist")) return 1;
    int levelTag=-1; const auto tankTags=p15->property("filteredTags").toList();
    for(int i=0;i<tankTags.size();++i)
        if(tankTags.at(i).toString()=="tank_level" || tankTags.at(i).toMap().value("name").toString()=="tank_level") levelTag=i;
    if (!verify(selectCombo(findItem(findItem,p15,"bindingTagCombo"),levelTag)
        && p15->property("bindingTag").toString()=="tank_level"
        && p15->property("bindingFallbackEditState").toInt()==0,
        "ZT101 select actual tank point without inventing fallback")) return 1;
    check(pressButton(findItem(findItem,p15,"applyBindingButton"))
        && findItem(findItem,p15,"bindingFallbackReading")->property("text").toString().contains(QStringLiteral("未配置")),
        "ZT101 new real tank binding has explicitly unconfigured fallback, not zero or cleared");
    zt101Snap("tank-bound-no-fallback");
    if (!verify(actualClick(findItem(findItem,p15,"returnToSelectedBindingCanvas")),"ZT101 non-pump return to original object")) return 1;
    QTest::qWait(450);
    check(root->property("selectedObjectId").toString()==tankId
        && sourceText("level").contains("tank_level")
        && sourceText("level").contains(QStringLiteral("未配置")),
        "ZT101 non-pump source and no fallback align in Inspector on return");
    if (!verify(actualClick(findItem(findItem,window->contentItem(),"topbar-save")) && !root->property("projectDirty").toBool(),
        "ZT101 actual save tank binding")) return 1;
    check(invoke(root,"openProjectAt",QVariant(tank)) && invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),"ZT101 reopen saved tank binding");
    QTest::qWait(450);
    if (!verify(selectActual(tankId),"ZT101 select reopened independent tank")) return 1;
    check(sourceText("level").contains("tank_level") && sourceText("level").contains(QStringLiteral("未配置")),
        "ZT101 tank persisted real source with no fallback");
    // Read-only source review on a separate real canonical engineering copy:
    // a disabled Tag, a missing live-design Tag, and a draft member with a
    // disabled same-property Tag. Do not write/enable either source via UI.
    const QString sourceFixture=dir.filePath("zt101-source-states.hy");
    QJsonObject fixture=QJsonDocument::fromJson(readBytes(QStringLiteral(HUAYAN_SOURCE_ROOT)+"/examples/projects/dual-pump-monitoring-canonical.hy")).object();
    QJsonObject content=fixture["content"].toObject();
    QJsonObject presentation=content["presentation"].toObject();
    QJsonArray sourcePages=presentation["pages"].toArray();
    QJsonObject sourcePage=sourcePages[0].toObject();
    QJsonArray sourceItems=sourcePage["items"].toArray();
    for(int i=0;i<sourceItems.size();++i) {
        QJsonObject item=sourceItems[i].toObject();
        const auto id=item["id"].toString();
        QJsonArray models=item["bindingModels"].toArray();
        if(id=="metric-flow" || id=="status-motor") {
            auto model=models[0].toObject();
            if(id=="metric-flow") model["enabled"]=false;
            else model["sourceRef"]=QStringLiteral("missing.source.tag");
            models[0]=model;
        } else if(id=="metric-pressure") {
            QJsonObject disabled{{"enabled",false},{"id",QStringLiteral("bm.pressure.disabled")},
                {"sourceType",QStringLiteral("tag")},{"sourceRef",QStringLiteral("pressure")},
                {"sourcePath",QStringLiteral("value")},{"targetProperty",QStringLiteral("value")},
                {"transformExpression",QString()},{"options",QJsonObject{}}};
            models.append(disabled);
        } else if(id=="pump-01") {
            // Actual two active sources on one property are a diagnostic
            // draft, not a validated/releasable engineering configuration.
            QJsonObject conflicting{{"enabled",true},{"id",QStringLiteral("bm.pump.pressure.conflict")},
                {"sourceType",QStringLiteral("tag")},{"sourceRef",QStringLiteral("pressure")},
                {"sourcePath",QStringLiteral("value")},{"targetProperty",QStringLiteral("dischargePressure")},
                {"transformExpression",QString()},{"options",QJsonObject{}}};
            models.append(conflicting);
        }
        item["bindingModels"]=models;sourceItems[i]=item;
    }
    sourcePage["items"]=sourceItems;sourcePages[0]=sourcePage;
    presentation["pages"]=sourcePages;content["presentation"]=presentation;fixture["content"]=content;
    QFile sourceFile(sourceFixture);
    const QByteArray beforeSourceFixture=QJsonDocument(fixture).toJson(QJsonDocument::Compact);
    if(!verify(sourceFile.open(QIODevice::WriteOnly) && sourceFile.write(beforeSourceFixture)==beforeSourceFixture.size(),
        "ZT101 separate canonical source-state diagnostic engineering fixture")) return 1;
    sourceFile.close();
    if(!verify(invoke(root,"openProjectAt",QVariant(sourceFixture)) && invoke(root,"activatePage",QVariant(QStringLiteral("canvas"))),
        "ZT101 open actual source-state diagnostic engineering copy")) return 1;
    QTest::qWait(450);root->setProperty("activeInspectorTab",QStringLiteral("properties"));QTest::qWait(100);
    const auto canvasReading=[&]() {
        auto *detail=findItem(findItem,window->contentItem(),"canvasReadingDetail");
        return detail?detail->property("text").toString():QString();
    };
    if(!verify(selectActual("metric-flow"),"ZT101 select real disabled Tag object")) return 1;
    check(sourceText("value").contains(QStringLiteral("已禁用点位")) && canvasReading().contains(QStringLiteral("已禁用点位"))
        && !canvasReading().contains(QStringLiteral("未绑定")) && !canvasReading().contains(QStringLiteral("来源冲突")),
        "ZT101 disabled canonical Tag is visibly disabled in both Inspector and canvas, not unbound or active");
    zt101Snap("disabled-tag");
    if(!verify(selectActual("status-motor"),"ZT101 select real missing Tag object")) return 1;
    check(sourceText("state").contains(QStringLiteral("点位缺失")) && sourceText("state").contains("missing.source.tag")
        && canvasReading().contains(QStringLiteral("缺失")) && !canvasReading().contains(QStringLiteral("未绑定")),
        "ZT101 missing source remains configured but unresolved on both presentations");
    zt101Snap("missing-tag");
    if(!verify(selectActual("metric-pressure"),"ZT101 select draft member and disabled same-target Tag")) return 1;
    check(sourceText("value").contains(QStringLiteral("成员：")) && sourceText("value").contains(QStringLiteral("未解析"))
        && sourceText("value").contains(QStringLiteral("已禁用点位")) && canvasReading().contains(QStringLiteral("成员引用"))
        && canvasReading().contains(QStringLiteral("已禁用点位")) && canvasReading().contains(QStringLiteral("未解析"))
        && !canvasReading().contains(QStringLiteral("来源冲突")) && !sourceText("value").contains(QStringLiteral("来源冲突")),
        "ZT101 inactive same-property Tag does not masquerade as live-source conflict or hide unresolved draft member");
    zt101Snap("disabled-tag-active-member");
    if(!verify(selectActual("pump-01"),"ZT101 select actual conflicting-source diagnostic draft")) return 1;
    check(sourceText("dischargePressure").contains(QStringLiteral("来源冲突")) && canvasReading().contains(QStringLiteral("来源冲突")),
        "ZT101 two real active same-property sources are still explicitly conflicting on both presentations");
    zt101Snap("active-source-conflict");
    check(!root->property("projectDirty").toBool() && readBytes(sourceFixture)==beforeSourceFixture,
        "ZT101 source-only review neither edits nor rewrites the diagnostic engineering copy");
    return failures==0?0:1;
}
