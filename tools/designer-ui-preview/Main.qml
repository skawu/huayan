import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
 id: win
 width: 1920; height: 1080; minimumWidth: 640; minimumHeight: 480
 visible: true; color: "#f4f6f9"; title: "Huayan Designer · 界面交互设计候选"
 readonly property color ink: "#253446"
 readonly property color muted: "#647589"
 readonly property color border: "#dce3eb"
 readonly property color accent: "#2468d9"
 readonly property color soft: "#eef4ff"
 readonly property bool compact: width < 1050
 property bool projectOpen: false
 property int workspace: 0
 property int page: 0
 property int selectedRow: -1
 property string currentProject: "北翼中央泵房监控工程"
 property string projectKind: "pump"
 readonly property string drawingTitle:projectKind==="tank"?"储罐总览":"泵站总览"
 readonly property int issueCount:rows(18).length
 property string projectId: "DEMO-PUMP"
 property string wizardName: ""
 property string wizardKind: "pump"
 property int wizardStep: 1
 property string pendingSource: "pump"
 property var stateValues: ({})
 property var savedValues: ({})
 property var devices: []
 property var savedDevices: []
 property string draggingId:""
 property real liveX:0
 property real liveY:0
 property bool loadingProject: false
 function defaultDevices(kind){if(kind==="tank")return [{n:"储水箱 T-101",id:"T-101",type:"tank",src:"device-tank.svg",x:.12,y:.18},{n:"储水箱 T-102",id:"T-102",type:"tank",src:"device-tank.svg",x:.56,y:.18}];return [{n:"储水箱 T-101",id:"T-101",type:"tank",src:"device-tank.svg",x:.015,y:.22},{n:"排水泵 P-101",id:"P-101",type:"pump",src:"device-pump-industrial.svg",x:.30,y:.21},{n:"排水泵 P-102",id:"P-102",type:"pump",src:"device-pump-industrial.svg",x:.30,y:.68},{n:"阀门 V-101",id:"V-101",type:"valve",src:"device-valve-ball.svg",x:.76,y:.18}]}
 function newProject(kind,name,id){projectKind=kind;currentProject=name;projectId=id;devices=defaultDevices(kind);savedDevices=JSON.parse(JSON.stringify(devices));stateValues={};savedValues={};lastDeviceId=kind==="tank"?"T-101":"P-101";lastDeviceName=kind==="tank"?"储水箱 T-101":"排水泵 P-101";hasChanges=false;projectOpen=true;tabs=[3,10];go(3)}
 function field(k,d){return stateValues[k]===undefined?d:stateValues[k]}
 function updateField(k,v){if(!k)return;let copy=Object.assign({},stateValues);copy[k]=v;stateValues=copy;hasChanges=true}
 function saveMock(){savedValues=Object.assign({},stateValues);savedDevices=JSON.parse(JSON.stringify(devices));hasChanges=false;notify("模拟保存完成 · 不写文件")}
 function moveDevice(i,x,y){let copy=JSON.parse(JSON.stringify(devices));copy[i].x=Math.max(0,Math.min(.78,x));copy[i].y=Math.max(0,Math.min(.78,y));devices=copy;hasChanges=true}
 function objectIndex(id){return devices.findIndex(function(d){return d.id===id})}
 function selectedPosition(axis){let i=objectIndex(selectedId);return i<0?"—":Math.round((draggingId===selectedId?(axis==="x"?liveX:liveY):devices[i][axis])*1000).toString()}
 function routeFromWelcome(){wizardName="";wizardStep=1;wizardKind="pump";go(1)}
 Component.onCompleted: {devices=defaultDevices("pump");savedDevices=JSON.parse(JSON.stringify(devices))}

 property string pendingAction: ""
 property string stateMode: "normal"
 property string selectedName: "排水泵 P-101"
 property string selectedId: "P-101"
 property string lastDeviceId: "P-101"
 property string lastDeviceName: "排水泵 P-101"
 property bool drawer: false
 property bool inspector: true
 property bool problems: false
 property bool hasChanges: false
 property string toast: ""
 property int zoom: 72
 property int inspectorTab: 0
 property int treeTab: 0
 property var tabs: [3,10]
 function closeTab(p){let old=tabs;let i=old.indexOf(p);tabs=old.filter(function(t){return t!==p});if(page===p)go(tabs.length?tabs[Math.max(0,i-1)]:3)}
 function tabLabel(p){return p===10?drawingTitle:p===8?"设备实例":p===13?"点位映射":p===3?"项目总览":names[p]}
 property var workspaces: ["项目","模型","画面","数据","逻辑","运行配置","发布"]
 property var symbols: ["▦","◇","▣","≡","⌘","◉","⇧"]
 property var groups: [[0,1,2,3,4,5],[6,7,8],[9,10,11],[12,13],[14,15],[16,17,18,19,20],[21,22]]
 property var ids: ["welcome","projectNew","projectImport","projectOverview","projectStructure","projectSettings","modelBrowser","modelDefinition","modelInstances","pageManager","canvas","library","dataSources","tags","bindings","actionEditor","alarmRules","historyTrend","validation","preview","diagnostics","deployTarget","publish"]
 property var names: ["启动与项目选择","新建工程","导入与迁移","项目总览","工程结构","工程设置","模型浏览","模型定义","实例配置","页面管理","画布编辑器","组件库","数据源","Tag / 点位映射","绑定配置","逻辑与动作","告警规则","历史与趋势","校验与问题","预览与仿真","在线诊断","部署目标","构建与发布"]
 property var summaries: ["选择一个工程开始工作","创建独立工程身份","分析工程来源与兼容性","工程状态与下一步","对象与页面的层级关系","工程级设置","定义与实例统一浏览","工业对象结构与参数","实例身份与独立参数","页面及导航关系","图元、对象与画面编排","版本化工业资产","数据连接定义与状态","统一点位与工业对象语义","源、目标与转换关系","条件、事件与动作","规则、条件和确认语义","采样策略与趋势展示","问题定位与修复","隔离模拟体验","只读状态与差异","目标、依赖与配置","构建、证据与交付"]
 function go(p) {
   if(p===0&&projectOpen){returnHome();return}
   if(p >= 3 && !projectOpen) projectOpen=true
   page=p
   for (let g=0;g<groups.length;g++) if(groups[g].indexOf(p)>=0) workspace=g
   if(p>=3) tabs=tabs.filter(function(t){return t!==p}).concat([p])
   selectedRow=-1; drawer=false; treeTab=0; inspectorTab=0; stateMode="normal"; if(p===10)selectObject(lastDeviceName,lastDeviceId);else if(p===7)selectObject(projectKind==="tank"?"储罐模型":"离心泵模型",projectKind==="tank"?"MODEL-TANK-01":"MODEL-PUMP-01");else if(rows(p).length>0){selectedRow=0;if(p===13||p===8){let idx=rows(p).findIndex(function(row){return row[0].split(".")[0]===lastDeviceId});if(idx>=0) selectedRow=idx}selectObject(rows(p)[selectedRow][1],rows(p)[selectedRow][0])}else selectObject("未选择","—")
 }
 function notify(t){toast=t; toastTimer.restart()}
 function openExample(kind){pendingSource=kind==="tank"?"tank":"pump";if(hasChanges){pendingAction="open";modal.message="当前界面有模拟修改。确认放弃并打开示例？";modal.open()}else newProject(pendingSource,pendingSource==="tank"?"储罐液位监控工程":"北翼中央泵房监控工程",pendingSource==="tank"?"DEMO-TANK":"DEMO-PUMP")}
 function returnHome(){if(hasChanges){pendingAction="home";modal.message="当前界面有模拟修改。确认放弃并返回启动页？";modal.open()}else{projectOpen=false;page=0}}
 function actionLabel(p){return ({4:"查看结构",5:"模拟应用",6:"查看模型",7:"新增成员",8:"新增实例",9:"新建页面",10:zoom+"%",11:"浏览资产",12:"新增数据源",13:"配置映射",14:"新增绑定",15:"新增动作",16:"添加规则",17:"添加趋势",18:"定位问题",19:"启动模拟",20:"刷新示意",21:"选择目标",22:"构建预检"})[p]||"查看详情"}
 function inspectorFields(){if(selectedId==="—")return []; if(inspectorTab===1)return [["来源",selectedId],["目标",page===10?"图元运行状态":"当前配置"],["映射状态","模拟绑定"]];if(inspectorTab===2)return [["工作模式","离线设计"],["数据来源","模拟"],["数据质量","未接现场"]];if(page===10)return [["对象名称",selectedName],["对象标识",selectedId]];let r=rows(page)[selectedRow];if(page===7||page===8)return [["模型 / 实例",selectedName],["稳定标识",selectedId],["来源定义",projectKind==="tank"?"储罐 · V1":"离心泵 · V1"],["参数模式",page===7?"定义约束":"独立覆盖"]];if(page===13)return [["Tag",selectedId],["工程对象",selectedName],["类型 / 单位",r?r[2]:"未选择"],["数据源","SRC-01 / 模拟"],["质量","未接现场"]];if(page===15)return [["动作",selectedName],["规则编号",selectedId],["触发","模拟条件"],["执行方式","人工确认"],["失败处理","停止 / 提示"]];if(page===18)return [["问题",selectedName],["编号",selectedId],["位置",r?r[2]:"未选择"],["严重性",r?r[3]:"未选择"],["下一步","定位对象并检查映射"]];if(page>=21)return [["目标",selectedName],["标识",selectedId],["版本","设计候选"],["签名","未配置"],["制品","未生成"]];return [["标识",selectedId],["名称",selectedName],["配置 / 类型",r?r[2]:"未选择"],["状态",r?r[3]:"只读"]]}

 function selectObject(n,id){selectedName=n;selectedId=id;inspectorTab=0;if(objectIndex(id)>=0){lastDeviceId=id;lastDeviceName=n}}
 Timer{id:toastTimer; interval:3000; onTriggered:toast=""}
 Shortcut{sequence:"Ctrl+S";onActivated:{if(projectOpen)saveMock()}}
 Shortcut{sequence:"Ctrl+O";onActivated:openExample()}
 Shortcut{sequence:"Ctrl+1";onActivated:go(3)}
 Shortcut{sequence:"Ctrl+2";onActivated:go(7)}
 Shortcut{sequence:"Ctrl+3";onActivated:go(10)}
 Shortcut{sequence:"Ctrl+4";onActivated:go(13)}
 Shortcut{sequence:"Esc";onActivated:{drawer=false;problems=false;modal.close()}}
 component Txt: Text {color:win.ink; font.family:"Noto Sans CJK SC"; font.pixelSize:13; elide:Text.ElideRight; verticalAlignment:Text.AlignVCenter}
 component Btn: Button {
  property bool primary:false
  property bool chosen:false
  font.family:"Noto Sans CJK SC"; font.pixelSize:13
  implicitHeight:32; leftPadding:12; rightPadding:12
  contentItem: Txt {text:parent.text; color:!parent.enabled?"#a6b1bf":parent.primary?"white":parent.chosen?win.accent:win.ink; horizontalAlignment:Text.AlignHCenter}
  background: Rectangle {radius:4; color:!parent.enabled?"#f1f3f6":parent.primary?(parent.down?"#174da7":win.accent):parent.chosen?win.soft:parent.hovered?"#eef2f6":"white";border.color:parent.activeFocus?win.accent:parent.primary?win.accent:parent.chosen?"#c9dcff":win.border; border.width:parent.activeFocus?2:1}
 }
 component Section: Rectangle {
   property string heading:""
   property alias contents: body.data
   color:"white"; border.color:win.border; radius:6
   ColumnLayout{anchors.fill:parent;anchors.margins:16;spacing:12
     Txt{text:parent.parent.heading;font.pixelSize:15;font.bold:true;Layout.fillWidth:true}
     ColumnLayout{id:body;Layout.fillWidth:true;Layout.fillHeight:true;spacing:8}
   }
 }
 component Field: Rectangle {
   property string value:""
   property bool editing:false
   property string stateKey:""
   color:editing?"white":"#f5f7fa";border.color:edit.activeFocus?win.accent:win.border;radius:3
   implicitHeight:32
   TextInput{id:edit;anchors.fill:parent;anchors.margins:8;text:parent.stateKey!==""?win.field(parent.stateKey,parent.value):parent.value;color:win.ink;font.family:"Noto Sans CJK SC";font.pixelSize:13;readOnly:!parent.editing;verticalAlignment:TextInput.AlignVCenter;clip:true;onEditingFinished:{if(parent.editing){if(parent.stateKey!=="")win.updateField(parent.stateKey,text);else parent.value=text;win.hasChanges=true}}}
 }
 component Line: Rectangle {color:win.border; implicitHeight:1; Layout.fillWidth:true}
 component Tag: Rectangle {
  property string caption:"模拟"
  property color tone:"#2468d9"
  implicitHeight:24; implicitWidth:t.implicitWidth+16;radius:4;color:Qt.lighter(tone,1.82)
  Txt{id:t;anchors.centerIn:parent;text:parent.caption;color:parent.tone;font.pixelSize:11}
 }
 component ItemRow: Rectangle {
  property string caption:""
  property string detail:""
  property bool picked:false
  signal clicked()
  activeFocusOnTab:true; Accessible.role:Accessible.Button;Accessible.name:caption; Keys.onReturnPressed:clicked();Keys.onSpacePressed:clicked()
  border.width:activeFocus?2:0;border.color:win.accent
  implicitHeight:34; color:picked?win.soft:ma.containsMouse?"#f0f4f8":"transparent";radius:3
  Rectangle{anchors.left:parent.left;width:3;height:parent.height;color:parent.picked?win.accent:"transparent"}
  RowLayout{anchors.fill:parent;anchors.leftMargin:10;anchors.rightMargin:8;spacing:8
    Txt{text:"◇";color:parent.parent.picked?win.accent:win.muted;font.pixelSize:14}
    Txt{text:parent.parent.caption;Layout.fillWidth:true;color:parent.parent.picked?win.accent:win.ink}
    Txt{text:parent.parent.detail;font.pixelSize:11;color:win.muted}
  }
  MouseArea{id:ma;anchors.fill:parent;hoverEnabled:true;onClicked:{parent.forceActiveFocus();parent.clicked()}}
 }
 function rows(p){
   if(projectKind==="tank"){if(p===12)return [["SRC-01","储罐数据源","本地模拟","模拟"]];if(p===17)return [["TR-001","储罐 T-101 液位","1 s / 7 d","设计候选"],["TR-002","储罐 T-102 液位","1 s / 7 d","设计候选"]];if(p===20)return [["T-101","储水箱 1#","离线 · 未接设备","只读"],["T-102","储水箱 2#","离线 · 未接设备","只读"]];if(p===6||p===7||p===8)return [["T-101","储水箱 1#","储罐模型","已配置"],["T-102","储水箱 2#","储罐模型","已配置"]];if(p===13)return [["T-101.Level","储水箱 1#","Float · m","模拟"],["T-102.Level","储水箱 2#","Float · m","待映射"]];if(p===14)return [["B-001","T-101.Level","储罐 / 液位","已配置"],["B-002","T-102.Level","储罐 / 液位","待映射"]];if(p===15)return [["ACT-001","高液位提示","条件 → 提示","模拟"]];if(p===18)return [["ISS-001","T-102.Level 未映射","数据 / Tag 映射","警告"]]}
   if(p===4)return [[currentProject,"工程","1 个工程","离线"],["设备对象","目录","3 个实例","已配置"],["画面资源","目录","3 个页面","待校验"]]
   if(p===5)return [["工程名称",currentProject,"文本","模拟"],["目标平台","Windows x64","配置","模拟"],["默认画面",drawingTitle,"页面","模拟"]]
   if(p===6||p===7||p===8)return [["P-101","排水泵 1#","离心泵模型","已配置"],["P-102","排水泵 2#","离心泵模型","已配置"],["T-101","储水箱","储罐模型","已配置"],["V-101","电动阀门","阀门模型","待校验"]]
   if(p===9)return [["PAGE-01",drawingTitle,"1920 × 1080","启动页"],["PAGE-02","设备详情","1920 × 1080","草稿"],["PAGE-03","告警与趋势","1920 × 1080","草稿"]]
   if(p===12)return [["SRC-01","泵房数据源","MQTT / 模拟","离线"],["SRC-02","设备状态","本地模拟","模拟"]]
   if(p===13)return [["P-101.Running","排水泵 1#","Bool · 运行状态","模拟"],["P-102.Pressure","排水泵 2#","Float · MPa","模拟"],["T-101.Level","储水箱","Float · m","模拟"],["V-101.Open","电动阀门","Bool · 开关","待映射"]]
   if(p===14)return [["B-001","P-101.Running","泵图元 / 运行状态","已配置"],["B-002","T-101.Level","储罐 / 液位","已配置"],["B-003","V-101.Open","阀门 / 开启","待映射"]]
   if(p===15)return [["ACT-001","泵启动请求","条件 → 确认 → 请求","模拟"],["ACT-002","泵停止请求","条件 → 请求","模拟"]]
   if(p===16)return [["AL-001","储罐高液位","Level > 4.5 m","警告"],["AL-002","排水泵故障","Fault = true","待校验"]]
   if(p===17)return [["TR-001","储罐液位","1 s / 7 d","设计候选"],["TR-002","排水压力","1 s / 7 d","设计候选"]]
   if(p===18)return [["ISS-001","V-101.Open 未映射","数据 / Tag 映射","警告"],["ISS-002","ACT-001 启动缺少互锁说明","逻辑 / Action","提示"]]
   if(p===19)return [["SIM-01","泵站隔离模拟","模拟数据","未启动"],["SIM-02","高液位场景","模拟输入","未启动"]]
   if(p===20)return [["P-101","排水泵","离线 · 未接设备","只读"],["SRC-01","泵房数据源","无现场连接","只读"]]
   if(p===21)return [["TARGET-01","Windows x64","Huayan Runtime 1.0","模拟"],["TARGET-02","边缘运行环境","未配置","未配置"]]
   if(p===22)return [["BUILD-001","工程构建","需校验、签名和输出目录","未构建"]]
   return []
 }
 function columnLabels(p){if(p===13)return ["Tag 名称","工程对象","类型 / 属性","状态"]; if(p===18)return ["问题编号","问题描述","定位","严重性"]; if(p===5)return ["设置项","当前值","类型","状态"];return ["标识","名称","描述 / 配置","状态"]}
 Dialog{id:modal;objectName:"confirmDialog";modal:true;anchors.centerIn:parent;width:Math.min(440,win.width-32);title:"界面模拟确认";standardButtons:Dialog.Ok|Dialog.Cancel
  property string message:""
  contentItem: ColumnLayout{spacing:12;Txt{text:modal.message;wrapMode:Text.Wrap;elide:Text.ElideNone;Layout.fillWidth:true}Tag{caption:"设计候选 · 不执行实际业务"}}
  onAccepted:{if(pendingAction==="home"){hasChanges=false;projectOpen=false;page=0}else if(pendingAction==="open"){hasChanges=false;newProject(pendingSource,pendingSource==="tank"?"储罐液位监控工程":"北翼中央泵房监控工程",pendingSource==="tank"?"DEMO-TANK":"DEMO-PUMP")}else if(pendingAction==="error"){stateMode="error"}else{win.hasChanges=true;win.notify("已模拟操作，未连接业务后端")}pendingAction=""}
 onRejected:pendingAction=""
 }
 component MenuCmd:MenuItem{implicitHeight:34;font.family:"Noto Sans CJK SC";font.pixelSize:13;contentItem:Txt{text:parent.text;Layout.fillWidth:true;color:win.ink;leftPadding:8}background:Rectangle{radius:4;color:parent.highlighted?win.soft:"white"}}
 Menu{id:compactMenu;objectName:"compactMenu";padding:6;background:Rectangle{color:"white";border.color:win.border;radius:6} x:Math.max(0,win.width-width-8);y:60;MenuCmd{text:"保存（模拟）";onTriggered:saveMock()}MenuCmd{text:"校验预检";onTriggered:{go(18);problems=true}}MenuCmd{text:"离线模拟";onTriggered:go(19)}MenuCmd{text:"发布预检";onTriggered:go(22)}MenuSeparator{}MenuCmd{text:"工程导入 / 迁移";onTriggered:go(2)}MenuCmd{text:"资源抽屉";onTriggered:drawer=!drawer}MenuCmd{text:"返回启动页";onTriggered:returnHome()}}
 header: Rectangle {height:60;color:"white";border.color:win.border
  RowLayout{anchors.fill:parent;anchors.margins:10;spacing:10
   Rectangle{width:32;height:32;radius:7;color:win.accent
    Row{anchors.centerIn:parent;spacing:3;Repeater{model:[9,16,22];Rectangle{width:4;height:modelData;radius:1;color:"white";anchors.bottom:parent.bottom}}}
   }
   ColumnLayout{spacing:1;Layout.preferredWidth:win.compact?135:180
    Txt{text:"Huayan Designer";font.bold:true;font.pixelSize:17}
    Txt{text:"界面交互设计候选";font.pixelSize:10;color:win.muted}
   }
   Rectangle{Layout.preferredWidth:1;Layout.fillHeight:true;color:win.border}
   ColumnLayout{visible:projectOpen;Layout.fillWidth:true;spacing:2
    Txt{text:currentProject;font.bold:true;Layout.fillWidth:true}
    Txt{text:hasChanges?"未保存 · 模拟操作":"已保存示意 · 离线工程";font.pixelSize:11;color:win.muted;Layout.fillWidth:true}
   }
   Item{Layout.fillWidth:!projectOpen}
   Tag{caption:win.compact?"模拟":"模拟数据 · 不接业务后端";tone:"#8e620b"}
   Btn{text:"保存";visible:projectOpen&&!win.compact;onClicked:saveMock()}
   Btn{text:"校验";visible:projectOpen&&!win.compact;onClicked:{go(18);problems=true}}
   Btn{text:"预览";visible:projectOpen&&!win.compact;onClicked:go(19)}
   Btn{objectName:"overflowMenu";text:win.compact?"☰":"发布预检";primary:true;visible:projectOpen;onClicked:win.compact?compactMenu.open():go(22)}
  }
 }
 footer: Rectangle {height:28;color:"#edf2f7";border.color:win.border
  RowLayout{anchors.fill:parent;anchors.leftMargin:12;anchors.rightMargin:12;spacing:12
   Txt{text:projectOpen?(hasChanges?"● 未保存（模拟）":"✓ 已保存（示意）"):"未打开工程";font.pixelSize:11}
   Txt{text:"○ 离线设计";font.pixelSize:11;color:win.muted}
   Txt{text:projectOpen?"△ "+issueCount+" 个示意问题":"";font.pixelSize:11;color:"#956115";visible:!win.compact}
   Item{Layout.fillWidth:true}
   Txt{text:win.compact?"设计候选":"界面交互设计候选 / 无业务后端 / 不读写工程";font.pixelSize:11;color:win.muted}
  }
 }
 RowLayout{anchors.fill:parent;spacing:0
  Rectangle{id:rail;visible:projectOpen;Layout.preferredWidth:win.compact?56:66;Layout.fillHeight:true;color:"#f5f7fa";border.color:win.border
   ColumnLayout{anchors.fill:parent;anchors.topMargin:6;anchors.bottomMargin:6;spacing:2
    Repeater{model:workspaces
     delegate:Rectangle{objectName:"workspace"+index;activeFocusOnTab:true;Accessible.role:Accessible.Button;Accessible.name:modelData;Keys.onReturnPressed:{go(groups[index][index===0?3:0]);if(win.compact)drawer=true} Keys.onSpacePressed:{go(groups[index][index===0?3:0]);if(win.compact)drawer=true} border.width:activeFocus?2:0;border.color:win.accent;Layout.fillWidth:true;Layout.preferredHeight:win.height<600?43:63;color:workspace===index?win.soft:"transparent"
      Rectangle{width:3;height:parent.height;color:workspace===index?win.accent:"transparent"}
      Column{anchors.centerIn:parent;spacing:2
       Txt{text:symbols[index];font.pixelSize:win.height<600?17:23;font.bold:true;color:workspace===index?win.accent:win.muted;anchors.horizontalCenter:parent.horizontalCenter}
       Txt{text:modelData;font.pixelSize:11;color:workspace===index?win.accent:win.muted;anchors.horizontalCenter:parent.horizontalCenter}
      }
      MouseArea{anchors.fill:parent;onClicked:{parent.forceActiveFocus();go(groups[index][index===0?3:0]);if(win.compact)drawer=true}}
     }
    }
    Item{Layout.fillHeight:true}
    Btn{text:"设置";visible:win.height>=600;Layout.alignment:Qt.AlignHCenter;onClicked:go(5)}
   }
  }
  Rectangle{id:tree;visible:projectOpen&&(!win.compact||drawer);Layout.preferredWidth:win.compact?170:248;Layout.fillHeight:true;color:"white";border.color:win.border
   ColumnLayout{anchors.fill:parent;anchors.margins:11;spacing:10
    RowLayout{Layout.fillWidth:true;Txt{text:workspaces[workspace]+"资源";font.bold:true;font.pixelSize:15;Layout.fillWidth:true}Btn{text:"‹";visible:win.compact;onClicked:drawer=false}}
    Txt{text:"工程上下文";font.pixelSize:11;color:win.muted}
    TextField{Layout.fillWidth:true;placeholderText:"搜索页面或对象";font.pixelSize:12;font.family:"Noto Sans CJK SC";id:search}
    Line{}
    RowLayout{Layout.fillWidth:true;Btn{text:"导航";chosen:treeTab===0;Layout.fillWidth:true;onClicked:treeTab=0}Btn{text:workspace===2?"组件":"对象";chosen:treeTab===1;Layout.fillWidth:true;onClicked:treeTab=1}}
    ScrollView{Layout.fillWidth:true;Layout.fillHeight:true;clip:true
     Column{width:tree.width-22;spacing:3
      Txt{text:treeTab===0?"工作区页面":"工程对象";font.bold:true; height:26;color:win.muted}
      Repeater{model:treeTab===0?groups[workspace]:workspace===2?[]:devices.map(function(d,i){return i})
       ItemRow{width:tree.width-22;caption:treeTab===0?names[modelData]:devices[index].n;picked:treeTab===0?page===modelData:selectedId===devices[index].id;visible:search.text===""||caption.indexOf(search.text)>=0;onClicked:treeTab===0?go(modelData):selectObject(caption,devices[index].id)}
      }
      Column{visible:workspace===2&&treeTab===0;width:parent.width;spacing:3;Txt{text:"工程页面";font.bold:true;height:27;color:win.muted}ItemRow{width:parent.width;caption:drawingTitle;picked:page===10;onClicked:go(10)}ItemRow{width:parent.width;caption:"设备详情";onClicked:go(9)}ItemRow{width:parent.width;caption:"告警与趋势";onClicked:go(9)}}
      GridLayout{visible:workspace===2&&treeTab===1;width:parent.width;columns:win.compact?1:2;rowSpacing:8;columnSpacing:6
      Repeater{model:[["离心泵","device-pump-industrial.svg"],["储水箱","device-tank.svg"],["电动阀","device-valve-ball.svg"]];Rectangle{Layout.fillWidth:true;Layout.preferredHeight:82;color:"#f4f7fa";radius:4;border.color:win.border;Image{source:modelData[1];anchors.horizontalCenter:parent.horizontalCenter;anchors.top:parent.top;anchors.topMargin:6;width:parent.width-10;height:48;fillMode:Image.PreserveAspectFit}Txt{anchors.bottom:parent.bottom;anchors.horizontalCenter:parent.horizontalCenter;text:modelData[0];font.pixelSize:11}MouseArea{anchors.fill:parent;onClicked:go(10)}}}}
      Rectangle{width:parent.width;height:1;color:win.border}
      Txt{text:"快速定位";height:26;color:win.muted;font.bold:true}
      ItemRow{width:parent.width;caption:"当前画面 · "+drawingTitle;onClicked:go(10)}
      ItemRow{width:parent.width;caption:"工程问题";detail:issueCount.toString();onClicked:{go(18);problems=true}}
      ItemRow{width:parent.width;caption:"返回启动页";onClicked:returnHome()}
     }
    }
    Txt{text:"当前工程唯一上下文";color:win.muted;font.pixelSize:11}
   }
  }
  ColumnLayout{Layout.fillWidth:true;Layout.fillHeight:true;spacing:0
   Rectangle{id:tabbar;visible:projectOpen;Layout.fillWidth:true;Layout.preferredHeight:38;color:"#e9eef4";border.color:win.border
    RowLayout{anchors.fill:parent;anchors.leftMargin:4;spacing:0
     Repeater{model:tabs.slice(Math.max(0,tabs.length-(win.compact?2:5)))
      delegate: Rectangle{Layout.preferredWidth:win.compact?105:Math.min(142,(win.width-66-248-(inspect.visible?302:0)-100)/5);Layout.fillHeight:true;color:page===modelData?"white":"transparent";border.color:win.border
       Rectangle{height:2;width:parent.width;color:page===modelData?win.accent:"transparent"}
       Txt{anchors.fill:parent;anchors.margins:9;anchors.rightMargin:win.compact?22:26;text:tabLabel(modelData);font.bold:page===modelData}
       MouseArea{anchors.fill:parent;anchors.rightMargin:24;onClicked:go(modelData)}
       ToolButton{objectName:"closeTab"+modelData;anchors.right:parent.right;anchors.verticalCenter:parent.verticalCenter;width:23;height:28;text:"×";font.pixelSize:15;onClicked:closeTab(modelData)}
      }
     }
     Item{Layout.fillWidth:true}
     Btn{text:"检查器";visible:page>=4;onClicked:win.compact?inspectPopup.open():inspector=!inspector}
    }
   }
   Rectangle{Layout.fillWidth:true;Layout.preferredHeight:projectOpen?54:0;visible:projectOpen;color:"white";border.color:win.border
    RowLayout{anchors.fill:parent;anchors.margins:12;spacing:8
     ColumnLayout{Layout.fillWidth:true;spacing:0;Txt{text:page===10?drawingTitle:names[page];font.bold:true;font.pixelSize:16;Layout.fillWidth:true}Txt{text:summaries[page];font.pixelSize:11;color:win.muted;Layout.fillWidth:true}}
     Btn{text:page===10?"选择":stateMode==="empty"?"显示示例":"显示空态";visible:!win.compact&&[3,7,8,15,17,18,19,21,22].indexOf(page)<0;onClicked:page===10?notify("选择模式"):stateMode=stateMode==="empty"?"normal":"empty"}
     Btn{objectName:"openLibrary";text:"组件库";visible:page===10;onClicked:go(11)}
     Btn{objectName:"contextAction";text:actionLabel(page);visible:page!==3;enabled:page!==22;onClicked:{if(page===10)zoom=zoom===72?100:72;else if(page===18){if(selectedRow===1)go(15);else{go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}}else {modal.message="模拟 "+actionLabel(page)+" · 不执行业务";modal.open()}}}
    }
   }
   Loader{id:content;Layout.fillWidth:true;Layout.fillHeight:true;sourceComponent:page===0?welcome:page===1||page===2?wizard:page===3?dashboard:page===10?canvas:page===11?library:page===7||page===8?modelEditor:page===15?logicEditor:page===18?issueEditor:page===21||page===22?releaseEditor:page===17?trendEditor:page===19?simulationEditor:table}
   Rectangle{Layout.fillWidth:true;Layout.preferredHeight:problems?152:32;visible:projectOpen;color:"white";border.color:win.border
    ColumnLayout{anchors.fill:parent;anchors.margins:4;spacing:4
     RowLayout{Txt{text:"问题  "+issueCount;font.bold:true;Layout.leftMargin:8}Txt{text:"输出    引用";color:win.muted;visible:!win.compact}Item{Layout.fillWidth:true}Btn{text:problems?"收起":"展开";onClicked:problems=!problems}}
     Repeater{model:problems?rows(18):[];ItemRow{Layout.fillWidth:true;caption:modelData[1];detail:"定位";onClicked:{if(modelData[0]==="ISS-001"){go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}else{go(15);selectObject("泵启动请求","ACT-001")}}}}
     Item{Layout.fillHeight:true;visible:problems}
    }
   }
  }
  Rectangle{id:inspect;visible:projectOpen&&page>=4&&inspector&&!win.compact;Layout.preferredWidth:302;Layout.fillHeight:true;color:"white";border.color:win.border
   ScrollView{anchors.fill:parent;clip:true
   ColumnLayout{width:inspect.width-26;x:13;y:13;spacing:10
    Txt{text:"检查器";font.bold:true;font.pixelSize:15}
    Txt{text:"当前对象 · "+selectedId;color:win.muted;font.pixelSize:11}
    Rectangle{Layout.fillWidth:true;Layout.preferredHeight:62;color:"#f4f7fb";radius:4
     RowLayout{anchors.fill:parent;anchors.margins:10;Txt{text:"◇";font.pixelSize:28;color:win.accent}ColumnLayout{Txt{text:selectedName;font.bold:true;Layout.fillWidth:true}Txt{text:selectedId+" · 模拟对象";color:win.muted;font.pixelSize:11}}}
    }
    RowLayout{Repeater{model:["属性","绑定","状态"];Btn{text:modelData;chosen:inspectorTab===index;Layout.fillWidth:true;onClicked:inspectorTab=index}}}
    Line{}
    Txt{text:[page===10?"标识与布局":"对象配置","绑定关系","状态信息"][inspectorTab];font.bold:true}
    Repeater{model:inspectorFields()
     ColumnLayout{Layout.fillWidth:true;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Field{Layout.fillWidth:true;value:modelData[1];editing:page===10&&inspectorTab===0&&index!==1}}
    }
    GridLayout{visible:page===10&&inspectorTab===0;columns:2;Layout.fillWidth:true;columnSpacing:8;rowSpacing:4
      Repeater{model:[["X",selectedPosition("x")],["Y",selectedPosition("y")],["宽度","按设计比例"],["高度","按设计比例"]];ColumnLayout{Layout.fillWidth:true;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Field{value:modelData[1];editing:false;Layout.fillWidth:true}}}
    }
    Line{}
    Btn{text:page===13?"打开关联画面":page===15?"查看相关问题":"查看关联点位";visible:page<21&&selectedId!=="—";Layout.fillWidth:true;onClicked:go(page===13?10:page===15?18:13)}
    Item{Layout.fillHeight:true}
    Txt{text:"当前仅验证界面交互";font.pixelSize:11;color:win.muted}
   }
   }
  }
 }
 Component{id:welcome
  Rectangle{color:"#f4f6f9"
   Flickable{anchors.fill:parent;contentHeight:welcomeCol.height+60;clip:true
    ColumnLayout{id:welcomeCol;width:Math.min(parent.width-48,1040);x:Math.max(24,(parent.width-width)/2);y:Math.max(25,(parent.height-height)/3);spacing:20
     Tag{caption:"工业应用工程 IDE";tone:win.accent}
     Txt{text:"开始一个工程";font.pixelSize:34;font.bold:true;Layout.fillWidth:true}
     Text{text:"从设备模型、工业画面到数据与逻辑，在一个工程上下文中持续工作。";font.family:"Noto Sans CJK SC";font.pixelSize:16;color:win.muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
     RowLayout{Layout.fillWidth:true;spacing:12;Btn{objectName:"newProject";text:"＋ 新建工程";primary:true;Layout.preferredHeight:44;Layout.fillWidth:true;onClicked:routeFromWelcome()}Btn{objectName:"openExample";text:"打开工程示例";Layout.preferredHeight:44;Layout.fillWidth:true;onClicked:openExample()}Btn{text:"模板";Layout.preferredHeight:44;Layout.fillWidth:true;onClicked:routeFromWelcome()}Btn{text:"导入 / 迁移";Layout.preferredHeight:44;Layout.fillWidth:!win.compact;visible:true;onClicked:go(2)}}
     Section{heading:"最近工程 · 模拟列表";Layout.fillWidth:true;Layout.preferredHeight:200
      contents:[ItemRow{Layout.fillWidth:true;caption:"北翼中央泵房监控工程";detail:"示例 · C:/Huayan/Projects/泵房.hy";onClicked:openExample("pump")},Line{},ItemRow{Layout.fillWidth:true;caption:"储罐液位监控工程";detail:"示例 · C:/Huayan/Projects/储罐.hy";onClicked:openExample("tank")},Item{Layout.fillHeight:true}]
     }
     Txt{text:"候选说明：交互与视觉评审专用，未接业务后端，不会读写实际工程。";color:win.muted;font.pixelSize:12;Layout.fillWidth:true}
    }
   }
  }
 }
 Component{id:wizard
  Rectangle{color:"#f4f6f9"
   ScrollView{id:wizardScroll;anchors.fill:parent;clip:true;contentWidth:availableWidth
    ColumnLayout{width:Math.min(wizardScroll.availableWidth-32,560);x:Math.max(16,(wizardScroll.availableWidth-width)/2);spacing:win.compact?8:12
     Item{Layout.preferredHeight:win.compact?4:18}
     Txt{text:names[page];font.pixelSize:26;font.bold:true;Layout.fillWidth:true}
     Txt{text:wizardStep===1?"步骤 1 / 2 · 工程身份":"步骤 2 / 2 · 检查并进入";color:win.accent;Layout.fillWidth:true}
     Section{heading:wizardStep===1?"工程信息":"确认工程";Layout.fillWidth:true;Layout.preferredHeight:win.height<600?210:260;contents:[
      Txt{text:"工程名称"},TextField{objectName:"wizardNameField";visible:wizardStep===1;Layout.fillWidth:true;font.family:"Noto Sans CJK SC";font.pixelSize:13;implicitHeight:34;background:Rectangle{color:"white";border.color:parent.activeFocus?win.accent:win.border;radius:4} placeholderText:"请输入模拟工程名称";text:wizardName;onTextEdited:wizardName=text},Txt{text:wizardName;visible:wizardStep===2;Layout.fillWidth:true},
      Txt{text:"工程示例类型"},ComboBox{objectName:"wizardKindBox";visible:wizardStep===1;Layout.fillWidth:true;font.family:"Noto Sans CJK SC";font.pixelSize:13;implicitHeight:34;background:Rectangle{color:"white";border.color:parent.activeFocus?win.accent:win.border;radius:4} model:["泵房工程","非泵：双储罐工程"];currentIndex:wizardKind==="tank"?1:0;onActivated:wizardKind=currentIndex===1?"tank":"pump"},
      Txt{text:wizardKind==="tank"?"非泵：双储罐工程":"泵房工程";visible:wizardStep===2;Layout.fillWidth:true},
      Tag{caption:page===2?"模拟导入 · 无文件接入":"不会创建真实工程文件"},Item{Layout.fillHeight:true}]}
     RowLayout{Layout.fillWidth:true;Btn{objectName:"wizardBack";text:"返回";onClicked:{if(wizardStep===2)wizardStep=1;else returnHome()}}Item{Layout.fillWidth:true}Btn{objectName:"wizardNext";text:"下一步";visible:wizardStep===1;enabled:wizardName.trim().length>0;primary:true;onClicked:wizardStep=2}Btn{objectName:"createExample";text:"进入工程界面";visible:wizardStep===2;enabled:wizardName.trim().length>0;primary:true;onClicked:newProject(wizardKind,wizardName.trim(),"MOCK-"+wizardKind+"-"+Date.now())}}
    }
   }
  }
 }
 Component{id:dashboard
  ScrollView{clip:true
   ColumnLayout{width:Math.max(300,content.width-32);x:16;spacing:12
    Rectangle{Layout.fillWidth:true;Layout.preferredHeight:122;color:"#edf4ff";radius:6;border.color:"#d8e5fa"
     RowLayout{anchors.fill:parent;anchors.margins:18;ColumnLayout{Layout.fillWidth:true;Txt{text:"工程概况";color:win.accent;font.pixelSize:12}Txt{text:currentProject;font.pixelSize:22;font.bold:true;Layout.fillWidth:true}Txt{text:"示意工程 · 离线编辑 · 数据未接入";color:win.muted;Layout.fillWidth:true}Btn{text:"继续编辑画面";primary:true;onClicked:go(10)}}Rectangle{width:95;height:95;radius:47;border.width:7;border.color:"#6ba1e9";color:"white";visible:!win.compact;Column{anchors.centerIn:parent;Txt{text:"2/4";font.pixelSize:24;font.bold:true;anchors.horizontalCenter:parent.horizontalCenter}Txt{text:"示意配置项";font.pixelSize:10;color:win.muted}}}}
    }
    GridLayout{columns:win.compact?1:2;columnSpacing:12;rowSpacing:12;Layout.fillWidth:true
     Section{heading:"工程配置闭环";Layout.fillWidth:true;Layout.preferredHeight:212;contents:[
      ItemRow{Layout.fillWidth:true;caption:"模型与实例";detail:devices.length+" 个 / 示意";picked:true;onClicked:go(8)},ItemRow{Layout.fillWidth:true;caption:"画面与导航";detail:"3 页";onClicked:go(10)},ItemRow{Layout.fillWidth:true;caption:"数据映射";detail:"2 项待确认";onClicked:go(13)},ItemRow{Layout.fillWidth:true;caption:"动作与规则";detail:"示意";onClicked:go(15)},Item{Layout.fillHeight:true}]}
     Section{heading:"建议下一步";Layout.fillWidth:true;Layout.preferredHeight:212;contents:[
      Txt{text:projectKind==="tank"?"补齐储罐 T-102 液位映射":"补齐阀门 V-101 状态映射";font.bold:true;Layout.fillWidth:true},Text{text:"在工程数据工作区选择点位，再回到画面确认引用。";font.family:"Noto Sans CJK SC";font.pixelSize:13;color:win.muted;wrapMode:Text.Wrap;Layout.fillWidth:true},Btn{text:"打开数据映射";primary:true;onClicked:go(13)},Line{},ItemRow{Layout.fillWidth:true;caption:"检查工程问题";detail:issueCount.toString();onClicked:go(18)},Item{Layout.fillHeight:true}]}
    }
    Section{heading:"目标环境";Layout.fillWidth:true;Layout.preferredHeight:110;contents:[ItemRow{Layout.fillWidth:true;caption:"Huayan Runtime / Windows x64";detail:"设计示意";onClicked:go(21)},Item{Layout.fillHeight:true}]}
   }
  }
 }
 Component{id:canvas
  Rectangle{color:"#e9eef4";clip:true
   Flickable{id:viewport;objectName:"canvasViewport";anchors.fill:parent;clip:true
    property real designWidth:Math.min(width-36,(height-26)*1.5)
    property real designHeight:Math.min(height-24,designWidth*.68)
    contentWidth:Math.max(width,designWidth*zoom/72+32)
    contentHeight:Math.max(height,designHeight*zoom/72+24)
    boundsBehavior:Flickable.StopAtBounds
    ScrollBar.vertical:ScrollBar{policy:ScrollBar.AsNeeded}
    ScrollBar.horizontal:ScrollBar{policy:ScrollBar.AsNeeded}
    Rectangle{id:paper;objectName:"canvasPaper";x:(viewport.contentWidth-width)/2;y:(viewport.contentHeight-height)/2;width:viewport.designWidth*zoom/72;height:viewport.designHeight*zoom/72;color:"white";border.color:"#c8d4e0"
     Canvas{anchors.fill:parent;onPaint:{let ctx=getContext("2d");ctx.fillStyle="#e0e7ef";for(let x=8;x<width;x+=14)for(let y=8;y<height;y+=14)ctx.fillRect(x,y,1,1)}}
     Rectangle{width:parent.width;height:win.height<600?32:48;color:"#25577b";Txt{anchors.left:parent.left;anchors.leftMargin:16;anchors.verticalCenter:parent.verticalCenter;text:projectKind==="tank"?"双储罐系统运行总览":"泵房系统运行总览";font.pixelSize:17;font.bold:true;color:"white"}Tag{anchors.right:parent.right;anchors.rightMargin:8;anchors.verticalCenter:parent.verticalCenter;caption:"离线模拟";tone:"#527b9a"}}
     RowLayout{anchors.top:parent.top;anchors.topMargin:win.height<600?40:60;anchors.left:parent.left;anchors.right:parent.right;anchors.margins:12;spacing:8
      Repeater{model:projectKind==="tank"?[["储罐T-101液位","3.48 m"],["储罐T-102液位","2.15 m"],["状态","模拟"]]:[["储罐液位","3.48 m"],["出口压力","0.68 MPa"],["瞬时流量","274 m³/h"]];Rectangle{Layout.fillWidth:true;Layout.preferredHeight:win.height<600?42:62;color:"#f4f8fc";radius:4;border.color:win.border;Column{anchors.centerIn:parent;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Txt{text:modelData[1];font.pixelSize:win.compact?15:20;font.bold:true}}}}
     }
     Item{id:diagram;x:paper.width*.085;y:Math.max(100,paper.height*.26);width:paper.width*.83;height:Math.max(66,paper.height-y-23)
      property real boxW:width*.21
      property real imgH:Math.min(height*.31,boxW*.56)
      property real boxH:imgH+16
      function port(i,rx,ry){let o=nodes.itemAt(i);if(!o)return Qt.point(0,0);let imw=Math.min(o.width*.92,imgH*260/160);return Qt.point(o.x+(o.width-imw)/2+imw*rx,o.y+imgH*ry)}
      Canvas{id:pipe;anchors.fill:parent
       onPaint:{
        let c=getContext("2d");c.clearRect(0,0,width,height);c.strokeStyle="#6f97ad";c.lineWidth=Math.max(2,Math.min(6,width*.006));c.lineJoin="round";c.lineCap="round"
        function path(points){c.beginPath();c.moveTo(points[0].x,points[0].y);for(let i=1;i<points.length;i++)c.lineTo(points[i].x,points[i].y);c.stroke()}
        if(nodes.count<2)return;
        if(projectKind==="tank"){let a=diagram.port(0,255/260,136/160),b=diagram.port(1,6/260,59/160),m=(a.x+b.x)/2;path([a,Qt.point(m,a.y),Qt.point(m,b.y),b]);return}
        if(nodes.count<4)return;
        let tank=diagram.port(0,255/260,136/160),in1=diagram.port(1,4/260,78/160),in2=diagram.port(2,4/260,78/160)
        let xHeader=Math.min(in1.x,in2.x)-diagram.boxW*.13
        path([tank,Qt.point(xHeader,tank.y),Qt.point(xHeader,in1.y),in1])
        path([Qt.point(xHeader,tank.y),Qt.point(xHeader,in2.y),in2])
        let out1=diagram.port(1,81/260,9/160),out2=diagram.port(2,81/260,9/160),valve=diagram.port(3,3/260,.5)
        let y1=Math.max(0,out1.y-diagram.imgH*.20),y2=Math.max(0,out2.y-diagram.imgH*.20),xMan=Math.max(out1.x,out2.x)+diagram.boxW*.9
        path([out1,Qt.point(out1.x,y1),Qt.point(xMan,y1),Qt.point(xMan,valve.y),valve])
        path([out2,Qt.point(out2.x,y2),Qt.point(xMan,y2),Qt.point(xMan,y1)])
       }
       Connections{target:win;function onDevicesChanged(){pipe.requestPaint()}function onProjectKindChanged(){pipe.requestPaint()}}
       Component.onCompleted:requestPaint()
      }
      Repeater{id:nodes;model:devices
       Rectangle{objectName:"device"+index;x:diagram.width*modelData.x;y:diagram.height*modelData.y;width:diagram.boxW;height:diagram.boxH;color:"transparent";border.width:selectedId===modelData.id?2:0;border.color:win.accent;radius:4
        onXChanged:{pipe.requestPaint();if(draggingId===modelData.id)liveX=x/diagram.width}
        onYChanged:{pipe.requestPaint();if(draggingId===modelData.id)liveY=y/diagram.height}
        Image{anchors.horizontalCenter:parent.horizontalCenter;anchors.top:parent.top;width:parent.width*.92;height:diagram.imgH;source:modelData.src;fillMode:Image.PreserveAspectFit}
        Txt{anchors.bottom:parent.bottom;anchors.left:parent.left;anchors.right:parent.right;text:modelData.n;horizontalAlignment:Text.AlignHCenter;font.pixelSize:win.compact?9:11}
        MouseArea{anchors.fill:parent;preventStealing:true;drag.target:parent;drag.threshold:0;drag.minimumX:0;drag.maximumX:diagram.width-parent.width;drag.minimumY:0;drag.maximumY:diagram.height-parent.height
         property real oldX:0;property real oldY:0
         onPressed:{oldX=parent.x;oldY=parent.y;selectObject(modelData.n,modelData.id);draggingId=modelData.id;liveX=parent.x/diagram.width;liveY=parent.y/diagram.height;viewport.interactive=false}
         onReleased:{let moved=Math.abs(parent.x-oldX)+Math.abs(parent.y-oldY)>1;let dx=parent.x/diagram.width,dy=parent.y/diagram.height;draggingId="";viewport.interactive=true;if(moved)moveDevice(index,dx,dy)}
         onCanceled:{draggingId="";viewport.interactive=true}
        }
       }
      }
     }
     Txt{anchors.left:parent.left;anchors.bottom:parent.bottom;anchors.margins:8;text:"连接与端口 · 仅设计态示意";color:win.muted;font.pixelSize:10}
    }
   }
   Txt{anchors.left:parent.left;anchors.top:parent.top;anchors.margins:2;text:"0      320      640      960      1280      1600";font.pixelSize:10;color:win.muted}
  }
 }
 Component{id:library
  ScrollView{clip:true
   GridLayout{width:Math.max(240,content.width-36);x:18;columns:win.compact?2:3;rowSpacing:12;columnSpacing:12
    Repeater{model:[["泵 · 工业离心泵","device-pump-industrial.svg"],["储罐 · 液位容器","device-tank.svg"],["阀 · 球阀","device-valve-ball.svg"]];Section{heading:modelData[0];Layout.fillWidth:true;Layout.preferredHeight:200;contents:[Image{source:modelData[1];fillMode:Image.PreserveAspectFit;Layout.fillWidth:true;Layout.fillHeight:true},Btn{text:"模拟插入";onClicked:{go(10);hasChanges=true;notify("模拟资产操作")}}]}}
   }
  }
 }

 Component{id:modelEditor
  ScrollView{clip:true
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"模型定义 · 设计示意"}Txt{text:page===7?(projectKind==="tank"?"储罐 / V1":"离心泵 / V1"):selectedId+" / 独立参数";font.bold:true;Layout.fillWidth:true}Btn{text:"返回浏览";onClicked:go(6)}}
    Section{heading:page===7?"定义与结构":"实例身份与参数覆盖";Layout.fillWidth:true;Layout.preferredHeight:150;contents:[
      RowLayout{Layout.fillWidth:true;ColumnLayout{Layout.fillWidth:true;Txt{text:"名称"}Field{value:page===7?(projectKind==="tank"?"储罐模型":"离心泵模型"):selectedName;stateKey:projectId+"/"+selectedId+"/name";editing:true;Layout.fillWidth:true}}ColumnLayout{Layout.fillWidth:true;Txt{text:"标识"}Field{value:selectedId;Layout.fillWidth:true}}},Txt{text:"来源：工业设备模板（模拟）  ·  离线版本 V1";color:win.muted;Layout.fillWidth:true},Item{Layout.fillHeight:true}]}
    Section{heading:page===7?"成员与参数约束":"独立参数";Layout.fillWidth:true;Layout.preferredHeight:250;contents:[
      Repeater{model:page===7?(projectKind==="tank"?[["Level","Float / m","0–5"],["HighLevel","Float / m","0–5"]]:[["Running","Bool","只读"],["Pressure","Float / MPa","0–2"],["RatedPressure","Float / MPa","0–2"]]):(projectKind==="tank"?[["液位","3.48","m"],["高液位阈值","4.50","m"],["设备编号",selectedId,"唯一"]]:[["额定压力","0.75","MPa"],["额定流量","280","m³/h"],["设备编号",selectedId,"唯一"]]);RowLayout{Layout.fillWidth:true;Txt{text:modelData[0];Layout.fillWidth:true}Field{objectName:"parameter"+index;value:modelData[1];stateKey:projectId+"/"+selectedId+"/parameter/"+index;editing:page===8;Layout.preferredWidth:win.compact?90:150}Txt{text:modelData[2];Layout.preferredWidth:75;color:win.muted}}},
      Line{},RowLayout{Item{Layout.fillWidth:true}Btn{text:page===7?"模拟新增成员":"模拟更新参数";primary:true;onClicked:{modal.message="模拟提交模型配置，未连接业务后端";modal.open()}}},Item{Layout.fillHeight:true}]}
    Section{heading:"关联工程对象";Layout.fillWidth:true;Layout.preferredHeight:130;contents:[ItemRow{caption:selectedId+" → Tag / 点位映射";Layout.fillWidth:true;onClicked:go(13)},ItemRow{caption:selectedId+" → "+drawingTitle+"画面";Layout.fillWidth:true;onClicked:go(10)}]}
   }
  }
 }
 Component{id:logicEditor
  ScrollView{clip:true
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"程序逻辑 · 模拟"}Txt{text:projectKind==="tank"?"ACT-001  高液位提示":"ACT-001  泵启动请求";font.bold:true;Layout.fillWidth:true}}
    Section{heading:"条件 → 确认 → 动作";Layout.fillWidth:true;Layout.preferredHeight:win.compact?320:200;contents:[
      GridLayout{columns:win.compact?1:3;Layout.fillWidth:true;Layout.fillHeight:true;rowSpacing:6;columnSpacing:10
       Repeater{model:[["01 条件",projectKind==="tank"?"Level > 4.5 m":"Level > 2.0 m"],["02 确认","人工确认"],["03 动作",projectKind==="tank"?"高液位提示（模拟）":"启动请求（模拟）"]];Rectangle{Layout.fillWidth:true;Layout.fillHeight:true;radius:5;color:"#eef4ff";border.color:win.border;Column{anchors.centerIn:parent;Txt{text:modelData[0];font.bold:true;anchors.horizontalCenter:parent.horizontalCenter}Txt{text:modelData[1];color:win.muted;anchors.horizontalCenter:parent.horizontalCenter}}MouseArea{anchors.fill:parent;onClicked:selectObject(modelData[0],"ACT-00"+(index+1))}}}
      },
      RowLayout{Layout.fillWidth:true;Tag{caption:"条件不满足";tone:"#946b0c"}Txt{text:"→ 结束并显示原因，不执行动作";Layout.fillWidth:true;color:win.muted}}
    ]}
    Section{heading:"条件与失效处理";Layout.fillWidth:true;Layout.preferredHeight:240;contents:[
      Txt{text:"触发对象"},Field{value:"T-101.Level";stateKey:projectId+"/logic/source";Layout.fillWidth:true;editing:true},Txt{text:"条件"},Field{value:"Level > 2.0 m";stateKey:projectId+"/logic/condition";Layout.fillWidth:true;editing:true},RowLayout{Tag{caption:"仅模拟"}Item{Layout.fillWidth:true}Btn{text:"模拟试算";primary:true;onClicked:{modal.message="条件试算示意：不向设备发送指令";modal.open()}}},Item{Layout.fillHeight:true}]}
   }
  }
 }
 Component{id:issueEditor
  ScrollView{clip:true
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"1 警告";tone:"#946b0c"}Tag{caption:"1 提示"}Txt{text:"工程校验结果（模拟）";Layout.fillWidth:true}}
    Section{heading:"问题列表 · 对象级定位";Layout.fillWidth:true;Layout.preferredHeight:210;contents:[
      Repeater{model:rows(18);ItemRow{Layout.fillWidth:true;caption:modelData[1];detail:modelData[3];picked:selectedRow===index;onClicked:{selectedRow=index;selectObject(modelData[1],modelData[0])}}},Line{},Txt{text:"选中问题后可定位到实际编辑界面（仅设计模拟）";color:win.muted;Layout.fillWidth:true},Btn{text:"定位所选对象";primary:true;onClicked:{if(selectedRow===1){go(15);selectObject("泵启动请求","ACT-001")}else{go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}}},Item{Layout.fillHeight:true}]}
    Section{heading:"修复建议";Layout.fillWidth:true;Layout.preferredHeight:145;contents:[Text{text:selectedRow===1?"检查动作参数与互锁条件；低风险模拟不发送设备指令。":"先选择数据来源与 Tag，再确认画面属性的映射关系。";font.family:"Noto Sans CJK SC";font.pixelSize:13;color:win.muted;wrapMode:Text.Wrap;Layout.fillWidth:true},Btn{text:"模拟复核";onClicked:{modal.message="模拟复核，不生成真实校验结论";modal.open()}},Item{Layout.fillHeight:true}]}
   }
  }
 }
 Component{id:releaseEditor
  ScrollView{clip:true
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"未构建 / 模拟";tone:"#a06c0d"}Txt{text:"制品交付与前置检查";font.bold:true;Layout.fillWidth:true}}
    Section{heading:"目标与版本";Layout.fillWidth:true;Layout.preferredHeight:185;contents:[
      Txt{text:"目标平台"},Field{value:"Windows x64 / Huayan Runtime";editing:page===21;Layout.fillWidth:true},Txt{text:"版本及修订"},Field{value:"设计候选（无真实版本）";Layout.fillWidth:true},Item{Layout.fillHeight:true}]}
    Section{heading:"前置条件";Layout.fillWidth:true;Layout.preferredHeight:210;contents:[
      ItemRow{caption:"工程校验";detail:"待确认";Layout.fillWidth:true;onClicked:go(18)},ItemRow{caption:"签名凭证";detail:"未配置";Layout.fillWidth:true;onClicked:notify("设计示意：未连接签名服务")},ItemRow{caption:"制品输出目录";detail:"未配置";Layout.fillWidth:true;onClicked:notify("设计示意：不写入目录")},Line{},RowLayout{Tag{caption:"实际发布不可用";tone:"#a06c0d"}Item{Layout.fillWidth:true}Btn{text:"构建制品";enabled:false}},Item{Layout.fillHeight:true}]}
    Section{heading:"交付证据";Layout.fillWidth:true;Layout.preferredHeight:118;contents:[Txt{text:"无制品 · 无签名 · 无 SHA256 · 无现场部署";color:win.muted;Layout.fillWidth:true},Txt{text:"当前仅审查界面信息与前置条件状态。";color:win.muted;Layout.fillWidth:true}]}
   }
  }
 }
 Component{id:trendEditor
  Rectangle{color:"#f4f6f9";ColumnLayout{anchors.fill:parent;anchors.margins:16;spacing:12
   Tag{caption:"趋势预览 · 模拟"}Section{heading:"储罐液位 / 采样策略";Layout.fillWidth:true;Layout.fillHeight:true;contents:[Canvas{Layout.fillWidth:true;Layout.fillHeight:true;onPaint:{let c=getContext("2d");c.strokeStyle="#dce3eb";for(let i=1;i<5;i++){c.beginPath();c.moveTo(0,height*i/5);c.lineTo(width,height*i/5);c.stroke()}c.strokeStyle="#2468d9";c.lineWidth=2;c.beginPath();for(let j=0;j<40;j++){let x=j*width/39;let y=height*(.5+.16*Math.sin(j*.3));if(j===0)c.moveTo(x,y);else c.lineTo(x,y)}c.stroke()}},Txt{text:"模拟序列 · 无实际历史数据";color:win.muted}]}
   Btn{text:"配置采样策略";onClicked:{modal.message="模拟配置采样策略";modal.open()}}
  }}
 }
 Component{id:simulationEditor
  Rectangle{color:"#f4f6f9";ColumnLayout{anchors.fill:parent;anchors.margins:16;spacing:12
   Tag{caption:"隔离模拟 · 无设备连接";tone:"#946b0c"}Section{heading:"模拟操作与状态";Layout.fillWidth:true;Layout.preferredHeight:220;contents:[Txt{text:"泵站运行预览"},Txt{text:"输入：模拟液位"},Field{value:"3.48 m";editing:true;Layout.fillWidth:true},Btn{text:"模拟运行";primary:true;onClicked:{modal.message="模拟动作运行；无现场命令";modal.open()}},Item{Layout.fillHeight:true}]}
   Section{heading:"结果";Layout.fillWidth:true;Layout.fillHeight:true;contents:[Txt{text:"尚未启动模拟 · 无实际运行结果";color:win.muted},Item{Layout.fillHeight:true}]}
  }}
 }

 Component{id:table
  Rectangle{color:"#f4f6f9"
   ColumnLayout{anchors.fill:parent;anchors.margins:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"设计数据";tone:"#8e620b"}Txt{text:(stateMode==="normal"?rows(page).length:0)+" 项记录";color:win.muted}Item{Layout.fillWidth:true}Btn{objectName:"simulateError";text:"模拟错误";visible:!win.compact;onClicked:{pendingAction="error";modal.message="模拟页面加载失败，保留当前工程数据？";modal.open()}}Btn{text:"清除选择";visible:!win.compact;onClicked:{selectedRow=-1;selectedName="未选择";selectedId="—"}}}
    Rectangle{Layout.fillWidth:true;Layout.fillHeight:true;color:"white";border.color:win.border;radius:5;clip:true
     ScrollView{objectName:"dataTableScroll";anchors.fill:parent;clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
     ColumnLayout{width:content.width-45;spacing:0
      Rectangle{Layout.fillWidth:true;Layout.preferredHeight:42;color:"#eef2f6"
       RowLayout{anchors.fill:parent;anchors.margins:10;Repeater{model:columnLabels(page);Txt{text:modelData;font.bold:true;font.pixelSize:12;Layout.fillWidth:true;Layout.preferredWidth:index===2?160:120;visible:!win.compact||index!==2}}}
      }
      Repeater{model:stateMode==="normal"?rows(page):[]
       Rectangle{objectName:"tableRow"+index;Layout.fillWidth:true;Layout.preferredHeight:48;color:selectedRow===index?win.soft:mouse.containsMouse?"#f4f7fb":"white"
        Rectangle{anchors.bottom:parent.bottom;height:1;width:parent.width;color:win.border}
        RowLayout{anchors.fill:parent;anchors.margins:10;Repeater{model:modelData;Txt{text:modelData;Layout.fillWidth:true;Layout.preferredWidth:index===2?160:120;visible:!win.compact||index!==2;color:index===3?(modelData.indexOf("待")>=0?"#99710b":win.muted):win.ink}}}
        MouseArea{id:mouse;anchors.fill:parent;hoverEnabled:true;onClicked:{selectedRow=index;selectObject(modelData[1],modelData[0])}}
       }
      }
      ColumnLayout{Layout.fillWidth:true;Layout.fillHeight:true;visible:stateMode!=="normal";Item{Layout.fillHeight:true}Txt{text:stateMode==="error"?"模拟加载失败":"尚无配置记录";font.pixelSize:18;font.bold:true;Layout.alignment:Qt.AlignHCenter}Txt{text:stateMode==="error"?"保留现有工程，不写入任何数据":"当前为空态设计演示";color:win.muted;Layout.alignment:Qt.AlignHCenter}Btn{text:"恢复示例";Layout.alignment:Qt.AlignHCenter;onClicked:stateMode="normal"}Item{Layout.fillHeight:true}}
      Item{Layout.fillHeight:true;visible:stateMode==="normal"}
     }}
    }
    Txt{text:"当前页面仅呈现界面状态，不执行实际 "+names[page]+" 业务。";color:win.muted;Layout.fillWidth:true;font.pixelSize:11}
   }
  }
 }
 Popup{id:inspectPopup;modal:true;anchors.centerIn:parent;width:Math.min(340,win.width-28);height:300;ColumnLayout{anchors.fill:parent;anchors.margins:14;Txt{text:"检查器 · "+selectedName;font.bold:true;font.pixelSize:15;Layout.fillWidth:true}Txt{text:"对象标识"}Field{value:selectedId;Layout.fillWidth:true}Txt{text:"名称"}Field{value:selectedName;editing:true;Layout.fillWidth:true}Tag{caption:"离线模拟"}Item{Layout.fillHeight:true}Btn{text:"关闭";Layout.fillWidth:true;onClicked:inspectPopup.close()}}}
 Rectangle{visible:toast!=="";anchors.bottom:parent.bottom;anchors.bottomMargin:42;anchors.horizontalCenter:parent.horizontalCenter;width:Math.min(420,parent.width-24);height:44;color:"#263b53";radius:5
  Txt{anchors.fill:parent;anchors.margins:8;horizontalAlignment:Text.AlignHCenter;text:toast;color:"white"}
 }
}
