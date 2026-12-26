from PySide6.QtGui import QGuiApplication,QInputMethodEvent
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



def choose(name,steps):
    click(name)
    for _ in range(steps):key(Qt.Key.Key_Down)
    key(Qt.Key.Key_Return)

def check():
    try:
        w.resize(1920,1080);w.openExample("pump");w.go(16);QTest.qWait(150)
        enter("alarmLimit","4.7");click("alarmTry");require(w.property("alarmTrialResult")=="不满足本条件","nonmatch never implies equipment normal")
        click("alarmLocateTag");require(w.property("page")==13 and w.property("selectedId")=="T-101.Level","existing Tag navigation")
        w.go(16);QTest.qWait(120);require(variant("alarmDraft")["limit"]=="4.7" and w.hasAlarmDraftEdits(),"draft retained after locating Tag")
        click("alarmCancel");require(variant("alarmDraft")["limit"]=="4.5","explicit cancel restores confirmed threshold")
        click("alarmSelect1");click("alarmLocateTag");require(w.property("selectedId")=="—" and "P-101.Fault" in w.property("toast"),"explicit missing reference toast")
        w.go(16);QTest.qWait(120);require(w.property("selectedId")=="AL-002" and w.property("toast")=="","old missing toast cleared on return")
        choose("alarmTagChoice",1);require(variant("alarmDraft")["tag"]=="P-101.Running" and not find("alarmApply").property("enabled"),"replacement Bool trial-only cannot confirm fault intent")
        require("仅试算" in w.rows(16).toVariant()[1][3] and ["引用状态","仅试算 · 条件意图不符"] in w.inspectorFields().toVariant(),"list and inspector explicit mismatch")
        click("alarmTry");require(w.property("alarmTrialResult")=="替代条件满足 · 仅试算","Bool test still usable only as trial");snap("p17-delta-1920-bool-block.png")
        click("alarmLocateTag");require(w.property("selectedId")=="P-101.Running","trial Tag navigation legitimate")
        w.go(16);QTest.qWait(120);require(variant("alarmDraft")["tag"]=="P-101.Running" and not find("alarmApply").property("enabled"),"replacement draft retained without enabling invalid confirm")
        click("alarmCancel");require(variant("alarmDraft")["tag"]=="P-101.Fault" and w.alarmConfig("AL-002").toVariant()["tag"]=="P-101.Fault","cancel and confirmed state both true missing reference")
        w.resize(640,480);w.go(15);w.go(16);QTest.qWait(120);click("alarmJumpTrial");click("alarmTry");require(find("alarmResult").mapToScene(QPointF(0,0)).y()+find("alarmResult").height()<413,"640 actual trial result visible")
        snap("p17-delta-640-result.png")
        print(f"PASS {checks} P17 independent-review delta checks",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
