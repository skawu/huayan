from pathlib import Path
from PySide6.QtCore import QUrl, Qt, QPointF, qVersion
from PySide6.QtGui import QGuiApplication, QAccessible
from PySide6.QtQuick import QQuickWindow
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtTest import QTest

app = QGuiApplication([])
engine = QQmlApplicationEngine()
here = Path(__file__).parent
engine.load(QUrl.fromLocalFile(str(here / "Main.qml")))
assert engine.rootObjects()
win = engine.rootObjects()[0]
evidence = here / "evidence"
evidence.mkdir(exist_ok=True)
checks = 0

def walk(item):
    yield item
    for child in item.childItems():
        yield from walk(child)

def find(name):
    matches = [x for x in walk(win.contentItem()) if x.objectName() == name and x.isVisible()]
    assert len(matches) == 1, (name, len(matches))
    return matches[0]

def value(key):
    x = win.property(key)
    return x.toVariant() if hasattr(x, "toVariant") else x

def check(condition, label):
    global checks
    assert condition, label
    checks += 1
    print("PASS", label, flush=True)

def key(k, modifier=Qt.NoModifier):
    QTest.keyClick(win, k, modifier)
    QTest.qWait(110)

def mouse(item):
    QTest.mouseClick(win, Qt.LeftButton, Qt.NoModifier, item.mapToScene(QPointF(item.width()/2, item.height()/2)).toPoint())
    QTest.qWait(110)

def shot(n):
    im = win.grabWindow()
    assert not im.isNull()
    assert im.save(str(evidence / (n + ".png")))

def fixture():
    # Establish controlled fixture only; subsequent Tab/Backtab/activation are real input.
    win.go(17)
    win.historySelect("TR-002")
    win.historyRangeChange(2)
    win.historyPick(94)
    win.go(13)
    QTest.qWait(110)

def tip_visible(label):
    return any(x.isVisible() and x.property("text") == label
               for x in walk(win.contentItem()))

print("Qt", qVersion(), "actual QQuickWindow offscreen/software; not Windows or DPI evidence", flush=True)
win.openExample("pump")
for width, height, close_key, select_key in (
        (1920,1080,Qt.Key_Return,Qt.Key_Space),
        (1280,720,Qt.Key_Space,Qt.Key_Return),
        (640,480,Qt.Key_Enter,Qt.Key_Return)):
    win.resize(width,height)
    fixture()
    title = find("documentTab17")
    close = find("closeTab17")
    ti = QAccessible.queryAccessibleInterface(title)
    ci = QAccessible.queryAccessibleInterface(close)
    check(ti.role()==QAccessible.Role.PageTab and ti.text(QAccessible.Text.Name)=="历史与趋势"
          and ci.role()==QAccessible.Role.Button and ci.text(QAccessible.Text.Name)=="关闭历史与趋势页签",
          f"{width}: distinct native accessibility roles and names")
    # Direct focus is the fixture starting point; actual Tab and Backtab establish the chain.
    title.forceActiveFocus()
    check(win.activeFocusItem().objectName()=="documentTab17",f"{width}: title focus fixture")
    before = list(value("tabs"))
    key(Qt.Key_Tab)
    check(win.activeFocusItem().objectName()=="closeTab17" and not title.property("activeFocus")
          and list(value("tabs"))==before,f"{width}: natural Tab reaches independent close without action")
    shot(f"r09-{width}-close-focus")
    QTest.qWait(500)
    check(tip_visible("关闭历史与趋势页签"),f"{width}: actual keyboard-focus tooltip visible")
    shot(f"r09-{width}-close-tooltip")
    key(Qt.Key_Backtab)
    check(win.activeFocusItem().objectName()=="documentTab17",f"{width}: Shift+Tab returns title")
    key(select_key)
    check(value("page")==17 and sorted(value("tabs"))==sorted(before)
          and value("historyId")=="TR-002" and value("historyRange")==2 and value("historyIndex")==94,
          f"{width}: real title activation selects only and retains TR-002 sample/time")
    fixture()
    before = list(value("tabs"))
    find("documentTab17").forceActiveFocus()
    key(Qt.Key_Tab)
    check(win.activeFocusItem().objectName()=="closeTab17",f"{width}: close focus established by Tab")
    key(close_key)
    check(value("page")==13 and value("tabs")==[p for p in before if p!=17],
          f"{width}: close key {close_key.name} removes only inactive target, no parent activation")
# Active target closure returns adjacent page, preserving other tabs.
win.resize(1280,720);fixture();win.go(17);QTest.qWait(120)
before = list(value("tabs"))
find("documentTab17").forceActiveFocus();key(Qt.Key_Tab);key(Qt.Key_Return)
check(value("page")==13 and value("tabs")==[p for p in before if p!=17],"active history close returns prior page and preserves other tabs")
# Mouse closing a representative inactive tab cannot activate its parent or remove another tab.
win.go(8);win.go(13);QTest.qWait(110)
before=list(value("tabs"));mouse(find("closeTab8"))
check(value("page")==13 and value("tabs")==[p for p in before if p!=8],"representative inactive model tab mouse close is isolated")
print(f"PASS {checks} targeted checks; no previous matrix repeated", flush=True)
