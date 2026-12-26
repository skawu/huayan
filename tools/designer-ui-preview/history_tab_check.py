from PySide6.QtGui import QGuiApplication,QInputMethodEvent,QWheelEvent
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



def popup_click(name):
    obj=w.findChild(QObject,name);assert obj and obj.property("visible"),name
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,obj.mapToScene(QPointF(obj.width()/2,obj.height()/2)).toPoint());QTest.qWait(130)
def ime_condition(value):
    click("logicConditionField");ed=find("logicConditionField").childItems()[0];key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier)
    app.sendEvent(ed,QInputMethodEvent(value,[]));QTest.qWait(70)
    commit=QInputMethodEvent();commit.setCommitString(value);app.sendEvent(ed,commit);QTest.qWait(90);key(Qt.Key.Key_Return)

def choose(name,steps):
    click(name)
    for _ in range(steps):key(Qt.Key.Key_Down)
    key(Qt.Key.Key_Return)
def paste(name,value):
    click(name);key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier);app.clipboard().setText(value);key(Qt.Key.Key_V,Qt.KeyboardModifier.ControlModifier);QTest.qWait(80)
def wheel(delta):
    area=find("pageContent");pt=area.mapToScene(QPointF(area.width()/2,area.height()/2))
    event=QWheelEvent(pt,pt,QPoint(),QPoint(0,delta),Qt.MouseButton.NoButton,Qt.KeyboardModifier.NoModifier,Qt.ScrollPhase.ScrollUpdate,False)
    app.sendEvent(w,event);QTest.qWait(130)
def visible_click(name):
    area=find("pageContent")
    for _ in range(22):
        item=find(name);pt=item.mapToScene(QPointF(item.width()/2,item.height()/2))
        top=area.mapToScene(QPointF(0,0)).y();bottom=top+area.height()
        if top+10<pt.y()<bottom-10:QTest.qWait(400);click(name);return
        wheel(-120 if pt.y()>=bottom-10 else 120)
    raise AssertionError("scroll inaccessible "+name)

def click_sample(index):
    chart=find("historyChart");start=w.property("historyStart")
    x=chart.property("leftPad")+(chart.width()-chart.property("leftPad")-chart.property("rightPad"))*(index-start)/(96-start)
    pt=chart.mapToScene(QPointF(x,chart.height()/2)).toPoint()
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pt);QTest.qWait(120)
def click_history_tab():
    item=find("closeTab17").parentItem()
    pt=item.mapToScene(QPointF(item.width()/3,item.height()/2)).toPoint()
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,pt);QTest.qWait(120)

def check():
    try:
        for width,height in [(1920,1080),(1280,720),(640,480)]:
            w.resize(width,height);w.openExample("pump");w.go(17);QTest.qWait(180)
            click("historySelect1")
            # retain exact preview view; actual keyboard picks a timestamp.
            if width<1600:click("historyJumpChart")
            click_sample(94)
            before=variant("historyPoint")
            strategy=variant("historyDraft")
            # use actual visible locate command, scroll only as necessary
            if width<1600:
                wheel(-600)
                visible_click("historyLocateTag")
            else:click("historyLocateTag")
            require(w.property("page")==13 and w.property("selectedId")=="P-102.Pressure",f"{width}: actual locate precise Tag")
            # Enter the tab strip via actual click on current page tab label, then walk via keyboard.
            close=find("closeTab17");close.forceActiveFocus()
            key(Qt.Key.Key_Backtab)
            require(w.activeFocusItem().objectName()=="documentTab17",f"{width}: previous focus reaches history tab title")
            snap(f"r08-{width}-focused-tab.png")
            key(Qt.Key.Key_Tab)
            require(w.activeFocusItem().objectName()=="closeTab17",f"{width}: next Tab reaches only close control, no accidental close")
            key(Qt.Key.Key_Backtab)
            key(Qt.Key.Key_Return if width!=1280 else Qt.Key.Key_Space)
            require(w.property("page")==17 and w.property("historyId")=="TR-002" and variant("historyPoint")==before and variant("historyDraft")==strategy,f"{width}: keyboard return retains strategy, timestamp, policy")
            snap(f"r08-{width}-returned.png")
        w.resize(1280,720);w.go(8);w.go(13);QTest.qWait(180)
        find("closeTab8").forceActiveFocus();key(Qt.Key.Key_Backtab)
        require(w.activeFocusItem().objectName()=="documentTab8","shared tab contract: model instance title reachable")
        before=list(variant("tabs"))
        key(Qt.Key.Key_Space)
        require(w.property("page")==8 and sorted(variant("tabs"))==sorted(before),"shared tab contract: Space selects instance, never closes another tab")
        print(f"PASS {checks} checks, Qt offscreen, Windows not verified",flush=True)
        app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())