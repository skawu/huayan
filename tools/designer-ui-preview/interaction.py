from PySide6.QtGui import QGuiApplication
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickWindow
from PySide6.QtCore import QUrl, QPoint, QPointF, Qt, QTimer, QObject
from PySide6.QtTest import QTest
from pathlib import Path
import sys
app=QGuiApplication(sys.argv);e=QQmlApplicationEngine();e.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))));w=e.rootObjects()[0]
checks=0
def require(condition, label):
    global checks
    assert condition,label
    checks+=1; print("PASS",label,flush=True)
def find(name):
    def visit(item):
        if item.objectName()==name and item.isVisible(): return item
        for k in item.childItems():
            r=visit(k)
            if r:return r
    r=visit(w.contentItem());assert r is not None,name;return r
def point(name):
    item=find(name);return item.mapToScene(QPointF(item.width()/2,item.height()/2)).toPoint()
def click(name):
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,point(name));QTest.qWait(90)
def key(k,mods=Qt.KeyboardModifier.NoModifier):
    QTest.keyClick(w,k,mods);QTest.qWait(100)
def click_menu(name):
    click("overflowMenu")
    menu=w.findChild(QObject,"compactMenu");assert menu and menu.property("visible") and menu.property("width")>=200
    item=w.findChild(QObject,name);assert item and item.property("width")>=180 and item.property("text")
    pos=item.mapToScene(QPointF(item.width()/2,item.height()/2)).toPoint()
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pos);QTest.qWait(120)
def enter(name,text):
    click(name);key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier)
    for ch in text:
        QTest.keyClick(w,Qt.Key(ord(ch.upper())) if ch.isalpha() else ord(ch))
    QTest.qWait(80)
def variant(name):
    v=w.property(name)
    return v.toVariant() if hasattr(v,"toVariant") else v
def snap(name):
    QTest.qWait(120);img=w.grabWindow();assert not img.isNull();img.save(str(Path(__file__).parent/"evidence"/name))
def check():
    try:
        w.resize(1280,720);QTest.qWait(100)
        click("newProject");require(w.property("page")==1 and w.property("wizardStep")==1,"new wizard step1")
        require(not find("wizardNext").property("enabled"),"empty name disables Next")
        enter("wizardNameField","TANK1")
        require(w.property("wizardName").lower()=="tank1","name entry retained")
        click("wizardKindBox");key(Qt.Key.Key_Down);key(Qt.Key.Key_Return)
        require(w.property("wizardKind")=="tank","actual dropdown selects nonpump")
        click("wizardNext");require(w.property("wizardStep")==2,"wizard confirmation");snap("r02-wizard-confirm.png")
        click("wizardBack");require(w.property("wizardStep")==1 and w.property("wizardKind")=="tank" and w.property("wizardName").lower()=="tank1","Back retains name/type")
        click("wizardNext");click("createExample")
        snap("r02-nonpump-overview.png");require(w.property("projectOpen") and w.property("projectKind")=="tank" and len(variant("devices"))==2 and w.property("currentProject").lower()=="tank1","nonpump project created in memory");firstId=w.property("projectId")
        key(Qt.Key.Key_3,Qt.KeyboardModifier.ControlModifier);require(w.property("page")==10,"Ctrl+3 canvas")
        click("device1");require(w.property("selectedId")=="T-102","actual second tank selected")
        before=variant("devices")[1]["x"];pt=point("device1");dest=pt+QPoint(22,12)
        QTest.mousePress(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pt);QTest.mouseMove(w,pt+QPoint(10,6),80);QTest.mouseMove(w,dest,120);QTest.mouseRelease(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,dest);QTest.qWait(120)
        require(abs(variant("devices")[1]["x"]-before)>.005,"actual graph drag persists normalized position");snap("r02-nonpump-drag.png")
        width0=find("canvasPaper").width();click("contextAction");require(find("canvasPaper").width()>width0,"zoom actually changes viewport scale")
        w.go(8);QTest.qWait(100);require(w.property("selectedId")=="T-102","instance route retains exact tank identity")
        enter("parameter0","3.90");key(Qt.Key.Key_Tab);vals=variant("stateValues")
        require(any(str(v)=="3.90" for v in vals.values()),"actual parameter edit enters RAM state")
        w.go(13);QTest.qWait(100);require(w.property("selectedId")=="T-102.Level","point mapping maintains selected tank")
        w.go(8);QTest.qWait(100);require(find("parameter0").property("value")=="2.15" and any(str(v)=="3.90" for v in variant("stateValues").values()),"cross-page RAM value retained")
        # Descendant editor holds projected text, not merely state entry
        ed=find("parameter0").childItems()[0];require(ed.property("text")=="3.90","edit control restores typed value");snap("r03-nonpump-parameter-return.png");w.go(10);QTest.qWait(100);require(find("metric0").property("text")=="3.48 m" and find("metric1").property("text")=="3.90 m","same independent mock values projected in canvas");snap("r03-nonpump-values.png");w.go(8);QTest.qWait(100)
        w.resize(640,480);QTest.qWait(100);click("overflowMenu")
        menu=w.findChild(QObject,"compactMenu");require(menu and menu.property("visible") and menu.property("width")>=200,"640 compact command menu has real width");snap("r03-640-menu.png")
        key(Qt.Key.Key_Escape);require(not menu.property("visible"),"compact menu keyboard dismiss")
        click_menu("compactValidate");require(w.property("page")==18,"compact validate actual click route")
        click_menu("compactPreview");require(w.property("page")==19,"compact preview actual click route")
        click_menu("compactPublish");require(w.property("page")==22,"compact publish actual click route")
        click_menu("compactResources");require(w.property("drawer"),"compact resource actual click")
        click_menu("compactImport");require(w.property("page")==2,"compact import actual click route")
        w.go(8);QTest.qWait(100)
        w.returnHome();QTest.qWait(100);dlg=w.findChild(QObject,"confirmDialog");require(dlg and dlg.property("visible"),"dirty exit asks confirmation")
        key(Qt.Key.Key_Escape);require(w.property("projectOpen") and w.property("hasChanges"),"cancel protects in-memory edits")
        click_menu("compactSave");require(not w.property("hasChanges"),"compact Save actual click simulates save")
        w.returnHome();require(not w.property("projectOpen"),"return from saved project")
        w.resize(1280,720);QTest.qWait(80)
        click("newProject");enter("wizardNameField","TANK1");click("wizardNext");click("createExample")
        secondId=w.property("projectId");require(secondId!=firstId and w.property("currentProject").lower()=="tank1" and w.property("projectKind")=="pump" and len(variant("stateValues"))==0,"same name distinct pump project ID")
        w.returnHome();QTest.qWait(100);projects=variant("mockProjects");index=next(i for i,p in enumerate(projects) if p["id"]==firstId)
        click("recent"+str(index));require(w.property("projectId")==firstId and w.property("projectKind")=="tank" and w.property("selectedId")=="T-102" and w.property("page")==8,"actual recent reentry restores exact project, route and object")
        require(any(str(v)=="3.90" for v in variant("stateValues").values()),"same-name project reentry restores edited RAM value")
        snap("r03-reopened-same-name.png");w.go(10);QTest.qWait(100);require(find("metric0").property("text")=="3.48 m" and find("metric1").property("text")=="3.90 m","reopened values remain independent")
        w.returnHome();w.openExample("pump");QTest.qWait(100);require(w.property("projectKind")=="pump" and len(variant("devices"))==4,"separate example pump project state")
        if w.property("problems"):click("problemPanelToggle")
        w.go(9);QTest.qWait(100);click("openCanvas1");require(w.property("page")==10 and w.property("canvasSubpage")==1,"page manager opens actual equipment detail design");snap("r03-equipment-detail.png")
        w.go(9);QTest.qWait(100);click("openCanvas2");require(w.property("canvasSubpage")==2,"page manager opens actual alarm/trend design");snap("r03-alarm-canvas.png")
        w.go(11);QTest.qWait(100);click("assetInspect0");ad=w.findChild(QObject,"assetDialog");require(ad and ad.property("visible"),"asset preview dialog opens")
        add=w.findChild(QObject,"placePreview");pos=add.mapToScene(QPointF(add.width()/2,add.height()/2)).toPoint()
        n=len(variant("devices"));QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pos);QTest.qWait(100)
        require(len(variant("devices"))==n+1 and w.property("selectedId").startswith("PREVIEW-"),"mock placement creates only independent unconnected preview object")
        w.go(19);QTest.qWait(100);click("startSim");require(w.property("simRunning"),"isolated simulation design state starts");require(any(row[1]=="模拟中" for row in w.inspectorFields().toVariant()),"simulation inspector projects same running state");snap("r03-simulation-running.png");click("stopSim");require(not w.property("simRunning") and w.property("simState")=="已停止","isolated simulation design state stops");require(any(row[1]=="已停止" for row in w.inspectorFields().toVariant()),"simulation inspector projects same stopped state")
        w.go(14);QTest.qWait(100);click("bindingRow1");require(w.property("selectedId")=="B-002","typed binding row selected")
        w.go(5);w.go(14);QTest.qWait(100);require(w.property("selectedId")=="B-002","binding selection restored by route")
        w.go(16);QTest.qWait(100);click("alarmRuleChoice");key(Qt.Key.Key_Down);key(Qt.Key.Key_Return);require(w.property("selectedId")=="AL-002","actual alarm rule selection")
        w.go(17);QTest.qWait(100);oldamp=find("historyChart").property("amplitude");click("trendRange1");require(w.property("trendRange")==1 and find("historyChart").property("amplitude")!=oldamp,"actual trend range changes projection");snap("r04-trend-range.png")
        click("samplePeriod");key(Qt.Key.Key_Down);key(Qt.Key.Key_Return);require(find("samplePeriod").property("currentIndex")==1,"sampling strategy selection")
        w.go(16);QTest.qWait(100);require(w.property("selectedId")=="AL-002","alarm selection restored by typed route")
        w.go(17);QTest.qWait(100);require(find("samplePeriod").property("currentIndex")==1,"sampling strategy retained across page")
        w.go(13);QTest.qWait(100);click("tableRow2");require(w.property("selectedId")=="T-101.Level","typed data Tag selection")
        w.go(5);w.go(13);QTest.qWait(100);require(w.property("selectedId")=="T-101.Level","data selection restored by route")
        w.go(18);QTest.qWait(100);click("issueRow1");click("typedInspectorAction");require(w.property("page")==15 and w.property("selectedId")=="ACT-001","issue inspector locates exact action")
        w.resize(640,480);w.go(18);QTest.qWait(100);click("issueRow0");click("inspectorToggle")
        ci=w.findChild(QObject,"compactInspector");act=w.findChild(QObject,"compactTypedInspectorAction");require(ci and ci.property("visible") and act.property("text")=="定位所选问题","compact inspector same typed action");snap("r04-compact-inspector.png")
        pt=act.mapToScene(QPointF(act.width()/2,act.height()/2)).toPoint();QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pt);QTest.qWait(100);require(w.property("page")==13 and w.property("selectedId")=="V-101.Open","compact inspector exact issue location")
        w.resize(1280,720);w.go(19);QTest.qWait(100);click("startSim");require(w.property("simRunning"),"project A simulation active");key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);click("homeNav");QTest.qWait(100);require(not w.property("simRunning") and not w.property("projectOpen"),"leaving project resets isolated simulation")
        projects=variant("mockProjects");idx=next(i for i,p in enumerate(projects) if p["id"]=="DEMO-TANK");click("recent"+str(idx));require(w.property("projectId")=="DEMO-TANK" and not w.property("simRunning") and w.property("simState")=="未启动","project B cannot inherit A simulation");w.go(19);QTest.qWait(100);snap("r04-project-b-sim-stopped.png")
        click("homeNav");QTest.qWait(100);projects=variant("mockProjects");idx=next(i for i,p in enumerate(projects) if p["id"]=="DEMO-PUMP");click("recent"+str(idx));require(w.property("projectId")=="DEMO-PUMP" and not w.property("simRunning"),"reopening A also starts isolated simulation stopped");w.go(14);QTest.qWait(100);require(w.property("selectedId")=="B-002","project route retains typed binding after reopen");w.go(16);QTest.qWait(100);require(w.property("selectedId")=="AL-002","project route retains typed alarm after reopen")
        w.setProperty("hasChanges",False)
        for p in range(23):w.go(p);QTest.qWait(40);assert w.property("page")==p
        print(f"PASS {checks} actual interaction/state checks and 23 programmatic routes",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
