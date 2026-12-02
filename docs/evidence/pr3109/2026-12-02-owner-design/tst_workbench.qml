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
    function test_canvas_pointer_edit_and_context() {
        w.go("主画面");wait(100)
        let a=control("drag-g-pump-a");verify(a!==null)
        let original=w.objects[0].x
        mouseDrag(a,40,40,35,20,Qt.LeftButton);wait(100)
        verify(w.objects[0].x>original,"pointer drag must update geometry")
        w.undo();compare(w.objects[0].x,original)
        w.select("g-pump-b");w.draft="未提交名称";wait(80);a=control("drag-g-pump-a");mouseDrag(a,40,40,35,20,Qt.LeftButton);wait(80)
        compare(w.selected,"g-pump-b");compare(w.objects[0].x,original);compare(w.draft,"未提交名称");w.draft=""
        w.select("g-pump-a");wait(80);let handle=control("resize-g-pump-a");verify(handle!==null)
        mouseDrag(handle,5,5,24,16,Qt.LeftButton);wait(80);verify(w.objects[0].w>220,"resize handle must commit width")
        w.undo();verify(!w.objects[0].w)
        w.select("g-pump-a");w.select("g-pump-b",true);w.alignLeft()
        compare(w.objects[0].x,w.objects[1].x)
        w.select("g-pump-a");let device=w.object().device;let count=w.objects.length
        w.duplicate();compare(w.objects.length,count+1);compare(w.object().device,device)
        let cloned=w.selected;w.deleteSelected();compare(w.objects.length,count);w.undo();verify(w.objects.some(o=>o.id===cloned))
        w.select("g-pump-a");w.fit=false;w.zoom=.75;w.panX=43;w.panY=-20
        w.go("设备实例");w.back();compare(w.zoom,.75);compare(w.panX,43);compare(w.panY,-20)
    }
    function test_model_first_two_instances_and_connections() {
        w.create("blank");w.deviceKind="储罐";w.go("对象实例");click("addDevice");click("addDevice")
        compare(w.devices.length,2);verify(w.devices[0].id!==w.devices[1].id)
        w.go("主画面");let a=w.insert("储罐");w.associateDevice(0);w.setParameter(220)
        let b=w.insert("储罐");w.associateDevice(1);w.setParameter(400)
        compare(w.devices[0].parameter,220);compare(w.devices[1].parameter,400)
        w.devices[1].type="离心泵";verify(!w.associateDevice(1));w.devices[1].type="储罐"
        w.go("数据源");w.configure("source","离线储罐数据");w.go("业务逻辑");w.configure("rule","液位联动")
        w.go("告警规则");w.configure("alarm",350);w.go("历史与趋势");w.configure("interval",10);w.go("主画面")
        w.tool="连接";w.port(a);w.port(b);compare(w.connections.length,1)
        click("validate");click("save");w.objects=[];w.devices=[];w.connections=[];w.reopen()
        compare(w.objects.length,2);compare(w.devices[0].parameter,220);compare(w.connections.length,1);compare(w.configuration.interval,10);compare(w.configuration.source,"离线储罐数据")
        w.go("部署目标");verify(!w.preview);verify(w.snapshot!==null)
    }
    function test_graphic_families_capture() {
        w.go("主画面");w.objects=[];w.connections=[]
        let kinds=["离心泵","储罐","阀门","仪表","文本"]
        for(let i=0;i<kinds.length;i++){w.insert(kinds[i]);w.geometry("x",80+i*220);w.geometry("y",300)}
        wait(150);let image=grabImage(w);image.save(decodeURIComponent(Qt.resolvedUrl("graphic-families.png").toString().replace(/^file:\/\/\//,"")))
    }
    function test_keyboard_input_and_domain_commit() {
        w.go("主画面");w.select("g-pump-a");wait(80)
        let field=control("nameField");mouseClick(field);keyClick(Qt.Key_A,Qt.ControlModifier);keyClick(Qt.Key_P)
        click("applyName");compare(w.object().name,"p")
        w.go("数据源");wait(80);field=control("domainValue");mouseClick(field);keyClick(Qt.Key_A,Qt.ControlModifier);keyClick(Qt.Key_D);keyClick(Qt.Key_Tab);wait(80)
        compare(w.configuration.source,"d")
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
