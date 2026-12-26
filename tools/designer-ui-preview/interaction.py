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
        snap("r02-nonpump-overview.png");require(w.property("projectOpen") and w.property("projectKind")=="tank" and len(variant("devices"))==2 and w.property("currentProject").lower()=="tank1","nonpump project created in memory")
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
        w.go(8);QTest.qWait(100);require(find("parameter0").property("value")=="3.48" and any(str(v)=="3.90" for v in variant("stateValues").values()),"cross-page RAM value retained")
        # Descendant editor holds projected text, not merely state entry
        ed=find("parameter0").childItems()[0];require(ed.property("text")=="3.90","edit control restores typed value");snap("r02-nonpump-parameter-return.png")
        w.resize(640,480);QTest.qWait(100);click("overflowMenu")
        menu=w.findChild(QObject,"compactMenu");require(menu and menu.property("visible"),"640 compact command menu visible");snap("r02-640-menu.png")
        key(Qt.Key.Key_Escape);require(not menu.property("visible"),"compact menu keyboard dismiss")
        w.returnHome();QTest.qWait(100);dlg=w.findChild(QObject,"confirmDialog");require(dlg and dlg.property("visible"),"dirty exit asks confirmation")
        key(Qt.Key.Key_Escape);require(w.property("projectOpen") and w.property("hasChanges"),"cancel protects in-memory edits")
        key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);require(not w.property("hasChanges"),"Ctrl+S simulates save")
        w.returnHome();require(not w.property("projectOpen"),"return from saved project")
        w.openExample("pump");QTest.qWait(100);require(w.property("projectKind")=="pump" and len(variant("devices"))==4 and len(variant("stateValues"))==0,"separate pump project state")
        for p in range(23):w.go(p);QTest.qWait(40);assert w.property("page")==p
        print(f"PASS {checks} actual interaction/state checks and 23 programmatic routes",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
