import QtQuick
import QtTest
TestCase {
    id: test
    name: "OwnerDesignTasks"
    width:1920; height:1080; visible:true
    when: windowShown
    Workbench {id:w;anchors.fill:parent}
    function control(name) {return findChild(w,name)}
    function click(name) {wait(80);let c=control(name);verify(c!==null,name);mouseClick(c);wait(30)}
    function init() {w.create("pump");w.inspector=true;w.problems=false;w.preview=false;w.draft="";w.candidate=true;w.side="工程资源"}
    function test_first_use_blank() {
        w.opened=false;click("createBlank");compare(w.objects.length,0)
        click("openCanvas");let id=w.insert("储罐");compare(w.object().id,id)
        w.draft="原料罐";click("applyName");compare(w.object().name,"原料罐")
        click("save");verify(!w.dirty);w.reopen();compare(w.object().name,"原料罐")
    }
    function test_continue_and_relation_return() {
        click("openCanvas");w.select("g-pump-a");let original=JSON.stringify(w.objects)
        click("bindingLink");compare(w.editor,"绑定");click("toTag");compare(w.editor,"工程点位")
        click("toDevice");compare(w.editor,"设备实例");click("back");click("back");click("back")
        compare(w.editor,"主画面");compare(w.selected,"g-pump-a");compare(JSON.stringify(w.objects),original)
        w.draft="一号供水泵";verify(!w.go("工程点位"));compare(w.editor,"主画面");compare(w.draft,"一号供水泵")
        w.pending=null;w.draft="" // Close modal with Escape, preserving editor.
        keyClick(Qt.Key_Escape);click("preview");verify(w.preview);verify(!control("applyName").enabled)
        click("preview");compare(w.selected,"g-pump-a")
    }
    function test_locate_fix_revalidate() {
        w.invalid=true;click("validate");click("problemLink");compare(w.editor,"绑定");compare(w.selected,"g-pump-b")
        click("fixBinding");verify(!w.invalid);verify(w.validationStale);click("validate");verify(!w.validationStale)
        w.undo();verify(w.invalid);w.redo();verify(!w.invalid)
    }
    function test_general_engineering_and_panels() {
        w.create("tank");w.go("主画面");w.select("g-tank");w.inspector=false;w.problems=true
        wait(50);compare(w.objects[0].kind,"储罐");verify(w.objects[0].device!=="obj-pump-a")
        w.inspector=true;w.go("部署目标");verify(!w.preview)
    }
    function test_z_capture_sizes() {
        w.go("主画面");w.select("g-pump-a");
        let sizes=[[1920,1080],[1366,768],[1280,720]]
        for(let i=0;i<sizes.length;i++) {
            test.width=sizes[i][0];test.height=sizes[i][1];wait(150)
            verify(control("save").visible);verify(control("bindingLink").visible)
            let image=grabImage(w);image.save(decodeURIComponent(Qt.resolvedUrl("workbench-"+sizes[i][0]+".png").toString().replace(/^file:\/\/\//,"")))
        }
    }
}
