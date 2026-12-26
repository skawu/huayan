from PySide6.QtGui import QGuiApplication
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickWindow
from PySide6.QtCore import QUrl,QTimer
from PySide6.QtTest import QTest
from pathlib import Path
import sys
app=QGuiApplication(sys.argv);engine=QQmlApplicationEngine();engine.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))));w=engine.rootObjects()[0]
def audit():
  try:
    folder=Path(__file__).parent/"evidence"/(sys.argv[1] if len(sys.argv)>1 else "allpages")
    folder.mkdir(parents=True,exist_ok=True)
    sizes=[(640,480),(1280,720),(1920,1080)] if "r04focus" in sys.argv else ([(640,480),(1920,1080)] if "targeted" in sys.argv else [(1280,720)])
    pages=[5,6,7,8,12,14,15,16,17,18,19,20,21,22] if "r04focus" in sys.argv else ([2,4,5,6,9,10,11,12,13,14,16,19,20,21] if "targeted" in sys.argv else ([19,17,5] if "focus" in sys.argv else list(range(23))))
    for width,height in sizes:
      w.resize(width,height);QTest.qWait(100)
      for p in pages:
        w.setProperty("projectOpen",p>=3);w.setProperty("hasChanges",False);w.setProperty("tabs",[3,10] if p>=3 else [3]);w.go(p);QTest.qWait(100)
        assert w.property("page")==p;img=w.grabWindow();assert not img.isNull();assert img.save(str(folder/f"{width}-{p:02}.png"))
      print(f"PASS {len(pages)} exact page renders per size {sizes} (direct routes, not product acceptance)",flush=True)
    app.exit(0)
  except Exception:
    import traceback;traceback.print_exc();app.exit(1)
QTimer.singleShot(160,audit);sys.exit(app.exec())
