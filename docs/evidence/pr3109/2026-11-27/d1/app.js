/* D1 交互参考原型：统一七区工作台 / 对象级页签 / 空白与模板双路径 /
   画面工具箱与真实鼠标编辑 / 模型复用 / 数据与逻辑 / 校验与发布边界。
   本文件为 tmp/ 内设计验证件，所有数据均为原型数据，不是生产工程事实。 */
(() => {
'use strict';

const $app = document.getElementById('app');
const $overlay = document.getElementById('overlay');
const $toast = document.getElementById('toast');
const h = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let seq = 0;
const uid = p => `${p}-${++seq}`;
const escAct = s => h(s);

const WS = [
  {id:'project', name:'项目', glyph:'▣'},
  {id:'model', name:'模型', glyph:'◇'},
  {id:'canvas', name:'画面', glyph:'▧'},
  {id:'data', name:'数据', glyph:'≋'},
  {id:'logic', name:'逻辑', glyph:'⌘'},
  {id:'runtime', name:'运行配置', glyph:'◎'},
  {id:'release', name:'发布', glyph:'⇧'},
];

const ASSETS = {
  basic:[
    {id:'rect', name:'矩形', glyph:'▭', w:120,h:52},
    {id:'text', name:'文本', glyph:'T', w:104,h:30},
    {id:'line', name:'线条', glyph:'╱', w:120,h:10},
    {id:'button', name:'按钮', glyph:'▣', w:84,h:34},
  ],
  industrial:[
    {id:'pump', name:'离心泵', glyph:'⏻', w:88,h:66, version:'v2'},
    {id:'valve', name:'调节阀', glyph:'⋈', w:74,h:58, version:'v1'},
    {id:'tank', name:'储罐', glyph:'▟', w:78,h:74, version:'v1'},
    {id:'gauge', name:'压力表', glyph:'◔', w:66,h:66, version:'v3'},
  ],
  reuse:[
    {id:'pump-monitor', name:'泵组监控模板', glyph:'▤', w:230,h:118, version:'v2'},
    {id:'pressure-loop', name:'压力回路模板', glyph:'◉', w:250,h:126, version:'v1'},
  ],
};
const assetById = id => Object.values(ASSETS).flat().find(a => a.id === id);

const state = {
  screen:'welcome', workspace:'project', project:null, dirty:false,
  mode:'offline', source:'未连接', validation:'not-run',
  tabs:[], activeTab:null, selected:null,
  compact:window.innerWidth <= 1280, treeHidden:false, inspectorOpen:true,
  issueExpanded:false, issueFilter:'all',
  toolbox:'basic', armed:null, tool:'select', zoom:100, multi:false,
  undo:[], redo:[], marquee:null, drag:null, suppressClick:false,
  types:[], instances:[], appDefs:[], appInstances:[],
  pages:[], dataSources:[], points:[], connections:[], rules:[], monitors:[], issues:[],
  dataTab:'sources', releaseStep:-1, dialog:null, lastAction:'',
  recent:[
    {id:'pump-demo', name:'双泵监控示例', path:'示例工程 / 双泵监控', time:'今天 09:41', available:true},
    {id:'north-wing', name:'北翼车间总览', path:'C:/Projects/北翼车间总览.hy', time:'3 天前', available:false},
  ],
};

// ── 原型工程种子 ────────────────────────────────────────
function seedTemplate(name) {
  state.types = [
    {id:'t-pump', name:'离心泵', version:'v1', category:'设备类型', desc:'定义泵类对象的属性、测量、状态与命令。', props:{'额定流量':'120 m³/h','额定压力':'1.6 MPa','电机功率':'22 kW'}},
    {id:'t-valve', name:'调节阀', version:'v1', category:'设备类型', desc:'定义阀门对象的通径、特性与反馈。', props:{'通径':'DN100','特性':'等百分比'}},
  ];
  state.instances = [
    {id:'i-pump-a', typeId:'t-pump', name:'1# 主泵', role:'主泵', params:{'额定流量':'120 m³/h','额定压力':'1.6 MPa'}, conn:'未连接', page:'主画面'},
    {id:'i-pump-b', typeId:'t-pump', name:'2# 备泵', role:'备泵', params:{'额定流量':'120 m³/h','额定压力':'1.4 MPa'}, conn:'未连接', page:'主画面'},
  ];
  state.appDefs = [{id:'ad-pump', name:'泵组监控应用定义', roles:['主泵','备泵'], need:'轮换、压力监测、故障切换'}];
  state.appInstances = [{id:'ai-pump', defId:'ad-pump', name:'泵组监控 01', binds:'1# 主泵 / 2# 备泵'}];
  state.pages = [{id:'page-main', name:'主画面', widgets:[
    {id:'w-pump-a', assetId:'pump', name:'1# 主泵', x:120,y:140,w:88,h:66, binding:'未绑定'},
    {id:'w-pump-b', assetId:'pump', name:'2# 备泵', x:280,y:140,w:88,h:66, binding:'未绑定'},
    {id:'w-gauge', assetId:'gauge', name:'出口压力', x:440,y:138,w:66,h:66, binding:'未绑定'},
  ]}];
  state.dataSources = [{id:'ds-1', name:'现场网关', kind:'MQTT', status:'未连接'}];
  state.points = [
    {id:'pt-1', name:'出口压力', sourceId:'ds-1', unit:'MPa', path:'pump/outlet/pressure'},
    {id:'pt-2', name:'1# 主泵运行', sourceId:'ds-1', unit:'—', path:'pump/a/running'},
  ];
  state.connections = [{id:'cn-1', app:'泵组监控 01', object:'1# 主泵', member:'出口压力', point:'出口压力', source:'现场网关', path:'pump/outlet/pressure', design:'未验证'}];
  state.rules = [{id:'r-1', name:'压力高报警', app:'泵组监控 01', trigger:'出口压力 > 1.8 MPa', action:'置报警并通知', result:'待验证'}];
  state.monitors = [{id:'m-1', name:'出口压力趋势', member:'出口压力', kind:'历史/趋势', ready:false}];
  state.issues = [
    {id:'is-1', sev:'error', msg:'1# 主泵的「出口压力」尚未绑定点位', where:{workspace:'canvas', kind:'widget', id:'w-gauge'}},
    {id:'is-2', sev:'warn', msg:'现场网关尚未配置连接参数', where:{workspace:'data', kind:'dataSource', id:'ds-1'}},
  ];
  state.validation = 'stale';
  state.project = {name, location:'示例工程 / ' + name + '.hy', mode:'offline', from:'template'};
}

function seedBlank(name, location) {
  state.types=[]; state.instances=[]; state.appDefs=[]; state.appInstances=[];
  state.pages=[]; state.dataSources=[]; state.points=[]; state.connections=[];
  state.rules=[]; state.monitors=[]; state.issues=[];
  state.validation='not-run';
  state.project = {name, location, mode:'offline', from:'blank'};
}

function resetToWelcome() {
  Object.assign(state, {screen:'welcome', project:null, dirty:false, tabs:[], activeTab:null,
    selected:null, workspace:'project', validation:'not-run', dialog:null, tool:'select', armed:null,
    types:[], instances:[], appDefs:[], appInstances:[], pages:[], dataSources:[], points:[],
    connections:[], rules:[], monitors:[], issues:[], issueExpanded:false});
  render();
}

// ── 页签与选择 ──────────────────────────────────────────
function tabId(workspace, kind, id) { return `${workspace}|${kind}|${id}`; }
function openTab(workspace, kind, id, name) {
  const tid = tabId(workspace, kind, id);
  if (!state.tabs.some(t => t.id === tid)) state.tabs.push({id:tid, workspace, kind, objectId:id, name});
  state.activeTab = tid;
  state.workspace = workspace;
  state.selected = {kind, id};
  render();
}
function closeTab(tid) {
  const i = state.tabs.findIndex(t => t.id === tid);
  if (i < 0) return;
  state.tabs.splice(i,1);
  if (state.activeTab === tid) {
    const next = state.tabs[Math.max(0, i-1)];
    state.activeTab = next ? next.id : null;
    if (next) { state.workspace = next.workspace; state.selected = {kind:next.kind, id:next.objectId}; }
    else { state.workspace='project'; state.selected=null; openTab('project','project','overview','工程概览'); return; }
  }
  render();
}
function selectInTree(kind, id) {
  const map = {type:'model', instance:'model', appDef:'model', appInstance:'model',
    page:'canvas', dataSource:'data', point:'data', connection:'data', rule:'logic', monitor:'runtime'};
  const names = {
    project:() => '工程概览',
    widget:() => findWidget(id)?.name || '图元',
    type:() => state.types.find(x=>x.id===id)?.name,
    instance:() => state.instances.find(x=>x.id===id)?.name,
    appDef:() => state.appDefs.find(x=>x.id===id)?.name,
    appInstance:() => state.appInstances.find(x=>x.id===id)?.name,
    page:() => state.pages.find(x=>x.id===id)?.name,
    dataSource:() => state.dataSources.find(x=>x.id===id)?.name,
    point:() => state.points.find(x=>x.id===id)?.name,
    connection:() => '成员连接 ' + id.slice(-4),
    rule:() => state.rules.find(x=>x.id===id)?.name,
    monitor:() => state.monitors.find(x=>x.id===id)?.name,
  };
  openTab(map[kind] || 'project', kind, id, names[kind]?.() || '对象');
}

// ── 撤销 / 脏标记 ───────────────────────────────────────
function snapshot() {
  return JSON.stringify({pages:state.pages, types:state.types, instances:state.instances,
    points:state.points, connections:state.connections, rules:state.rules});
}
function pushUndo(label) {
  state.undo.push({label, snap:snapshot()});
  if (state.undo.length > 40) state.undo.shift();
  state.redo = [];
}
function restore(snap) {
  const o = JSON.parse(snap);
  Object.assign(state, o);
}
function undo() {
  const e = state.undo.pop(); if (!e) return toast('没有可撤销的操作');
  state.redo.push({label:e.label, snap:snapshot()});
  restore(e.snap); state.dirty = true; state.lastAction='撤销：'+e.label; render();
}
function redo() {
  const e = state.redo.pop(); if (!e) return toast('没有可重做的操作');
  state.undo.push({label:e.label, snap:snapshot()});
  restore(e.snap); state.dirty = true; state.lastAction='重做：'+e.label; render();
}
function markDirty(label) { state.dirty = true; if (label) state.lastAction = label; }

let toastTimer;
function toast(msg) {
  $toast.textContent = msg; $toast.classList.add('show');
  clearTimeout(toastTimer); toastTimer = setTimeout(()=>$toast.classList.remove('show'), 2200);
}

// ── 渲染：欢迎页 ────────────────────────────────────────
function renderWelcome() {
  const recents = state.recent.length ? state.recent.map(r => `
    <div class="recent-item ${r.available?'':'stale'}">
      <div class="meta"><b>${h(r.name)}</b><span>${h(r.path)} · ${h(r.time)}</span></div>
      ${r.available
        ? `<button class="btn sm primary" data-act="open-recent" data-id="${escAct(r.id)}">打开</button>`
        : `<div class="recent-actions"><button class="btn sm" data-act="relocate" data-id="${escAct(r.id)}">重新定位</button><button class="btn sm ghost" data-act="remove-recent" data-id="${escAct(r.id)}">移除记录</button></div>`}
    </div>`).join('') : `<div class="divider-text">暂无最近工程记录</div>`;
  $app.innerHTML = `
  <div class="welcome">
    <div class="welcome-hero">
      <h1>从空白工程，<br>到<em>可运行</em>的工业应用。</h1>
      <p>模型、画面、数据在同一份工程里协同。统一选择、对象页签与专业画布，让工程师不必先看说明就能开始。</p>
      <div class="hero-points">
        <div class="hero-point"><b>七个工作区</b><span>一个工程上下文，切换不丢现场</span></div>
        <div class="hero-point"><b>模型复用</b><span>一份类型定义，多个独立实例</span></div>
        <div class="hero-point"><b>所见即所编</b><span>拖放、选择、属性、绑定一次完成</span></div>
      </div>
    </div>
    <div class="welcome-panel">
      <h2>开始工作</h2>
      <p class="sub">选择一种方式进入工程。原型数据仅用于交互设计验证。</p>
      <button class="entry" data-act="new-dialog" data-from="blank">
        <span class="ico">＋</span><span><b>新建空白工程</b><span>从空白页面开始，先做画面也可以</span></span><span class="arrow">›</span>
      </button>
      <button class="entry" data-act="new-dialog" data-from="template">
        <span class="ico">▤</span><span><b>从模板新建</b><span>查看模板实际内容与依赖后创建</span></span><span class="arrow">›</span>
      </button>
      <button class="entry" data-act="open-dialog">
        <span class="ico">▂</span><span><b>打开已有工程</b><span>从本机选择工程文件</span></span><span class="arrow">›</span>
      </button>
      <div class="welcome-sep">最近访问</div>
      ${recents}
      <div class="divider-text" style="text-align:center">原型数据 · 不代表真实工程或现场连接</div>
    </div>
  </div>`;
}

// ── 渲染：工作台 ────────────────────────────────────────
function renderShell() {
  const compact = state.compact;
  $app.innerHTML = `
  <div class="shell ${compact?'compact':''} ${state.treeHidden?'no-tree':''}">
    ${renderTopbar()}
    <div class="body">
      ${renderActivity()}
      ${renderTree()}
      ${renderEditor()}
      ${renderInspector()}
    </div>
    ${renderStatusbar()}
  </div>`;
}
function renderTopbar() {
  const chip = `<div class="project-chip ${state.dirty?'':'saved'}"><span class="dot"></span><b>${h(state.project.name)}</b>
    <span class="sep">·</span><span>${state.dirty?'未保存':'已保存'}</span></div>`;
  return `<div class="topbar">
    <div class="brand-mark">华</div>${chip}<div class="spacer"></div>
    <div class="tgroup">
      <button class="tbtn" data-act="save" data-tip="保存当前工程 (Ctrl+S)">保存</button>
      <button class="tbtn lowfreq" data-act="undo" ${state.undo.length?'':'disabled'} data-tip="撤销 (Ctrl+Z)">撤销</button>
      <button class="tbtn lowfreq" data-act="redo" ${state.redo.length?'':'disabled'} data-tip="重做 (Ctrl+Y)">重做</button>
    </div>
    <div class="tgroup">
      <button class="tbtn" data-act="validate">校验</button>
      <button class="tbtn lowfreq" data-act="preview">预览</button>
      <button class="tbtn primary" data-act="goto-release">发布</button>
    </div>
  </div>`;
}
function renderActivity() {
  return `<div class="activity">${WS.map(w => `
    <button class="act-btn ${state.workspace===w.id?'active':''}" data-act="workspace" data-id="${w.id}" data-tip="${w.name}">
      <span class="glyph">${w.glyph}</span><span>${w.name}</span></button>`).join('')}
  </div>`;
}
function renderTree() {
  const groups = treeGroups();
  const body = groups.length ? groups.map(g => `
    <div class="tree-group"><div class="tree-group-title">${h(g.title)}<span class="count">${g.items.length}</span></div>
      ${g.items.length ? g.items.map(it => `
        <div class="tree-item ${it.child?'child':''} ${isSelected(it.kind,it.id)?'selected':''}"
             data-act="select-object" data-kind="${it.kind}" data-id="${escAct(it.id)}">
          <span class="tw">${it.tw||''}</span><span class="label">${h(it.name)}</span>
          ${it.badge?`<span class="badge ${it.badgeTone||''}">${h(it.badge)}</span>`:''}
        </div>`).join('') : `<div class="tree-empty">暂无${h(g.title)}<br><button class="btn sm" data-act="${g.createAct}">${h(g.createLabel)}</button></div>`}
    </div>`).join('') : `<div class="tree-empty">工程还是空的</div>`;
  return `<aside class="tree-pane">
    <div class="tree-head"><b>${h(WS.find(w=>w.id===state.workspace).name)}</b><span class="spacer"></span>
      <button class="btn sm ghost" data-act="toggle-tree" data-tip="收起/展开资源树">⇤</button>
      <button class="btn sm ghost" data-act="new-object" data-tip="新建当前类对象">＋</button></div>
    <div class="tree-scroll">${body}</div><div class="resizer" data-resize="tree"></div>
  </aside>`;
}
function isSelected(kind,id) { return state.selected?.kind===kind && state.selected?.id===id; }

function treeGroups() {
  const w = state.workspace;
  if (w==='project') return [
    {title:'工程', createAct:'new-dialog', createLabel:'新建工程', items:[
      {kind:'project', id:'overview', name:'工程概览', tw:'▦'},
    ]},
    {title:'结构', createAct:'new-page', createLabel:'新建页面', items:[
      ...state.pages.map(p=>({kind:'page',id:p.id,name:p.name,tw:'▧'})),
      ...state.types.map(t=>({kind:'type',id:t.id,name:t.name,tw:'◇'})),
    ]},
  ];
  if (w==='model') return [
    {title:'对象类型', createAct:'new-type', createLabel:'新建类型', items:state.types.map(t=>({kind:'type',id:t.id,name:t.name,tw:'◇',badge:t.version}))},
    {title:'对象实例', createAct:'new-instance', createLabel:'新建实例', items:state.instances.map(i=>({kind:'instance',id:i.id,name:i.name,tw:'◈',badge:i.conn, badgeTone:i.conn==='未连接'?'warn':''}))},
    {title:'应用定义', createAct:'new-appdef', createLabel:'新建定义', items:state.appDefs.map(a=>({kind:'appDef',id:a.id,name:a.name,tw:'▤'}))},
    {title:'应用实例', createAct:'new-appinst', createLabel:'新建实例', items:state.appInstances.map(a=>({kind:'appInstance',id:a.id,name:a.name,tw:'▥'}))},
  ];
  if (w==='canvas') return [
    {title:'页面', createAct:'new-page', createLabel:'新建页面', items:state.pages.map(p=>({kind:'page',id:p.id,name:p.name,tw:'▧'}))},
    {title:'页面图元', createAct:'arm-basic', createLabel:'插入图元', items:(state.pages.find(p=>p.id===state.selected?.id)||state.pages[0])?.widgets.map(x=>({kind:'widget',id:x.id,name:x.name,tw:'·',child:true})) || []},
  ];
  if (w==='data') return [
    {title:'数据源', createAct:'new-source', createLabel:'新增数据源', items:state.dataSources.map(d=>({kind:'dataSource',id:d.id,name:d.name,tw:'◍',badge:d.status,badgeTone:d.status==='未连接'?'warn':''}))},
    {title:'点位', createAct:'new-point', createLabel:'新增点位', items:state.points.map(p=>({kind:'point',id:p.id,name:p.name,tw:'∘'}))},
    {title:'成员连接', createAct:'new-connection', createLabel:'新增连接', items:state.connections.map(c=>({kind:'connection',id:c.id,name:`连接 ${c.object} → ${c.point}`,tw:'⇄'}))},
  ];
  if (w==='logic') return [
    {title:'应用与规则', createAct:'new-rule', createLabel:'新建规则', items:state.rules.map(r=>({kind:'rule',id:r.id,name:r.name,tw:'⌘'}))},
  ];
  if (w==='runtime') return [
    {title:'监测定义', createAct:'new-monitor', createLabel:'新建监测', items:state.monitors.map(m=>({kind:'monitor',id:m.id,name:m.name,tw:'◎'}))},
  ];
  return [
    {title:'发布', createAct:'validate', createLabel:'先执行校验', items:[{kind:'release',id:'release',name:'发布到目标',tw:'⇧'}]},
  ];
}
function renderEditor() {
  const tabs = state.tabs.length ? state.tabs.map(t => `
    <div class="tab ${state.activeTab===t.id?'active':''}" data-act="activate-tab" data-id="${escAct(t.id)}">
      <span class="kind">${h(t.workspace==='canvas'?'画面':t.workspace==='model'?'模型':t.workspace==='data'?'数据':t.workspace==='logic'?'逻辑':t.workspace==='runtime'?'运行':'工程')}</span>
      <span>${h(t.name)}</span><button class="close" data-act="close-tab" data-id="${escAct(t.id)}" aria-label="关闭页签">×</button>
    </div>`).join('') : `<div class="tab active"><span class="kind">工程</span><span>工程概览</span></div>`;
  return `<div class="editor">
    <div class="tabbar">${tabs}<button class="add" data-act="show-overview" data-tip="工程概览">＋</button></div>
    ${renderToolbar()}
    <div class="stage" id="stage">${renderStage()}</div>
    ${renderIssueBar()}
  </div>`;
}
function renderToolbar() {
  if (state.workspace==='canvas') return `<div class="toolbar">
    <button class="tool ${state.tool==='select'?'active':''}" data-act="tool" data-id="select" data-tip="选择">↖ 选择</button>
    <button class="tool ${state.tool==='pan'?'active':''}" data-act="tool" data-id="pan" data-tip="平移">✥ 平移</button>
    <button class="tool ${state.multi?'active':''}" data-act="toggle-multi" data-tip="多选">▣ 多选</button>
    <span class="divider"></span>
    <button class="tool lowfreq" data-act="arm-basic" data-tip="插入基础图元">＋ 插入</button>
    <button class="tool" data-act="undo" ${state.undo.length?'':'disabled'} data-tip="撤销">↶</button>
    <button class="tool" data-act="redo" ${state.redo.length?'':'disabled'} data-tip="重做">↷</button>
    <button class="tool lowfreq" data-act="align" data-tip="对齐选中图元">⊞ 对齐</button>
    <button class="tool lowfreq danger" data-act="delete-selected" data-tip="删除选中">⌫</button>
    <span class="spacer"></span>
    <button class="tool" data-act="zoom" data-id="out">−</button><span class="zoom-label">${state.zoom}%</span>
    <button class="tool" data-act="zoom" data-id="in">＋</button>
    <button class="tool" data-act="fit" data-tip="适应画布">适应</button>
  </div>`;
  return `<div class="toolbar">
    <button class="tool" data-act="new-object" data-tip="新建当前类对象">＋ 新建</button>
    <button class="tool lowfreq" data-act="refresh-tree" data-tip="刷新当前集合">↻ 刷新</button>
    <span class="divider"></span>
    <button class="tool" data-act="validate">✓ 校验</button>
    <span class="spacer"></span>
    <span class="tiny">当前对象：${h(state.selected? state.selected.kind : '工程概览')}</span>
  </div>`;
}
function renderIssueBar() {
  const counts = {error:state.issues.filter(i=>i.sev==='error').length, warn:state.issues.filter(i=>i.sev==='warn').length};
  const label = state.validation==='not-run' ? '尚未校验' : state.validation==='stale' ? '校验结果已过期' :
    state.validation==='pass' ? '校验通过' : `${counts.error} 个错误 · ${counts.warn} 个提醒`;
  const list = state.issues.filter(i => state.issueFilter==='all' || i.sev===state.issueFilter);
  return `<div class="issue-bar ${state.issueExpanded?'expanded':''}" data-act="toggle-issues">
    <span>问题中心</span><span class="count">${label}</span>
    ${state.issueExpanded ? `<div class="filters" style="margin:4px 0">
        <button class="btn sm ${state.issueFilter==='all'?'primary':''}" data-act="issue-filter" data-id="all">全部</button>
        <button class="btn sm ${state.issueFilter==='error'?'primary':''}" data-act="issue-filter" data-id="error">错误</button>
        <button class="btn sm ${state.issueFilter==='warn'?'primary':''}" data-act="issue-filter" data-id="warn">提醒</button>
      </div>
      ${list.length ? list.map(i=>`<div class="issue-row" data-act="goto-issue" data-id="${escAct(i.id)}">
        <span class="sev" style="background:${i.sev==='error'?'var(--critical)':'var(--warning)'}"></span>
        <span class="msg">${h(i.msg)}</span><span class="loc">双击或点击定位</span></div>`).join('')
        : `<div class="tiny">当前筛选下没有问题</div>`}` : `<span class="spacer"></span><span class="tiny">点击展开</span>`}
  </div>`;
}
function renderStatusbar() {
  const modes = [['offline','离线设计','var(--good)'],['sim','模拟','var(--simulated)'],['online','在线只读','var(--offline)']];
  return `<div class="statusbar">
    <div>${modes.map(([id,name,color])=>`<span class="mode" style="margin-right:10px;${state.mode===id?'font-weight:600;color:var(--text)':''}">
      <span class="dot" style="background:${state.mode===id?color:'var(--border-strong)'}"></span>${name}</span>`).join('')}</div>
    <span class="sep">|</span><span>数据来源：${h(state.source)}</span>
    <span class="sep">|</span><span>${state.dirty?'有未保存修改':'所有修改已保存'}</span>
    <span class="spacer"></span><span>修订 ${state.project.from==='blank'?'空白':'模板'} · 交互原型</span>
    <span class="sep">|</span><span class="proto">原型数据 · 非现场连接</span>
  </div>`;
}

// ── 工作区内容 ─────────────────────────────────────────
function renderStage() {
  switch (state.workspace) {
    case 'project': return renderProject();
    case 'model': return renderModel();
    case 'canvas': return renderCanvas();
    case 'data': return renderData();
    case 'logic': return renderLogic();
    case 'runtime': return renderRuntime();
    case 'release': return renderRelease();
  }
  return '';
}
function renderProject() {
  const incomplete = [];
  if (!state.pages.length) incomplete.push('还没有页面：新建一个页面即可开始放图元');
  if (!state.types.length) incomplete.push('还没有对象类型：可以稍后再从模型工作区选用');
  if (!state.dataSources.length) incomplete.push('还没有数据源：画面可以先做，数据稍后配置');
  if (state.instances.some(i=>i.conn==='未连接')) incomplete.push('有对象实例尚未配置数据路径');
  return `<div class="page">
    <div class="page-head"><div><h2>工程概览</h2><p>${h(state.project.name)} · ${h(state.project.location)}</p></div>
      <div class="spacer"></div><button class="btn" data-act="simulate-save-error">模拟保存失败</button></div>
    <div class="grid3">
      <div class="tile"><b>${state.pages.length}</b><span>画面页面</span><div class="row"><button class="btn sm" data-act="workspace" data-id="canvas">进入画面</button></div></div>
      <div class="tile"><b>${state.types.length} / ${state.instances.length}</b><span>对象类型 / 实例</span><div class="row"><button class="btn sm" data-act="workspace" data-id="model">进入模型</button></div></div>
      <div class="tile"><b>${state.connections.length}</b><span>成员连接</span><div class="row"><button class="btn sm" data-act="workspace" data-id="data">进入数据</button></div></div>
    </div>
    <div class="card" style="margin-top:14px"><h3>下一步</h3>
      ${incomplete.length ? incomplete.map(x=>`<div class="kv"><span>${h(x)}</span></div>`).join('')
        : `<div class="tiny">工程结构完整，可以校验并发布。</div>`}
      <div class="row" style="margin-top:12px;display:flex;gap:8px">
        <button class="btn primary" data-act="new-page">新建第一个页面</button>
        <button class="btn" data-act="validate">校验工程</button></div>
    </div>
    <div class="card"><h3>工程属性</h3>
      <div class="grid2"><div class="field"><label>工程名称</label><input value="${h(state.project.name)}" data-field="projectName"></div>
        <div class="field"><label>保存位置</label><input value="${h(state.project.location)}" readonly></div></div>
      <div class="tiny">原型数据：名称可编辑，保存位置为设计占位。</div>
    </div>
  </div>`;
}
function renderModel() {
  const sel = state.selected;
  const detail = (() => {
    if (sel?.kind==='type') { const t=state.types.find(x=>x.id===sel.id); return t ? typeDetail(t) : null; }
    if (sel?.kind==='instance') { const i=state.instances.find(x=>x.id===sel.id); return i ? instanceDetail(i) : null; }
    if (sel?.kind==='appDef') { const a=state.appDefs.find(x=>x.id===sel.id); return a ? appDefDetail(a) : null; }
    if (sel?.kind==='appInstance') { const a=state.appInstances.find(x=>x.id===sel.id); return a ? appInstDetail(a) : null; }
    return null;
  })();
  if (detail) return `<div class="page">${detail}</div>`;
  return `<div class="page">
    <div class="page-head"><div><h2>对象与类型</h2><p>左侧按类型、实例、应用定义与应用实例分类；选择后编辑真实字段。</p></div></div>
    ${state.types.length ? `<div class="card"><h3>对象类型 <span class="spacer"></span><button class="btn sm primary" data-act="new-type">新建类型</button></h3>
      <table class="grid"><thead><tr><th>名称</th><th>版本</th><th>引用实例</th><th>状态</th></tr></thead><tbody>
      ${state.types.map(t=>`<tr data-act="select-object" data-kind="type" data-id="${escAct(t.id)}"><td>${h(t.name)}</td><td>${h(t.version)}</td>
        <td>${state.instances.filter(i=>i.typeId===t.id).length}</td><td><span class="tag info">已定义</span></td></tr>`).join('')}
      </tbody></table></div>` : `<div class="empty-callout"><b>还没有对象类型</b><div>可以从空白开始，也可以选用一个通用工业类型。</div>
        <button class="btn primary" data-act="new-type">新建 / 选用类型</button></div>`}
  </div>`;
}
function typeDetail(t) {
  const n = state.instances.filter(i=>i.typeId===t.id).length;
  return `<div class="page-head"><div><h2>${h(t.name)} <span class="tag info">${h(t.version)}</span></h2><p>${h(t.desc)}</p></div>
    <div class="spacer"></div><button class="btn primary" data-act="new-instance" data-type="${escAct(t.id)}">新建实例</button></div>
  <div class="card"><h3>定义属性</h3>
    ${Object.entries(t.props).map(([k,v])=>`<div class="field"><label>${h(k)}</label><input value="${h(v)}" data-field="typeProp" data-key="${escAct(k)}" data-id="${escAct(t.id)}"></div>`).join('')}
    <div class="notice info">改动公共定义会影响 ${n} 个实例。修改后可选择升级版本，也可保留实例当前值。</div>
    <div style="display:flex;gap:8px"><button class="btn" data-act="impact">查看影响</button>
      <button class="btn primary" data-act="upgrade" ${n?'':'disabled'}>发布新版本并应用</button></div>
  </div>
  <div class="card"><h3>实例</h3>${n ? `<table class="grid"><thead><tr><th>实例</th><th>角色</th><th>数据路径</th></tr></thead><tbody>
    ${state.instances.filter(i=>i.typeId===t.id).map(i=>`<tr data-act="select-object" data-kind="instance" data-id="${escAct(i.id)}"><td>${h(i.name)}</td><td>${h(i.role)}</td><td>${h(i.conn)}</td></tr>`).join('')}
  </tbody></table>` : `<div class="tiny">尚无实例。点击右上角新建实例。</div>`}</div>`;
}
function instanceDetail(i) {
  const t=state.types.find(x=>x.id===i.typeId);
  return `<div class="page-head"><div><h2>${h(i.name)}</h2><p>类型：${h(t?.name||'—')} · 数据路径与表现可独立配置</p></div></div>
  <div class="card"><h3>实例参数</h3>
    <div class="field"><label>实例名称</label><input value="${h(i.name)}" data-field="instanceName" data-id="${escAct(i.id)}"></div>
    <div class="field"><label>角色</label><input value="${h(i.role)}" data-field="instanceRole" data-id="${escAct(i.id)}"></div>
    ${Object.entries(i.params).map(([k,v])=>`<div class="field"><label>${h(k)}</label><input value="${h(v)}" data-field="instanceParam" data-key="${escAct(k)}" data-id="${escAct(i.id)}"></div>`).join('')}
  </div>
  <div class="card"><h3>关联</h3>
    <div class="kv"><span>数据路径</span><span>${h(i.conn)}</span></div>
    <div class="kv"><span>关联画面</span><span>${h(i.page||'未关联')}</span></div>
    <div style="display:flex;gap:8px;margin-top:10px"><button class="btn" data-act="goto-data">配置数据</button>
      <button class="btn" data-act="goto-canvas">定位关联画面</button></div>
  </div>`;
}
function appDefDetail(a) {
  return `<div class="page-head"><div><h2>${h(a.name)}</h2><p>描述角色与行为/监测需求；实例绑定真实对象。</p></div></div>
  <div class="card"><h3>角色与需求</h3><div class="field"><label>角色</label><input value="${h(a.roles.join('、'))}" readonly></div>
    <div class="field"><label>行为与监测需求</label><textarea readonly>${h(a.need)}</textarea></div></div>`;
}
function appInstDetail(a) {
  return `<div class="page-head"><div><h2>${h(a.name)}</h2><p>应用定义实例，绑定真实对象。</p></div></div>
  <div class="card"><h3>角色绑定</h3><div class="kv"><span>绑定对象</span><span>${h(a.binds)}</span></div>
    <button class="btn" data-act="goto-data" style="margin-top:10px">配置成员连接</button></div>`;
}
function renderCanvas() {
  const page = state.pages.find(p=>p.id===(state.selected?.kind==='page'?state.selected.id:state.activeTab?.split('|')[2])) || state.pages[0];
  if (!page) return `<div class="page"><div class="page-head"><div><h2>画面</h2><p>页面与图元属于同一工程，先建一个页面即可开始编辑。</p></div></div>
    <div class="empty-callout"><b>还没有页面</b><div>新建一个页面，然后从工具箱拖入图元。</div>
      <button class="btn primary" data-act="new-page">新建页面</button></div></div>`;
  const assets = ASSETS[state.toolbox];
  return `<div class="canvas-layout">
    <div class="toolbox"><h4>资产工具箱</h4>
      <div class="toolbox-tabs">${[['basic','基础'],['industrial','工业'],['reuse','工程复用']].map(([id,n])=>
        `<button class="${state.toolbox===id?'active':''}" data-act="toolbox" data-id="${id}">${n}</button>`).join('')}</div>
      <div class="toolbox-items">${assets.map(a=>`<div class="tool-item ${state.armed===a.id?'armed':''}" draggable="true"
        data-act="arm" data-id="${escAct(a.id)}" data-asset="${escAct(a.id)}"><span class="glyph">${a.glyph}</span>
        <span>${h(a.name)}</span><span class="ver">${a.version||'基础'}</span></div>`).join('')}</div>
      <div style="padding:8px 10px;border-top:1px solid var(--border)" class="tiny">点击选择后点画布，或直接拖入。资产带版本标识。</div>
    </div>
    <div class="canvas-wrap">
      <div class="canvas-toolbar"><span class="tiny">页面：</span><b style="font-size:var(--fs-control)">${h(page.name)}</b>
        <span class="divider"></span><span class="tiny">${page.widgets.length} 个图元</span>
        <span class="spacer"></span><span class="tiny">${state.tool==='select'?'选择工具':'平移工具'}</span></div>
      <div class="canvas-viewport" id="viewport"><div class="canvas-grid" style="transform:scale(${state.zoom/100})">
        <div class="canvas-page" data-page="${escAct(page.id)}">
          ${page.widgets.length ? page.widgets.map(w => widgetHtml(w,page.id)).join('')
            : `<div class="canvas-empty"><div><b>空白页面</b><div class="tiny">从左侧工具箱拖入，或点击图元后在此放置</div></div></div>`}
          ${state.marquee?`<div class="marquee" style="left:${state.marquee.x}px;top:${state.marquee.y}px;width:${state.marquee.w}px;height:${state.marquee.h}px"></div>`:''}
        </div>
      </div></div>
      <div class="tiny">提示：单击选择，Shift 多选，拖动移动，手柄改尺寸，空白处清除选择；Esc 取消放置，Ctrl+Z 撤销。</div>
    </div>
  </div>`;
}
function widgetHtml(w,pageId) {
  const sel = state.selected?.kind==='widget' && state.selected.id===w.id;
  const multi = state.multiSelected?.includes(w.id);
  const cat = ['pump','valve','tank','gauge','pump-monitor','pressure-loop'].includes(w.assetId) ? (w.assetId.includes('monitor')||w.assetId.includes('loop')?'reuse':'industrial') : 'basic';
  const a = assetById(w.assetId);
  return `<div class="widget ${cat} ${sel?'sel':''} ${multi?'multi':''}" data-widget-id="${escAct(w.id)}" data-page="${escAct(pageId)}"
    style="left:${w.x}px;top:${w.y}px;width:${w.w}px;height:${w.h}px">
    ${['nw','n','ne','e','se','s','sw','w'].map(p=>`<span class="handle h-${p}" data-handle="${p}"></span>`).join('')}
    <span>${h(w.name)}</span></div>`;
}
function renderData() {
  const tab = state.dataTab;
  const tabs = [['sources','数据源'],['points','点位'],['connections','成员连接']];
  let body = '';
  if (tab==='sources') body = state.dataSources.length ? `<table class="grid"><thead><tr><th>名称</th><th>类型</th><th>状态</th><th>操作</th></tr></thead><tbody>
    ${state.dataSources.map(d=>`<tr class="${isSelected('dataSource',d.id)?'sel':''}" data-act="select-object" data-kind="dataSource" data-id="${escAct(d.id)}">
      <td>${h(d.name)}</td><td>${h(d.kind)}</td><td><span class="tag ${d.status==='未连接'?'warn':'good'}">${h(d.status)}</span></td>
      <td><button class="btn sm" data-act="edit-source" data-id="${escAct(d.id)}">编辑</button></td></tr>`).join('')}</tbody></table>`
    : `<div class="empty-callout"><b>还没有数据源</b><div>新增一个数据源，点位才能有真实来源。</div><button class="btn primary" data-act="new-source">新增数据源</button></div>`;
  if (tab==='points') body = state.points.length ? `<table class="grid"><thead><tr><th>点位</th><th>来源</th><th>单位</th><th>路径</th></tr></thead><tbody>
    ${state.points.map(p=>`<tr class="${isSelected('point',p.id)?'sel':''}" data-act="select-object" data-kind="point" data-id="${escAct(p.id)}">
      <td>${h(p.name)}</td><td>${h(state.dataSources.find(s=>s.id===p.sourceId)?.name||'—')}</td><td>${h(p.unit)}</td><td>${h(p.path)}</td></tr>`).join('')}</tbody></table>`
    : `<div class="empty-callout"><b>还没有点位</b><div>点位描述物理/协议映射，不等于模型成员语义。</div><button class="btn primary" data-act="new-point">新增点位</button></div>`;
  if (tab==='connections') body = state.connections.length ? `<table class="grid"><thead><tr><th>应用</th><th>对象</th><th>成员</th><th>点位</th><th>来源</th><th>路径</th><th>设计状态</th></tr></thead><tbody>
    ${state.connections.map(c=>`<tr class="${isSelected('connection',c.id)?'sel':''}" data-act="select-object" data-kind="connection" data-id="${escAct(c.id)}">
      <td>${h(c.app)}</td><td>${h(c.object)}</td><td>${h(c.member)}</td><td>${h(c.point)}</td><td>${h(c.source)}</td>
      <td>${h(c.path)}</td><td><span class="tag warn">${h(c.design)}</span></td></tr>`).join('')}</tbody></table>`
    : `<div class="empty-callout"><b>还没有成员连接</b><div>连接把应用对象成员映射到点位与数据路径。</div><button class="btn primary" data-act="new-connection">新增连接</button></div>`;
  return `<div class="page"><div class="page-head"><div><h2>数据</h2><p>数据源与点位是物理/协议映射；成员连接表达模型成员语义。</p></div></div>
    <div class="filters">${tabs.map(([id,n])=>`<button class="btn sm ${tab===id?'primary':''}" data-act="data-tab" data-id="${id}">${n}</button>`).join('')}
      <span class="spacer" style="flex:1"></span>
      <select data-field="filterObject"><option>全部对象</option>${state.instances.map(i=>`<option>${h(i.name)}</option>`).join('')}</select>
      <select data-field="filterSource"><option>全部来源</option>${state.dataSources.map(d=>`<option>${h(d.name)}</option>`).join('')}</select>
      <button class="btn sm primary" data-act="new-${tab==='sources'?'source':tab==='points'?'point':'connection'}">＋ 新增</button></div>
    <div class="card">${body}</div></div>`;
}
function renderLogic() {
  return `<div class="page"><div class="page-head"><div><h2>逻辑</h2><p>局部动作在画面检查器配置；全局逻辑围绕应用角色、触发、条件和步骤组织。</p></div>
    <div class="spacer"></div><button class="btn primary" data-act="new-rule">新建规则</button></div>
    ${state.rules.length ? state.rules.map(r=>`<div class="card"><h3>${h(r.name)} <span class="spacer"></span>
      <span class="tag warn">${h(r.result)}</span></h3>
      <div class="kv"><span>所属应用</span><span>${h(r.app)}</span></div>
      <div class="kv"><span>触发</span><span>${h(r.trigger)}</span></div>
      <div class="kv"><span>动作</span><span>${h(r.action)}</span></div>
      <div class="tiny">原型数据：不执行引擎，不产出真实设备动作。</div></div>`).join('')
      : `<div class="empty-callout"><b>还没有规则</b><div>请先选择一个应用或对象，再新建规则。</div><button class="btn primary" data-act="new-rule">新建规则</button></div>`}
  </div>`;
}
function renderRuntime() {
  const stateLabel = {'not-run':'尚未校验',stale:'结果已过期',pass:'校验通过',error:'存在错误'}[state.validation];
  return `<div class="page"><div class="page-head"><div><h2>运行配置</h2><p>监测定义引用模型成员；校验、预览和在线诊断严格区分。</p></div></div>
    <div class="grid2">
      <div class="card"><h3>告警与历史</h3><div class="notice warn">当前环境未经验证，暂无法配置真实告警与历史持久化。</div>
        <button class="btn" disabled>当前无法配置</button></div>
      <div class="card"><h3>校验</h3><div class="kv"><span>当前状态</span><span>${stateLabel}</span></div>
        <button class="btn primary" data-act="validate">重新校验</button>
        <button class="btn" data-act="toggle-issues">查看问题</button></div>
      <div class="card"><h3>预览 / 仿真</h3><div class="tiny">使用明确修订与模拟输入；不会写入现场。</div>
        <div class="field" style="margin-top:10px"><label>模拟输入（原型）</label><input value="出口压力 = 1.65 MPa（模拟）" readonly></div>
        <button class="btn" data-act="preview">进入预览</button></div>
      <div class="card"><h3>监测定义</h3>${state.monitors.length?state.monitors.map(m=>`<div class="kv"><span>${h(m.name)}</span><span>${h(m.kind)}</span></div>`).join('')
        :`<div class="tiny">尚未定义监测项。</div>`}
        <button class="btn sm" data-act="new-monitor" style="margin-top:8px">新建监测定义</button></div>
    </div></div>`;
}
function renderRelease() {
  const steps = ['保存工程','校验通过','目标检查','确认发布','签名与包接纳','完成'];
  const done = state.releaseStep;
  return `<div class="page"><div class="page-head"><div><h2>发布</h2><p>正式包与工程副本导出不同；本原型不执行真实签名，不连接设备。</p></div></div>
    <div class="card"><div class="release-steps">${steps.map((s,i)=>`<span class="${i<=done?'done':i===done+1?'on':''}">${i+1}. ${s}</span>`).join('')}</div>
      <div class="kv"><span>工程</span><span>${h(state.project.name)}</span></div>
      <div class="kv"><span>校验</span><span>${{'not-run':'尚未校验',stale:'结果已过期',pass:'通过',error:'存在错误'}[state.validation]}</span></div>
      <div class="kv"><span>当前环境就绪状态</span><span class="tag warn">未经验证</span></div>
      ${state.validation!=='pass' ? `<div class="notice warn">先完成校验并通过，才能进入发布确认。失败不会报成功。</div>
        <button class="btn primary" data-act="validate">先执行校验</button>`
        : `<button class="btn primary" data-act="publish-open">开始发布确认</button>`}
    </div>
    <div class="card"><h3>阻断与结果</h3><div class="tiny">发布失败会保留现场、显示原因并允许取消；不会写入设备。</div></div>
  </div>`;
}

// ── 检查器 ─────────────────────────────────────────────
function renderInspector() {
  const s = state.selected;
  let title='检查器', body='';
  const field = (label,value,fkey,extra='') => `<div class="field"><label>${h(label)}</label>
    <input value="${h(value)}" data-field="${fkey}" ${extra}></div>`;
  if (s?.kind==='widget') {
    const page = state.pages.find(p=>p.widgets.some(w=>w.id===s.id));
    const w = page?.widgets.find(x=>x.id===s.id);
    if (w) {
      title = '图元 · ' + w.name;
      body = `<div class="inspector-section"><h4>基本信息</h4>
        ${field('名称',w.name,'widgetName',`data-id="${escAct(w.id)}"`)}
        ${field('资产 ID',w.assetId,'', 'readonly')}
        ${field('版本',assetById(w.assetId)?.version||'基础','','readonly')}</div>
        <div class="inspector-section"><h4>几何</h4>
        ${field('X',w.x,'widgetGeom',`data-id="${escAct(w.id)}" data-geom="x"`)}
        ${field('Y',w.y,'widgetGeom',`data-id="${escAct(w.id)}" data-geom="y"`)}
        ${field('宽',w.w,'widgetGeom',`data-id="${escAct(w.id)}" data-geom="w"`)}
        ${field('高',w.h,'widgetGeom',`data-id="${escAct(w.id)}" data-geom="h"`)}</div>
        <div class="inspector-section"><h4>绑定与状态</h4>
        <div class="kv"><span>绑定</span><span>${h(w.binding)}</span></div>
        <div class="state-line"><span class="dot" style="background:var(--good)"></span>设计态 · 非现场数据</div>
        <button class="btn sm" data-act="goto-data" style="margin-top:10px">定位数据</button></div>`;
    }
  } else if (s?.kind==='type') {
    const t=state.types.find(x=>x.id===s.id);
    if (t) { title='对象类型 · '+t.name; body=`<div class="inspector-section"><h4>定义</h4>
      ${field('名称',t.name,'typeName',`data-id="${escAct(t.id)}"`)}
      <div class="kv"><span>版本</span><span>${h(t.version)}</span></div></div>
      <div class="inspector-section"><h4>属性</h4>${Object.entries(t.props).map(([k,v])=>`<div class="kv"><span>${h(k)}</span><span>${h(v)}</span></div>`).join('')}</div>
      <button class="btn primary sm" data-act="new-instance" data-type="${escAct(t.id)}">新建实例</button>`; }
  } else if (s?.kind==='instance') {
    const i=state.instances.find(x=>x.id===s.id);
    if (i) { title='对象实例 · '+i.name; body=`<div class="inspector-section"><h4>实例</h4>
      ${field('名称',i.name,'instanceName',`data-id="${escAct(i.id)}"`)}
      ${field('角色',i.role,'instanceRole',`data-id="${escAct(i.id)}"`)}
      <div class="kv"><span>数据路径</span><span>${h(i.conn)}</span></div></div>
      <button class="btn sm" data-act="goto-data">配置数据</button>`; }
  } else if (s?.kind==='dataSource') {
    const d=state.dataSources.find(x=>x.id===s.id);
    if (d) { title='数据源 · '+d.name; body=`<div class="inspector-section"><h4>连接参数</h4>
      ${field('名称',d.name,'sourceName',`data-id="${escAct(d.id)}"`)}
      <div class="kv"><span>类型</span><span>${h(d.kind)}</span></div>
      <div class="kv"><span>状态</span><span>${h(d.status)}</span></div></div>
      <div class="notice warn">原型数据：不执行真实连接。</div>`; }
  } else if (s?.kind==='point') {
    const p=state.points.find(x=>x.id===s.id);
    if (p) { title='点位 · '+p.name; body=`<div class="inspector-section"><h4>映射</h4>
      ${field('名称',p.name,'pointName',`data-id="${escAct(p.id)}"`)}
      <div class="kv"><span>单位</span><span>${h(p.unit)}</span></div>
      <div class="kv"><span>路径</span><span>${h(p.path)}</span></div></div>`; }
  } else if (s?.kind==='rule') {
    const r=state.rules.find(x=>x.id===s.id);
    if (r) { title='规则 · '+r.name; body=`<div class="inspector-section"><h4>触发与步骤</h4>
      <div class="kv"><span>触发</span><span>${h(r.trigger)}</span></div>
      <div class="kv"><span>动作</span><span>${h(r.action)}</span></div></div>`; }
  } else if (s?.kind==='page') {
    const p=state.pages.find(x=>x.id===s.id);
    if (p) { title='页面 · '+p.name; body=`<div class="inspector-section"><h4>页面属性</h4>
      ${field('名称',p.name,'pageName',`data-id="${escAct(p.id)}"`)}
      <div class="kv"><span>图元数</span><span>${p.widgets.length}</span></div>
      <div class="kv"><span>入口页面</span><span>${state.pages[0]?.id===p.id?'是':'否'}</span></div></div>
      <button class="btn sm danger" data-act="delete-page" data-id="${escAct(p.id)}">删除页面</button>`; }
  } else if (!s && state.workspace==='canvas') {
    title='页面属性'; body='<div class="inspector-empty">未选择图元。点击画布图元可编辑名称、几何与绑定。</div>';
  } else {
    title='检查器'; body=`<div class="inspector-empty">选择左侧对象或当前任务中的图元后，这里显示可编辑属性。</div>`;
  }
  return `<aside class="inspector ${state.inspectorOpen?'':'inspector-collapsed'}">
    <div class="inspector-head"><b>${h(title)}</b><span class="spacer"></span>
      <button class="btn sm ghost" data-act="toggle-inspector" data-tip="折叠检查器">${state.inspectorOpen?'⇥':'⇤'}</button></div>
    <div class="inspector-body">${body}</div><div class="resizer" data-resize="inspector"></div>
  </aside>`;
}

// ── 对话框 ─────────────────────────────────────────────
function renderDialog() {
  if (!state.dialog) { $overlay.innerHTML=''; return; }
  const d = state.dialog;
  let inner = '';
  if (d.type==='new') {
    const tpl = d.from==='template';
    inner = `<h3>${tpl?'从模板新建':'新建空白工程'}</h3><p class="sub">${tpl?'模板内容与依赖会先行展示，再决定是否创建。':'空白工程不会预置页面、类型或点位。'}</p>
      <div class="choice-grid">
        <button class="choice ${d.from==='blank'?'active':''}" data-act="choice-from" data-from="blank"><b>空白工程</b><span>先做画面也可以</span></button>
        <button class="choice ${tpl?'active':''}" data-act="choice-from" data-from="template"><b>模板工程</b><span>通用设备监控模板</span></button>
        <button class="choice" data-act="open-dialog"><b>打开已有</b><span>选择本机工程文件</span></button>
      </div>
      ${tpl ? `<div class="notice info">模板包含：1 个通用设备类型、2 个独立实例、1 个应用定义、1 个画面页面、1 个数据源。依赖：无外部工程引用。</div>` : ''}
      <div class="field"><label>工程名称</label><input id="dlg-name" value="${h(d.name||'')}" placeholder="例如：北翼车间监控"></div>
      <div class="field"><label>保存位置</label><input id="dlg-loc" value="${h(d.loc||'我的工程 / ')}"></div>
      ${d.err?`<div class="notice err">${h(d.err)}</div>`:''}
      <div class="dialog-actions"><button class="btn" data-act="close-dialog">取消</button>
        <button class="btn primary" data-act="create-project">创建工程</button></div>`;
  } else if (d.type==='open') {
    inner = `<h3>打开已有工程</h3><p class="sub">原型：选择一个最近记录，不会读取真实文件。</p>
      ${state.recent.map(r=>`<div class="recent-item ${r.available?'':'stale'}" style="margin-bottom:8px">
        <div class="meta"><b>${h(r.name)}</b><span>${h(r.path)}</span></div>
        <button class="btn sm primary" data-act="open-recent" data-id="${escAct(r.id)}">打开</button></div>`).join('')}
      <div class="dialog-actions"><button class="btn" data-act="close-dialog">取消</button></div>`;
  } else if (d.type==='confirm') {
    inner = `<h3>${h(d.title)}</h3><p class="sub">${h(d.text)}</p>
      ${d.warn?`<div class="notice warn">${h(d.warn)}</div>`:''}
      <div class="dialog-actions"><button class="btn" data-act="close-dialog">取消</button>
        <button class="btn ${d.danger?'danger':'primary'}" data-act="confirm-action">${h(d.ok||'确认')}</button></div>`;
  } else if (d.type==='notice') {
    inner = `<h3>${h(d.title)}</h3><div class="notice ${d.tone||'info'}">${h(d.text)}</div>
      ${d.actions||''}<div class="dialog-actions"><button class="btn primary" data-act="close-dialog">知道了</button></div>`;
  } else if (d.type==='impact') {
    const t=state.types.find(x=>x.id===d.id); const n=state.instances.filter(i=>i.typeId===d.id).length;
    inner = `<h3>定义变更影响</h3><p class="sub">${h(t?.name||'类型')} 的公共定义已修改。</p>
      <div class="notice info">影响 ${n} 个实例。升级后实例显示新版本；也可保留各自当前参数值。</div>
      <div class="dialog-actions"><button class="btn" data-act="close-dialog">暂不升级</button>
        <button class="btn primary" data-act="confirm-upgrade" data-id="${escAct(d.id)}">发布新版本并应用</button></div>`;
  } else if (d.type==='publish') {
    inner = `<h3>发布确认</h3><p class="sub">原型：仅演示确认与失败保留现场，不执行真实签名或设备动作。</p>
      <div class="notice info">目标：本机安装包候选 · 校验结果：通过 · 修订：原型修订 1</div>
      <div class="field"><label>发布说明</label><input value="交互原型候选" readonly></div>
      <div class="dialog-actions"><button class="btn" data-act="close-dialog">取消</button>
        <button class="btn primary" data-act="do-publish">确认发布</button></div>`;
  }
  $overlay.innerHTML = `<div class="overlay"><div class="dialog ${d.wide?'wide':''}">${inner}</div></div>`;
}
function openDialog(d) { state.dialog=d; renderDialog(); }
function closeDialog() { state.dialog=null; renderDialog(); }

// ── 动作分发 ───────────────────────────────────────────
function handleAct(act, el, ev) {
  const id = el.dataset.id, kind = el.dataset.kind, from = el.dataset.from;
  switch (act) {
    case 'new-dialog': openDialog({type:'new', from, name:'', loc:'我的工程 /'}); break;
    case 'choice-from': openDialog({type:'new', from:el.dataset.from, name:state.dialog?.name||'', loc:state.dialog?.loc||'我的工程 /'}); break;
    case 'open-dialog': openDialog({type:'open'}); break;
    case 'close-dialog': closeDialog(); break;
    case 'create-project': {
      const name = document.getElementById('dlg-name')?.value.trim();
      const loc = document.getElementById('dlg-loc')?.value.trim();
      if (!name) { openDialog({...state.dialog, err:'请输入工程名称，原输入已保留。'}); return; }
      if (name.length>40) { openDialog({...state.dialog, err:'工程名称不能超过 40 个字符，原输入已保留。'}); return; }
      if (from==='template' || state.dialog.from==='template') seedTemplate(name); else seedBlank(name, loc||'我的工程');
      state.screen='workbench'; state.dialog=null; state.dirty=false;
      state.tabs=[]; state.activeTab=null; state.selected=null; state.workspace='project';
      openTab('project','project','overview','工程概览');
      toast('工程已创建 · 原型数据'); break;
    }
    case 'open-recent': {
      const r=state.recent.find(x=>x.id===id); if (!r) break;
      seedTemplate(r.name); state.screen='workbench'; state.dialog=null; state.dirty=false;
      state.tabs=[]; state.activeTab=null; state.selected=null; state.workspace='project';
      openTab('project','project','overview','工程概览'); toast('已打开原型工程'); break;
    }
    case 'relocate': openDialog({type:'notice', title:'重新定位工程', tone:'info',
      text:'原型：可重新选择文件位置；不会删除原工程记录或文件。'}); break;
    case 'remove-recent': state.recent=state.recent.filter(x=>x.id!==id); render(); toast('仅移除最近记录，未删除原文件'); break;
    case 'workspace': state.workspace=id; state.selected=null; render(); break;
    case 'toggle-tree': state.treeHidden=!state.treeHidden; render(); break;
    case 'toggle-inspector': state.inspectorOpen=!state.inspectorOpen; render(); break;
    case 'select-object': selectInTree(kind,id); break;
    case 'activate-tab': {
      const t=state.tabs.find(x=>x.id===id); if (!t) break;
      state.activeTab=id; state.workspace=t.workspace; state.selected={kind:t.kind,id:t.objectId}; render(); break;
    }
    case 'close-tab': closeTab(id); break;
    case 'show-overview': openTab('project','project','overview','工程概览'); break;
    case 'new-object': ({project:()=>openTab('project','project','overview','工程概览'), model:()=>newType(),
      canvas:()=>newPage(), data:()=>newSource(), logic:()=>newRule(), runtime:()=>newMonitor(), release:()=>validate()})[state.workspace]?.(); break;
    case 'refresh-tree': toast('资源树已从当前工程上下文刷新'); render(); break;
    case 'save': state.dirty=false; state.lastAction='保存完成'; render(); toast('已保存（原型）'); break;
    case 'undo': undo(); break;
    case 'redo': redo(); break;
    case 'validate': {
      state.validation='pass'; state.issues=[]; state.dirty=true; state.lastAction='校验完成';
      render(); toast('校验通过 · 原型数据'); break;
    }
    case 'preview': openDialog({type:'notice', title:'预览 / 仿真', tone:'info',
      text:'预览使用明确修订与模拟输入，不写入现场。此处为设计验证件。'}); break;
    case 'goto-release': state.workspace='release'; state.selected=null; render(); break;
    case 'simulate-save-error': openDialog({type:'notice', title:'保存失败（模拟）', tone:'err',
      text:'原因：工程文件变为只读（原型模拟）。已保留当前编辑与选择，未覆盖原文件。',
      actions:`<div class="notice info">恢复动作：另存到可写位置，或解除只读后重试。</div>
        <button class="btn sm" data-act="save-as">另存到可写位置</button>`}); break;
    case 'save-as': closeDialog(); state.dirty=false; render(); toast('已另存（原型）'); break;
    case 'new-page': newPage(); break;
    case 'new-type': newType(); break;
    case 'new-instance': newInstance(el.dataset.type); break;
    case 'new-appdef': newAppDef(); break;
    case 'new-appinst': newAppInst(); break;
    case 'new-source': newSource(); break;
    case 'new-point': newPoint(); break;
    case 'new-connection': newConnection(); break;
    case 'new-rule': newRule(); break;
    case 'new-monitor': newMonitor(); break;
    case 'data-tab': state.dataTab=id; render(); break;
    case 'tool': state.tool=id; render(); break;
    case 'toggle-multi': state.multi=!state.multi; render(); break;
    case 'toolbox': state.toolbox=id; state.armed=null; render(); break;
    case 'arm-basic': state.toolbox='basic'; state.workspace='canvas'; state.armed='rect'; render(); break;
    case 'arm': state.armed=state.armed===id?null:id; render(); break;
    case 'zoom': state.zoom=Math.max(50,Math.min(150,state.zoom+(id==='in'?25:-25))); render(); break;
    case 'fit': state.zoom=100; render(); toast('已适应画布'); break;
    case 'align': alignSelected(); break;
    case 'delete-selected': deleteSelected(); break;
    case 'toggle-issues': state.issueExpanded=!state.issueExpanded; render(); break;
    case 'issue-filter': state.issueFilter=id; render(); break;
    case 'goto-issue': gotoIssue(id); break;
    case 'impact': openDialog({type:'impact', id:state.selected?.id}); break;
    case 'upgrade': openDialog({type:'impact', id:state.selected?.id}); break;
    case 'confirm-upgrade': confirmUpgrade(id); break;
    case 'goto-data': state.workspace='data'; state.dataTab='connections'; state.selected=state.connections[0]?{kind:'connection',id:state.connections[0].id}:null; render(); break;
    case 'goto-canvas': state.workspace='canvas'; state.selected=state.pages[0]?{kind:'page',id:state.pages[0].id}:null; render(); break;
    case 'delete-page': confirmDeletePage(id); break;
    case 'publish-open': openDialog({type:'publish'}); break;
    case 'do-publish': state.releaseStep=5; closeDialog(); render(); toast('原型发布流程完成 · 未签名、未连接设备'); break;
    case 'edit-source': state.selected={kind:'dataSource',id}; render(); break;
    case 'confirm-action': confirmAction(); break;
    default: break;
  }
}

function confirmAction() {
  const d=state.dialog; if (!d) return;
  if (d.action==='delete-page') { state.pages=state.pages.filter(p=>p.id!==d.id);
    state.tabs=state.tabs.filter(t=>t.id!==tabId('canvas','page',d.id));
    const next=state.pages[0]; state.selected=next?{kind:'page',id:next.id}:null;
    markDirty('删除页面'); }
  closeDialog(); render();
}
function confirmDeletePage(id) {
  const p=state.pages.find(x=>x.id===id); if (!p) return;
  openDialog({type:'confirm', title:'删除页面？', danger:true, ok:'删除', action:'delete-page', id,
    text:`将删除「${p.name}」及其 ${p.widgets.length} 个图元。`,
    warn:'若该页面被应用或对象引用，删除会被拒绝；原型演示会保留引用保护提示。'});
}
function confirmUpgrade(id) {
  const t=state.types.find(x=>x.id===id); if (!t) return;
  const v=Number(t.version.replace('v',''))+1; t.version='v'+v;
  state.instances.filter(i=>i.typeId===id).forEach(i=>i.page=i.page||state.pages[0]?.name);
  markDirty('类型升级到 '+t.version); closeDialog(); render(); toast(`已发布 ${t.name} ${t.version} 并应用到实例`);
}
function gotoIssue(id) {
  const issue=state.issues.find(x=>x.id===id); if (!issue) return;
  state.workspace=issue.where.workspace; state.selected={kind:issue.where.kind,id:issue.where.id};
  const w=issue.where.workspace;
  const tab=state.tabs.find(t=>t.workspace===w&&t.kind===issue.where.kind&&t.objectId===issue.where.id);
  if (tab) state.activeTab=tab.id;
  else {
    const tid=tabId(w,issue.where.kind,issue.where.id);
    state.tabs.push({id:tid,workspace:w,kind:issue.where.kind,objectId:issue.where.id,name:'定位对象'});
    state.activeTab=tid;
  }
  render(); toast('已定位到问题对象');
}
function alignSelected() {
  if (!(state.multiSelected?.length>1)) return toast('先用 Shift 多选两个以上图元');
  const page=state.pages.find(p=>p.widgets.some(w=>w.id===state.multiSelected[0])); if (!page) return;
  pushUndo('对齐图元');
  const ws=page.widgets.filter(w=>state.multiSelected.includes(w.id)); const x=Math.min(...ws.map(w=>w.x));
  ws.forEach(w=>w.x=x); markDirty('对齐图元'); render(); toast('已左对齐');
}
function deleteSelected() {
  const s=state.selected; if (s?.kind!=='widget') return toast('请先选择一个图元');
  const page=state.pages.find(p=>p.widgets.some(w=>w.id===s.id)); if (!page) return;
  pushUndo('删除图元'); page.widgets=page.widgets.filter(w=>w.id!==s.id);
  state.selected=null; markDirty('删除图元'); render();
}
function newPage() {
  pushUndo('新建页面');
  const n=state.pages.length+1; const p={id:uid('page'),name:n===1?'主画面':'页面 '+n,widgets:[]};
  state.pages.push(p); markDirty('新建页面'); openTab('canvas','page',p.id,p.name); toast('页面已创建');
}
function newType() {
  pushUndo('新建类型');
  const t={id:uid('type'),name:'通用设备类型 '+(state.types.length+1),version:'v1',category:'设备类型',
    desc:'原型：通用工业类型定义。',props:{'额定参数':'待配置','状态点':'待选择'}};
  state.types.push(t); markDirty('新建类型'); openTab('model','type',t.id,t.name);
}
function newInstance(typeId) {
  const t=state.types.find(x=>x.id===typeId)||state.types[0];
  if (!t) return openDialog({type:'notice', title:'需要先有类型', tone:'info', text:'请先新建或选用一个对象类型，再创建实例。'});
  pushUndo('新建实例');
  const i={id:uid('inst'),typeId:t.id,name:t.name+' 实例 '+(state.instances.filter(x=>x.typeId===t.id).length+1),
    role:'待配置',params:Object.fromEntries(Object.keys(t.props).map(k=>[k,t.props[k]])),conn:'未连接',page:state.pages[0]?.name||''};
  state.instances.push(i); markDirty('新建实例'); openTab('model','instance',i.id,i.name); toast('实例已创建，参数可独立修改');
}
function newAppDef() { pushUndo('新建应用定义'); const a={id:uid('ad'),name:'应用定义 '+(state.appDefs.length+1),roles:['待配置'],need:'待描述'};
  state.appDefs.push(a); markDirty('新建应用定义'); openTab('model','appDef',a.id,a.name); }
function newAppInst() { const d=state.appDefs[0]; if (!d) return toast('请先新建应用定义');
  pushUndo('新建应用实例'); const a={id:uid('ai'),defId:d.id,name:d.name+' 实例',binds:'待绑定'};
  state.appInstances.push(a); markDirty('新建应用实例'); openTab('model','appInstance',a.id,a.name); }
function newSource() { pushUndo('新增数据源'); const d={id:uid('ds'),name:'数据源 '+(state.dataSources.length+1),kind:'MQTT',status:'未连接'};
  state.dataSources.push(d); state.dataTab='sources'; markDirty('新增数据源'); selectInTree('dataSource',d.id); }
function newPoint() { pushUndo('新增点位'); const p={id:uid('pt'),name:'点位 '+(state.points.length+1),sourceId:state.dataSources[0]?.id||'',unit:'—',path:'待配置'};
  state.points.push(p); state.dataTab='points'; markDirty('新增点位'); selectInTree('point',p.id); }
function newConnection() { pushUndo('新增成员连接'); const c={id:uid('cn'),app:state.appInstances[0]?.name||'未指定',
    object:state.instances[0]?.name||'未指定',member:'待选择',point:state.points[0]?.name||'未指定',
    source:state.dataSources[0]?.name||'未指定',path:'待配置',design:'未验证'};
  state.connections.push(c); state.dataTab='connections'; markDirty('新增成员连接'); selectInTree('connection',c.id); }
function newRule() { pushUndo('新建规则'); const r={id:uid('rule'),name:'规则 '+(state.rules.length+1),app:state.appInstances[0]?.name||'未指定',
  trigger:'待配置',action:'待配置',result:'待验证'}; state.rules.push(r); markDirty('新建规则'); selectInTree('rule',r.id); }
function newMonitor() { pushUndo('新建监测'); const m={id:uid('mon'),name:'监测 '+(state.monitors.length+1),member:'待选择',kind:'趋势',ready:false};
  state.monitors.push(m); markDirty('新建监测'); selectInTree('monitor',m.id); }

// ── 输入变更（change 后才重绘，避免输入中丢焦点） ────────
document.addEventListener('change', e => {
  const el=e.target, f=el.dataset.field, id=el.dataset.id, key=el.dataset.key, geom=el.dataset.geom;
  if (!f) return;
  let changed=false;
  if (f==='widgetName') { const w=findWidget(id); if (w && w.name!==el.value) { pushUndo('重命名图元'); w.name=el.value; changed=true; } }
  if (f==='widgetGeom') { const w=findWidget(id); const v=Number(el.value); if (w && Number.isFinite(v) && w[geom]!==v) { pushUndo('修改几何'); w[geom]=v; changed=true; } }
  if (f==='pageName') { const p=state.pages.find(x=>x.id===id); if (p && p.name!==el.value) { pushUndo('重命名页面'); p.name=el.value; const t=state.tabs.find(x=>x.id===tabId('canvas','page',id)); if (t) t.name=el.value; changed=true; } }
  if (f==='typeProp') { const t=state.types.find(x=>x.id===id); if (t && t.props[key]!==el.value) { t.props[key]=el.value; changed=true; } }
  if (f==='typeName') { const t=state.types.find(x=>x.id===id); if (t && t.name!==el.value) { t.name=el.value; changed=true; } }
  if (f==='instanceName') { const i=state.instances.find(x=>x.id===id); if (i && i.name!==el.value) { i.name=el.value; changed=true; } }
  if (f==='instanceRole') { const i=state.instances.find(x=>x.id===id); if (i && i.role!==el.value) { i.role=el.value; changed=true; } }
  if (f==='instanceParam') { const i=state.instances.find(x=>x.id===id); if (i && i.params[key]!==el.value) { i.params[key]=el.value; changed=true; } }
  if (f==='sourceName') { const d=state.dataSources.find(x=>x.id===id); if (d && d.name!==el.value) { d.name=el.value; changed=true; } }
  if (f==='pointName') { const p=state.points.find(x=>x.id===id); if (p && p.name!==el.value) { p.name=el.value; changed=true; } }
  if (f==='projectName') { if (state.project.name!==el.value) { state.project.name=el.value; changed=true; } }
  if (changed) { markDirty('属性修改'); render(); }
});
function findWidget(id) { for (const p of state.pages) { const w=p.widgets.find(x=>x.id===id); if (w) return w; } return null; }
function currentPage() { return state.pages.find(p=>p.id===(state.selected?.kind==='page'?state.selected.id:state.activeTab?.split('|')[2])) || state.pages[0]; }

// ── 事件委托 ───────────────────────────────────────────
document.addEventListener('click', e => {
  if (state.suppressClick) { state.suppressClick=false; e.stopPropagation(); return; }
  const el=e.target.closest('[data-act]');
  if (!el || !$app.contains(el) && !$overlay.contains(el)) return;
  e.preventDefault();
  if (el.dataset.act==='toggle-issues' && e.target.closest('[data-act="issue-filter"],[data-act="goto-issue"]')) return;
  handleAct(el.dataset.act, el, e);
});

// ── 画布真实指针交互 ───────────────────────────────────
document.addEventListener('pointerdown', e => {
  if (state.screen!=='workbench' || state.workspace!=='canvas') return;
  const handle=e.target.closest('[data-handle]');
  const wEl=e.target.closest('[data-widget-id]');
  const pageEl=e.target.closest('[data-page]');
  if (!pageEl) return;
  const page=state.pages.find(p=>p.id===pageEl.dataset.page); if (!page) return;
  if (state.armed) {
    const a=assetById(state.armed);
    const rect=pageEl.getBoundingClientRect();
    const scale=state.zoom/100;
    const x=Math.round((e.clientX-rect.left)/scale-a.w/2), y=Math.round((e.clientY-rect.top)/scale-a.h/2);
    pushUndo('插入图元 '+a.name);
    const w={id:uid('w'),assetId:a.id,name:a.name,x:Math.max(0,x),y:Math.max(0,y),w:a.w,h:a.h,binding:'未绑定'};
    page.widgets.push(w); state.armed=null; state.selected={kind:'widget',id:w.id};
    markDirty('插入图元'); render(); toast('已插入 '+a.name); return;
  }
  if (wEl) {
    const w=page.widgets.find(x=>x.id===wEl.dataset.widgetId); if (!w) return;
    if (e.shiftKey) {
      state.multiSelected=state.multiSelected||[];
      if (state.multiSelected.includes(w.id)) state.multiSelected=state.multiSelected.filter(x=>x!==w.id);
      else state.multiSelected.push(w.id);
    } else {
      state.selected={kind:'widget',id:w.id}; state.multiSelected=[];
    }
    state.drag={id:w.id, mode:handle?handle:'move', sx:e.clientX, sy:e.clientY,
      x:w.x,y:w.y,w:w.w,h:w.h, pageId:page.id, moved:false,
      snap:snapshot(), label:handle?'调整尺寸':'移动图元'};
    render();
    try { e.target.setPointerCapture?.(e.pointerId); } catch(_) {}
    return;
  }
  if (state.tool==='pan') return;
  const rect=pageEl.getBoundingClientRect(); const scale=state.zoom/100;
  state.drag={mode:state.multi?'marquee':'clear', sx:(e.clientX-rect.left)/scale, sy:(e.clientY-rect.top)/scale,
    pageId:page.id, moved:false};
});
document.addEventListener('pointermove', e => {
  const d=state.drag; if (!d) return;
  const dx=e.clientX-d.sx, dy=e.clientY-d.sy;
  if (Math.abs(dx)<3 && Math.abs(dy)<3 && !d.moved) return;
  d.moved=true;
  const page=state.pages.find(p=>p.id===d.pageId); if (!page) return;
  if (d.mode==='marquee') {
    const scale=state.zoom/100, sdx=dx/scale, sdy=dy/scale;
    state.marquee={x:Math.min(d.sx,d.sx+sdx),y:Math.min(d.sy,d.sy+sdy),w:Math.abs(sdx),h:Math.abs(sdy)};
    const node=document.querySelector('.marquee');
    if (node) { node.style.left=state.marquee.x+'px'; node.style.top=state.marquee.y+'px';
      node.style.width=state.marquee.w+'px'; node.style.height=state.marquee.h+'px'; }
    return;
  }
  if (d.mode==='clear') return;
  const w=page.widgets.find(x=>x.id===d.id); if (!w) return;
  const scale=state.zoom/100, sdx=dx/scale, sdy=dy/scale;
  if (d.mode==='move') { w.x=Math.max(0,Math.round(d.x+sdx)); w.y=Math.max(0,Math.round(d.y+sdy)); }
  else {
    if (d.mode.includes('e')) w.w=Math.max(40,Math.round(d.w+sdx));
    if (d.mode.includes('s')) w.h=Math.max(28,Math.round(d.h+sdy));
    if (d.mode.includes('w')) { w.x=Math.max(0,Math.round(d.x+sdx)); w.w=Math.max(40,Math.round(d.w-sdx)); }
    if (d.mode.includes('n')) { w.y=Math.max(0,Math.round(d.y+sdy)); w.h=Math.max(28,Math.round(d.h-sdy)); }
  }
  const node=document.querySelector(`[data-widget-id="${CSS.escape(w.id)}"]`);
  if (node) { node.style.left=w.x+'px'; node.style.top=w.y+'px'; node.style.width=w.w+'px'; node.style.height=w.h+'px'; }
});
document.addEventListener('pointerup', e => {
  const d=state.drag; if (!d) return;
  state.drag=null;
  if (d.mode==='clear' && !d.moved) { state.selected=null; state.multiSelected=[]; render(); return; }
  if (d.mode==='marquee') {
    const page=state.pages.find(p=>p.id===d.pageId);
    if (page) { const m=state.marquee; state.multiSelected=page.widgets.filter(w=>
      w.x<m.x+m.w && w.x+w.w>m.x && w.y<m.y+m.h && w.y+w.h>m.y).map(w=>w.id); }
    state.marquee=null; markDirty('框选'); render(); return;
  }
  if (d.moved) {
    state.undo.push({label:d.label, snap:d.snap}); state.redo=[];
    if (state.undo.length>40) state.undo.shift();
    markDirty(d.label); render();
  }
});
document.addEventListener('keydown', e => {
  const typing=['INPUT','TEXTAREA','SELECT'].includes(document.activeElement?.tagName);
  if (e.key==='Escape') { if (state.dialog) closeDialog(); else if (state.armed) { state.armed=null; render(); } }
  if (typing) return;
  if ((e.ctrlKey||e.metaKey) && e.key.toLowerCase()==='s') { e.preventDefault(); handleAct('save',{}); }
  if ((e.ctrlKey||e.metaKey) && e.key.toLowerCase()==='z') { e.preventDefault(); e.shiftKey?redo():undo(); }
  if ((e.ctrlKey||e.metaKey) && e.key.toLowerCase()==='y') { e.preventDefault(); redo(); }
  if ((e.key==='Delete'||e.key==='Backspace') && state.selected?.kind==='widget') { e.preventDefault(); deleteSelected(); }
});
document.addEventListener('dragstart', e => {
  const el=e.target.closest('[data-asset]'); if (!el) return;
  e.dataTransfer.setData('text/plain', el.dataset.asset); e.dataTransfer.effectAllowed='copy';
});
document.addEventListener('dragover', e => { if (e.target.closest('.canvas-page')) e.preventDefault(); });
document.addEventListener('drop', e => {
  const pageEl=e.target.closest('.canvas-page'); if (!pageEl) return;
  e.preventDefault();
  const asset=e.dataTransfer.getData('text/plain'); const a=assetById(asset); if (!a) return;
  const page=state.pages.find(p=>p.id===pageEl.dataset.page); if (!page) return;
  const rect=pageEl.getBoundingClientRect(), scale=state.zoom/100;
  pushUndo('拖入图元 '+a.name);
  const w={id:uid('w'),assetId:a.id,name:a.name,x:Math.max(0,Math.round((e.clientX-rect.left)/scale-a.w/2)),
    y:Math.max(0,Math.round((e.clientY-rect.top)/scale-a.h/2)),w:a.w,h:a.h,binding:'未绑定'};
  page.widgets.push(w); state.selected={kind:'widget',id:w.id}; markDirty('拖入图元'); render(); toast('已拖入 '+a.name);
});
window.addEventListener('resize', () => {
  const compact=window.innerWidth<=1280;
  if (compact!==state.compact) { state.compact=compact; render(); }
});

function render() {
  if (state.screen==='welcome') renderWelcome(); else renderShell();
  renderDialog();
}

// 验证接口：只读快照，供原型交互验证脚本核对状态；不代表生产 API。
window.__proto = {
  state,
  snapshot: () => JSON.parse(JSON.stringify({
    screen:state.screen, workspace:state.workspace, project:state.project, dirty:state.dirty,
    tabs:state.tabs, activeTab:state.activeTab, selected:state.selected, pages:state.pages,
    types:state.types, instances:state.instances, dataSources:state.dataSources,
    points:state.points, connections:state.connections, issues:state.issues,
    validation:state.validation, dialog:state.dialog, releaseStep:state.releaseStep,
    armed:state.armed, zoom:state.zoom, undo:state.undo.length, redo:state.redo.length,
  })),
  reset: resetToWelcome,
};

render();
})();
