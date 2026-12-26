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
        w.resize(1280,720)
        w.openExample("tank")
        w.go(15); QTest.qWait(150)
        require(w.property("logicCondition")=="Level > 4.5 m" and find("logicNodeValue0").property("text")=="Level > 4.5 m" and find("logicConditionField").childItems()[0].property("text")=="Level > 4.5 m","tank condition node and editor equal")
        require(["触发条件","Level > 4.5 m"] in w.inspectorFields().toVariant(),"tank condition inspector equal")
        click("logicConditionField");key(Qt.Key.Key_A,Qt.KeyboardModifier.ControlModifier);app.clipboard().setText("Level > 4.8 m");key(Qt.Key.Key_V,Qt.KeyboardModifier.ControlModifier);key(Qt.Key.Key_Tab)
        require(w.property("logicCondition")=="Level > 4.8 m" and find("logicNodeValue0").property("text")=="Level > 4.8 m" and ["触发条件","Level > 4.8 m"] in w.inspectorFields().toVariant(),"real UI edit projects to node and inspector")
        click("logicNode1");require(w.property("logicStage")==1 and w.property("selectedId")=="ACT-001","click flow node preserves actual rule identity")
        find("logicNode2").forceActiveFocus();key(Qt.Key.Key_Return);require(w.property("logicStage")==2 and ["流程节点","动作"] in w.inspectorFields().toVariant(),"keyboard Enter selects action node")
        snap("r05-tank-logic-edited.png")
        key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);require(w.property("toast")!="","save feedback present")
        click("homeNav");require(w.property("toast")=="","leave project clears stale notification")
        w.openExample("pump");w.go(15);QTest.qWait(150)
        require(w.property("logicCondition")=="Level > 2.0 m" and find("logicNodeValue0").property("text")=="Level > 2.0 m","pump has independent default condition")
        snap("r05-pump-logic.png")
        w.go(19);QTest.qWait(150);require(w.property("selectedName")=="泵站隔离模拟","pump simulation title correct")
        click("startSim");key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);w.openExample("tank");QTest.qWait(100)
        require(w.property("toast")=="" and not w.property("simRunning"),"switch resets toast and simulation")
        w.go(19);QTest.qWait(100)
        require(w.property("selectedName")=="双储罐隔离模拟" and ["模拟任务","双储罐隔离模拟"] in w.inspectorFields().toVariant(),"tank simulation title correct in actual inspector")
        snap("r05-tank-simulation.png")
        w.go(15);QTest.qWait(100)
        require(w.property("logicCondition")=="Level > 4.8 m" and find("logicNodeValue0").property("text")=="Level > 4.8 m","reopen retains edited condition")
        w.resize(640,480);QTest.qWait(120);snap("r05-640-tank-logic.png")
        print(f"PASS {checks} R05 targeted actual checks",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
