from PySide6.QtGui import QGuiApplication
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickWindow
from PySide6.QtCore import QUrl, QPoint, QPointF, Qt, QTimer
from PySide6.QtTest import QTest
from pathlib import Path
import sys
app=QGuiApplication(sys.argv);e=QQmlApplicationEngine();e.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))));w=e.rootObjects()[0]
def find(name):
    def visit(item):
        if item.objectName()==name and item.isVisible(): return item
        for k in item.childItems():
            r=visit(k)
            if r:return r
    r=visit(w.contentItem())
    assert r is not None,name
    return r
def click(name):
    item=find(name);point=item.mapToScene(QPointF(item.width()/2,item.height()/2)).toPoint()
    QTest.mouseClick(w,Qt.MouseButton.LeftButton,Qt.KeyboardModifier.NoModifier,point)
    QTest.qWait(80)
def check():
    try:
        w.resize(1280,720);QTest.qWait(80)
        click("newProject");assert w.property("page")==1
        click("createExample");assert w.property("projectOpen") and w.property("page")==3
        QTest.keyClick(w,Qt.Key.Key_3,Qt.KeyboardModifier.ControlModifier);QTest.qWait(80);assert w.property("page")==10
        click("device2");assert w.property("selectedId")=="P-102"
        click("closeTab10");assert w.property("page")!=10
        QTest.keyClick(w,Qt.Key.Key_3,Qt.KeyboardModifier.ControlModifier);QTest.qWait(80);assert w.property("page")==10 and w.property("selectedId")=="P-102"
        click("workspace3");assert w.property("workspace")==3
        w.go(13);QTest.qWait(80);assert w.property("selectedId")=="P-102.Pressure";click("tableRow2");assert w.property("selectedId")=="T-101.Level"
        click("simulateError");QTest.qWait(80)
        dlg=w.findChild(type(w), "confirmDialog") # dialog not a window, use QObject
        from PySide6.QtCore import QObject
        dlg=w.findChild(QObject,"confirmDialog");assert dlg and dlg.property("visible")
        QTest.keyClick(w,Qt.Key.Key_Escape);QTest.qWait(100);assert not dlg.property("visible")
        w.setProperty("hasChanges",True);w.returnHome();QTest.qWait(100);assert dlg.property("visible")
        QTest.keyClick(w,Qt.Key.Key_Escape);QTest.qWait(100);assert w.property("projectOpen") and w.property("hasChanges")
        QTest.keyClick(w,Qt.Key.Key_S,Qt.KeyboardModifier.ControlModifier);QTest.qWait(100);assert not w.property("hasChanges")
        w.returnHome();assert not w.property("projectOpen")
        QTest.keyClick(w,Qt.Key.Key_O,Qt.KeyboardModifier.ControlModifier);QTest.qWait(100);assert w.property("projectOpen")
        for p in range(23):
            w.go(p);QTest.qWait(35);assert w.property("page")==p
        print("PASS 16 interactive assertions and 23 programmatic routes",flush=True)
        app.exit(0)
    except Exception as exc:
        import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(120,check)
sys.exit(app.exec())
