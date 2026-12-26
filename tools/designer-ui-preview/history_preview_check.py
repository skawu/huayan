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
        if top+10<pt.y()<bottom-10:click(name);return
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
        w.resize(1920,1080);w.openExample("pump");w.go(17);QTest.qWait(150)
        require(w.property("historyId")=="TR-001" and ["Tag / 单位","T-101.Level / m"] in w.inspectorFields().toVariant(),"P18 pump first exact Tag unit")
        click("trendRange0");click_sample(95);p1=variant("historyPoint");require(p1["index"]==95 and p1["value"] is not None,"P18 actual chart selects shown sample")
        snap("p18-1920-one-hour.png")
        click("trendRange1");require(variant("historyPoint")==p1,"P18 6h overlapping timestamp unchanged")
        snap("p18-1920-six-hour.png")
        click("trendRange2");require(variant("historyPoint")==p1,"P18 24h overlapping timestamp unchanged")
        snap("p18-1920-24-hour.png")
        click_sample(94);p=variant("historyPoint");require(p["value"] is None and p["quality"]=="缺失（示意）" and find("historySelectedValue").property("text")=="—（缺失）","P18 click missing point not shown as zero")
        require(["质量","缺失（示意）"] in w.inspectorFields().toVariant(),"P18 inspector missing quality same")
        click("trendRange0");require(variant("historyPoint")["index"]==94 and variant("historyPoint")["value"] is None,"P18 missing preserved in overlapping range")
        snap("p18-1920-gap.png")
        click_sample(94);key(Qt.Key.Key_Right);require(variant("historyPoint")==p1,"P18 keyboard arrow selects exactly neighboring sample")
        choose("samplePeriod",1);choose("sampleRetention",1);require(w.property("historyDirty") and variant("historyDraft")["period"]==1 and variant("historyDraft")["retention"]==1,"P18 actual independent policy draft")
        require(variant("historyPoint")==p1,"P18 planned sample interval does not alter fixture data")
        click("historyConfirm");require(not w.property("historyDirty") and w.historyConfig("TR-001").toVariant()["confirmed"],"P18 explicit confirm only RAM policy")
        click("historySelect1");require(w.property("historyId")=="TR-002" and ["Tag / 单位","P-102.Pressure / MPa"] in w.inspectorFields().toVariant() and variant("historyDraft")["period"]==0,"P18 pressure strategy independent and correct units")
        snap("p18-1920-pressure.png")
        choose("samplePeriod",2);click("historyCancel");require(variant("historyDraft")["period"]==0 and not w.property("historyDirty"),"P18 cancel restores independent policy")
        click("historyLocateTag");require(w.property("page")==13 and w.property("selectedId")=="P-102.Pressure","P18 actual locate exact pressure Tag")
        click_history_tab();require(w.property("page")==17 and w.property("historyId")=="TR-002" and ["Tag / 单位","P-102.Pressure / MPa"] in w.inspectorFields().toVariant(),"P18 actual tab return exact strategy")
        click("historySelect0");require(variant("historyDraft")["period"]==1 and variant("historyDraft")["retention"]==1 and variant("historyPoint")==p1,"P18 strategy restoration retains config and selected time")
        w.openExample("tank");w.go(17);QTest.qWait(120);require(w.property("historyId")=="TR-001" and variant("historyDraft")["period"]==0,"P18 nonpump first independent")
        click("historySelect1");require(["Tag / 单位","T-102.Level / m"] in w.inspectorFields().toVariant() and variant("historyDraft")["period"]==0,"P18 nonpump second strategy actual T102 not pressure")
        snap("p18-1920-tank.png")
        click("historyLocateTag");require(w.property("selectedId")=="T-102.Level" and ["映射","待映射"] in w.inspectorFields().toVariant(),"P18 exact existing pending mapping located without claiming it mapped")
        click_history_tab();require(w.property("historyId")=="TR-002","P18 return retains tank strategy")
        w.openExample("pump");w.go(17);QTest.qWait(120);click("historySelect0");require(variant("historyDraft")["period"]==1 and variant("historyPoint")==p1,"P18 original project reopening retains exact selected policy/time")
        w.resize(1280,720);w.go(16);w.go(17);QTest.qWait(120);click("trendRange1");click_sample(95);snap("p18-1280-chart.png")
        click("historyJumpConfig");visible_click("samplePeriod");key(Qt.Key.Key_Escape);require(find("samplePeriod").property("currentIndex")==1,"P18 1280 actual strategy access");snap("p18-1280-settings.png")
        w.resize(640,480);w.go(16);w.go(17);QTest.qWait(120)
        click("historyJumpChart");chart=find("historyChart");area=find("pageContent");y=chart.mapToScene(QPointF(0,chart.height()/2)).y();top=area.mapToScene(QPointF(0,0)).y();bottom=top+area.height()
        require(top+8<y<bottom-8,"P18 640 explicit chart jump actual mouse access")
        click_sample(94);require(variant("historyPoint")["value"] is None,"P18 640 actual chart sample interaction")
        for _ in range(2):wheel(-120)
        snap("p18-640-gap.png")
        for _ in range(10):
            i=find("samplePeriod");area=find("pageContent");y=i.mapToScene(QPointF(0,i.height()/2)).y();top=area.mapToScene(QPointF(0,0)).y();bottom=top+area.height()
            if top+8<y<bottom-8:break
            wheel(-120 if y>=bottom-8 else 120)
        visible_click("samplePeriod");key(Qt.Key.Key_Escape);require(find("samplePeriod").property("currentIndex")==1,"P18 640 actual config reach");snap("p18-640-settings.png")
        click("inspectorToggle");snap("p18-640-inspector.png")
        print(f"PASS {checks} P18 scoped actual Qt history design checks; no real history, storage, alarm or export",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
