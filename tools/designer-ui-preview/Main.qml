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
 property int canvasSubpage:0
 readonly property string canvasPageTitle:[drawingTitle,"设备详情","告警与趋势"][canvasSubpage]
 property bool simRunning:false
 property string simState:"未启动"
 readonly property string simTitle:projectKind==="tank"?"双储罐隔离模拟":"泵站隔离模拟"
 readonly property string logicCondition:field(projectId+"/logic/condition",projectKind==="tank"?"Level > 4.5 m":"Level > 2.0 m")
 property int logicStage:0
 // P17 design-only mock editor state, isolated from other workspace behavior.
 property var alarmDraft: ({})
 property var alarmDraftCache: ({})
 property string alarmTrialResult:"未试算"
 property string alarmTrialInput:"4.6"
 property bool alarmTrialKnown:true
 property string alarmDraftIdentity:""
 function alarmDefault(id){return id==="AL-002"?{tag:"P-101.Fault",op:"=",limit:"true",severity:"严重",ack:"人工确认",recovery:"条件解除"}:{tag:"T-101.Level",op:">",limit:"4.5",severity:"警告",ack:"人工确认",recovery:"条件解除"}}
 function alarmConfig(id){let k=projectId+"/alarm/"+id;return stateValues[k]===undefined?alarmDefault(id):stateValues[k]}
 function alarmTags(){return rows(13).map(function(r){return {id:r[0],type:r[2].indexOf("Bool")===0?"Bool":"Float",unit:r[2].indexOf("MPa")>=0?"MPa":r[2].indexOf("· m")>=0?"m":""}})}
 function alarmTagInfo(tag){return alarmTags().find(function(t){return t.id===tag})||null}
 function alarmValid(d){let t=alarmTagInfo(d.tag);if(!t)return false;if(t.type==="Bool")return (d.op==="="||d.op==="!=")&&(d.limit==="true"||d.limit==="false");return [">",">=","<","<=","=","!="].indexOf(d.op)>=0&&String(d.limit).trim()!==""&&isFinite(Number(d.limit))}
 function alarmCondition(d){let t=alarmTagInfo(d.tag);return d.tag+" "+d.op+" "+d.limit+(t&&t.unit?" "+t.unit:"")}
 function alarmRows(){let defs=projectKind==="tank"?[["AL-001","储罐高液位"]]:[["AL-001","储罐高液位"],["AL-002","排水泵故障"]];return defs.map(function(r){let draft=alarmDraftIdentity===projectId+"/"+r[0]&&selectedId===r[0]&&hasAlarmDraftEdits();let d=draft?alarmDraft:alarmConfig(r[0]);return [r[0],r[1],alarmCondition(d),(draft?"未确认 · ":"")+(alarmValid(d)?(!ruleIntentMatches(r[0],d)?"仅试算 / 条件意图不符":d.severity):"引用缺失 / 待修正")]})}
 function resetAlarmDraft(){if(page!==16||selectedId.indexOf("AL-")!==0)return;clearToast();let k=projectId+"/"+selectedId;alarmDraft=Object.assign({},alarmDraftCache[k]||alarmConfig(selectedId));alarmDraftIdentity=k;alarmTrialResult="未试算";let t=alarmTagInfo(alarmDraft.tag);alarmTrialInput=(t&&t.type==="Bool"||alarmDraft.tag==="P-101.Fault")?"true":"4.6";alarmTrialKnown=true}
 function cancelAlarmDraft(){let c=Object.assign({},alarmDraftCache);delete c[alarmDraftIdentity];alarmDraftCache=c;resetAlarmDraft()}
 function editAlarm(k,v){if(alarmDraftIdentity!==projectId+"/"+selectedId)return;clearToast();let d=Object.assign({},alarmDraft);d[k]=v;if(k==="tag"){let t=alarmTagInfo(v);if(t&&t.type==="Bool"){d.op="=";d.limit="true";alarmTrialInput="true"}else{d.op=">";d.limit="4.5";alarmTrialInput="4.6"}}alarmDraft=d;let c=Object.assign({},alarmDraftCache);c[alarmDraftIdentity]=d;alarmDraftCache=c;alarmTrialResult="未试算"}
 function hasAlarmDraftEdits(){return alarmDraftIdentity===projectId+"/"+selectedId&&JSON.stringify(alarmDraft)!==JSON.stringify(alarmConfig(selectedId))}
 function ruleIntentMatches(id,d){return id==="AL-002"?d.tag==="P-101.Fault"&&d.op==="="&&d.limit==="true":(d.tag==="T-101.Level"||d.tag==="T-102.Level")&&(d.op===">"||d.op===">=")}
 function alarmConfirmable(){return alarmValid(alarmDraft)&&ruleIntentMatches(selectedId,alarmDraft)}
 function applyAlarm(){if(!alarmConfirmable())return;let k=projectId+"/alarm/"+selectedId,v=Object.assign({},alarmDraft),a=Object.assign({},stateValues),b=Object.assign({},savedValues);a[k]=v;b[k]=v;stateValues=a;savedValues=b;let c=Object.assign({},alarmDraftCache);delete c[alarmDraftIdentity];alarmDraftCache=c;rememberProject();notify("规则配置已确认 · 仅保留当前会话")}
 function tryAlarm(){let d=alarmDraft,t=alarmTagInfo(d.tag);if(!alarmValid(d)){alarmTrialResult="阻断 · 引用缺失或条件无效";return}if(!alarmTrialKnown){alarmTrialResult="未知 · 输入质量未知";return}let a,b;if(t.type==="Bool"){if(["true","false"].indexOf(alarmTrialInput)<0){alarmTrialResult="阻断 · 请输入 true 或 false";return}a=alarmTrialInput==="true";b=d.limit==="true"}else{if(String(alarmTrialInput).trim()===""||!isFinite(Number(alarmTrialInput))){alarmTrialResult="阻断 · 请输入有效数值";return}a=Number(alarmTrialInput);b=Number(d.limit)}let yes=({">":a>b,">=":a>=b,"<":a<b,"<=":a<=b,"=":a===b,"!=":a!==b})[d.op];alarmTrialResult=!ruleIntentMatches(selectedId,d)?(yes?"替代条件满足 · 仅试算":"替代条件不满足 · 仅试算"):yes?"满足条件 · "+d.severity:"不满足本条件"}
 function alarmInspector(){let d=alarmDraftIdentity===projectId+"/"+selectedId?alarmDraft:alarmConfig(selectedId);let t=alarmTagInfo(d.tag);return [["规则标识",selectedId],["触发 Tag",d.tag],["引用状态",t?(!ruleIntentMatches(selectedId,d)?"仅试算 · 条件意图不符": "存在 · "+t.type+(t.unit?" / "+t.unit:"")):"缺失 · 禁止确认"],["条件",alarmCondition(d)],["级别",d.severity],["确认方式",d.ack],["恢复条件",d.recovery],["试算结果",alarmTrialResult]]}
 // P22/P23 design-only session state. No filesystem, credential, deployment or build APIs.
 readonly property string deployId:field(projectId+"/deploy/active","TARGET-01")
 function deployName(id){return id==="TARGET-02"?"边缘运行环境":"Windows x64"}
 function deployConfig(id){return field(projectId+"/deploy/"+id,{label:id==="TARGET-02"?"":"Windows 工作站",version:"",confirmed:false})}
 function publishConfig(id){return field(projectId+"/publish/"+id,{revision:"",output:"",scheme:"未选择",confirmed:false})}
 property var deployDrafts:({})
 property var publishDrafts:({})
 readonly property string deployKey:projectId+"/"+deployId
 readonly property var targetDraft:deployDrafts[deployKey]||deployConfig(deployId)
 readonly property var releaseDraft:publishDrafts[deployKey]||publishConfig(deployId)
 readonly property bool targetDirty:JSON.stringify(targetDraft)!==JSON.stringify(deployConfig(deployId))
 readonly property bool releaseDirty:JSON.stringify(releaseDraft)!==JSON.stringify(publishConfig(deployId))
 property string preflightResult:"未执行设计态预检"
 property string preflightKey:""
 function recordDeployValue(k,v){let a=Object.assign({},stateValues),b=Object.assign({},savedValues);a[k]=v;b[k]=v;stateValues=a;savedValues=b;rememberProject()}
 function pickDeploy(id){if(id!=="TARGET-01"&&id!=="TARGET-02")return;clearToast();recordDeployValue(projectId+"/deploy/active",id);preflightResult="未执行设计态预检";preflightKey="";if(page===21||page===22){selectedRow=id==="TARGET-01"?0:1;selectObject(deployName(id),id)}}
 function editDeploy(kind,k,v){let cache=Object.assign({},kind==="target"?deployDrafts:publishDrafts),d=Object.assign({},kind==="target"?targetDraft:releaseDraft);d[k]=v;d.confirmed=false;cache[deployKey]=d;if(kind==="target")deployDrafts=cache;else publishDrafts=cache;preflightResult="未执行设计态预检";preflightKey=""}
 function cancelDeploy(kind){let cache=Object.assign({},kind==="target"?deployDrafts:publishDrafts);delete cache[deployKey];if(kind==="target")deployDrafts=cache;else publishDrafts=cache;preflightResult="未执行设计态预检";preflightKey=""}
 function confirmDeploy(kind){let d=Object.assign({},kind==="target"?targetDraft:releaseDraft);d.confirmed=true;recordDeployValue(projectId+"/"+(kind==="target"?"deploy":"publish")+"/"+deployId,d);cancelDeploy(kind);notify("设计配置已确认 · 仅本次会话")}
 function deployStatus(id){let d=deployConfig(id),draft=deployDrafts[projectId+"/"+id];if(draft&&JSON.stringify(draft)!==JSON.stringify(d))return "未确认草稿";return d.confirmed?"已确认设计配置":id==="TARGET-02"?"未配置":"待确认设计配置"}
 function deployRows(){return [["TARGET-01",deployName("TARGET-01"),"运行版本待核",deployStatus("TARGET-01")],["TARGET-02",deployName("TARGET-02"),"运行版本待核",deployStatus("TARGET-02")]]}
 function publishPreflight(){let result=[];if(!deployConfig(deployId).confirmed||targetDirty)result.push("目标设计配置未确认");if(!releaseDraft.revision.trim())result.push("设计修订未填写");if(!releaseDraft.output.trim())result.push("输出位置未填写");else result.push("输出位置仅文本 · 路径资格未核验");if(!publishConfig(deployId).confirmed||releaseDirty)result.push("发布准备配置未确认");if(releaseDraft.scheme==="未选择")result.push("签名方案未选择");result.push("签名凭证未获，无法实际签名");if(issueCount>0)result.push(issueCount+" 个示意问题待处理");result.push("运行版本及工程未实际校验");return result}
 function designPreflightKey(){return deployKey+"|"+JSON.stringify(targetDraft)+"|"+JSON.stringify(releaseDraft)+"|"+JSON.stringify(rows(18))}
 function runDesignPreflight(){preflightKey=designPreflightKey();preflightResult="设计态预检：以下 "+publishPreflight().length+" 项待处理/未验证；不生成制品";clearToast()}
 function deployInspector(){let d=targetDraft,r=releaseDraft;return [["工程",currentProject],["工程标识",projectId],["目标",deployName(deployId)+" · "+deployId],["目标名称",d.label||"未配置"],["配置",targetDirty?"未确认草稿":deployStatus(deployId)],["计划运行版本",d.version||"未填写 · 待核"],["实际运行版本","未核验"],["设计修订",r.revision||"未填写"],["输出位置",r.output?"已填写文本 · 未访问":"未填写"],["签名凭证","未获"],["制品 / 部署","未构建 / 未部署"]]}
 // P18 fixed synthetic sample sequence; no real history service, storage, alarm or export.
 property var historyDrafts:({})
 property var historyViews:({})
 readonly property string historyId:selectedId==="TR-002"?"TR-002":"TR-001"
 readonly property string historyKey:projectId+"/"+historyId
 function historySpec(id){return id==="TR-002"?(projectKind==="tank"?{tag:"T-102.Level",title:"储罐 T-102 液位",unit:"m",axisMax:5}:{tag:"P-102.Pressure",title:"排水泵 P-102 压力",unit:"MPa",axisMax:1.2}):{tag:"T-101.Level",title:"储罐 T-101 液位",unit:"m",axisMax:5}}
 function historyConfig(id){return field(projectId+"/history/"+id,{period:0,retention:0,confirmed:false})}
 readonly property var historyDraft:historyDrafts[historyKey]||historyConfig(historyId)
 readonly property bool historyDirty:JSON.stringify(historyDraft)!==JSON.stringify(historyConfig(historyId))
 readonly property var historyView:historyViews[historyKey]||{range:1,index:96}
 readonly property int historyRange:historyView.range
 readonly property int historyIndex:historyView.index
 readonly property int historyStart:[92,72,0][historyRange]
 function historyEdit(k,v){let a=Object.assign({},historyDrafts),d=Object.assign({},historyDraft);d[k]=v;d.confirmed=false;a[historyKey]=d;historyDrafts=a}
 function historyCancel(){let a=Object.assign({},historyDrafts);delete a[historyKey];historyDrafts=a}
 function historyConfirm(){let d=Object.assign({},historyDraft);d.confirmed=true;recordDeployValue(projectId+"/history/"+historyId,d);historyCancel();notify("策略已确认 · 仅保留当前会话")}
 function historyRows(){return ["TR-001","TR-002"].map(function(id){let spec=historySpec(id),saved=historyConfig(id),draft=historyDrafts[projectId+"/"+id];let d=draft||saved;return [id,spec.title,["1 s","5 s","10 s"][d.period]+" / "+["7 d","30 d"][d.retention],draft&&JSON.stringify(draft)!==JSON.stringify(saved)?"未确认草稿":saved.confirmed?"已确认（设计）":"待确认（设计）"]})}
 function historySelect(id){let n=historyRows().findIndex(function(r){return r[0]===id});if(n<0)return;clearToast();selectedRow=n;selectObject(historyRows()[n][1],id)}
 function historyRangeChange(r){let a=Object.assign({},historyViews),start=[92,72,0][r];a[historyKey]={range:r,index:Math.max(start,historyIndex)};historyViews=a}
 function historyPick(index){let a=Object.assign({},historyViews);a[historyKey]={range:historyRange,index:Math.max(historyStart,Math.min(96,index))};historyViews=a}
 function historyTime(i){let mins=9*60-24*60+i*15,day=mins<0?"D0":"D1";mins=(mins+24*60)%(24*60);let h=Math.floor(mins/60),m=mins%60;return day+" "+(h<10?"0":"")+h+":"+(m<10?"0":"")+m}
 function historySample(id,i){let spec=historySpec(id);if(i===94||i===60)return {index:i,time:historyTime(i),value:null,quality:"缺失（示意）"};let seed=0;for(let n=0;n<projectId.length;n++)seed=(seed+projectId.charCodeAt(n))%23;let phase=seed*.09+(id==="TR-002"?.8:0),v=spec.unit==="MPa"?.68+.11*Math.sin(i*.18+phase)+.035*Math.cos(i*.43+phase):3.1+.52*Math.sin(i*.14+phase)+.14*Math.cos(i*.4+phase)+(id==="TR-002"?-.45:0);return {index:i,time:historyTime(i),value:Number(v.toFixed(spec.unit==="MPa"?3:2)),quality:"合成样本（非现场）"}}
 readonly property var historyPoint:historySample(historyId,historyIndex)
 function historyText(point){return point.value===null?"—（缺失）":point.value.toFixed(historySpec(historyId).unit==="MPa"?3:2)+" "+historySpec(historyId).unit}
 function historyTagRow(){let tag=historySpec(historyId).tag;return rows(13).find(function(r){return r[0]===tag})||null}
 function locateHistoryTag(){let tag=historySpec(historyId).tag;if(!historyTagRow())return;go(13);let i=rows(13).findIndex(function(r){return r[0]===tag});if(i<0)return;selectedRow=i;selectObject(rows(13)[i][1],tag)}
 function historyInspector(){let d=historyDraft,p=historyPoint,spec=historySpec(historyId),row=historyTagRow();return [["策略标识",historyId],["Tag / 单位",spec.tag+" / "+spec.unit],["映射状态",row?row[3]:"引用缺失"],["采样周期",["1 s","5 s","10 s"][d.period]],["保留期限",["7 d","30 d"][d.retention]],["配置",historyDirty?"未确认草稿":historyConfig(historyId).confirmed?"已确认（设计）":"待确认（设计）"],["示意时刻",p.time],["示意值",historyText(p)],["质量",p.quality],["真实历史","未连接 / 无实际数据"]]}
 function mappedTag(tag){return field(projectId+"/mapping/"+tag,"no")==="yes"}
 function mappingStatus(tag){return mappedTag(tag)?"已确认（设计）":"待映射"}
 readonly property string pendingTag:projectKind==="tank"?"T-102.Level":"V-101.Open"
 function confirmMapping(tag){if(tag!==pendingTag)return;pendingAction="mapping";pendingId=tag;modal.message="确认 "+tag+" 的设计映射？仅更新当前会话中的模拟映射与示意问题，不连接实际设备。";modal.open()}
 function clearToast(){toastTimer.stop();toast=""}
 property var chosenAsset:({name:"",src:"",type:""})
 function openCanvasPage(which){canvasSubpage=which;go(10)}
 function placeAsset(){let copy=JSON.parse(JSON.stringify(devices));let id="PREVIEW-"+Date.now();copy.push({n:chosenAsset.name+"（未连接）",id:id,type:chosenAsset.type,src:chosenAsset.src,x:.68,y:.65});devices=copy;lastDeviceId=id;lastDeviceName=copy[copy.length-1].n;hasChanges=true;openCanvasPage(0);selectObject(lastDeviceName,lastDeviceId);assetDialog.close()}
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
 property var mockProjects: []
 property var routeSelections: ({})
 property int trendRange:0
 property var trendRanges:["近1小时","近6小时","近24小时"]
 property string pendingId:""
 property string draggingId:""
 property real liveX:0
 property real liveY:0
 property bool loadingProject: false
 function defaultDevices(kind){if(kind==="tank")return [{n:"储水箱 T-101",id:"T-101",type:"tank",src:"device-tank.svg",x:.12,y:.18},{n:"储水箱 T-102",id:"T-102",type:"tank",src:"device-tank.svg",x:.56,y:.18}];return [{n:"储水箱 T-101",id:"T-101",type:"tank",src:"device-tank.svg",x:.015,y:.22},{n:"排水泵 P-101",id:"P-101",type:"pump",src:"device-pump-industrial.svg",x:.30,y:.21},{n:"排水泵 P-102",id:"P-102",type:"pump",src:"device-pump-industrial.svg",x:.30,y:.68},{n:"阀门 V-101",id:"V-101",type:"valve",src:"device-valve-ball.svg",x:.76,y:.18}]}
 function newProject(kind,name,id){clearToast();logicStage=0;routeSelections={};projectKind=kind;canvasSubpage=0;simRunning=false;simState="未启动";currentProject=name;projectId=id;devices=defaultDevices(kind);savedDevices=JSON.parse(JSON.stringify(devices));stateValues={};savedValues={};lastDeviceId=kind==="tank"?"T-101":"P-101";lastDeviceName=kind==="tank"?"储水箱 T-101":"排水泵 P-101";hasChanges=false;projectOpen=true;tabs=[3,10];go(3);rememberProject()}
 function field(k,d){return stateValues[k]===undefined?d:stateValues[k]}
 function updateField(k,v){if(!k)return;let copy=Object.assign({},stateValues);copy[k]=v;stateValues=copy;hasChanges=true}
 function saveMock(){currentProject=field(projectId+"/settings/name",currentProject);savedValues=Object.assign({},stateValues);savedDevices=JSON.parse(JSON.stringify(devices));hasChanges=false;rememberProject();notify("配置已保留于当前会话 · 不写文件")}
 function moveDevice(i,x,y){let copy=JSON.parse(JSON.stringify(devices));copy[i].x=Math.max(0,Math.min(.78,x));copy[i].y=Math.max(0,Math.min(.78,y));devices=copy;hasChanges=true}
 function objectIndex(id){return devices.findIndex(function(d){return d.id===id})}
 function selectedPosition(axis){let i=objectIndex(selectedId);return i<0?"—":Math.round((draggingId===selectedId?(axis==="x"?liveX:liveY):devices[i][axis])*1000).toString()}
 function routeFromWelcome(){wizardName="";wizardStep=1;wizardKind="pump";go(1)}
 function rememberProject(){if(!projectOpen)return;let record={id:projectId,name:currentProject,kind:projectKind,values:Object.assign({},savedValues),devices:JSON.parse(JSON.stringify(savedDevices)),page:page>=3?page:3,canvasSubpage:canvasSubpage,selections:JSON.parse(JSON.stringify(routeSelections)),objectId:lastDeviceId,objectName:lastDeviceName};let copy=mockProjects.filter(function(p){return p.id!==projectId});mockProjects=[record].concat(copy)}
 function openStored(id){let r=mockProjects.find(function(p){return p.id===id});if(!r)return;if(hasChanges){pendingAction="stored";pendingId=id;modal.message="当前有未保存的模拟修改。确认放弃并切换工程？";modal.open();return}rememberProject();clearToast();logicStage=0;projectKind=r.kind;simRunning=false;simState="未启动";routeSelections=JSON.parse(JSON.stringify(r.selections||{}));canvasSubpage=r.canvasSubpage||0;projectId=r.id;currentProject=r.name;stateValues=Object.assign({},r.values);savedValues=Object.assign({},r.values);devices=JSON.parse(JSON.stringify(r.devices));savedDevices=JSON.parse(JSON.stringify(r.devices));lastDeviceId=r.objectId;lastDeviceName=r.objectName;hasChanges=false;projectOpen=true;tabs=[3,10];go(r.page);if(r.page===10||r.page===8)selectObject(r.objectName,r.objectId)}
 Component.onCompleted: {devices=defaultDevices("pump");savedDevices=JSON.parse(JSON.stringify(devices));mockProjects=[{id:"DEMO-PUMP",name:"北翼中央泵房监控工程",kind:"pump",values:{},devices:defaultDevices("pump"),page:3,objectId:"P-101",objectName:"排水泵 P-101"},{id:"DEMO-TANK",name:"储罐液位监控工程",kind:"tank",values:{},devices:defaultDevices("tank"),page:3,objectId:"T-101",objectName:"储水箱 T-101"}]}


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
 function tabLabel(p){return p===10?canvasPageTitle:p===8?"设备实例":p===13?"点位映射":p===3?"项目总览":names[p]}
 property var workspaces: ["项目","模型","画面","数据","逻辑","运行配置","发布"]
 property var symbols: ["▦","◇","▣","≡","⌘","◉","⇧"]
 property var groups: [[0,1,2,3,4,5],[6,7,8],[9,10,11],[12,13],[14,15],[16,17,18,19,20],[21,22]]
 property var ids: ["welcome","projectNew","projectImport","projectOverview","projectStructure","projectSettings","modelBrowser","modelDefinition","modelInstances","pageManager","canvas","library","dataSources","tags","bindings","actionEditor","alarmRules","historyTrend","validation","preview","diagnostics","deployTarget","publish"]
 property var names: ["启动与项目选择","新建工程","导入与迁移","项目总览","工程结构","工程设置","模型浏览","模型定义","实例配置","页面管理","画布编辑器","组件库","数据源","Tag / 点位映射","绑定配置","逻辑与动作","告警规则","历史与趋势","校验与问题","预览与仿真","在线诊断","部署目标","构建与发布"]
 property var summaries: ["选择一个工程开始工作","创建独立工程身份","分析工程来源与兼容性","工程状态与下一步","对象与页面的层级关系","工程级设置","定义与实例统一浏览","工业对象结构与参数","实例身份与独立参数","页面及导航关系","图元、对象与画面编排","版本化工业资产","数据连接定义与状态","统一点位与工业对象语义","源、目标与转换关系","条件、事件与动作","规则、条件和确认语义","采样策略与趋势展示","问题定位与修复","隔离模拟体验","只读状态与差异","目标、依赖与配置","构建、证据与交付"]
 function go(p) {
   let from=page;if(from!==p)problems=false;if(from!==p&&(from===16||p===16))alarmDraftIdentity="";let remembered=routeSelections[String(p)];
   if(p===2){wizardStep=1;wizardKind="pump"}
   if(p===0&&projectOpen){returnHome();return}
   if(p >= 3 && !projectOpen) projectOpen=true
   page=p
   for (let g=0;g<groups.length;g++) if(groups[g].indexOf(p)>=0) workspace=g
   if(p>=3) tabs=tabs.filter(function(t){return t!==p}).concat([p])
   selectedRow=-1; drawer=false; treeTab=0; inspectorTab=0; stateMode="normal"; if(p===10)selectObject(lastDeviceName,lastDeviceId);else if(p===3)selectObject(currentProject,projectId);else if(p===21||p===22){selectedRow=deployId==="TARGET-01"?0:1;selectObject(deployName(deployId),deployId)}else if(p===7)selectObject(projectKind==="tank"?"储罐模型":"离心泵模型",projectKind==="tank"?"MODEL-TANK-01":"MODEL-PUMP-01");else if(rows(p).length>0){selectedRow=0;if(p===13||p===8){let idx=rows(p).findIndex(function(row){return row[0].split(".")[0]===lastDeviceId});if(idx>=0) selectedRow=idx}selectObject(rows(p)[selectedRow][1],rows(p)[selectedRow][0])}else selectObject("未选择","—");if(remembered&&p>=3&&p!==10&&p!==7&&p!==21&&p!==22&&!(p===13&&[6,8,10].indexOf(from)>=0)&&!(p===8&&[6,10,13].indexOf(from)>=0)){let ri=rows(p).findIndex(function(r){return r[0]===remembered.id});if(ri>=0){selectedRow=ri;selectObject(rows(p)[ri][1],rows(p)[ri][0])}}
 }
 function notify(t){toast=t; toastTimer.restart()}
 function openExample(kind){openStored(kind==="tank"?"DEMO-TANK":"DEMO-PUMP")}
 function returnHome(){if(hasChanges){pendingAction="home";modal.message="当前界面有模拟修改。确认放弃并返回启动页？";modal.open()}else{rememberProject();clearToast();simRunning=false;simState="未启动";projectOpen=false;page=0}}
 function actionLabel(p){return ({4:"查看结构",5:"应用设置",6:"查看模型",7:"新增成员",8:"新增实例",9:"新建页面",10:zoom+"%",11:"浏览资产",12:"新增数据源",13:"配置映射",14:"新增绑定",15:"新增动作",16:"添加规则",17:"添加趋势",18:"定位问题",19:"启动模拟",20:"刷新示意",21:"选择目标",22:"构建预检"})[p]||"查看详情"}
 function inspectorFields(){if(selectedId==="—")return [];if(page===21||page===22)return inspectorTab===1?[["工作模式","仅界面设计"],["实际校验","未执行"],["实际构建","未执行"],["实际签名","未执行"],["SHA256","无"],["部署","未执行"]]:deployInspector();if(page===17)return inspectorTab===1?[["数据性质","固定合成示意序列"],["真实历史服务","未连接"],["当前示意值",historyText(historyPoint)],["样本质量",historyPoint.quality]]:historyInspector();if(page===16&&inspectorTab===1)return [["设计状态",alarmValid(alarmDraft)?"条件可试算":"阻断 · 引用或条件无效"],["试算结果",alarmTrialResult],["运行环境","未连接"],["实际告警","未生成"]]; if(page===10&&canvasSubpage===0&&inspectorTab===1)return [["来源",selectedId],["目标","图元运行状态"],["映射状态","模拟绑定"]];if((page===10&&inspectorTab===2)||(page!==10&&inspectorTab===1))return [["工作模式","离线设计"],["当前语义状态",page===19?simState:page===20?"未连接":page>=21?"未构建":"待实际校验"],["数据质量","未接现场"]];if(page===3)return [["工程名称",currentProject],["工程标识",projectId],["类型",projectKind==="tank"?"双储罐工程":"泵房工程"],["模式","离线设计"]];if(page===10)return [["对象名称",selectedName],["对象标识",selectedId]];let r=rows(page)[selectedRow];if(page===7||page===8)return [["身份类别",page===7?"可复用定义":"工程对象实例"],["来源定义",projectKind==="tank"?"储罐 · V1":"离心泵 · V1"],["参数语义",page===7?"定义约束":"独立覆盖"],["引用范围",page===7?"工程内模型实例":"点位 / 画面"],["设计检查","待校验"]];if(page===13)return [["Tag",selectedId],["工程对象",selectedName],["类型 / 单位",r?r[2]:"未选择"],["数据源","SRC-01 / 模拟"],["映射",selectedId===pendingTag?mappingStatus(selectedId):"设计示意"],["质量","未接现场"]];if(page===9)return [["页面名称",selectedName],["页面标识",selectedId],["页面用途",selectedId==="PAGE-01"?"工程主画面（默认打开）":"辅助画面"],["设计状态","离线设计"],["运行环境","未连接"]];if(page===12)return [["来源",selectedName],["标识",selectedId],["协议","本地模拟"],["连接","未连接"],["质量","未知"]];if(page===14)return [["方向","来源 → 图元属性"],["类型兼容","待校验（模拟）"],["质量传播","无真实数据"],["影响范围","引用的画面对象"],["检查状态","未实际执行校验"]];if(page===16)return alarmInspector();if(page===19)return [["模拟任务",selectedName],["任务标识",selectedId],["来源","设计输入"],["状态",simState],["现场设备","未连接"]];if(page===17)return [["历史策略",selectedName],["标识",selectedId],["采样",["1 s","5 s","10 s"][Number(field(projectId+"/trend/period","0"))]+" / "+["7 d","30 d"][Number(field(projectId+"/trend/retention","0"))]+"（示意）"],["真实历史","无"],["数据来源","示意曲线"]];if(page===20)return [["对象",selectedName],["标识",selectedId],["连接","未连接"],["质量","未知"],["数据新鲜度","无实际数据"]];if(page===15)return [["动作",selectedName],["规则编号",selectedId],["流程节点",["条件","确认","动作"][logicStage]],["触发条件",logicCondition],["执行方式","人工确认"],["失败处理","停止 / 提示"]];if(page===18)return [["问题",selectedName],["编号",selectedId],["位置",r?r[2]:"未选择"],["严重性",r?r[3]:"未选择"],["下一步","定位对象并检查映射"]];if(page>=21)return [["目标",selectedName],["标识",selectedId],["版本","设计候选"],["签名","未配置"],["制品","未生成"]];return [["标识",selectedId],["名称",selectedName],["配置 / 类型",r?r[2]:"未选择"],["状态",r?r[3]:"只读"]]}

 function selectObject(n,id){selectedName=n;selectedId=id;inspectorTab=0;if(page===16&&id.indexOf("AL-")===0&&alarmDraftIdentity!==projectId+"/"+id)resetAlarmDraft();let base=id.split(".")[0],i=objectIndex(base);if(i>=0){lastDeviceId=devices[i].id;lastDeviceName=devices[i].n}if(page>=3){let next=Object.assign({},routeSelections);next[String(page)]={id:id,name:n};routeSelections=next}}
 function contextTabs(){return page===10&&canvasSubpage===0?["属性","绑定","状态"]:[7,8,12,13,14,15,16,17,18,19,20,21,22].indexOf(page)>=0?["语义","状态"]:["详情"]}
 function inspectorActionLabel(){return ({7:"查看工程实例",8:"查看关联点位",9:"打开当前画面",10:"查看关联点位",12:"查看点位映射",13:"打开关联画面",14:"检查绑定问题",15:"查看逻辑问题",16:"检查告警条件",17:historyTagRow()?"定位点位映射":"",18:"定位所选问题",19:"返回画面设计",20:"定位对象",21:"进入发布预检",22:"返回目标配置"})[page]||""}
 function locateIssue(){if(selectedId==="—")return;if(selectedId==="ISS-002"){go(15);selectedRow=0;selectObject("泵启动请求","ACT-001")}else{go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}}
 function inspectorAction(){if(page===17){locateHistoryTag();return}if(page===16&&content.item){content.item.jumpToTrial();return}if(page===18){locateIssue();return} let target=({7:8,8:13,9:10,10:13,12:13,13:10,14:18,15:18,16:18,19:10,20:10,21:22,22:21})[page];if(target!==undefined)go(target)}

 Timer{id:toastTimer; interval:3000; onTriggered:toast=""}
 Shortcut{sequence:"Ctrl+S";onActivated:{if(projectOpen)saveMock()}}
 Shortcut{sequence:"Ctrl+O";onActivated:openExample()}
 Shortcut{sequence:"Ctrl+1";onActivated:go(3)}
 Shortcut{sequence:"Ctrl+2";onActivated:go(7)}
 Shortcut{sequence:"Ctrl+3";onActivated:go(10)}
 Shortcut{sequence:"Ctrl+4";onActivated:go(13)}
 Shortcut{sequence:"Esc";onActivated:{drawer=false;problems=false;inspectPopup.close();modal.close()}}
 component Txt: Text {color:win.ink; font.family:"Noto Sans CJK SC"; font.pixelSize:13; elide:Text.ElideRight; verticalAlignment:Text.AlignVCenter}
 component Btn: Button {
  property bool primary:false
  property bool chosen:false
  font.family:"Noto Sans CJK SC"; font.pixelSize:13
  implicitHeight:32; leftPadding:12; rightPadding:12
  contentItem: Txt {text:parent.text; color:!parent.enabled?"#a6b1bf":parent.primary?"white":parent.chosen?win.accent:win.ink; horizontalAlignment:Text.AlignHCenter}
  background: Rectangle {radius:4; color:!parent.enabled?"#f1f3f6":parent.primary?(parent.down?"#174da7":win.accent):parent.chosen?win.soft:parent.hovered?"#eef2f6":"white";border.color:parent.activeFocus?win.accent:parent.primary?win.accent:parent.chosen?"#c9dcff":win.border; border.width:parent.activeFocus?2:1}
 }
 component Choice: ComboBox {
  font.family:"Noto Sans CJK SC";font.pixelSize:13;implicitHeight:32;leftPadding:9;rightPadding:25
  contentItem:Txt{text:parent.displayText;verticalAlignment:Text.AlignVCenter;color:parent.enabled?win.ink:win.muted}
  indicator:Txt{x:parent.width-width-8;y:parent.height/2-height/2;text:"▾";color:win.muted;font.pixelSize:14}
  background:Rectangle{color:parent.enabled?"white":"#f1f3f6";radius:4;border.width:parent.activeFocus?2:1;border.color:parent.activeFocus?win.accent:win.border}
 }
 component RailIcon: Canvas {
  property int symbol:0
  property color tone:win.muted
  width:22;height:22
  onToneChanged:requestPaint()
  onPaint:{let c=getContext("2d");c.clearRect(0,0,width,height);c.save();c.scale(width/24,height/24);c.strokeStyle=tone;c.lineWidth=1.6;c.lineCap="round";c.lineJoin="round"
   function path(points){c.beginPath();c.moveTo(points[0],points[1]);for(let i=2;i<points.length;i+=2)c.lineTo(points[i],points[i+1]);c.stroke()}
   function rect(x,y,w,h){c.strokeRect(x,y,w,h)}
   if(symbol===0){rect(3,4,18,16);rect(6,7,5,4);rect(13,7,5,4);rect(6,13,5,4);rect(13,13,5,4)}
   if(symbol===1){path([12,3,21,8,12,13,3,8,12,3]);path([3,8,3,17,12,22,21,17,21,8]);path([12,13,12,22])}
   if(symbol===2){rect(3,5,18,13);path([7,21,17,21]);path([12,18,12,21]);path([7,14,11,10,14,13,18,9])}
   if(symbol===3){for(let i=0;i<3;i++){rect(3,4+i*6,18,3);path([6,5.5+i*6,7,5.5+i*6])}}
   if(symbol===4){rect(3,3,5,5);rect(16,16,5,5);rect(16,3,5,5);path([8,5.5,16,5.5]);path([5.5,8,5.5,18.5,16,18.5])}
   if(symbol===5){c.beginPath();c.arc(12,12,9,0,Math.PI*2);c.stroke();path([6,12,9,12,11,7,14,16,16,12,18,12])}
   if(symbol===6){path([12,3,5,10,9,10,9,17,15,17,15,10,19,10,12,3]);path([4,20,20,20])}
   c.restore()
  }
 }

 component Section: Rectangle {
   objectName:"uxSection"
   property string heading:""
   property alias contents: body.data
   property int inset: win.compact?12:16
   property int contentGap: win.compact?8:10
   color:"white";border.color:win.border;radius:6
   implicitHeight:Math.ceil(inset*2+titleText.implicitHeight+contentGap+body.implicitHeight)
   Layout.minimumHeight:implicitHeight
   ColumnLayout{anchors.fill:parent;anchors.margins:parent.inset;spacing:parent.contentGap
     Txt{id:titleText;objectName:"sectionTitle";text:parent.parent.heading;font.pixelSize:15;font.bold:true;Layout.fillWidth:true}
     ColumnLayout{id:body;objectName:"sectionBody";Layout.fillWidth:true;Layout.fillHeight:true;spacing:8}
   }
 }
 // Normalize only comparison-operator tokens in a condition; leave quoted literals and all other text intact.
 function normalizeConditionOperators(value){
   let pieces=String(value).split(/("[^"]*"|'[^']*'|“[^”]*”|‘[^’]*’|《[^》]*》|〈[^〉]*〉)/g)
   let tokens={"＞":">","》":">","〉":">","＜":"<","《":"<","〈":"<","＝":"=","！":"!","≥":">=","≧":">=","≤":"<=","≦":"<=","≠":"!="}
   for(let i=0;i<pieces.length;i+=2){
      pieces[i]=pieces[i].replace(/([A-Za-z0-9_\u4e00-\u9fff.])([ \t　]*)([＞》〉＜《〈＝！≥≧≤≦≠<>=!]+)([ \t　]*)(?=[+\-]?(?:[0-9０-９])|true\b|false\b)/g,function(all,left,before,op,after){
         let normalized="";for(let j=0;j<op.length;j++)normalized+=tokens[op[j]]||op[j]
         if([">",">=","<","<=","=","==","!="].indexOf(normalized)<0)return all
         return left+before.replace(/　/g," ")+normalized+after.replace(/　/g," ")
      })
   }
   return pieces.join("")
 }
 component Field: Rectangle {
   property string value:""
   property bool editing:false
   property string stateKey:""
   property bool normalizeAscii:false
   function commitValue(){if(!editing||edit.inputMethodComposing)return;let v=edit.text;if(normalizeAscii)v=win.normalizeConditionOperators(v);if(edit.text!==v)edit.text=v;if(stateKey!==""){if(win.field(stateKey,value)!==v)win.updateField(stateKey,v)}else if(value!==v){value=v;win.hasChanges=true}}
   color:editing?"white":"#f5f7fa";border.color:edit.activeFocus?win.accent:win.border;radius:3
   implicitHeight:32
   TextInput{id:edit;anchors.fill:parent;anchors.margins:8;text:parent.stateKey!==""?win.field(parent.stateKey,parent.value):parent.value;color:win.ink;font.family:"Noto Sans CJK SC";font.pixelSize:13;readOnly:!parent.editing;verticalAlignment:TextInput.AlignVCenter;clip:true;onEditingFinished:parent.commitValue();onAccepted:parent.commitValue()}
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
   if(projectKind==="tank"){if(p===12)return [["SRC-01","储罐数据源","本地模拟","模拟"]];if(p===17)return historyRows();if(p===20)return [["T-101","储水箱 1#","离线 · 未接设备","只读"],["T-102","储水箱 2#","离线 · 未接设备","只读"]];if(p===6||p===7||p===8)return [["T-101","储水箱 1#","储罐模型","已配置"],["T-102","储水箱 2#","储罐模型","已配置"]].concat(devices.filter(function(d){return d.id.indexOf("PREVIEW-")===0}).map(function(d){return [d.id,d.n,"未连接图元","仅模拟"]}));if(p===13)return [["T-101.Level","储水箱 1#","Float · m","模拟"],["T-102.Level","储水箱 2#","Float · m",mappingStatus("T-102.Level")]];if(p===14)return [["B-001","T-101.Level","储罐 / 液位","已配置"],["B-002","T-102.Level","储罐 / 液位",mappingStatus("T-102.Level")]];if(p===15)return [["ACT-001","高液位提示","条件 → 提示","模拟"]];if(p===18)return mappedTag("T-102.Level")?[]:[["ISS-001","T-102.Level 未映射","数据 / Tag 映射","警告"]]}
   if(p===4)return [[currentProject,"工程","1 个工程","离线"],["设备对象","目录","3 个实例","已配置"],["画面资源","目录","3 个页面","待校验"]]
   if(p===5)return [["工程名称",currentProject,"文本","模拟"],["目标平台","Windows x64","配置","模拟"],["默认画面",drawingTitle,"页面","模拟"]]
   if(p===6||p===7||p===8)return [["P-101","排水泵 1#","离心泵模型","已配置"],["P-102","排水泵 2#","离心泵模型","已配置"],["T-101","储水箱","储罐模型","已配置"],["V-101","电动阀门","阀门模型","待校验"]].concat(devices.filter(function(d){return d.id.indexOf("PREVIEW-")===0}).map(function(d){return [d.id,d.n,"未连接图元","仅模拟"]}))
   if(p===9)return [["PAGE-01",drawingTitle,"1920 × 1080","主画面"],["PAGE-02","设备详情","1920 × 1080","草稿"],["PAGE-03","告警与趋势","1920 × 1080","草稿"]]
   if(p===12)return [["SRC-01","泵房数据源","MQTT / 模拟","离线"],["SRC-02","设备状态","本地模拟","模拟"]]
   if(p===13)return [["P-101.Running","排水泵 1#","Bool · 运行状态","模拟"],["P-102.Pressure","排水泵 2#","Float · MPa","模拟"],["T-101.Level","储水箱","Float · m","模拟"],["V-101.Open","电动阀门","Bool · 开关",mappingStatus("V-101.Open")]]
   if(p===14)return [["B-001","P-101.Running","泵图元 / 运行状态","已配置"],["B-002","T-101.Level","储罐 / 液位","已配置"],["B-003","V-101.Open","阀门 / 开启",mappingStatus("V-101.Open")]]
   if(p===15)return [["ACT-001","泵启动请求","条件 → 确认 → 请求","模拟"],["ACT-002","泵停止请求","条件 → 请求","模拟"]]
   if(p===16)return alarmRows()
   if(p===17)return historyRows()
   if(p===18)return (mappedTag("V-101.Open")?[]:[["ISS-001","V-101.Open 未映射","数据 / Tag 映射","警告"]]).concat([["ISS-002","ACT-001 启动缺少互锁说明","逻辑 / Action","提示"]])
   if(p===19)return [["SIM-01",simTitle,"模拟数据","未启动"],["SIM-02","高液位场景","模拟输入","未启动"]]
   if(p===20)return [["P-101","排水泵","离线 · 未接设备","只读"],["SRC-01","泵房数据源","无现场连接","只读"]]
   if(p===21)return deployRows()
   if(p===22)return [[deployId,deployName(deployId),"设计预检 · 未实际校验","未构建"]]
   return []
 }
 function columnLabels(p){if(p===13)return ["Tag 名称","工程对象","类型 / 属性","状态"]; if(p===18)return ["问题编号","问题描述","定位","严重性"]; if(p===5)return ["设置项","当前值","类型","状态"];return ["标识","名称","描述 / 配置","状态"]}
 Dialog{id:modal;objectName:"confirmDialog";modal:true;anchors.centerIn:parent;width:Math.min(440,win.width-32);title:"界面模拟确认";standardButtons:Dialog.Ok|Dialog.Cancel
  property string message:""
  Component.onCompleted:{standardButton(Dialog.Ok).text="确认";standardButton(Dialog.Ok).objectName="modalConfirm";standardButton(Dialog.Cancel).text="取消";standardButton(Dialog.Cancel).objectName="modalCancel"}
  contentItem: ColumnLayout{spacing:12;Txt{text:modal.message;wrapMode:Text.Wrap;elide:Text.ElideNone;Layout.fillWidth:true}Tag{caption:"设计候选 · 不执行实际业务"}}
  onAccepted:{if(pendingAction==="home"){hasChanges=false;stateValues=Object.assign({},savedValues);devices=JSON.parse(JSON.stringify(savedDevices));rememberProject();clearToast();simRunning=false;simState="未启动";projectOpen=false;page=0}else if(pendingAction==="stored"){hasChanges=false;stateValues=Object.assign({},savedValues);devices=JSON.parse(JSON.stringify(savedDevices));openStored(pendingId)}else if(pendingAction==="open"){hasChanges=false;newProject(pendingSource,pendingSource==="tank"?"储罐液位监控工程":"北翼中央泵房监控工程",pendingSource==="tank"?"DEMO-TANK":"DEMO-PUMP")}else if(pendingAction==="mapping"){updateField(projectId+"/mapping/"+pendingId,"yes");notify("设计映射已确认 · 仅更新示意问题");}else if(pendingAction==="error"){stateMode="error"}else{win.hasChanges=true;win.notify("已模拟操作，未连接业务后端")}pendingAction=""}
 onRejected:pendingAction=""
 }
 component MenuCmd:MenuItem{implicitWidth:218;implicitHeight:34;font.family:"Noto Sans CJK SC";font.pixelSize:13;contentItem:Txt{text:parent.text;Layout.fillWidth:true;color:win.ink;leftPadding:8}background:Rectangle{radius:4;color:parent.highlighted?win.soft:"white"}}
 Menu{id:compactMenu;objectName:"compactMenu";width:230;padding:6;background:Rectangle{color:"white";border.color:win.border;radius:6} x:Math.max(0,win.width-width-8);y:60;MenuCmd{objectName:"compactSave";text:"保存（模拟）";onTriggered:saveMock()}MenuCmd{objectName:"compactValidate";text:"校验预检";onTriggered:{go(18)}}MenuCmd{objectName:"compactPreview";text:"离线模拟";onTriggered:go(19)}MenuCmd{objectName:"compactPublish";text:"发布预检";onTriggered:go(22)}MenuSeparator{}MenuCmd{objectName:"compactImport";text:"工程导入 / 迁移";onTriggered:go(2)}MenuCmd{objectName:"compactResources";text:"资源抽屉";onTriggered:drawer=!drawer}MenuCmd{text:"返回启动页";onTriggered:returnHome()}}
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
   Btn{text:"校验";visible:projectOpen&&!win.compact;onClicked:{go(18)}}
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
       RailIcon{symbol:index;tone:workspace===index?win.accent:win.muted;width:win.height<600?18:22;height:width;anchors.horizontalCenter:parent.horizontalCenter}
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
      Column{visible:workspace===2&&treeTab===0;width:parent.width;spacing:3;Txt{text:"工程页面";font.bold:true;height:27;color:win.muted}ItemRow{width:parent.width;caption:drawingTitle;picked:page===10&&canvasSubpage===0;onClicked:openCanvasPage(0)}ItemRow{width:parent.width;caption:"设备详情";picked:page===10&&canvasSubpage===1;onClicked:openCanvasPage(1)}ItemRow{width:parent.width;caption:"告警与趋势";picked:page===10&&canvasSubpage===2;onClicked:openCanvasPage(2)}}
      GridLayout{visible:workspace===2&&treeTab===1;width:parent.width;columns:win.compact?1:2;rowSpacing:8;columnSpacing:6
      Repeater{model:[["离心泵","device-pump-industrial.svg"],["储水箱","device-tank.svg"],["电动阀","device-valve-ball.svg"]];Rectangle{Layout.fillWidth:true;Layout.preferredHeight:82;color:"#f4f7fa";radius:4;border.color:win.border;Image{source:modelData[1];anchors.horizontalCenter:parent.horizontalCenter;anchors.top:parent.top;anchors.topMargin:6;width:parent.width-10;height:48;fillMode:Image.PreserveAspectFit}Txt{anchors.bottom:parent.bottom;anchors.horizontalCenter:parent.horizontalCenter;text:modelData[0];font.pixelSize:11}MouseArea{anchors.fill:parent;onClicked:go(10)}}}}
      Rectangle{width:parent.width;height:1;color:win.border}
      Txt{text:"快速定位";height:26;color:win.muted;font.bold:true}
      ItemRow{width:parent.width;caption:"当前画面 · "+drawingTitle;onClicked:go(10)}
      ItemRow{width:parent.width;caption:"工程问题";detail:issueCount.toString();onClicked:{go(18)}}
      ItemRow{objectName:"homeNav";width:parent.width;caption:"返回启动页";onClicked:returnHome()}
     }
    }
    Txt{text:"当前工程唯一上下文";color:win.muted;font.pixelSize:11}
   }
  }
  ColumnLayout{Layout.fillWidth:true;Layout.fillHeight:true;spacing:0
   Rectangle{id:tabbar;visible:projectOpen;Layout.fillWidth:true;Layout.preferredHeight:38;color:"#e9eef4";border.color:win.border
    RowLayout{anchors.fill:parent;anchors.leftMargin:4;spacing:0
     Repeater{model:tabs.slice(Math.max(0,tabs.length-(win.compact?2:5)))
      delegate: Rectangle{id:documentTab;objectName:"documentTab"+modelData;activeFocusOnTab:true;Accessible.role:Accessible.PageTab;Accessible.name:tabLabel(modelData);Accessible.selected:page===modelData;function activateTitle(event){if(!activeFocus){event.accepted=false;return}event.accepted=true;if(!event.isAutoRepeat&&page!==modelData)go(modelData)}Keys.onReturnPressed:event=>activateTitle(event);Keys.onEnterPressed:event=>activateTitle(event);Keys.onSpacePressed:event=>activateTitle(event);Layout.preferredWidth:win.compact?105:Math.min(142,(win.width-66-248-(inspect.visible?302:0)-100)/5);Layout.fillHeight:true;color:page===modelData?"white":"transparent";border.color:activeFocus?win.accent:win.border;border.width:activeFocus?2:1
       Rectangle{height:2;width:parent.width;color:page===modelData?win.accent:"transparent"}
       Txt{anchors.fill:parent;anchors.margins:9;anchors.rightMargin:win.compact?22:26;text:tabLabel(modelData);font.bold:page===modelData}
       MouseArea{anchors.fill:parent;anchors.rightMargin:24;onClicked:go(modelData)}
       ToolButton{id:closeControl;objectName:"closeTab"+modelData;anchors.right:parent.right;anchors.verticalCenter:parent.verticalCenter;width:23;height:28;text:"×";padding:0;activeFocusOnTab:true;hoverEnabled:true
        readonly property string closeLabel:"关闭"+tabLabel(modelData)+"页签"
        Accessible.role:Accessible.Button;Accessible.name:closeLabel
        ToolTip.text:closeLabel;ToolTip.delay:450;ToolTip.timeout:3000;ToolTip.visible:enabled&&(hovered||activeFocus)
        function closeFromKey(event){event.accepted=true;if(!event.isAutoRepeat)clicked()}
        Keys.onReturnPressed:event=>closeFromKey(event);Keys.onEnterPressed:event=>closeFromKey(event)
        contentItem:Txt{text:closeControl.text;font.pixelSize:16;color:closeControl.activeFocus?win.accent:win.ink;horizontalAlignment:Text.AlignHCenter}
        background:Rectangle{radius:4;color:closeControl.down?"#c9dcff":closeControl.activeFocus||closeControl.hovered?win.soft:"transparent";border.width:closeControl.activeFocus?2:0;border.color:win.accent}
        onClicked:closeTab(modelData)
       }
      }
     }
     Item{Layout.fillWidth:true}
     Btn{objectName:"inspectorToggle";text:"检查器";visible:page>=4&&[4,5,11].indexOf(page)<0;onClicked:win.compact?inspectPopup.open():inspector=!inspector}
    }
   }
   Rectangle{Layout.fillWidth:true;Layout.preferredHeight:projectOpen?54:0;visible:projectOpen;color:"white";border.color:win.border
    RowLayout{anchors.fill:parent;anchors.margins:12;spacing:8
     ColumnLayout{Layout.fillWidth:true;spacing:0;Txt{text:page===10?canvasPageTitle:names[page];font.bold:true;font.pixelSize:16;Layout.fillWidth:true}Txt{text:summaries[page];font.pixelSize:11;color:win.muted;Layout.fillWidth:true}}
     Btn{text:page===10?"选择":stateMode==="empty"?"显示示例":"显示空态";visible:!win.compact&&[3,4,5,6,7,8,9,11,12,14,15,16,17,18,19,20,21,22].indexOf(page)<0;onClicked:page===10?notify("选择模式"):stateMode=stateMode==="empty"?"normal":"empty"}
     Btn{objectName:"openLibrary";text:"组件库";visible:page===10;onClicked:go(11)}
     Btn{objectName:"contextAction";text:actionLabel(page);visible:[13].indexOf(page)>=0||(page===10&&canvasSubpage===0);enabled:page===13?selectedId===pendingTag&&!mappedTag(selectedId):page!==22;onClicked:{if(page===13){confirmMapping(selectedId)}else if(page===10)zoom=zoom===72?100:72;else if(page===18){if(selectedRow===1)go(15);else{go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}}else {modal.message="模拟 "+actionLabel(page)+" · 不执行业务";modal.open()}}}
    }
   }
   Loader{id:content;objectName:"pageContent";clip:true;Layout.minimumHeight:0;Layout.fillWidth:true;Layout.fillHeight:true;sourceComponent:page===0?welcome:page===1?wizard:page===2?importEditor:page===3?dashboard:page===4?structureEditor:page===5?settingsEditor:page===6?browserEditor:page===9?pageEditor:page===12?sourceEditor:page===14?bindingEditor:page===16?alarmEditor:page===20?diagnosticEditor:page===21?targetEditor:page===10?(canvasSubpage===0?canvas:canvasSubpage===1?detailCanvas:alarmCanvas):page===11?library:page===7||page===8?modelEditor:page===15?logicEditor:page===18?issueEditor:page===22?releaseEditor:page===17?trendEditor:page===19?simulationEditor:table}
   Rectangle{objectName:"problemPanel";clip:true;Layout.fillWidth:true;Layout.preferredHeight:problems&&!win.compact?Math.min(116,Math.floor(win.height*.17)):40;visible:projectOpen;color:"white";border.color:win.border
    ColumnLayout{anchors.fill:parent;anchors.margins:4;spacing:4
     RowLayout{Txt{text:"问题  "+issueCount;font.bold:true;Layout.leftMargin:8}Txt{text:"输出    引用";color:win.muted;visible:!win.compact}Item{Layout.fillWidth:true}Btn{objectName:"problemPanelToggle";text:win.compact?"查看":problems?"收起":"展开";onClicked:win.compact?go(18):problems=!problems}}
     Repeater{model:problems&&!win.compact?rows(18):[];ItemRow{Layout.fillWidth:true;caption:modelData[1];detail:"定位";onClicked:{if(modelData[0]==="ISS-001"){go(13);selectedRow=projectKind==="tank"?1:3;selectObject(projectKind==="tank"?"储水箱 2#":"电动阀门",projectKind==="tank"?"T-102.Level":"V-101.Open")}else{go(15);selectObject("泵启动请求","ACT-001")}}}}
     Item{Layout.fillHeight:true;visible:problems}
    }
   }
  }
  Rectangle{id:inspect;visible:projectOpen&&page>=4&&[4,5,11].indexOf(page)<0&&inspector&&!win.compact;Layout.preferredWidth:302;Layout.fillHeight:true;color:"white";border.color:win.border
   ScrollView{anchors.fill:parent;clip:true
   ColumnLayout{width:inspect.width-26;x:13;y:13;spacing:10
    Txt{text:"检查器";font.bold:true;font.pixelSize:15}
    Txt{text:([7,8,14,16].indexOf(page)>=0?"当前语义上下文 · ":"当前对象 · ")+selectedId;color:win.muted;font.pixelSize:11}
    Rectangle{Layout.fillWidth:true;Layout.preferredHeight:62;color:"#f4f7fb";radius:4
     RowLayout{anchors.fill:parent;anchors.margins:10;Txt{text:"◇";font.pixelSize:28;color:win.accent}ColumnLayout{Txt{text:selectedName;font.bold:true;Layout.fillWidth:true}Txt{text:selectedId+" · 模拟对象";color:win.muted;font.pixelSize:11}}}
    }
    RowLayout{Repeater{model:contextTabs();Btn{text:modelData;chosen:inspectorTab===index;Layout.fillWidth:true;onClicked:inspectorTab=index}}}
    Line{}
    Txt{text:page===10&&inspectorTab===0?"标识与布局":contextTabs()[inspectorTab]==="状态"?"状态信息":contextTabs()[inspectorTab]==="绑定"?"绑定关系":"语义与上下文";font.bold:true}
    Repeater{model:inspectorFields()
     ColumnLayout{Layout.fillWidth:true;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Field{Layout.fillWidth:true;value:modelData[1];editing:page===10&&inspectorTab===0&&index!==1}}
    }
    GridLayout{visible:page===10&&inspectorTab===0;columns:2;Layout.fillWidth:true;columnSpacing:8;rowSpacing:4
      Repeater{model:[["X",selectedPosition("x")],["Y",selectedPosition("y")],["宽度","按设计比例"],["高度","按设计比例"]];ColumnLayout{Layout.fillWidth:true;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Field{value:modelData[1];editing:false;Layout.fillWidth:true}}}
    }
    Line{}
    Btn{objectName:"typedInspectorAction";text:inspectorActionLabel();visible:text!==""&&selectedId!=="—";Layout.fillWidth:true;onClicked:inspectorAction()}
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
     Section{heading:"最近工程 · 本会话模拟记录";Layout.fillWidth:true;Layout.preferredHeight:Math.min(290,mockProjects.length*38+80)
      contents:[Repeater{model:mockProjects.slice(0,5);ItemRow{objectName:"recent"+index;Layout.fillWidth:true;caption:modelData.name;detail:modelData.id;onClicked:openStored(modelData.id)}},Item{Layout.fillHeight:true}]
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
     Section{heading:wizardStep===1?"工程信息":"确认工程";Layout.fillWidth:true;contents:[
      Txt{text:"工程名称"},TextField{id:wizardNameInput;objectName:"wizardNameField";activeFocusOnTab:true;KeyNavigation.tab:wizardKindInput;KeyNavigation.backtab:wizardBackButton;Component.onCompleted:Qt.callLater(function(){if(wizardStep===1)wizardNameInput.forceActiveFocus()});onAccepted:{if(!inputMethodComposing&&wizardName.trim().length>0){wizardStep=2;Qt.callLater(function(){wizardCreateButton.forceActiveFocus()})}} visible:wizardStep===1;Layout.fillWidth:true;font.family:"Noto Sans CJK SC";font.pixelSize:13;implicitHeight:34;background:Rectangle{color:"white";border.color:parent.activeFocus?win.accent:win.border;radius:4} placeholderText:"请输入模拟工程名称";text:wizardName;onTextEdited:wizardName=text},Txt{text:wizardName;visible:wizardStep===2;Layout.fillWidth:true},
      Txt{text:"工程示例类型"},Choice{id:wizardKindInput;objectName:"wizardKindBox";activeFocusOnTab:true;KeyNavigation.tab:wizardNextButton;KeyNavigation.backtab:wizardNameInput;visible:wizardStep===1;Layout.fillWidth:true;font.family:"Noto Sans CJK SC";font.pixelSize:13;implicitHeight:34;background:Rectangle{color:"white";border.color:parent.activeFocus?win.accent:win.border;radius:4} model:["泵房工程","非泵：双储罐工程"];currentIndex:wizardKind==="tank"?1:0;onActivated:wizardKind=currentIndex===1?"tank":"pump"},
      Txt{text:wizardKind==="tank"?"非泵：双储罐工程":"泵房工程";visible:wizardStep===2;Layout.fillWidth:true},
      Tag{caption:page===2?"模拟导入 · 无文件接入":"不会创建真实工程文件"},Item{Layout.fillHeight:true}]}
     RowLayout{Layout.fillWidth:true;Btn{id:wizardBackButton;objectName:"wizardBack";text:"返回";activeFocusOnTab:true;KeyNavigation.tab:wizardStep===1?wizardNameInput:wizardCreateButton;KeyNavigation.backtab:wizardStep===1?wizardNextButton:wizardCreateButton;Keys.onReturnPressed:clicked();onClicked:{if(wizardStep===2){wizardStep=1;Qt.callLater(function(){wizardNameInput.forceActiveFocus()})}else returnHome()}}Item{Layout.fillWidth:true}Btn{id:wizardNextButton;objectName:"wizardNext";activeFocusOnTab:true;KeyNavigation.tab:wizardBackButton;KeyNavigation.backtab:wizardKindInput;Keys.onReturnPressed:if(enabled)clicked();text:"下一步";visible:wizardStep===1;enabled:wizardName.trim().length>0;primary:true;onClicked:{wizardStep=2;Qt.callLater(function(){wizardCreateButton.forceActiveFocus()})}}Btn{id:wizardCreateButton;objectName:"createExample";activeFocusOnTab:true;KeyNavigation.tab:wizardBackButton;KeyNavigation.backtab:wizardBackButton;Keys.onReturnPressed:if(enabled)clicked();text:"进入工程界面";visible:wizardStep===2;enabled:wizardName.trim().length>0;primary:true;onClicked:newProject(wizardKind,wizardName.trim(),"MOCK-"+wizardKind+"-"+Date.now())}}
    }
   }
  }
 }
 Component{id:dashboard
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(300,content.width-32);x:16;spacing:12
    Rectangle{Layout.fillWidth:true;Layout.preferredHeight:122;color:"#edf4ff";radius:6;border.color:"#d8e5fa"
     RowLayout{anchors.fill:parent;anchors.margins:18;ColumnLayout{Layout.fillWidth:true;Txt{text:"工程概况";color:win.accent;font.pixelSize:12}Txt{text:currentProject;font.pixelSize:22;font.bold:true;Layout.fillWidth:true}Txt{text:"示意工程 · 离线编辑 · 数据未接入";color:win.muted;Layout.fillWidth:true}Btn{text:"继续编辑画面";primary:true;onClicked:go(10)}}Rectangle{width:95;height:95;radius:47;border.width:7;border.color:"#6ba1e9";color:"white";visible:!win.compact;Column{anchors.centerIn:parent;Txt{text:"2/4";font.pixelSize:24;font.bold:true;anchors.horizontalCenter:parent.horizontalCenter}Txt{text:"示意配置项";font.pixelSize:10;color:win.muted}}}}
    }
    GridLayout{columns:win.compact?1:2;columnSpacing:12;rowSpacing:12;Layout.fillWidth:true
     Section{heading:"工程配置闭环";Layout.fillWidth:true;contents:[
      ItemRow{Layout.fillWidth:true;caption:"模型与实例";detail:devices.length+" 个 / 示意";picked:true;onClicked:go(8)},ItemRow{Layout.fillWidth:true;caption:"画面与导航";detail:"3 页";onClicked:go(10)},ItemRow{Layout.fillWidth:true;caption:"数据映射";detail:mappedTag(pendingTag)?"设计映射已确认":"1 项待确认";onClicked:go(13)},ItemRow{Layout.fillWidth:true;caption:"动作与规则";detail:"示意";onClicked:go(15)},Item{Layout.fillHeight:true}]}
     Section{heading:"建议下一步";Layout.fillWidth:true;contents:[
      Txt{text:mappedTag(pendingTag)?"设计映射已确认，查看剩余问题":projectKind==="tank"?"补齐储罐 T-102 液位映射":"补齐阀门 V-101 状态映射";font.bold:true;Layout.fillWidth:true},Text{text:"在工程数据工作区选择点位，再回到画面确认引用。";font.family:"Noto Sans CJK SC";font.pixelSize:13;color:win.muted;wrapMode:Text.Wrap;Layout.fillWidth:true},Btn{text:"打开数据映射";primary:true;onClicked:go(13)},Line{},ItemRow{Layout.fillWidth:true;caption:"检查工程问题";detail:issueCount.toString();onClicked:go(18)},Item{Layout.fillHeight:true}]}
    }
    Section{heading:"目标环境";Layout.fillWidth:true;contents:[ItemRow{Layout.fillWidth:true;caption:"Huayan Runtime / Windows x64";detail:"设计示意";onClicked:go(21)},Item{Layout.fillHeight:true}]}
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
      Repeater{model:projectKind==="tank"?[["T-101 设计液位",field(projectId+"/T-101/parameter/0","3.48")+" m"],["T-102 设计液位",field(projectId+"/T-102/parameter/0","2.15")+" m"],["状态","模拟"]]:[["储罐液位","3.48 m"],["出口压力","0.68 MPa"],["瞬时流量","274 m³/h"]];Rectangle{Layout.fillWidth:true;Layout.preferredHeight:win.height<600?42:62;color:"#f4f8fc";radius:4;border.color:win.border;Column{anchors.centerIn:parent;Txt{text:modelData[0];font.pixelSize:11;color:win.muted}Txt{objectName:"metric"+index;text:modelData[1];font.pixelSize:win.compact?15:20;font.bold:true}}}}
     }
     Item{id:diagram;x:paper.width*.085;y:Math.max(100,paper.height*.26);width:paper.width*.83;height:Math.max(66,paper.height-y-23)
      property real boxW:width*.21
      property real imgH:Math.min(height*.31,boxW*.56)
      property real boxH:imgH+22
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
       Rectangle{objectName:"device"+index;x:diagram.width*modelData.x;y:diagram.height*modelData.y;width:diagram.boxW;height:diagram.boxH;color:"transparent";radius:4
        Rectangle{objectName:"selectionFrame"+index;visible:selectedId===modelData.id;anchors.top:parent.top;anchors.horizontalCenter:parent.horizontalCenter;width:parent.width;height:diagram.imgH+4;color:"transparent";border.width:2;border.color:win.accent;radius:4}
        onXChanged:{pipe.requestPaint();if(draggingId===modelData.id)liveX=x/diagram.width}
        onYChanged:{pipe.requestPaint();if(draggingId===modelData.id)liveY=y/diagram.height}
        Image{anchors.horizontalCenter:parent.horizontalCenter;anchors.top:parent.top;width:parent.width*.92;height:diagram.imgH;source:modelData.src;fillMode:Image.PreserveAspectFit}
        Txt{objectName:"deviceLabel"+index;anchors.top:parent.top;anchors.topMargin:diagram.imgH+6;anchors.left:parent.left;anchors.right:parent.right;text:modelData.n;horizontalAlignment:Text.AlignHCenter;font.pixelSize:win.compact?9:11}
        MouseArea{anchors.fill:parent;preventStealing:true;drag.target:parent;drag.threshold:0;drag.minimumX:0;drag.maximumX:diagram.width-parent.width;drag.minimumY:0;drag.maximumY:diagram.height-parent.height
         property real oldX:0;property real oldY:0
         onPressed:{oldX=parent.x;oldY=parent.y;selectObject(modelData.n,modelData.id);draggingId=modelData.id;liveX=parent.x/diagram.width;liveY=parent.y/diagram.height;viewport.interactive=false}
         onReleased:{let moved=Math.abs(parent.x-oldX)+Math.abs(parent.y-oldY)>1;let dx=parent.x/diagram.width,dy=parent.y/diagram.height;draggingId="";viewport.interactive=true;if(moved)moveDevice(index,dx,dy)}
         onCanceled:{draggingId="";viewport.interactive=true}
        }
       }
      }
     }
     Txt{anchors.left:parent.left;anchors.bottom:parent.bottom;anchors.margins:8;text:"连接与端口 · 仅设计态示意";visible:!win.compact;color:win.muted;font.pixelSize:10}
    }
   }
   Txt{anchors.left:parent.left;anchors.top:parent.top;anchors.margins:2;text:"0      320      640      960      1280      1600";font.pixelSize:10;color:win.muted}
  }
 }
 Component{id:library
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"工业图元 · 仓库原始预览资产"}Txt{text:"3 个设备图元";Layout.fillWidth:true}}
    GridLayout{columns:win.compact?2:3;Layout.fillWidth:true;rowSpacing:12;columnSpacing:12
     Repeater{model:[{name:"工业离心泵",src:"device-pump-industrial.svg",type:"pump"},{name:"液位储罐",src:"device-tank.svg",type:"tank"},{name:"球阀",src:"device-valve-ball.svg",type:"valve"}];Section{heading:modelData.name;Layout.fillWidth:true;contents:[
      Image{source:modelData.src;fillMode:Image.PreserveAspectFit;Layout.fillWidth:true;Layout.preferredHeight:108},
      Txt{text:"来源：设计资产";color:win.muted;Layout.fillWidth:true;font.pixelSize:11},
      Btn{objectName:"assetInspect"+index;text:"查看资产";onClicked:{chosenAsset=modelData;assetDialog.open()}}]}}
    }
    Txt{text:"来源与适用性仍需正式资产契约核对。模拟放置只生成未连接图元。";color:win.muted;Layout.fillWidth:true}
   }
  }
 }
 Dialog{id:assetDialog;objectName:"assetDialog";modal:true;anchors.centerIn:parent;width:Math.min(380,win.width-32);title:"图元预览 · "+chosenAsset.name
  contentItem:ColumnLayout{spacing:10;Image{source:chosenAsset.src;fillMode:Image.PreserveAspectFit;Layout.fillWidth:true;Layout.preferredHeight:146}Txt{text:"来源：批准基线中的工业SVG候选资产";Layout.fillWidth:true;color:win.muted}Tag{caption:"放置后未建立连接"}RowLayout{Btn{text:"取消";onClicked:assetDialog.close()}Item{Layout.fillWidth:true}Btn{objectName:"placePreview";text:"模拟放置";primary:true;onClicked:placeAsset()}}}
 }
 Component{id:importEditor
  Rectangle{color:"#f4f6f9"
   ScrollView{id:importScroll;anchors.fill:parent;clip:true;contentWidth:availableWidth
    ColumnLayout{width:Math.min(importScroll.availableWidth-32,630);x:(importScroll.availableWidth-width)/2;spacing:12
     Item{Layout.preferredHeight:12}Txt{text:"导入与迁移";font.pixelSize:26;font.bold:true;Layout.fillWidth:true}
     Txt{text:"1 选择来源  →  2 兼容性检查  →  3 确认目标";color:win.accent;Layout.fillWidth:true}
     Section{heading:"来源与兼容性";Layout.fillWidth:true;contents:[
      Txt{text:"来源包（仅设计示例）"},Choice{id:importSource;objectName:"importSource";model:["泵房工程示意包","双储罐工程示意包"];Layout.fillWidth:true;onActivated:wizardKind=currentIndex===1?"tank":"pump"},
      RowLayout{Tag{caption:"来源未读取";tone:"#946b0c"}Tag{caption:"模拟版本检查"}},Txt{text:"不会访问真实文件，未知版本需实际后端开发后验证。";font.pixelSize:11;color:win.muted;Layout.fillWidth:true},
      Btn{text:"模拟兼容性检查";primary:true;onClicked:{stateMode="importChecked";notify("仅模拟：来源版本与对象引用检查")}}]}
     Section{heading:"迁移结果与目标";Layout.fillWidth:true;contents:[
      Txt{text:stateMode==="importChecked"?"示意兼容性：可继续；工程引用未实际验证。":"尚未检查来源";Layout.fillWidth:true},
      Txt{text:"保留原工程 · 以独立模拟身份打开";color:win.muted;Layout.fillWidth:true},
      RowLayout{Btn{text:"返回";onClicked:returnHome()}Item{Layout.fillWidth:true}Btn{text:"进入模拟工程";enabled:stateMode==="importChecked";primary:true;onClicked:newProject(wizardKind,wizardKind==="tank"?"导入储罐工程（示意）":"导入泵房工程（示意）","MOCK-IMPORT-"+Date.now())}}]}
    }
   }
  }
 }
 Component{id:structureEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    Txt{text:"工程对象结构";font.bold:true;font.pixelSize:18;Layout.fillWidth:true}
    Section{heading:"工程根节点 · "+currentProject;Layout.fillWidth:true;contents:[
      ItemRow{caption:"▾ 模型与实例";detail:devices.length+" 个对象";Layout.fillWidth:true;onClicked:go(6)},
      Repeater{model:devices;ItemRow{Layout.fillWidth:true;caption:"    "+modelData.n;detail:modelData.id;onClicked:{selectObject(modelData.n,modelData.id);go(8)}}},
      Line{},ItemRow{Layout.fillWidth:true;caption:"▾ 画面及导航";detail:"3 页";onClicked:go(9)},ItemRow{Layout.fillWidth:true;caption:"▾ 数据与绑定";detail:"映射";onClicked:go(13)},ItemRow{Layout.fillWidth:true;caption:"▾ 运行配置";detail:"设计";onClicked:go(16)}]}
    Section{heading:"工程身份与引用";Layout.fillWidth:true;contents:[Txt{text:"工程 ID："+projectId;Layout.fillWidth:true},Txt{text:"对象使用稳定标识；这里仅显示与导航，不执行实际结构修改。";color:win.muted;Layout.fillWidth:true}]}
   }
  }
 }
 Component{id:settingsEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"工程级配置"}Txt{text:projectId;Layout.fillWidth:true}}
    Section{heading:"基本信息";Layout.fillWidth:true;contents:[
      Txt{text:"工程名称"},Field{value:currentProject;stateKey:projectId+"/settings/name";editing:true;Layout.fillWidth:true},Txt{text:"默认画面"},Field{value:drawingTitle;stateKey:projectId+"/settings/defaultPage";editing:true;Layout.fillWidth:true},
      Txt{text:"稳定工程标识："+projectId;color:win.muted;Layout.fillWidth:true}]}
    Section{heading:"目标与编辑偏好";Layout.fillWidth:true;contents:[
      Txt{text:"目标环境"},Choice{model:["Windows x64","边缘运行环境"];Layout.fillWidth:true},Txt{text:"工作模式"},Field{value:"离线设计 · 不接现场";Layout.fillWidth:true},
      RowLayout{Item{Layout.fillWidth:true}Btn{text:"应用设置";primary:true;onClicked:saveMock()}}]}
   }
  }
 }
 Component{id:browserEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    Txt{text:"模型定义与实体实例";font.bold:true;font.pixelSize:18;Layout.fillWidth:true}
    Section{heading:"可复用模型定义";Layout.fillWidth:true;contents:[
      RowLayout{Image{source:projectKind==="tank"?"device-tank.svg":"device-pump-industrial.svg";fillMode:Image.PreserveAspectFit;Layout.preferredWidth:108;Layout.preferredHeight:64}ColumnLayout{Layout.fillWidth:true;Txt{text:projectKind==="tank"?"储罐模型":"离心泵模型";font.bold:true;Layout.fillWidth:true}Txt{text:"定义约束 · 版本示意 V1";color:win.muted;Layout.fillWidth:true}}Btn{text:"编辑定义";onClicked:go(7)}}]}
    Section{heading:"工程实例 · "+devices.length+" 个";Layout.fillWidth:true;contents:[
      Repeater{model:devices;ItemRow{Layout.fillWidth:true;caption:modelData.n;detail:modelData.id;onClicked:{selectObject(modelData.n,modelData.id);go(8)}}},
      Line{},Txt{text:"实例参数独立，定义与实例身份不同。";color:win.muted;Layout.fillWidth:true}]}
   }
  }
 }
 Component{id:pageEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"页面与导航"}Txt{text:"3 个页面";Layout.fillWidth:true}Btn{text:"模拟新建";onClicked:{modal.message="仅验证新建页面命令；本候选限定三种画面设计";modal.open()}}}
    GridLayout{columns:win.compact?1:2;Layout.fillWidth:true;rowSpacing:12;columnSpacing:12
      Repeater{model:[drawingTitle,"设备详情","告警与趋势"];Section{heading:modelData;Layout.fillWidth:true;contents:[
       Rectangle{Layout.fillWidth:true;Layout.preferredHeight:99;color:"#eef3f8";border.color:win.border;radius:3
        Rectangle{width:parent.width;height:16;color:"#346182"}
        Loader{anchors.fill:parent;anchors.topMargin:20;anchors.margins:6;sourceComponent:index===0?miniProcess:index===1?miniDetail:miniTrend}},
       RowLayout{Tag{caption:index===0?"启动页":"设计页"}Item{Layout.fillWidth:true}Btn{objectName:"openCanvas"+index;text:"打开画面";onClicked:{selectedRow=index;selectObject(modelData,"PAGE-0"+(index+1));openCanvasPage(index)}}}]}}
    }
    Txt{text:"三种页面设计示例 · 不保存实际画面";color:win.muted;Layout.fillWidth:true;font.pixelSize:11}
   }
  }
 }
 Component{id:miniProcess;RowLayout{spacing:4;Image{source:"device-tank.svg";Layout.fillWidth:true;Layout.fillHeight:true;fillMode:Image.PreserveAspectFit}Rectangle{Layout.preferredWidth:18;Layout.preferredHeight:3;color:"#7397ad"}Image{source:projectKind==="tank"?"device-tank.svg":"device-pump-industrial.svg";Layout.fillWidth:true;Layout.fillHeight:true;fillMode:Image.PreserveAspectFit}}}
 Component{id:miniDetail;RowLayout{spacing:7;Image{source:projectKind==="tank"?"device-tank.svg":"device-pump-industrial.svg";Layout.fillWidth:true;Layout.fillHeight:true;fillMode:Image.PreserveAspectFit}ColumnLayout{Layout.fillWidth:true;Repeater{model:3;Rectangle{Layout.fillWidth:true;Layout.preferredHeight:12;color:"white";border.color:"#afc4d4"}}}}}
 Component{id:miniTrend;Canvas{onPaint:{let c=getContext("2d");c.fillStyle="white";c.fillRect(0,0,width,height);c.strokeStyle="#b9cad8";for(let i=1;i<=3;i++){c.beginPath();c.moveTo(0,height*i/4);c.lineTo(width,height*i/4);c.stroke()}c.strokeStyle=win.accent;c.lineWidth=2;c.beginPath();for(let j=0;j<28;j++){let x=width*j/27,y=height*(.55+.23*Math.sin(j*.35));if(j===0)c.moveTo(x,y);else c.lineTo(x,y)}c.stroke()}}}
 Component{id:detailCanvas
  ScrollView{clip:true;ColumnLayout{width:content.width-32;x:16;spacing:12
   Section{heading:"设备详情 · "+selectedName;Layout.fillWidth:true;contents:[RowLayout{Layout.fillWidth:true;Image{source:projectKind==="tank"?"device-tank.svg":"device-pump-industrial.svg";Layout.fillWidth:true;Layout.preferredHeight:108;fillMode:Image.PreserveAspectFit}ColumnLayout{Layout.fillWidth:true;Txt{text:"设备标识："+selectedId;Layout.fillWidth:true}Txt{text:"状态：离线设计";Layout.fillWidth:true}Txt{text:"数据来源：模拟";Layout.fillWidth:true}Btn{text:"选择参数";onClicked:go(8)}}},Tag{caption:"不显示实际现场数据"}]}
   Section{heading:"设备参数";Layout.fillWidth:true;contents:[ItemRow{caption:projectKind==="tank"?"设计液位":"额定压力";detail:projectKind==="tank"?field(projectId+"/"+selectedId+"/parameter/0",selectedId==="T-102"?"2.15":"3.48")+" m":field(projectId+"/"+selectedId+"/parameter/0","0.75")+" MPa";Layout.fillWidth:true;onClicked:go(8)},ItemRow{caption:"关联点位";detail:"模拟";Layout.fillWidth:true;onClicked:go(13)}]}
  }}
 }
 Component{id:alarmCanvas
  ScrollView{clip:true;ColumnLayout{width:content.width-32;x:16;spacing:12
   Section{heading:"告警与趋势 · 仅设计示例";Layout.fillWidth:true;contents:[Loader{sourceComponent:miniTrend;Layout.fillWidth:true;Layout.fillHeight:true},Txt{text:"示意曲线 · 无实际历史数据";color:win.muted;Layout.fillWidth:true}]}
   Section{heading:"规则列表";Layout.fillWidth:true;contents:[ItemRow{Layout.fillWidth:true;caption:"储罐高液位";detail:"配置示意";onClicked:go(16)},ItemRow{Layout.fillWidth:true;caption:"历史趋势配置";detail:"示意";onClicked:go(17)}]}
  }}
 }
 Component{id:sourceEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"离线 / 未连接";tone:"#946b0c"}Txt{text:"SRC-01 · 数据连接定义";font.bold:true;Layout.fillWidth:true}}
    Section{heading:"连接配置";Layout.fillWidth:true;contents:[
      Txt{text:"连接名称"},Field{value:projectKind==="tank"?"储罐数据源":"泵房数据源";stateKey:projectId+"/source/name";editing:true;Layout.fillWidth:true},
      Txt{text:"协议 / 来源"},Choice{model:["本地模拟数据","MQTT 配置示意"];Layout.fillWidth:true},
      Txt{text:"连接地址"},Field{value:"未配置实际地址";stateKey:projectId+"/source/endpoint";editing:true;Layout.fillWidth:true}]}
    Section{heading:"连接与点位引用";Layout.fillWidth:true;contents:[
      RowLayout{Tag{caption:"未连接"}Txt{text:"无真实网络连接、无现场数据";Layout.fillWidth:true}},ItemRow{Layout.fillWidth:true;caption:"查看 Tag / 点位映射";detail:rows(13).length+" 项";onClicked:go(13)},RowLayout{Btn{text:"测试连接";enabled:false}Txt{text:"运行环境未连接";color:win.muted;Layout.fillWidth:true}Btn{text:"保存配置";primary:true;onClicked:saveMock()}}]}
   }
  }
 }
 Component{id:bindingEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"绑定配置"}Txt{text:"来源 → 目标属性";Layout.fillWidth:true}}
    Section{heading:"绑定关系";Layout.fillWidth:true;contents:[
      Repeater{model:rows(14);ItemRow{objectName:"bindingRow"+index;Layout.fillWidth:true;caption:modelData[1]+" → "+modelData[2];detail:modelData[3];picked:selectedRow===index;onClicked:{selectedRow=index;selectObject(modelData[1],modelData[0])}}}]}
    Section{heading:"当前映射详情";Layout.fillWidth:true;contents:[
      Txt{text:"来源 Tag"},Field{value:rows(14)[Math.min(rows(14).length-1,Math.max(0,selectedRow))][1];stateKey:projectId+"/"+selectedId+"/source";editing:true;Layout.fillWidth:true},
      Txt{text:"目标图元属性"},Field{value:rows(14)[Math.min(rows(14).length-1,Math.max(0,selectedRow))][2];stateKey:projectId+"/"+selectedId+"/target";editing:true;Layout.fillWidth:true},
      RowLayout{Tag{caption:"类型 / 质量：模拟"}Item{Layout.fillWidth:true}Btn{text:"定位画面";onClicked:go(10)}Btn{text:"应用设置";primary:true;onClicked:{if(selectedId===(projectKind==="tank"?"B-002":"B-003")&&!mappedTag(pendingTag))confirmMapping(pendingTag);else saveMock()}}}]}
   }
  }
 }
 Component{id:alarmEditor
  ScrollView{id:alarmScroll;objectName:"alarmScroll";function jumpToTrial(){alarmScroll.contentItem.contentY=Math.max(0,Math.min(alarmScroll.contentItem.contentHeight-alarmScroll.contentItem.height,trialSection.mapToItem(alarmScroll.contentItem.contentItem,0,0).y-8))}clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn;contentWidth:availableWidth
   ColumnLayout{width:Math.max(240,alarmScroll.availableWidth-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"离线设计 · 不产生实际告警";tone:"#946b0c"}Item{Layout.fillWidth:true}Btn{objectName:"alarmJumpTrial";text:"条件试算 ↓";onClicked:alarmScroll.jumpToTrial()}Tag{visible:!win.compact;caption:hasAlarmDraftEdits()?"有未确认修改":"配置未修改";tone:hasAlarmDraftEdits()?"#946b0c":"#647589"}}
    Section{heading:"告警规则";Layout.fillWidth:true;contents:[
     Repeater{model:rows(16);ItemRow{objectName:"alarmSelect"+index;Layout.fillWidth:true;caption:modelData[0]+" · "+modelData[1]+(win.compact?"":"  |  "+modelData[2]);detail:modelData[3];picked:selectedId===modelData[0];onClicked:{if(hasAlarmDraftEdits()){switchAlarm.targetId=modelData[0];switchAlarm.targetName=modelData[1];switchAlarm.targetRow=index;switchAlarm.open()}else{selectedRow=index;selectObject(modelData[1],modelData[0])}}}},
     Txt{text:"规则按工程与规则身份独立保留；离开本页保留未确认草稿，仅明确取消才放弃。";color:win.muted;Layout.fillWidth:true;font.pixelSize:11}]}
    GridLayout{columns:win.width>=1600?2:1;columnSpacing:12;rowSpacing:12;Layout.fillWidth:true
    Section{heading:"触发条件";Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;Layout.preferredWidth:win.width>=1600?680:400;contents:[
     Txt{text:"监测 Tag（来自当前工程点位）";font.bold:true},
     Choice{objectName:"alarmTagChoice";Layout.fillWidth:true;model:[alarmDraft.tag||"未选择"].concat(alarmTags().map(function(t){return t.id}).filter(function(t){return t!==alarmDraft.tag}));currentIndex:0;onActivated:editAlarm("tag",model[currentIndex])},
     RowLayout{Layout.fillWidth:true;Tag{caption:alarmTagInfo(alarmDraft.tag)?"引用存在 · "+alarmTagInfo(alarmDraft.tag).type+(alarmTagInfo(alarmDraft.tag).unit?" / "+alarmTagInfo(alarmDraft.tag).unit:""):"引用缺失 · "+(alarmDraft.tag||"未选择");tone:alarmTagInfo(alarmDraft.tag)?"#32764e":"#ad4f31"}Item{Layout.fillWidth:true}Btn{objectName:"alarmLocateTag";text:alarmTagInfo(alarmDraft.tag)?"查看点位":"定位缺失引用";onClicked:{go(13);let i=rows(13).findIndex(function(r){return r[0]===alarmDraft.tag});if(i>=0){selectedRow=i;selectObject(rows(13)[i][1],rows(13)[i][0])}else {selectedRow=-1;selectObject("未找到引用","—");notify("当前点位表无 "+alarmDraft.tag+"；请补齐来源后选择")}}}},
     GridLayout{columns:win.compact?1:2;Layout.fillWidth:true;columnSpacing:12;rowSpacing:8
      ColumnLayout{Layout.fillWidth:true;Txt{text:"比较方式"}Choice{objectName:"alarmOperator";Layout.fillWidth:true;model:(alarmTagInfo(alarmDraft.tag)&&alarmTagInfo(alarmDraft.tag).type==="Bool"||alarmDraft.tag==="P-101.Fault")?["=","!="]:[">",">=","<","<=","=","!="];currentIndex:Math.max(0,model.indexOf(alarmDraft.op));onActivated:editAlarm("op",model[currentIndex])}}
      ColumnLayout{Layout.fillWidth:true;Txt{text:(alarmTagInfo(alarmDraft.tag)&&alarmTagInfo(alarmDraft.tag).type==="Bool"||alarmDraft.tag==="P-101.Fault")?"布尔条件":"阈值"+(alarmTagInfo(alarmDraft.tag)&&alarmTagInfo(alarmDraft.tag).unit?"（"+alarmTagInfo(alarmDraft.tag).unit+"）":"")}Choice{objectName:"alarmBoolLimit";visible:(alarmTagInfo(alarmDraft.tag)&&alarmTagInfo(alarmDraft.tag).type==="Bool")||alarmDraft.tag==="P-101.Fault";Layout.fillWidth:true;model:["true","false"];currentIndex:alarmDraft.limit==="false"?1:0;onActivated:editAlarm("limit",model[currentIndex])}TextField{objectName:"alarmLimit";visible:!(alarmTagInfo(alarmDraft.tag)&&alarmTagInfo(alarmDraft.tag).type==="Bool"||alarmDraft.tag==="P-101.Fault");Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:"white";radius:3;border.color:parent.activeFocus?win.accent:win.border}font.family:"Noto Sans CJK SC";font.pixelSize:13;text:alarmDraft.limit||"";onTextEdited:editAlarm("limit",text)}}
      ColumnLayout{Layout.fillWidth:true;Txt{text:"告警级别"}Choice{objectName:"alarmSeverity";Layout.fillWidth:true;model:["提示","警告","严重"];currentIndex:Math.max(0,model.indexOf(alarmDraft.severity));onActivated:editAlarm("severity",model[currentIndex])}}
      ColumnLayout{Layout.fillWidth:true;Txt{text:"确认方式"}Choice{objectName:"alarmAck";Layout.fillWidth:true;model:["人工确认","自动确认（设计）"];currentIndex:Math.max(0,model.indexOf(alarmDraft.ack));onActivated:editAlarm("ack",model[currentIndex])}}
     },
     Text{visible:!ruleIntentMatches(selectedId,alarmDraft);text:selectedId==="AL-002"?"替代条件仅用于试算。P-101.Fault 尚缺失，不能确认排水泵故障规则。":"替代条件仅用于试算。储罐高液位规则要求储罐液位 Tag 与高限比较方式，当前不能确认。";font.family:"Noto Sans CJK SC";font.pixelSize:13;color:"#ad4f31";wrapMode:Text.Wrap;Layout.fillWidth:true},Txt{text:"恢复条件";font.bold:true},Choice{objectName:"alarmRecovery";Layout.fillWidth:true;model:["条件解除","条件解除并人工确认"];currentIndex:Math.max(0,model.indexOf(alarmDraft.recovery));onActivated:editAlarm("recovery",model[currentIndex])},
     RowLayout{Layout.fillWidth:true;Item{Layout.fillWidth:true}Btn{objectName:"alarmCancel";text:"取消修改";enabled:hasAlarmDraftEdits();onClicked:cancelAlarmDraft()}Btn{objectName:"alarmApply";text:"确认配置";primary:true;enabled:hasAlarmDraftEdits()&&alarmConfirmable();onClicked:applyAlarm()}}]}
    Section{id:trialSection;heading:"条件试算";Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;Layout.preferredWidth:win.width>=1600?420:400;contents:[
     Txt{text:alarmCondition(alarmDraft);font.bold:true;Layout.fillWidth:true},Text{text:"用设计态输入验证条件表达式。不连接运行环境、不发出告警或动作。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true},
     RowLayout{Layout.fillWidth:true;Txt{text:"输入质量"}Choice{objectName:"alarmQuality";Layout.fillWidth:true;model:["已知","未知"];currentIndex:alarmTrialKnown?0:1;onActivated:{alarmTrialKnown=currentIndex===0;alarmTrialResult="未试算"}}},
     RowLayout{Layout.fillWidth:true;Txt{text:"输入值"}TextField{objectName:"alarmTrialInput";Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:parent.enabled?"white":"#f1f3f6";radius:3;border.color:parent.activeFocus?win.accent:win.border}enabled:alarmTrialKnown;font.family:"Noto Sans CJK SC";font.pixelSize:13;text:alarmTrialInput;onTextEdited:{alarmTrialInput=text;alarmTrialResult="未试算"}}Btn{objectName:"alarmTry";text:"试算";primary:true;onClicked:tryAlarm()}},
     Rectangle{Layout.fillWidth:true;Layout.preferredHeight:56;radius:4;color:alarmTrialResult.indexOf("阻断")===0?"#fff1eb":alarmTrialResult.indexOf("满足")===0?"#fff7df":"#f1f5f9";border.color:win.border;Column{anchors.fill:parent;anchors.margins:8;spacing:2;Txt{text:"设计态试算结果";color:win.muted;font.pixelSize:11}Txt{objectName:"alarmResult";text:alarmTrialResult;font.bold:true}}}
    ]}
   }
   }
   Dialog{id:switchAlarm;objectName:"alarmSwitchDialog";modal:true;anchors.centerIn:parent;width:Math.min(380,win.width-30);title:"切换告警规则";property string targetId:"";property string targetName:"";property int targetRow:0;standardButtons:Dialog.Ok|Dialog.Cancel;Component.onCompleted:{standardButton(Dialog.Ok).text="放弃并切换";standardButton(Dialog.Ok).objectName="alarmSwitchConfirm";standardButton(Dialog.Cancel).text="继续编辑";standardButton(Dialog.Cancel).objectName="alarmSwitchCancel"} contentItem:Txt{text:"当前规则有未确认修改。放弃修改并切换？";wrapMode:Text.Wrap} onAccepted:{cancelAlarmDraft();selectedRow=targetRow;selectObject(targetName,targetId)}}
  }
 }
 Component{id:diagnosticEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    Section{heading:"连接状态 · 当前离线";Layout.fillWidth:true;contents:[RowLayout{Tag{caption:"未接现场";tone:"#946b0c"}Tag{caption:"只读设计"}},Txt{text:"运行环境未连接，无实时数据。";color:win.muted;Layout.fillWidth:true},Btn{text:"实际刷新";enabled:false}]}
    Section{heading:"工程对象质量";Layout.fillWidth:true;contents:[
      Repeater{model:devices;ItemRow{Layout.fillWidth:true;caption:modelData.n;detail:"离线 / 未知质量";onClicked:selectObject(modelData.n,modelData.id)}},Line{},Btn{text:"定位画面";onClicked:go(10)}]}
    Section{heading:"差异与事件";Layout.fillWidth:true;contents:[Txt{text:"暂无实际在线差异；当前为离线界面。";color:win.muted;Layout.fillWidth:true}]}
   }
  }
 }
 Component{id:targetEditor
  ScrollView{id:targetScroll;objectName:"targetScroll";clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn;contentWidth:availableWidth
   ColumnLayout{width:Math.max(240,targetScroll.availableWidth-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"设计态 · 未连接运行环境";tone:"#946b0c"}Item{Layout.fillWidth:true}Btn{text:"发布预检";objectName:"targetToPublish";primary:true;onClicked:go(22)}}
    Section{heading:"当前工程与部署目标";Layout.fillWidth:true;contents:[
     Txt{text:currentProject+" · "+projectId;font.bold:true;Layout.fillWidth:true},
     Repeater{model:deployRows();ItemRow{objectName:"targetSelect"+index;caption:modelData[0]+" · "+modelData[1];detail:modelData[3];Layout.fillWidth:true;picked:deployId===modelData[0];onClicked:pickDeploy(modelData[0])}},
     Text{text:"目标选择仅限当前工程。两个目标的未确认草稿分别保留，明确取消才放弃。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true}]}
    GridLayout{columns:win.width>=1600?2:1;Layout.fillWidth:true;columnSpacing:12;rowSpacing:12
     Section{heading:"目标配置 · "+deployId;Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;contents:[
      RowLayout{Layout.fillWidth:true;Tag{caption:deployName(deployId)}Item{Layout.fillWidth:true}Tag{caption:targetDirty?"未确认草稿":deployStatus(deployId);tone:targetDirty?"#946b0c":"#647589"}},
      Txt{text:"目标名称（设计）"},TextField{objectName:"targetLabel";Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:"white";radius:3;border.color:parent.activeFocus?win.accent:win.border} placeholderText:"输入设计名称";text:targetDraft.label;font.family:"Noto Sans CJK SC";onTextEdited:editDeploy("target","label",text)},
      Txt{text:"计划运行版本（可选文本）"},TextField{objectName:"targetVersion";Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:"white";radius:3;border.color:parent.activeFocus?win.accent:win.border} placeholderText:"未填写计划版本";text:targetDraft.version;font.family:"Noto Sans CJK SC";onTextEdited:editDeploy("target","version",text)},
      Text{text:"实际 Huayan Runtime 版本待核；未发现、探测或连接任何设备。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true},
      RowLayout{Layout.fillWidth:true;Item{Layout.fillWidth:true}Btn{objectName:"targetCancel";text:"取消修改";enabled:targetDirty;onClicked:cancelDeploy("target")}Btn{objectName:"targetConfirm";text:"确认配置";primary:true;enabled:targetDraft.label.trim().length>0&&(!deployConfig(deployId).confirmed||targetDirty);onClicked:confirmDeploy("target")}}]}
     Section{heading:"依赖与后续准备";Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;contents:[
      ItemRow{caption:"运行环境";detail:"版本待核";Layout.fillWidth:true},ItemRow{caption:"工程数据依赖";detail:issueCount+" 个示意问题";Layout.fillWidth:true;onClicked:go(18)},
      ItemRow{caption:"点位映射";detail:"设计态";Layout.fillWidth:true;onClicked:go(13)},ItemRow{caption:"输出位置与签名";detail:releaseDraft.output?"已填写文本 · 未访问":"未填写";Layout.fillWidth:true;onClicked:go(22)},
      Text{text:"本页仅设计配置。配置确认不代表部署、兼容或运行验证成功。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true}
     ]}
    }
   }
  }
 }

 Component{id:modelEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"模型定义 · 设计示意"}Txt{text:page===7?(projectKind==="tank"?"储罐 / V1":"离心泵 / V1"):selectedId+" / 独立参数";font.bold:true;Layout.fillWidth:true}Btn{text:"返回浏览";onClicked:go(6)}}
    Section{heading:page===7?"定义与结构":"实例身份与参数覆盖";Layout.fillWidth:true;contents:[
      RowLayout{Layout.fillWidth:true;ColumnLayout{Layout.fillWidth:true;Txt{text:"名称"}Field{value:page===7?(projectKind==="tank"?"储罐模型":"离心泵模型"):selectedName;stateKey:projectId+"/"+selectedId+"/name";editing:true;Layout.fillWidth:true}}ColumnLayout{Layout.fillWidth:true;Txt{text:"标识"}Field{value:selectedId;Layout.fillWidth:true}}},Txt{text:"来源：工业设备模板（模拟）  ·  离线版本 V1";color:win.muted;Layout.fillWidth:true},Item{Layout.fillHeight:true}]}
    Section{heading:page===7?"成员与参数约束":"独立参数";Layout.fillWidth:true;contents:[
      Repeater{model:page===7?(projectKind==="tank"?[["Level","Float / m","0–5"],["HighLevel","Float / m","0–5"]]:[["Running","Bool","只读"],["Pressure","Float / MPa","0–2"],["RatedPressure","Float / MPa","0–2"]]):(projectKind==="tank"?[["液位",selectedId==="T-102"?"2.15":"3.48","m"],["高液位阈值","4.50","m"],["设备编号",selectedId,"唯一"]]:[["额定压力","0.75","MPa"],["额定流量","280","m³/h"],["设备编号",selectedId,"唯一"]]);RowLayout{Layout.fillWidth:true;Txt{text:modelData[0];Layout.preferredWidth:win.compact?112:166;Layout.minimumWidth:80}Field{objectName:"parameter"+index;value:modelData[1];stateKey:projectId+"/"+selectedId+"/parameter/"+index;editing:page===8;Layout.preferredWidth:win.compact?100:204;Layout.minimumWidth:80;Layout.maximumWidth:240}Txt{text:modelData[2];Layout.preferredWidth:72;color:win.muted}Item{Layout.fillWidth:true}}},
      Line{},RowLayout{Item{Layout.fillWidth:true}Btn{text:page===7?"新增成员":"更新参数";primary:true;onClicked:{modal.message="当前界面仅保存设计输入，不修改实际模型";modal.open()}}},Item{Layout.fillHeight:true}]}
    Section{heading:"关联工程对象";Layout.fillWidth:true;contents:[ItemRow{caption:selectedId+" → Tag / 点位映射";Layout.fillWidth:true;onClicked:go(13)},ItemRow{caption:selectedId+" → "+drawingTitle+"画面";Layout.fillWidth:true;onClicked:go(10)}]}
   }
  }
 }
 Component{id:logicEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:"程序逻辑"}Txt{text:projectKind==="tank"?"ACT-001  高液位提示":"ACT-001  泵启动请求";font.bold:true;Layout.fillWidth:true}}
    Section{heading:"条件 → 确认 → 动作";Layout.fillWidth:true;contents:[
      GridLayout{columns:win.compact?1:3;Layout.fillWidth:true;Layout.fillHeight:true;rowSpacing:6;columnSpacing:10
       Repeater{model:[["01 条件",logicCondition],["02 确认","人工确认"],["03 动作",projectKind==="tank"?"高液位提示":"启动请求"]];Btn{objectName:"logicNode"+index;Layout.fillWidth:true;Layout.fillHeight:true;Layout.minimumHeight:64;implicitHeight:78;chosen:logicStage===index;text:modelData[0]+" · "+modelData[1];contentItem:Column{spacing:4;Txt{text:modelData[0];font.bold:true;anchors.horizontalCenter:parent.horizontalCenter}Txt{objectName:"logicNodeValue"+index;text:modelData[1];color:win.muted;anchors.horizontalCenter:parent.horizontalCenter}}onClicked:logicStage=index;Keys.onReturnPressed:logicStage=index}}
      },
      RowLayout{Layout.fillWidth:true;Tag{caption:"条件不满足";tone:"#946b0c"}Txt{text:"→ 结束并显示原因，不执行动作";Layout.fillWidth:true;color:win.muted}}
    ]}
    Section{heading:"条件与失效处理";Layout.fillWidth:true;contents:[
      Txt{text:"触发对象"},Field{value:"T-101.Level";stateKey:projectId+"/logic/source";Layout.fillWidth:true;editing:true},Txt{text:"条件"},Field{objectName:"logicConditionField";normalizeAscii:true;value:projectKind==="tank"?"Level > 4.5 m":"Level > 2.0 m";stateKey:projectId+"/logic/condition";Layout.fillWidth:true;editing:true},RowLayout{Tag{caption:"仅模拟"}Item{Layout.fillWidth:true}Btn{text:"试算条件";primary:true;onClicked:{modal.message="条件试算示意：不向设备发送指令";modal.open()}}},Item{Layout.fillHeight:true}]}
   }
  }
 }
 Component{id:issueEditor
  ScrollView{clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
   ColumnLayout{width:Math.max(240,content.width-32);x:16;spacing:12
    RowLayout{Tag{caption:rows(18).filter(function(r){return r[3]==="警告"}).length+" 警告";tone:"#946b0c"}Tag{caption:rows(18).filter(function(r){return r[3]==="提示"}).length+" 提示"}Txt{text:"工程校验结果（模拟）";Layout.fillWidth:true}}
    Section{heading:"问题列表 · 对象级定位";Layout.fillWidth:true;contents:[
      Repeater{model:rows(18);ItemRow{objectName:"issueRow"+index;Layout.fillWidth:true;caption:modelData[1];detail:modelData[3];picked:selectedRow===index;onClicked:{selectedRow=index;selectObject(modelData[1],modelData[0])}}},Line{},Txt{text:"选中问题后可定位到实际编辑界面（仅设计模拟）";color:win.muted;Layout.fillWidth:true},Btn{text:"定位所选对象";enabled:issueCount>0&&selectedId!=="—";primary:true;onClicked:locateIssue()},Item{Layout.fillHeight:true}]}
    Section{heading:"修复建议";Layout.fillWidth:true;contents:[Text{text:issueCount===0?"当前没有剩余示意问题；未进行实际工程校验。":selectedId==="ISS-002"?"检查动作参数与互锁条件；低风险模拟不发送设备指令。":"先选择数据来源与 Tag，再确认画面属性的映射关系。";font.family:"Noto Sans CJK SC";font.pixelSize:13;color:win.muted;wrapMode:Text.Wrap;Layout.fillWidth:true},Btn{text:"模拟复核";onClicked:{modal.message="模拟复核，不生成真实校验结论";modal.open()}},Item{Layout.fillHeight:true}]}
   }
  }
 }
 Component{id:releaseEditor
  ScrollView{id:releaseScroll;objectName:"releaseScroll";function jumpToChecklist(){let f=releaseScroll.contentItem;f.contentY=Math.max(0,Math.min(f.contentHeight-f.height,checklist.mapToItem(f.contentItem,0,0).y-8))}clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn;contentWidth:availableWidth
   ColumnLayout{width:Math.max(240,releaseScroll.availableWidth-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"仅发布准备 · 未实际构建";tone:"#946b0c"}Item{Layout.fillWidth:true}Btn{objectName:"publishJump";text:"前置检查 ↓";visible:win.width<1600;onClicked:releaseScroll.jumpToChecklist()}Btn{objectName:"publishToTarget";text:"目标配置";onClicked:go(21)}}
    Section{heading:"交付上下文";Layout.fillWidth:true;contents:[
      RowLayout{Layout.fillWidth:true;Txt{text:currentProject+" · "+projectId;Layout.fillWidth:true;font.bold:true}Tag{caption:deployId}},
      Txt{text:deployName(deployId)+" · "+(targetDraft.label||"未配置名称");font.pixelSize:16;font.bold:true;Layout.fillWidth:true},Txt{text:"计划运行版本："+(targetDraft.version||"未填写")+" / 实际版本待核";color:win.muted;Layout.fillWidth:true},
      RowLayout{Layout.fillWidth:true;Tag{caption:targetDirty?"目标有未确认草稿":deployStatus(deployId);tone:"#946b0c"}Item{Layout.fillWidth:true}Tag{caption:releaseDirty?"准备草稿未确认":publishConfig(deployId).confirmed?"准备配置已确认":"准备配置未确认";tone:"#647589"}}]}
    GridLayout{columns:win.width>=1600?2:1;Layout.fillWidth:true;columnSpacing:12;rowSpacing:12
     Section{heading:"发布准备 · 设计态";Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;contents:[
      Txt{text:"设计修订（不是真实版本号）"},TextField{objectName:"publishRevision";Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:"white";radius:3;border.color:parent.activeFocus?win.accent:win.border} placeholderText:"例如 UX-R01";text:releaseDraft.revision;font.family:"Noto Sans CJK SC";onTextEdited:editDeploy("publish","revision",text)},
      Txt{text:"拟定输出位置（仅文本）"},TextField{objectName:"publishOutput";Layout.fillWidth:true;implicitHeight:32;background:Rectangle{color:"white";radius:3;border.color:parent.activeFocus?win.accent:win.border} placeholderText:"未填写 · 不访问文件系统";text:releaseDraft.output;font.family:"Noto Sans CJK SC";onTextEdited:editDeploy("publish","output",text)},
      Text{text:"只记录未来交付位置的设计文本，不验证路径、不创建目录、不写任何文件。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true},
      Txt{text:"拟定签名方案"},Choice{objectName:"publishScheme";Layout.fillWidth:true;model:["未选择","组织签名服务（拟）","离线签名（拟）"];currentIndex:Math.max(0,model.indexOf(releaseDraft.scheme));onActivated:editDeploy("publish","scheme",model[currentIndex])},
      Tag{caption:"凭证未获 · 不读取、不生成密钥";tone:"#946b0c"},
      RowLayout{Layout.fillWidth:true;Item{Layout.fillWidth:true}Btn{objectName:"publishCancel";text:"取消修改";enabled:releaseDirty;onClicked:cancelDeploy("publish")}Btn{objectName:"publishConfirm";text:"确认准备";primary:true;enabled:releaseDirty&&releaseDraft.revision.trim().length>0;onClicked:confirmDeploy("publish")}}]}
     Section{id:checklist;heading:"前置条件 · 仅示意";Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;contents:[
      ItemRow{objectName:"publishIssueLink";caption:"工程应处理问题";detail:issueCount+" 个示意";Layout.fillWidth:true;onClicked:go(18)},
      ItemRow{objectName:"publishTagLink";caption:"检查点位引用";detail:"设计表";Layout.fillWidth:true;onClicked:go(13)},
      ItemRow{caption:"目标配置";detail:targetDirty?"未确认草稿":deployStatus(deployId);Layout.fillWidth:true;onClicked:go(21)},
      ItemRow{caption:"输出位置";detail:releaseDraft.output?"文本已填写 / 未访问":"未填写";Layout.fillWidth:true},
      ItemRow{caption:"签名凭证";detail:"未获";Layout.fillWidth:true},
      RowLayout{Layout.fillWidth:true;Btn{objectName:"runPreflight";text:"设计态预检";primary:true;onClicked:runDesignPreflight()}Item{Layout.fillWidth:true}Btn{objectName:"realBuildDisabled";text:"实际构建";enabled:false}},
      Text{text:"实际构建不可用：无已核验运行版本、实际校验、签名凭证及输出路径资格。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:"#ad4f31";Layout.fillWidth:true},
      Rectangle{Layout.fillWidth:true;Layout.preferredHeight:64;color:"#fff7df";border.color:win.border;radius:4;Text{objectName:"preflightResult";anchors.fill:parent;anchors.margins:8;text:preflightKey===designPreflightKey()?preflightResult:"未执行设计态预检";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.ink;verticalAlignment:Text.AlignVCenter}},
      Repeater{model:preflightKey===designPreflightKey()?publishPreflight():[];Text{text:"• "+modelData;font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true}}
     ]}
    }
    Section{objectName:"actualEvidenceSection";heading:"实际交付证据";Layout.fillWidth:true;contents:[
      GridLayout{columns:win.compact?2:3;Layout.fillWidth:true;rowSpacing:8;columnSpacing:12;Repeater{model:["实际校验：未执行","制品：未生成","签名：未执行","SHA256：无","部署：未执行","发行：未执行"];Tag{caption:modelData;tone:"#647589"}}},
      Txt{text:"预检仅检查设计态占位状态，不能证明工程或发布就绪。";color:win.muted;Layout.fillWidth:true}]}
   }
  }
 }
 Component{id:trendEditor
  ScrollView{id:trendScroll;objectName:"historyScroll";function ensureControlVisible(item){let f=contentItem,y=item.mapToItem(f.contentItem,0,0).y;if(y<f.contentY)f.contentY=y;else if(y+item.height>f.contentY+f.height-5)f.contentY=Math.min(f.contentHeight-f.height,y+item.height-f.height+5)}clip:true;ScrollBar.vertical.policy:ScrollBar.AlwaysOn;contentWidth:availableWidth
   ColumnLayout{width:Math.max(240,trendScroll.availableWidth-32);x:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:win.compact?"合成示意 · 非历史":"固定合成示意序列 · 非真实历史";tone:"#946b0c"}Item{Layout.fillWidth:true}Btn{objectName:"historyJumpChart";text:"趋势 ↓";visible:win.width<1600;onClicked:{let f=trendScroll.contentItem;f.contentY=Math.max(0,Math.min(f.contentHeight-f.height,trendSection.mapToItem(f.contentItem,0,0).y-8))}}Btn{objectName:"historyJumpConfig";text:"采样策略 ↓";visible:win.width<1600;onClicked:{let f=trendScroll.contentItem;f.contentY=Math.max(0,Math.min(f.contentHeight-f.height,historySettings.mapToItem(f.contentItem,0,0).y-8))}}}
    Section{heading:"历史策略";Layout.fillWidth:true;contents:[
      Repeater{model:historyRows();ItemRow{objectName:"historySelect"+index;caption:modelData[0]+" · "+modelData[1];detail:modelData[3];Layout.fillWidth:true;picked:historyId===modelData[0];onClicked:historySelect(modelData[0])}},
      Txt{text:"当前工程："+currentProject+" · "+projectId;Layout.fillWidth:true;color:win.muted;font.pixelSize:11}
    ]}
    GridLayout{columns:win.width>=1600?2:1;Layout.fillWidth:true;columnSpacing:12;rowSpacing:12
     Section{id:trendSection;heading:historySpec(historyId).title+" · "+historySpec(historyId).tag;Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;Layout.preferredWidth:win.width>=1600?800:420;contents:[
      RowLayout{Layout.fillWidth:true;Txt{text:"时间范围";color:win.muted}Repeater{model:["近1小时","近6小时","近24小时"];Btn{objectName:"trendRange"+index;text:modelData;chosen:historyRange===index;onClicked:historyRangeChange(index)}}Item{Layout.fillWidth:true}},
      RowLayout{Layout.fillWidth:true;Rectangle{width:22;height:3;color:"#2468d9"}Txt{text:historySpec(historyId).tag+" ("+historySpec(historyId).unit+")";color:win.ink}Item{Layout.fillWidth:true}Tag{caption:"缺失：曲线断点";tone:"#647589"}},
      Canvas{id:historyChart;objectName:"historyChart";Layout.fillWidth:true;implicitHeight:win.compact?142:win.height<800?220:340;Layout.preferredHeight:implicitHeight;activeFocusOnTab:true
       property int leftPad:historySpec(historyId).unit==="MPa"?54:40
       property int rightPad:18
       property string snapshot:historyKey+"/"+historyRange+"/"+historyIndex
       onSnapshotChanged:requestPaint();onWidthChanged:requestPaint();onHeightChanged:requestPaint()
       Keys.onLeftPressed:historyPick(historyIndex-1);Keys.onRightPressed:historyPick(historyIndex+1)
       MouseArea{anchors.fill:parent;onClicked:function(mouse){historyChart.forceActiveFocus();let t=(mouse.x-historyChart.leftPad)/(historyChart.width-historyChart.leftPad-historyChart.rightPad);historyPick(Math.round(historyStart+t*(96-historyStart)))}}
       onPaint:{let c=getContext("2d");c.clearRect(0,0,width,height);let l=leftPad,r=rightPad,t=18,b=32,gw=width-l-r,gh=height-t-b,spec=historySpec(historyId),max=spec.axisMax;c.font="11px sans-serif";c.fillStyle="#647589";c.strokeStyle="#dce3eb";c.lineWidth=1
        for(let i=0;i<=5;i++){let y=t+gh*i/5;c.beginPath();c.moveTo(l,y);c.lineTo(width-r,y);c.stroke();c.fillText((max*(5-i)/5).toFixed(spec.unit==="MPa"?2:0),4,y+4)}
        c.fillText(spec.unit,4,10);for(let j=0;j<=4;j++){let idx=Math.round(historyStart+(96-historyStart)*j/4),x=l+gw*(idx-historyStart)/(96-historyStart);c.strokeStyle="#e5eaf0";c.beginPath();c.moveTo(x,t);c.lineTo(x,t+gh);c.stroke();c.fillStyle="#647589";c.fillText(historyTime(idx),Math.max(0,Math.min(width-66,x-29)),height-10)}
        c.strokeStyle="#2468d9";c.lineWidth=2.2;c.beginPath();let active=false;
        for(let k=historyStart;k<=96;k++){let p=historySample(historyId,k),x=l+gw*(k-historyStart)/(96-historyStart);if(p.value===null){active=false;continue}let y=t+gh*(1-p.value/max);if(!active)c.moveTo(x,y);else c.lineTo(x,y);active=true}c.stroke()
        let sx=l+gw*(historyIndex-historyStart)/(96-historyStart);c.strokeStyle="#426d9e";c.lineWidth=1;c.setLineDash([4,3]);c.beginPath();c.moveTo(sx,t);c.lineTo(sx,t+gh);c.stroke();c.setLineDash([]);let p=historyPoint;if(p.value!==null){let sy=t+gh*(1-p.value/max);c.fillStyle="#2468d9";c.beginPath();c.arc(sx,sy,4,0,Math.PI*2);c.fill()}else{c.fillStyle="#a96d27";c.fillText("×",Math.max(l,sx-4),t+12)}
        if(historyChart.activeFocus){c.strokeStyle=win.accent;c.strokeRect(.5,.5,width-1,height-1)}
       }
      },
      Rectangle{Layout.fillWidth:true;Layout.preferredHeight:win.compact?48:60;radius:4;color:"#f4f7fb";border.color:win.border;RowLayout{anchors.fill:parent;anchors.margins:win.compact?6:10;ColumnLayout{Layout.fillWidth:true;Txt{text:"所选示意时刻 · "+historyPoint.time;color:win.muted;font.pixelSize:11}Txt{objectName:"historySelectedValue";text:historyText(historyPoint);font.bold:true;font.pixelSize:17}}Tag{objectName:"historyQuality";caption:historyPoint.quality;tone:historyPoint.value===null?"#946b0c":"#647589"}}},
      Text{text:"点击曲线时刻，或聚焦图表后按左右方向键。D0/D1为示意日期；同一序列每15分钟一个示意样本，范围仅截取，不改变样本及质量。缺失样本不绘制为0。";font.family:"Noto Sans CJK SC";font.pixelSize:12;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true}
     ]}
     Section{id:historySettings;heading:"采样与保留策略 · "+historyId;Layout.fillWidth:true;Layout.alignment:Qt.AlignTop;Layout.preferredWidth:win.width>=1600?350:420;contents:[
      RowLayout{Layout.fillWidth:true;Tag{caption:historyDirty?"未确认草稿":historyConfig(historyId).confirmed?"已确认（设计）":"待确认（设计）";tone:historyDirty?"#946b0c":"#647589"}Item{Layout.fillWidth:true}},
      Txt{text:"监测 Tag";font.bold:true},Field{value:historySpec(historyId).tag;Layout.fillWidth:true},Txt{text:"工程映射："+(historyTagRow()?historyTagRow()[3]:"引用缺失");color:win.muted;Layout.fillWidth:true},
      Btn{objectName:"historyLocateTag";text:"定位点位映射";enabled:historyTagRow()!==null;Layout.fillWidth:true;onClicked:locateHistoryTag()},
      Txt{text:"计划采样周期"},Choice{objectName:"samplePeriod";model:["1 s","5 s","10 s"];Layout.fillWidth:true;currentIndex:historyDraft.period;onActivated:historyEdit("period",currentIndex)},
      Txt{text:"计划保留期限"},Choice{objectName:"sampleRetention";model:["7 d","30 d"];Layout.fillWidth:true;currentIndex:historyDraft.retention;onActivated:historyEdit("retention",currentIndex)},
      RowLayout{Layout.fillWidth:true;Item{Layout.fillWidth:true}Btn{id:historyCancelButton;objectName:"historyCancel";text:"取消修改";enabled:historyDirty;onClicked:historyCancel();onActiveFocusChanged:if(activeFocus)trendScroll.ensureControlVisible(historyCancelButton)}Btn{id:historyConfirmButton;objectName:"historyConfirm";text:"确认策略";primary:true;enabled:historyDirty||!historyConfig(historyId).confirmed;onClicked:historyConfirm();onActiveFocusChanged:if(activeFocus)trendScroll.ensureControlVisible(historyConfirmButton)}},
      Text{text:"计划策略仅保存当前会话设计配置。它不改变固定示意样本的时间间隔，也不会启动实际采集、保留、历史查询或导出。";font.family:"Noto Sans CJK SC";font.pixelSize:13;wrapMode:Text.Wrap;color:win.muted;Layout.fillWidth:true}
     ]}
    }
   }
  }
 }
 Component{id:simulationEditor
  ScrollView{clip:true;ColumnLayout{width:content.width-32;x:16;spacing:12
   RowLayout{Tag{caption:"隔离模拟 · 无设备连接";tone:"#946b0c"}Item{Layout.fillWidth:true}Tag{caption:simState;tone:simRunning?"#2468d9":"#647589"}}
   Section{heading:"模拟输入与控制";Layout.fillWidth:true;contents:[
    Txt{text:"输入：设计液位"},Field{value:"3.48";stateKey:projectId+"/sim/input";editing:!simRunning;Layout.fillWidth:true},
    Txt{text:"仅投影输入到示意结果，不执行任何设备命令。";color:win.muted;Layout.fillWidth:true},
    RowLayout{Btn{objectName:"startSim";text:"开始模拟";enabled:!simRunning;primary:true;onClicked:{simRunning=true;simState="模拟中"}}Btn{objectName:"stopSim";text:"停止模拟";enabled:simRunning;onClicked:{simRunning=false;simState="已停止"}}}]}
   Section{heading:"模拟输出与状态";Layout.fillWidth:true;contents:[
    RowLayout{Tag{caption:simState}Txt{text:simRunning?field(projectId+"/sim/input","3.48")+" m · 模拟投影":"无运行中输出";font.bold:true;Layout.fillWidth:true}},
    ItemRow{Layout.fillWidth:true;caption:"查看画面预览";detail:"设计候选";onClicked:openCanvasPage(0)},Txt{text:"未连接运行环境，无实际运行结果。";color:win.muted;Layout.fillWidth:true}]}
  }}
 }
 Component{id:table
  Rectangle{id:dataTable; color:"#f4f6f9"
   function simulateTableError(){pendingAction="error";modal.message="模拟页面加载失败，保留当前工程数据？";modal.open()}
   function clearTableSelection(){selectedRow=-1;selectedName="未选择";selectedId="—"}
   Menu{id:tableMoreMenu;objectName:"tableMoreMenu";parent:tableMoreButton;width:230;padding:6;x:tableMoreButton.width-width;y:tableMoreButton.height;focus:true;background:Rectangle{color:"white";border.color:win.border;radius:6}
    MenuCmd{objectName:"compactTableError";text:"模拟错误";onTriggered:dataTable.simulateTableError()}
    MenuCmd{objectName:"compactTableClear";text:"清除选择";enabled:selectedId!=="—";onTriggered:dataTable.clearTableSelection()}
   }

   ColumnLayout{anchors.fill:parent;anchors.margins:16;spacing:12
    RowLayout{Layout.fillWidth:true;Tag{caption:"设计数据";tone:"#8e620b"}Txt{text:(stateMode==="normal"?rows(page).length:0)+" 项记录";color:win.muted}Item{Layout.fillWidth:true}Btn{objectName:"simulateError";text:"模拟错误";visible:!win.compact;onClicked:dataTable.simulateTableError()}Btn{objectName:"clearSelection";text:"清除选择";visible:!win.compact;enabled:selectedId!=="—";onClicked:dataTable.clearTableSelection()}Btn{id:tableMoreButton;objectName:"tableMore";text:"更多操作 ▾";visible:win.compact;Accessible.name:"点位表更多操作";onClicked:tableMoreMenu.open()}}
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
      ColumnLayout{Layout.fillWidth:true;Layout.fillHeight:true;visible:stateMode!=="normal";Item{Layout.fillHeight:true}Txt{text:stateMode==="error"?"模拟加载失败":"尚无配置记录";font.pixelSize:18;font.bold:true;Layout.alignment:Qt.AlignHCenter}Txt{text:stateMode==="error"?"保留现有工程，不写入任何数据":"当前为空态设计演示";color:win.muted;Layout.alignment:Qt.AlignHCenter}Btn{objectName:"restoreTableExample";text:"恢复示例";Layout.alignment:Qt.AlignHCenter;onClicked:stateMode="normal"}Item{Layout.fillHeight:true}}
      Item{Layout.fillHeight:true;visible:stateMode==="normal"}
     }}
    }
    Txt{text:"当前页面仅呈现界面状态，不执行实际 "+names[page]+" 业务。";color:win.muted;Layout.fillWidth:true;font.pixelSize:11}
   }
  }
 }
 Popup{id:inspectPopup;objectName:"compactInspector";modal:true;focus:true;closePolicy:Popup.CloseOnEscape|Popup.CloseOnPressOutside;anchors.centerIn:parent;width:Math.min(380,win.width-28);height:Math.min(420,win.height-48);padding:12;background:Rectangle{color:"white";border.color:win.border;radius:6}
  ColumnLayout{anchors.fill:parent;spacing:8
   RowLayout{Txt{text:"检查器 · "+selectedName;font.bold:true;font.pixelSize:15;Layout.fillWidth:true}Btn{text:"关闭";onClicked:inspectPopup.close()}}
   RowLayout{Layout.fillWidth:true;Repeater{model:contextTabs();Btn{text:modelData;chosen:inspectorTab===index;Layout.fillWidth:true;onClicked:inspectorTab=index}}}
   ScrollView{id:compactInspectorScroll;Layout.fillWidth:true;Layout.fillHeight:true;clip:true;contentWidth:availableWidth
    ColumnLayout{width:compactInspectorScroll.availableWidth;spacing:7
     Repeater{model:inspectorFields();RowLayout{Layout.fillWidth:true;Txt{text:modelData[0];Layout.preferredWidth:105;color:win.muted;wrapMode:Text.Wrap}Field{value:modelData[1];Layout.fillWidth:true}}}
     GridLayout{visible:page===10&&canvasSubpage===0&&inspectorTab===0;columns:2;Layout.fillWidth:true;Repeater{model:[["X",selectedPosition("x")],["Y",selectedPosition("y")]];ColumnLayout{Layout.fillWidth:true;Txt{text:modelData[0]}Field{value:modelData[1];Layout.fillWidth:true}}}}
    }
   }
   Btn{objectName:"compactTypedInspectorAction";text:inspectorActionLabel();visible:text!==""&&selectedId!=="—";Layout.fillWidth:true;onClicked:{inspectPopup.close();inspectorAction()}}
  }
 }
 Rectangle{visible:toast!=="";anchors.bottom:parent.bottom;anchors.bottomMargin:42;anchors.horizontalCenter:parent.horizontalCenter;width:Math.min(420,parent.width-24);height:44;color:"#263b53";radius:5
  Txt{anchors.fill:parent;anchors.margins:8;horizontalAlignment:Text.AlignHCenter;text:toast;color:"white"}
 }
}
