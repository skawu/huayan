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


def check():
    try:
        w.resize(1280,720);click("newProject");QTest.qWait(100)
        require(find("wizardNameField").property("activeFocus"),"D1 wizard starts name focused")
        enter("wizardNameField","R06");key(Qt.Key.Key_Tab)
        require(find("wizardKindBox").property("activeFocus"),"D1 Tab name to type")
        key(Qt.Key.Key_Tab);require(find("wizardNext").property("activeFocus"),"D1 Tab type to primary Next before Back")
        key(Qt.Key.Key_Return);require(w.property("wizardStep")==2 and find("createExample").property("activeFocus"),"D1 Enter Next and focus primary action")
        snap("r06-wizard-keyboard.png")
        key(Qt.Key.Key_Return);require(w.property("projectOpen") and w.property("page")==3,"D1 Enter creates mock project")
        w.go(13);QTest.qWait(150);click("problemPanelToggle")
        panel=find("problemPanel");area=find("pageContent");require(panel.height()<=116 and area.height()>300,"D2 1280 explicit panel bounded, editor retains area")
        for name in ["simulateError","clearSelection"]:
            i=find(name);require(i.mapToScene(QPointF(0,0)).y()+i.height()<=panel.mapToScene(QPointF(0,0)).y(),"D2 "+name+" stays above problem panel")
        snap("r06-1280-panel.png")
        w.go(10);QTest.qWait(100);require(not w.property("problems"),"D2 route change closes panel")
        w.resize(640,480);QTest.qWait(120);click("problemPanelToggle")
        require(w.property("page")==18 and find("problemPanel").height()<=40 and not w.property("problems"),"D2 640 View routes to full validation without duplicate panel")
        snap("r06-640-validation.png")
        w.resize(1280,720);w.go(15);QTest.qWait(120)
        click("logicConditionField");ed=find("logicConditionField").childItems()[0];key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier)
        ev=QInputMethodEvent("Level 〉 4.2 m",[]);app.sendEvent(ed,ev);QTest.qWait(100)
        commit=QInputMethodEvent();commit.setCommitString("Level 〉 4.2 m");app.sendEvent(ed,commit);QTest.qWait(100);key(Qt.Key.Key_Return)
        require(w.property("logicCondition")=="Level > 4.2 m" and find("logicNodeValue0").property("text")=="Level > 4.2 m","D3 Qt input method commit retains text and normalizes fullwidth bracket")
        require(["触发条件","Level > 4.2 m"] in w.inspectorFields().toVariant(),"D3 inspector same committed condition")
        snap("r06-ime-condition.png")
        w.go(9);QTest.qWait(120)
        require(w.property("selectedId")=="PAGE-01" and ["页面用途","工程主画面（默认打开）"] in w.inspectorFields().toVariant() and ["运行环境","未连接"] in w.inspectorFields().toVariant(),"D4 page role separate from runtime state")
        snap("r06-page-inspector.png")
        w.resize(640,480);QTest.qWait(120);click("inspectorToggle");snap("r06-640-page-inspector.png");key(Qt.Key.Key_Escape)
        w.resize(1280,720);w.go(13);QTest.qWait(120);click("tableRow3");require(w.property("selectedId")=="V-101.Open" and w.property("issueCount")==2,"D5 pending tag actual selected")
        click("contextAction");dlg=w.findChild(QObject,"confirmDialog");require(dlg.property("visible") and "仅更新" in dlg.property("message"),"D5 explicit simulated boundary before confirmation")
        snap("r06-mapping-confirm.png")
        button=w.findChild(QObject,"modalConfirm");assert button and button.property("text")=="确认";QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,button.mapToScene(QPointF(button.width()/2,button.height()/2)).toPoint());QTest.qWait(120)
        require(w.property("issueCount")==1 and ["映射","已确认（设计）"] in w.inspectorFields().toVariant(),"D5 confirm updates Tag and issue count in memory")
        snap("r06-mapping-confirmed.png")
        w.go(18);QTest.qWait(120);require(w.property("selectedId")=="ISS-002","D5 remaining real fixture issue identity not misindexed")
        w.go(14);QTest.qWait(120);require(w.rows(14).toVariant()[2][3]=="已确认（设计）","D5 binding reflects same mapping state")
        key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);w.openExample("tank");QTest.qWait(120)
        require(w.property("issueCount")==1 and w.rows(13).toVariant()[1][3]=="待映射","D5 project identity isolation")
        w.resize(1920,1080);w.go(10);QTest.qWait(150);click("device0")
        frame=find("selectionFrame0");label=find("deviceLabel0")
        require(frame.mapToScene(QPointF(0,frame.height())).y()+1<=label.mapToScene(QPointF(0,0)).y(),"D6 blue frame ends before label")
        snap("r06-1920-tank-selection.png")
        print(f"PASS {checks} R06 targeted checks through actual Qt mouse/keyboard/IME event and geometry",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
