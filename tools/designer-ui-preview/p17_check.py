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
        require(w.property("selectedId")=="AL-001" and variant("alarmDraft")["tag"]=="T-101.Level","numeric rule existing Tag")
        enter("alarmLimit","4.7");require(variant("alarmDraft")["limit"]=="4.7" and w.hasAlarmDraftEdits(),"threshold editor changes draft only")
        choose("alarmSeverity",1);require(variant("alarmDraft")["severity"]=="严重","severity control actually configurable")
        choose("alarmAck",1);require(variant("alarmDraft")["ack"]=="自动确认（设计）","ack configurable")
        choose("alarmRecovery",1);require(variant("alarmDraft")["recovery"]=="条件解除并人工确认","recovery configurable")
        click("alarmTry");require(w.property("alarmTrialResult")=="不满足条件 · 正常","4.6 < threshold4.7 no match");snap("p17-1920-no-match.png")
        enter("alarmTrialInput","4.8");click("alarmTry");require(w.property("alarmTrialResult")=="满足条件 · 严重","4.8 > threshold4.7 matches")
        require(["试算结果","满足条件 · 严重"] in w.inspectorFields().toVariant(),"trial result inspector synchronized");snap("p17-1920-match.png")
        choose("alarmQuality",1);click("alarmTry");require(w.property("alarmTrialResult")=="未知 · 输入质量未知","unknown input not treated as normal or alarm");snap("p17-1920-unknown.png")
        click("alarmApply");require(not w.hasAlarmDraftEdits() and w.alarmConfig("AL-001").toVariant()["limit"]=="4.7" and w.rows(16).toVariant()[0][3]=="严重","confirmed RAM rule and list updated")
        enter("alarmLimit","4.9");click("alarmSelect1");dlg=w.findChild(QObject,"alarmSwitchDialog");require(dlg.property("visible"),"dirty switch requires explicit discard")
        b=w.findChild(QObject,"alarmSwitchCancel");QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,b.mapToScene(QPointF(b.width()/2,b.height()/2)).toPoint());QTest.qWait(100)
        require(w.property("selectedId")=="AL-001" and variant("alarmDraft")["limit"]=="4.9","cancel switch retains draft")
        click("alarmCancel");require(variant("alarmDraft")["limit"]=="4.7" and not w.hasAlarmDraftEdits(),"cancel modification restores confirmed")
        click("alarmSelect1");require(w.property("selectedId")=="AL-002" and not find("alarmApply").property("enabled") and not find("alarmApply").property("enabled"),"missing P-101.Fault blocks confirmation")
        click("alarmTry");require(w.property("alarmTrialResult").startswith("阻断"),"missing Tag trial blocked not fabricated");snap("p17-1920-missing.png")
        click("alarmLocateTag");require(w.property("page")==13 and w.property("selectedId")=="—" and "P-101.Fault" in w.property("toast"),"missing reference locates table with explicit absence")
        w.go(16);QTest.qWait(150);require(w.property("selectedId")=="AL-002","rule selection restoration")
        choose("alarmTagChoice",1);require(variant("alarmDraft")["tag"]=="P-101.Running" and find("alarmBoolLimit").isVisible(),"existing Bool reference selectable")
        click("alarmTry");require(w.property("alarmTrialResult").startswith("满足条件"),"boolean true comparison")
        enter("alarmTrialInput","false");click("alarmTry");require(w.property("alarmTrialResult").startswith("不满足"),"boolean false comparison");snap("p17-1920-bool.png")
        click("alarmCancel");require(variant("alarmDraft")["tag"]=="P-101.Fault" and not find("alarmApply").property("enabled"),"cancel replacement restores missing reference")
        w.go(3);w.openExample("tank");w.go(16);QTest.qWait(150);require(w.property("selectedId")=="AL-001" and variant("alarmDraft")["limit"]=="4.5" and len(w.rows(16).toVariant())==1,"nonpump own rules and threshold isolated")
        w.openExample("pump");w.go(16);QTest.qWait(150);click("alarmSelect0");require(variant("alarmDraft")["limit"]=="4.7" and variant("alarmDraft")["severity"]=="严重","reopen original exact confirmed settings")
        w.resize(1280,720);QTest.qWait(150);click("alarmJumpTrial");require(find("alarmTry").mapToScene(QPointF(0,0)).y()<650,"1280 trial jump actual control reachable");click("alarmTry");snap("p17-1280-trial.png")
        w.resize(640,480);QTest.qWait(150);w.go(15);w.go(16);QTest.qWait(150);click("alarmJumpTrial");require(find("alarmTry").mapToScene(QPointF(0,0)).y()<410,"640 trial jump reachable")
        click("alarmTry");snap("p17-640-trial.png");click("inspectorToggle");snap("p17-640-inspector.png")
        print(f"PASS {checks} P17 focused actual checks",flush=True);app.exit(0)
    except Exception:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,check);sys.exit(app.exec())
