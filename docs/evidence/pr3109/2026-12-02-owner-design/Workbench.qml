import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    width: 1920; height: 1080; color: "#F3F5F7"
    property color ink: "#1B2633"
    property color blue: "#2563EB"
    property color line: "#CBD5E1"
    property bool opened: false
    property bool candidate: true
    property bool inspector: true
    property bool problems: false
    property bool preview: false
    property bool dirty: false
    property bool fit: true
    property bool invalid: false
    property bool validationStale: true
    property int revision: 0
    property string projectName: "双泵站设计验证"
    property string editor: "工程概览"
    property string selected: ""
    property string draft: ""
    property string side: "工程资源"
    property string workspace: "项目"
    property var tabs: ["工程概览"]
    property var backstack: []
    property var snapshot: null
    property var undoStack: []
    property var redoStack: []
    property var objects: []
    property string notice: "设计候选 · 全部数据为虚构，未接现场"
    property var pending: null
    readonly property var domains: ["项目", "模型", "画面", "数据", "逻辑", "运行配置", "发布"]
    property var expanded: ["画面"]
    readonly property var groups: [
        {name:"项目",items:["工程概览","工程结构","工程设置"]},
        {name:"模型",items:["对象类型","对象实例","应用定义","应用实例"]},
        {name:"画面",items:["主画面","资产库"]},
        {name:"数据",items:["数据源","工程点位","成员连接"]},
        {name:"逻辑",items:["绑定","业务逻辑"]},
        {name:"运行配置",items:["告警规则","历史与趋势","在线诊断"]},
        {name:"发布",items:["部署目标","发布结果"]}
    ]
    readonly property var resources: ["工程概览", "工程结构", "工程设置", "对象类型", "对象实例", "应用定义", "应用实例", "主画面", "资产库", "数据源", "工程点位", "成员连接", "绑定", "业务逻辑", "告警规则", "历史与趋势", "在线诊断", "部署目标", "发布结果"]
    function copy(x) { return JSON.parse(JSON.stringify(x)) }
    function state() { return {objects:copy(objects), revision:revision, invalid:invalid} }
    function change(fn) {
        if (preview) return false
        undoStack = undoStack.concat([state()]); redoStack=[]; fn()
        objects=copy(objects); dirty=true; revision++; validationStale=true; return true
    }
    function restore(s) {objects=copy(s.objects);revision=s.revision;invalid=s.invalid;dirty=true;validationStale=true}
    function undo() {if(preview || !undoStack.length)return; redoStack=redoStack.concat([state()]);let a=copy(undoStack);restore(a.pop());undoStack=a}
    function redo() {if(preview || !redoStack.length)return; undoStack=undoStack.concat([state()]);let a=copy(redoStack);restore(a.pop());redoStack=a}
    function create(kind) {
        opened=true;preview=false;editor="工程概览";tabs=[editor];backstack=[];selected="";draft="";revision=0;dirty=true;invalid=false;validationStale=true;undoStack=[];redoStack=[]
        projectName=kind==="blank"?"未命名工程":kind==="tank"?"储罐工程设计验证":"双泵站设计验证"
        objects=kind==="blank"?[]:kind==="tank"?[{id:"g-tank",device:"obj-tank",name:"原料罐",kind:"储罐",x:400,y:270,binding:"液位"}]:[{id:"g-pump-a",device:"obj-pump-a",name:"1# 泵",kind:"离心泵",x:400,y:250,binding:"出口压力"},{id:"g-pump-b",device:"obj-pump-b",name:"2# 泵",kind:"离心泵",x:400,y:470,binding:"出口压力"}]
        notice="已创建虚构设计工程；选择画面或模型开始"
    }
    function activate(to) {editor=to;if(tabs.indexOf(to)<0)tabs=tabs.concat([to]);draft=""}
    function go(to) {if(draft.length){pending=to;guard.open();return false}backstack=backstack.concat([{editor:editor,selected:selected,fit:fit}]);activate(to);return true}
    function back() {if(!backstack.length)return;let a=copy(backstack), s=a.pop();if(draft.length){notice="请先应用或取消字段输入";return}backstack=a;activate(s.editor);selected=s.selected;fit=s.fit}
    function select(id) {if(draft.length && selected!==id){notice="请先应用或取消字段输入";return}selected=id;inspector=true}
    function object() {return objects.find(o=>o.id===selected)||null}
    function applyDraft() {if(!draft.trim()||!object())return false;let value=draft.trim();change(()=>objects.find(o=>o.id===selected).name=value);draft="";return true}
    function insert(kind) {let id="g-"+(revision+objects.length+1);change(()=>objects.push({id:id,device:"",name:kind+" "+(objects.length+1),kind:kind,x:600,y:350,binding:"未关联"}));selected=id;side="画面大纲";return id}
    function save() {if(draft.length&&!applyDraft()){notice="名称不能为空，未保存";return false}snapshot=copy({projectName:projectName,objects:objects,revision:revision,invalid:invalid,editor:editor,selected:selected});dirty=false;notice="设计会话快照已保存（内存，不是 .hy 文件）";return true}
    function reopen() {if(!snapshot){notice="本会话还没有快照";return}let s=copy(snapshot);opened=true;projectName=s.projectName;objects=s.objects;revision=s.revision;invalid=s.invalid;editor=s.editor;selected=s.selected;tabs=["工程概览"];if(editor!=="工程概览")tabs=tabs.concat([editor]);draft="";dirty=false;notice="恢复本会话快照；生产保存/退出重开尚未验证"}
    function validate() {problems=true;validationStale=false;notice=invalid?"1 个阻断：2# 泵成员引用不存在":"设计夹具校验无阻断；不代表真实工程校验"}
    function fixBinding() {change(()=>invalid=false);notice="已修复设计夹具引用，请重新校验"}
    function togglePreview() {if(draft.length){notice="请先应用或取消输入";return}preview=!preview;notice=preview?"隔离模拟 · 只读 · 不调用现场":"已返回编辑上下文"}
    component Cmd: Button {
        implicitHeight: 30
        font.family: "Microsoft YaHei UI"; font.pixelSize: 12
        palette.buttonText: root.ink
        ToolTip.visible: hovered; ToolTip.text: text
        background: Rectangle {color: parent.down?"#DCE7FA":parent.hovered?"#EAF2FF":"#F8FAFC";border.color:parent.activeFocus?root.blue:root.line;radius:3}
    }
    component Caption: Label {font.family:"Microsoft YaHei UI";font.pixelSize:13;color:root.ink;elide:Text.ElideRight}
    ColumnLayout {
        anchors.fill: parent; spacing:0
        Rectangle {
            Layout.fillWidth:true;Layout.preferredHeight:28;color:"#ECEFF3"
            RowLayout {anchors.fill:parent;anchors.leftMargin:12
                Caption {text:"Huayan Designer — 产品设计验证件";font.bold:true}
                Item{Layout.fillWidth:true}
                Caption {text:"未连接设备  |  候选，未冻结";Layout.rightMargin:12}
            }
        }
        MenuBar {
            Layout.fillWidth:true
            Menu {title:"工程";Action{text:"新建空白工程";onTriggered:root.create("blank")} Action{text:"从双泵站创建";onTriggered:root.create("pump")} Action{text:"从储罐创建";onTriggered:root.create("tank")} Action{text:"保存设计快照";onTriggered:root.save()} Action{text:"恢复会话快照";onTriggered:root.reopen()}}
            Menu {title:"编辑";Action{text:"撤销";onTriggered:root.undo()} Action{text:"重做";onTriggered:root.redo()}}
            Menu {title:"视图";Action{text:"检查器";checkable:true;checked:root.inspector;onTriggered:root.inspector=!root.inspector} Action{text:"问题区";onTriggered:root.problems=!root.problems} Action{text:"比较：七区活动栏 / 融合导航";onTriggered:root.candidate=!root.candidate}}
            Menu {title:"运行";Action{text:"校验";onTriggered:root.validate()} Action{text:"隔离模拟 / 返回编辑";onTriggered:root.togglePreview()}}
        }
        ToolBar {
            Layout.fillWidth:true;Layout.preferredHeight:40
            RowLayout {anchors.fill:parent;anchors.margins:4;spacing:6
                Caption {text:root.opened?root.projectName+(root.dirty?" *":""):"尚未打开工程";Layout.preferredWidth:230;font.bold:true}
                Cmd {objectName:"save";text:"保存";enabled:root.opened&&!root.preview;onClicked:root.save()}
                Cmd {text:"撤销";enabled:root.undoStack.length>0&&!root.preview;onClicked:root.undo()}
                Cmd {objectName:"validate";text:"校验";enabled:root.opened;onClicked:root.validate()}
                Cmd {objectName:"preview";text:root.preview?"返回编辑":"隔离模拟";enabled:root.opened;onClicked:root.togglePreview()}
                Item {Layout.fillWidth:true}
                Cmd {text:"工程概览";enabled:root.opened;onClicked:root.go("工程概览")}
                Cmd {text:"发布准备";enabled:root.opened&&!root.preview;onClicked:root.go("部署目标")}
            }
        }
        Rectangle {Layout.fillWidth:true;Layout.preferredHeight:26;color:"#EAF2FF";Caption{anchors.centerIn:parent;text:root.preview?"模拟 · 固定修订 "+root.revision+" · 无真实数据/动作":root.candidate?"融合导航候选 B · 七工作区能力保留 · 一级呈现尚待正式评审":"基线对照 A · 七区活动栏 · 共用同一工程与编辑器"}}
        RowLayout {
            Layout.fillWidth:true;Layout.fillHeight:true;spacing:1
            Rectangle {
                visible:!root.candidate;Layout.preferredWidth:72;Layout.fillHeight:true;color:"#ECEFF3"
                Column {anchors.fill:parent;spacing:4;Repeater {model:root.domains;Cmd{required property string modelData;width:72;height:44;text:modelData;onClicked:{root.workspace=modelData;root.side="工程资源"}}}}
            }
            Rectangle {
                Layout.preferredWidth:root.width<1400?210:248;Layout.fillHeight:true;color:"white";border.color:root.line
                ColumnLayout {anchors.fill:parent;anchors.margins:8;spacing:5
                    Caption{text:root.candidate?"工程导航":root.workspace; font.bold:true}
                    ComboBox {Layout.fillWidth:true;model:["工程资源","画面大纲","插入资产"];currentIndex:model.indexOf(root.side);onActivated:root.side=currentText}
                    TextField {id:search;Layout.fillWidth:true;placeholderText:"搜索当前视图";font.pixelSize:12}
                    ScrollView {Layout.fillWidth:true;Layout.fillHeight:true;clip:true
                        Column {width:parent.width;spacing:2
                            Repeater {
                                model: root.side==="工程资源"?root.groups:[]
                                Column {
                                    id:group;required property var modelData
                                    width:196
                                    visible:root.candidate||root.workspace===modelData.name
                                    Cmd {width:196;text:(root.expanded.indexOf(group.modelData.name)>=0?"⌄  ":"›  ")+group.modelData.name
                                        font.bold:true
                                        onClicked:{let a=root.expanded.slice();let n=a.indexOf(group.modelData.name);if(n<0)a.push(group.modelData.name);else a.splice(n,1);root.expanded=a}
                                    }
                                    Repeater {
                                        model: root.expanded.indexOf(group.modelData.name)>=0?group.modelData.items:[]
                                        Cmd {required property string modelData
                                            width:196;text:"    "+modelData;visible:search.text.length===0||modelData.indexOf(search.text)>=0
                                            enabled:root.opened&&!root.preview
                                            onClicked:root.go(modelData)
                                            background:Rectangle{color:root.editor===parent.modelData?"#EAF2FF":"white";border.width:0}
                                        }
                                    }
                                }
                            }
                            Repeater {
                                model:root.side==="插入资产"?["离心泵","储罐","阀门","仪表","文本"]:root.side==="画面大纲"?root.objects.map(o=>o.name):[]
                                Cmd {required property string modelData;required property int index
                                    width:196;text:root.side==="工程资源"?"›  "+modelData:modelData;visible:search.text.length===0||modelData.indexOf(search.text)>=0
                                    enabled:root.opened&&!root.preview
                                    onClicked:{if(root.side==="插入资产")root.insert(modelData);else if(root.side==="画面大纲")root.select(root.objects[index].id);else root.go(modelData)}
                                }
                            }
                        }
                    }
                    Cmd{text:"+ 新建画面";Layout.fillWidth:true;enabled:root.opened&&!root.preview;onClicked:root.go("主画面")}
                }
            }
            ColumnLayout {
                Layout.fillWidth:true;Layout.fillHeight:true;spacing:0
                ScrollView {Layout.fillWidth:true;Layout.preferredHeight:34;clip:true
                    Row {spacing:1;Repeater{model:root.tabs;Cmd{required property string modelData;text:modelData;onClicked:root.go(modelData);background:Rectangle{color:root.editor===parent.text?"white":"#ECEFF3";border.color:root.line}}}}
                }
                ToolBar {Layout.fillWidth:true;Layout.preferredHeight:38
                    RowLayout {anchors.fill:parent;anchors.margins:3
                        Cmd {objectName:"back";text:"返回来源";enabled:root.backstack.length>0;onClicked:root.back()}
                        Caption{text:root.editor;Layout.fillWidth:true;font.bold:true}
                        Cmd{text:"插入";visible:root.editor==="主画面";enabled:!root.preview;onClicked:root.side="插入资产"}
                        Cmd{text:"适应画面";visible:root.editor==="主画面";onClicked:root.fit=true}
                        Cmd{text:root.inspector?"收起属性":"显示属性";onClicked:root.inspector=!root.inspector}
                    }
                }
                Rectangle {
                    id:content;Layout.fillWidth:true;Layout.fillHeight:true;color:"#F3F5F7";clip:true
                    Column {visible:!root.opened;anchors.centerIn:parent;spacing:16
                        Caption{text:"开始工业应用工程";font.pixelSize:20;font.bold:true}
                        Cmd{objectName:"createBlank";text:"新建空白工程";onClicked:root.create("blank")}
                        Cmd{objectName:"createPump";text:"从双泵站创建";onClicked:root.create("pump")}
                        Cmd{text:"从储罐创建";onClicked:root.create("tank")}
                        Cmd{text:"继续本会话工程";enabled:root.snapshot!==null;onClicked:root.reopen()}
                    }
                    Item {
                        id:sheet;visible:root.opened&&root.editor==="主画面"
                        width:1200;height:760
                        scale:Math.min((content.width-32)/width,(content.height-32)/height)
                        anchors.centerIn:parent
                        Rectangle{anchors.fill:parent;color:"white";border.color:root.line}
                        Caption{x:28;y:24;text:root.projectName+" / 主画面";font.pixelSize:22;font.bold:true}
                        Caption{x:28;y:62;text:root.preview?"模拟 · 未接现场":"设计态 · 设备图形为语义轮廓候选";font.pixelSize:16}
                        Rectangle {visible:root.objects.length>1;x:170;y:230;width:18;height:330;color:"#94A3B8"}
                        Rectangle {visible:root.objects.length>1;x:840;y:230;width:18;height:330;color:"#94A3B8"}
                        Repeater {
                            model:root.objects
                            Item {
                                id:g;required property var modelData
                                x:modelData.x;y:modelData.y;width:220;height:150
                                Rectangle{visible:root.objects.length>1;x:-220;y:52;width:220;height:12;color:"#94A3B8"}
                                Rectangle{visible:root.objects.length>1;x:140;y:52;width:300;height:12;color:"#94A3B8"}
                                Rectangle {x:0;y:0;width:220;height:150;color:"transparent";border.width:root.selected===g.modelData.id?2:0;border.color:root.blue}
                                Rectangle {x:24;y:18;width:100;height:80;radius:g.modelData.kind==="储罐"?8:40;color:"#ECEFF3";border.color:"#647386";border.width:3
                                    Rectangle{x:88;y:10;width:64;height:60;radius:4;color:"#CBD5E1";border.color:"#647386";border.width:2}
                                    Caption{anchors.centerIn:parent;text:g.modelData.kind==="储罐"?"液位":"M";font.pixelSize:24}
                                }
                                Caption{x:12;y:102;width:205;text:g.modelData.name;horizontalAlignment:Text.AlignHCenter;font.pixelSize:18;font.bold:true}
                                Caption{x:12;y:128;width:205;text:root.preview?"模拟 · 停止":"未接入 · "+g.modelData.binding;horizontalAlignment:Text.AlignHCenter;font.pixelSize:14}
                                MouseArea {anchors.fill:parent;enabled:!root.preview
                                    property real startX;property real startY
                                    onPressed:{root.select(g.modelData.id);startX=mouseX;startY=mouseY}
                                    onReleased:{let dx=mouseX-startX,dy=mouseY-startY;if(Math.abs(dx)+Math.abs(dy)>5)root.change(()=>{let o=root.objects.find(o=>o.id===g.modelData.id);o.x=Math.max(0,Math.min(980,o.x+dx));o.y=Math.max(100,Math.min(600,o.y+dy))})}
                                }
                            }
                        }
                        Caption {visible:root.objects.length===0;anchors.centerIn:parent;text:"从左侧“插入资产”选择图元，开始编排";font.pixelSize:22}
                        Caption {x:28;y:714;text:"工艺连接只表达设计关系；流向、运行、质量、告警须独立表达";font.pixelSize:14}
                    }
                    ScrollView {
                        visible:root.opened&&root.editor!=="主画面";anchors.fill:parent;anchors.margins:24;clip:true
                        Column {width:Math.max(300,content.width-48);spacing:12
                            Caption{text:root.editor;font.pixelSize:20;font.bold:true}
                            Caption {width:parent.width;wrapMode:Text.Wrap;text:root.editor==="工程概览"?"工程任务：建立对象和画面 → 关联数据 → 定位问题 → 准备发布。模型与画面可双轨编辑。":root.editor==="部署目标"||root.editor==="发布结果"?"发布尚未执行。保存与有效校验之后，仍需目标能力、依赖、权限及签发检查。":root.editor==="设备实例"?"具体实例："+(root.object()?root.object().device:"")+"；实例参数与类型定义分开编辑。":"当前集合或对象的设计投影；不代表产品后端已实现。"}
                            Row {spacing:8;visible:root.editor==="工程概览"
                                Cmd{objectName:"openCanvas";text:"编辑主画面";onClicked:root.go("主画面")}
                                Cmd{text:"配置对象实例";onClicked:root.go("对象实例")}
                            }
                            Repeater {model:root.editor==="对象实例"?root.objects:[]
                                Cmd{required property var modelData;text:modelData.name+"  ·  "+modelData.kind;onClicked:{root.select(modelData.id);root.go("设备实例")}}
                            }
                            Row {spacing:8;visible:["绑定","工程点位","设备实例","成员连接"].indexOf(root.editor)>=0
                                Cmd{objectName:"toTag";text:"查看点位";onClicked:root.go("工程点位")}
                                Cmd{objectName:"toDevice";text:"查看设备实例";onClicked:root.go("设备实例")}
                                Cmd{text:"关联画面";onClicked:root.go("主画面")}
                            }
                            GridLayout {columns:2;visible:["绑定","工程点位","设备实例","成员连接"].indexOf(root.editor)>=0
                                Caption{text:"表现对象"} Caption{text:root.object()?root.object().id:"未选择"}
                                Caption{text:"工业对象"} Caption{text:root.object()?root.object().device:"未关联"}
                                Caption{text:"目标属性"} Caption{text:"压力显示 / 数值"}
                                Caption{text:"来源成员"} Caption{text:root.invalid?"不存在的成员":"出口压力 · kPa";color:root.invalid?"#B42318":root.ink}
                                Caption{text:"点位 / 数据源"} Caption{text:"Pressure_A / 虚构数据源，未接入"}
                            }
                            Cmd {objectName:"fixBinding";visible:root.editor==="绑定"&&root.invalid;text:"选择有效成员：出口压力";enabled:!root.preview;onClicked:root.fixBinding()}
                            Caption {visible:root.editor==="部署目标"||root.editor==="发布结果";text:"工程修订 → Release Baseline → RuntimeSnapshot → RuntimePackage → Runtime"}
                            Cmd {visible:root.editor==="部署目标"||root.editor==="发布结果";text:"构建未接通（设计验证件）";enabled:false}
                            Caption {visible:["在线诊断","业务逻辑","告警规则","历史与趋势"].indexOf(root.editor)>=0;text:"保留专业编辑入口；本轮原型未验证此领域完整任务"}
                        }
                    }
                }
                Rectangle {
                    visible:root.problems;Layout.fillWidth:true;Layout.preferredHeight:120;color:"white";border.color:root.line
                    ColumnLayout {anchors.fill:parent;anchors.margins:8
                        Caption{text:"问题  |  修订 "+root.revision+(root.validationStale?" · 结果已过期":" · 已校验")}
                        Cmd{objectName:"problemLink";text:root.invalid?"阻断  ·  2# 泵 → 压力显示 → 来源成员不存在 · 定位":"无阻断（设计夹具）";enabled:root.invalid;onClicked:{root.select(root.objects[Math.min(1,root.objects.length-1)].id);root.go("绑定")}}
                        Cmd{text:"注入引用错误（设计自审）";enabled:root.objects.length>0&&!root.preview;onClicked:{root.change(()=>root.invalid=true);root.validate()}}
                    }
                }
            }
            Rectangle {
                visible:root.inspector&&root.opened;Layout.preferredWidth:root.width<1400?260:300;Layout.fillHeight:true;color:"white";border.color:root.line
                ColumnLayout {anchors.fill:parent;anchors.margins:12;spacing:10
                    Caption{text:"检查器";font.bold:true}
                    Caption {text:root.object()?root.object().name:"未选择对象";font.pixelSize:16;font.bold:true}
                    Caption {text:root.object()?"画面图元 · "+root.object().kind:"选择画面图元查看局部属性"}
                    Label {text:"名称";visible:root.object()!==null}
                    TextField {id:nameField;objectName:"nameField";Layout.fillWidth:true;visible:root.object()!==null;enabled:!root.preview;text:root.draft.length?root.draft:root.object()?root.object().name:"";onTextEdited:root.draft=text}
                    Row {visible:root.object()!==null;spacing:6;Cmd{objectName:"applyName";text:"应用";enabled:!root.preview&&root.draft.trim().length>0;onClicked:root.applyDraft()} Cmd{text:"取消输入";onClicked:root.draft=""}}
                    Caption{text:root.draft.length?"字段尚未提交":"字段已同步设计会话"}
                    Rectangle {Layout.fillWidth:true;height:1;color:root.line}
                    Caption{text:"数据与关联";font.bold:true}
                    Cmd{objectName:"bindingLink";text:"查看绑定与来源";enabled:root.object()!==null;onClicked:root.go("绑定")}
                    Cmd{text:"查看设备实例";enabled:root.object()!==null;onClicked:root.go("设备实例")}
                    Caption{Layout.fillWidth:true;wrapMode:Text.Wrap;text:"来源：设计夹具\n质量：未知\n新鲜度：无样本\n连接：未连接\n告警：未评估"}
                    Item{Layout.fillHeight:true}
                    Caption{Layout.fillWidth:true;wrapMode:Text.Wrap;text:"资产来源 / 版本 / 升级影响按需查看，不覆盖设备图形。"}
                }
            }
        }
        Rectangle {Layout.fillWidth:true;Layout.preferredHeight:26;color:"#ECEFF3";Caption{anchors.fill:parent;anchors.leftMargin:12;verticalAlignment:Text.AlignVCenter;text:(root.preview?"模拟只读":"离线设计")+"  |  "+root.notice}}
    }
    Dialog {
        id:guard;title:"当前字段尚未提交";anchors.centerIn:parent;modal:true
        Column {spacing:12;Label{text:"应用后继续，或放弃字段输入；取消将留在原处。"}
            Row {spacing:8
                Cmd{text:"应用并继续";onClicked:{if(root.applyDraft()){guard.close();root.go(root.pending)}}}
                Cmd{text:"放弃输入并继续";onClicked:{root.draft="";guard.close();root.go(root.pending)}}
                Cmd{text:"取消";onClicked:guard.close()}
            }
        }
    }
}
