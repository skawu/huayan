import os, sys
from pathlib import Path
from PySide6.QtGui import QGuiApplication
from PySide6.QtQuick import QQuickWindow
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtCore import QUrl,QTimer
app=QGuiApplication(sys.argv)
engine=QQmlApplicationEngine()
engine.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))))
if not engine.rootObjects(): sys.exit(1)
w=engine.rootObjects()[0]
if "--audit" in sys.argv:
    from PySide6.QtTest import QTest
    from PySide6.QtCore import Qt
    out=Path(__file__).parent/"evidence";out.mkdir(exist_ok=True)
    def check():
        for width,height in [(1920,1080),(1280,720),(640,480)]:
            w.resize(width,height); QTest.qWait(130)
            for p in range(23):
                w.setProperty("projectOpen",p>=3)
                w.setProperty("hasChanges",False)
                w.setProperty("tabs",[3,10] if p>=3 else [3])
                w.go(p);QTest.qWait(90)
                assert w.property("page")==p
                if p in [0,1,3,7,10,13,15,18,22]:
                    img=w.grabWindow()
                    assert not img.isNull(),(width,p)
                    img.save(str(out/f"{width}-{p:02}.png"))
            print(f"PASS {width}x{height}: 23 page routes, 9 screenshot scenes",flush=True)
        app.quit()
    QTimer.singleShot(150,check)
sys.exit(app.exec())
