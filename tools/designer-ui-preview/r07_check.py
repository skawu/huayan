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



def popup_click(name):
    obj=w.findChild(QObject,name);assert obj and obj.property("visible"),name
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,obj.mapToScene(QPointF(obj.width()/2,obj.height()/2)).toPoint());QTest.qWait(130)
def ime_condition(value):
    click("logicConditionField");ed=find("logicConditionField").childItems()[0];key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier)
    app.sendEvent(ed,QInputMethodEvent(value,[]));QTest.qWait(70)
    commit=QInputMethodEvent();commit.setCommitString(value);app.sendEvent(ed,commit);QTest.qWait(90);key(Qt.Key.Key_Return)
def check():
    try:
        w.resize(640,480);w.openExample("pump");w.go(13);QTest.qWait(100)
        require(find("tableMore").property("text")=="更多操作 ▾" and find("tableMore").mapToScene(QPointF(0,0)).y()<200,"D2 640 local more command visibly discoverable")
        click("tableMore");m=w.findChild(QObject,"tableMoreMenu");require(m.property("visible") and m.property("width")>=220,"D2 640 actual menu shown at readable width")
        require(w.findChild(QObject,"compactTableClear").property("enabled"),"D2 clear selection command enabled")
        snap("r07-640-more-menu.png");popup_click("compactTableClear")
        require(w.property("selectedId")=="—" and w.property("selectedRow")==-1 and not m.property("visible"),"D2 actual compact command clears selection and dismisses menu")
        snap("r07-640-cleared.png")
        click("tableMore");require(not w.findChild(QObject,"compactTableClear").property("enabled"),"D2 clear disabled when nothing selected")
        popup_click("compactTableError");dlg=w.findChild(QObject,"confirmDialog");require(dlg.property("visible") and "保留当前工程数据" in dlg.property("message"),"D2 actual error command confirmation reachable")
        popup_click("modalCancel");require(w.property("stateMode")=="normal","D2 cancel leaves table unaffected")
        click("tableMore");popup_click("compactTableError");popup_click("modalConfirm")
        require(w.property("stateMode")=="error" and find("restoreTableExample").isVisible(),"D2 confirm shows designed error state with visible recovery");snap("r07-640-error.png")
        click("restoreTableExample");require(w.property("stateMode")=="normal","D2 restore example actual command");click("tableRow0")
        require(w.property("selectedId")=="P-101.Running","D2 table usable after recovery")
        w.resize(1280,720);w.go(15);QTest.qWait(120)
        ime_condition("Level 》 4.2 m")
        require(w.property("logicCondition")=="Level > 4.2 m" and find("logicNodeValue0").property("text")=="Level > 4.2 m" and ["触发条件","Level > 4.2 m"] in w.inspectorFields().toVariant(),"D3 U+300B exact actual IME composition commit preserves all chars and unifies projection")
        snap("r07-ime-u300b.png")
        ime_condition("Level ≤ 4.8 m");require(w.property("logicCondition")=="Level <= 4.8 m","D3 paired comparator normalization")
        ime_condition('Name="A＞3"；Level ≥ 4.2 m');require(w.property("logicCondition")=='Name="A＞3"；Level >= 4.2 m',"D3 preserves literal/punctuation while normalizing comparator")
        snap("r07-ime-literal.png")
        cases={"Level》4.2 m":"Level>4.2 m","Level《4.2 m":"Level<4.2 m","Level ＞＝ 4.2 m":"Level >= 4.2 m","Fault≠false":"Fault!=false","Level ≦ 4.2 m":"Level <= 4.2 m","标题《样例》；Name=Ｘ":"标题《样例》；Name=Ｘ","Level ＞＞ 4.2 m":"Level ＞＞ 4.2 m"}
        for inp,out in cases.items():require(w.normalizeConditionOperators(inp)==out,"D3 comparator mapping/preserve "+inp)
        # P17 related controls untouched after integration, actual positive and negative interaction.
        w.resize(1920,1080);w.go(16);QTest.qWait(120);enter("alarmLimit","4.7");click("alarmTry")
        require(w.property("alarmTrialResult")=="不满足本条件","P17 comparison control remains valid")
        click("alarmOperator");key(Qt.Key.Key_Down);key(Qt.Key.Key_Down);key(Qt.Key.Key_Return)
        require(variant("alarmDraft")["op"]=="<" and not find("alarmApply").property("enabled"),"P17 intent guard still blocks low-threshold")
        snap("r07-p17-related-check.png")
        print(f"PASS {checks} R07 scoped actual Qt checks; Windows real IME and DPI not run",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
