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
def check():
    try:
        w.resize(1920,1080);w.openExample("pump");w.go(21);QTest.qWait(130)
        require(w.property("deployId")=="TARGET-01" and w.property("selectedId")=="TARGET-01","P22 default target identity")
        paste("targetLabel","Pump workstation A");paste("targetVersion","planned 6.12")
        require(w.property("targetDirty") and variant("targetDraft")["label"]=="Pump workstation A","P22 actual editable RAM draft")
        click("targetSelect1");require(w.property("deployId")=="TARGET-02" and variant("targetDraft")["label"]=="" and not find("targetConfirm").property("enabled"),"P22 edge independent unconfigured")
        snap("p22-1920-edge-empty.png")
        paste("targetLabel","Edge design B");click("targetConfirm")
        require(not w.property("targetDirty") and variant("targetDraft")["confirmed"],"P22 edge confirm scoped state")
        click("targetSelect0");require(variant("targetDraft")["label"]=="Pump workstation A" and w.property("targetDirty"),"P22 Windows draft retained across target switch")
        click("targetCancel");require(variant("targetDraft")["label"]=="Windows 工作站" and not w.property("targetDirty"),"P22 cancel restores default")
        paste("targetLabel","Pump workstation A");paste("targetVersion","planned 6.12");click("targetConfirm")
        require(w.deployConfig("TARGET-01").toVariant()["label"]=="Pump workstation A" and ["实际运行版本","未核验"] in w.inspectorFields().toVariant(),"P22 confirmed design and actual version not verified")
        snap("p22-1920-confirmed.png")
        click("targetToPublish");require(w.property("page")==22 and w.property("selectedId")=="TARGET-01","P23 same selected target identity")
        click("runPreflight");lst=w.publishPreflight().toVariant()
        require("输出位置未填写" in lst and "签名凭证未获，无法实际签名" in lst and "2 个示意问题待处理" in lst and not find("realBuildDisabled").property("enabled"),"P23 three actual reasons and build permanently disabled")
        snap("p23-1920-blockers.png")
        paste("publishRevision","UX-R01");paste("publishOutput","Design output A");choose("publishScheme",1)
        require(w.property("releaseDirty") and variant("releaseDraft")["scheme"]=="组织签名服务（拟）","P23 actual editable release prep and scheme")
        click("publishCancel");require(variant("releaseDraft")["output"]=="" and variant("releaseDraft")["scheme"]=="未选择","P23 cancel restores previous")
        paste("publishRevision","UX-R01");paste("publishOutput","Design output A");choose("publishScheme",1);click("publishConfirm")
        click("runPreflight");lst=w.publishPreflight().toVariant()
        require("输出位置未填写" not in lst and "签名凭证未获，无法实际签名" in lst and "2 个示意问题待处理" in lst and "运行版本及工程未实际校验" in lst and not find("realBuildDisabled").property("enabled"),"P23 filled text never implies actual readiness")
        snap("p23-1920-prepared.png")
        click("publishToTarget");click("targetSelect1");click("targetToPublish")
        require(w.property("selectedId")=="TARGET-02" and variant("releaseDraft")["output"]=="" and variant("targetDraft")["label"]=="Edge design B","P23 target release configuration isolated")
        snap("p23-1920-edge.png")
        click("publishToTarget");click("targetSelect0");click("targetToPublish")
        require(variant("releaseDraft")["output"]=="Design output A" and variant("releaseDraft")["revision"]=="UX-R01","P23 confirmed prep retained after switching")
        click("publishIssueLink");require(w.property("page")==18 and w.property("issueCount")==2,"P23 actual navigation to existing issue list")
        w.go(22);QTest.qWait(120);click("publishTagLink");require(w.property("page")==13,"P23 actual navigation to point mapping")
        click("tableRow3");click("contextAction");b=w.findChild(QObject,"modalConfirm");QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,b.mapToScene(QPointF(b.width()/2,b.height()/2)).toPoint());QTest.qWait(120)
        require(w.property("issueCount")==1,"existing mock mapping changes existing issue fact")
        w.go(22);QTest.qWait(120);click("runPreflight");require("1 个示意问题待处理" in w.publishPreflight().toVariant() and w.property("selectedId")=="TARGET-01","P23 re-run reads changed issue facts without changing validator")
        snap("p23-1920-issue-recheck.png")
        key(Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);w.openExample("tank");w.go(21);QTest.qWait(120)
        require(w.property("deployId")=="TARGET-01" and variant("targetDraft")["label"]=="Windows 工作站" and not variant("targetDraft")["confirmed"],"nonpump independent target config")
        click("targetToPublish");require(variant("releaseDraft")["output"]=="" and w.property("issueCount")==1,"nonpump independent release config and own issues")
        w.openExample("pump");w.go(22);QTest.qWait(120);require(variant("releaseDraft")["output"]=="Design output A" and w.property("selectedName")=="Windows x64","reopen original project and specific target config")
        w.resize(1280,720);w.go(21);w.go(22);QTest.qWait(120);click("publishJump");visible_click("runPreflight");require(not find("realBuildDisabled").property("enabled"),"1280 checklist action reachable and actual build disabled");snap("p23-1280-checklist.png")
        w.resize(640,480);w.go(21);w.go(22);QTest.qWait(150);click("publishJump");visible_click("runPreflight");require(not find("realBuildDisabled").property("enabled"),"640 checklist action reachable and actual build disabled")
        # scroll further to fully visible current result
        for _ in range(4):wheel(-120)
        snap("p23-640-checklist.png")
        click("inspectorToggle");snap("p23-640-inspector.png")
        print(f"PASS {checks} P22/P23 scoped actual Qt checks; no real file/credential/build/release",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
