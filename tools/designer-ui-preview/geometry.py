from PySide6.QtGui import QGuiApplication
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickWindow
from PySide6.QtCore import QUrl,QTimer,QPointF,QRectF
from PySide6.QtTest import QTest
from pathlib import Path
import sys
app=QGuiApplication(sys.argv);engine=QQmlApplicationEngine();engine.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))));w=engine.rootObjects()[0]
def descend(item):
    for child in item.childItems():
        if not child.isVisible():continue
        yield child
        yield from descend(child)
def descendants_unclipped(item):
    for child in item.childItems():
        if not child.isVisible() or child.width()<=0.5 or child.height()<=0.5:continue
        yield child
        if not child.clip():yield from descendants_unclipped(child)
def bounds(item,relative):
    a=item.mapToItem(relative,QPointF(0,0));b=item.mapToItem(relative,QPointF(item.width(),item.height()))
    return QRectF(a,b).normalized()
def audit():
    problems=[];sections=0;bounds_checks=0;sibling_checks=0
    for width,height,pages in [(1280,720,list(range(23))),(640,480,[2,4,5,6,7,8,9,11,12,14,16,17,19,20,21,22]),(1920,1080,[5,6,7,8,12,14,16,17,19,20,21,22])]:
        w.resize(width,height);QTest.qWait(100)
        for p in pages:
            w.setProperty("projectOpen",p>=3);w.setProperty("hasChanges",False);w.go(p);QTest.qWait(100)
            items=[x for x in descend(w.contentItem()) if x.objectName()=="uxSection"]
            sections+=len(items)
            for i,section in enumerate(items):
                outer=QRectF(0,0,section.width(),section.height())
                title=next((x for x in descend(section) if x.objectName()=="sectionTitle"),None)
                body=next((x for x in descend(section) if x.objectName()=="sectionBody"),None)
                if not body or not title:
                    problems.append((width,p,i,"missing section body/title"));continue
                for item in [title,body]+list(descendants_unclipped(body)):
                    box=bounds(item,section);bounds_checks+=1
                    if box.left()<-0.5 or box.top()<-0.5 or box.right()>outer.right()+.5 or box.bottom()>outer.bottom()+.5:
                        problems.append((width,p,i,item.metaObject().className(),round(box.bottom(),1),round(outer.height(),1)))
                for candidate in items[i+1:]:
                    if candidate.parentItem()!=section.parentItem():continue
                    sibling_checks+=1
                    overlap=bounds(section,section.parentItem()).intersected(bounds(candidate,section.parentItem()))
                    if overlap.width()>.5 and overlap.height()>.5:problems.append((width,p,i,"overlapping sibling",overlap.width(),overlap.height()))
    print(f"Geometry checked {sections} sections, {bounds_checks} title/body/unclipped descendant rects, {sibling_checks} sibling pairs")
    if problems:
        print("FAIL",len(problems));[print(x) for x in problems];app.exit(1)
    else:
        print("PASS no visible unclipped section content outside card and no intersecting sibling cards (scroll clipping exempt)");app.exit(0)
QTimer.singleShot(160,audit);sys.exit(app.exec())
