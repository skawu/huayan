---
doc_id: HY-ARCH-ASSET-074-B2A
title: 工业资产包 Linux 持柄读取 B2a 限定技术方案
locale: zh-CN
document_type: technical-proposal
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: draft
lifecycle: 草稿
implementation_scope: target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers: [software-design-owner, security-compliance-owner, qa-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: null
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#2697", "#1519", "#2401"]
generated_from: null
---

# 工业资产包 Linux 持柄读取 B2a 限定技术方案

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-ASSET-074-B2A | 1.0 | 草稿 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | null |
<!-- DOC-CONTROL:END -->

## 范围、现状及请求

本草案仅为 #74/SR13 下一独立技术片的实施审查，不扩大既有A1.3授权。真实B1 develop 5087441273da615c2a657087dfc67f14a911724c，已审候选 PR3138 tree3ccf2be0cd714ba65a5a8c6e5aca27f46914993f，禅道原生2716/2736及A1.3审定2707；B1定向85/85、原record102/102/domain19/19及正式24 success+1 optional skip。B1仅parsePhysicalManifest、isPhysicalResourcePath、verifyPhysicalResourceBytes（生产源码 assets service 内部静态库）：读取输入字节，不代表信任、授权、实际来源或产品接纳。A1.3精确批准1dbed1fc598c5a3259271595a8be85af308d394c保留，不改原草案或其PR3137。

B2a请求范围：可独立的 Linux 低层受控根句柄、严格持柄读取和局部身份一致性原语；在实际资格环境与合成根下自测。**内部封闭能力，不装配生产来源，不暴露任何应用/Designer/用户调用，不授予真实 ReadGrant、不接AssetService，不返回 PHYSICAL_ACCEPTED。** B2b真实来源/授权提供方、包目录闭包、B3 Windows、B4唯一应用门禁、C完整Case39矩阵仍独立审签。未知/不支持一律失败关闭，禁止回退到未经证明的路径拼接或兼容读取。

## 生产内部原语与职责

候选模块 `services/hy-service-engineering-asset/src/hyrootedphysicalreader.{h,cpp}` 与既有hy_asset_physical_manifest静态codec相邻，标准C++20，Linux专属实现编译保护，其他平台返回 NOT_VERIFIED，不启动Windows工作。入口仅项目内部（候选名 LinuxRootedReader）；不提供从路径构造的公开 API 或 root URI/string。构造参数须是已持有、由上层真实受权来源提供者传入的内部不可伪造目录fd能力（未来B2b装配），B2a测试fixture仅隔离根，不能自报根、签发许可或代人批准。保留自有dup并由RAII清理，不接管调用者fd；root句柄不等于授权，权限证明、根登记及真实主体留B2b。

- 先检查运行主体非root且无有效权限能力（不能确认则NOT_VERIFIED）；root fd必须是有效目录、fstat及fstatfs可真实核对。首片实际资格仅本地ext4、挂载nodev、真实 Linux 内核支持openat2；fstatfs的EXT4_SUPER_MAGIC仅可作交叉证据（ext2/3共同魔数，不独自证明ext4），必须用实际内核statx(rootfd,"",AT_EMPTY_PATH,STATX_MNT_ID)取得并检查返回mask包含mount ID，再与同一进程可信内核procfs的 /proc/self/mountinfo 中相同mount ID的实际filesystem type=ext4交叉核对，并用fstatvfs确认ST_NODEV；禁止仅凭装配自报类型。procfs或当前mount namespace的信任无法核实时直接失败关闭。检查读前后根身份、挂载标识和nodev；明确拒绝未资格化FUSE、网络、伪regular/proc等以及无法证实的挂载/FS；nodev不是唯一安全边界，也不能推导真实业务授权。敌对内核/特权管理员改变挂载语义不属于已证明范围。禁用未证明等价性的openat逐段fallback。
- 固定 manifest入口唯一 `asset-package.manifest.json`，其内部读取不接外部给的路径；资源必须来自B1严格解析后且isPhysicalResourcePath通过。路径是纯受控相对名、无NUL/链接、有限长度/深度；B1保留层级冲突与固定入口祖先拒绝，不在B2a另写一套词法。
- openat2 必须使用 RESOLVE_BENEATH|RESOLVE_NO_SYMLINKS|RESOLVE_NO_MAGICLINKS|RESOLVE_NO_XDEV，文件打开O_RDONLY|O_NONBLOCK|O_NOCTTY|O_CLOEXEC|O_NOFOLLOW；实际同一挂载的nodev前置、no-xdev，打开后立即fstat普通文件且nlink=1，拒绝目录/特殊/设备/链接；O_NONBLOCK仅限制FIFO等打开，不承诺普通文件I/O具有绝对可取消deadline。禁止读设备、FUSE或网络FS，不操作块设备和挂载，不允许为测试修改真实权限域。
- 读取前严格执行A1.3：manifest≤256KiB，resource按kind定义/文本≤1MiB、graphic≤8MiB，每包资源≤512，路径≤240 bytes、段≤64 bytes、深度≤8，单包依赖≤16；闭包≤16包、全局资源≤1024、原始内容含manifest累计≤64MiB、依赖深度≤8、引用边≤4096、全树目录条目≤2048。B2a实际落实独立内部不可复制ReadBudget上下文：每次读取前核B1声明size、实际fstat size、单件上限、资源/manifest计数与累计已消耗，使用减法剩余额度避免溢出；即使调用方直接构造未验证PhysicalResource或预算也须拒绝超限，不允许在内部调用之间重置budget或把声明值直接用于无界分配。全树目录条目/依赖图与跨包context由B2b/B4接续，无法知道的整包/闭包规模仅NOT VERIFIED，不冒充全包限制已实证。循环有界读取同一已打开fd、处理EINTR并按实际累计量/单调截止时间30s检查，拒绝短读/超额/额外尾字节、无法确认的超时；读取后再次核对 dev/ino/mode/nlink/size/mtime/ctime 和截止时间。不把单调检查宣称为强制终止阻塞I/O；若后续目标FS无法满足有限阻塞条件，需要独立隔离worker/终止方案另案审定。
- 在返回任何完整字节前，资源同fd bytes必须B1 verifyPhysicalResourceBytes 长度/摘要通过；manifest只解析为ParsedPhysicalManifest并产生 raw/canonical摘要（此阶段无授权锚所以不能判真）。允许 openat2 O_PATH 只读取名字当前元数据、核对同一 held fd身份（必须再次拒绝symlink/unknown文件类型、比较dev/ino），禁止用名称重新打开做实际读取/验证，任何观察到替换/竞态拒绝 SAFE failure，不把中途混读/局部结果交上层。根句柄被移名时对已持对象读取不逃逸；但根登记实际身份/命名集合改变、外部权限撤销仍需B2b真实权威复核。不可声称发现瞬间换后恢复的历史全部变化。
- 结果只返回内部未接纳的完整冻结 bytes+文件元数据/稳定错误（按RAII和最小错误通道封装，禁止调用方直接访问未校验的缓冲）。错误资源/manifest不返回部分可用bytes，不输出原始不可信路径、凭据或绝对目录。延续A5错误码：PATH_UNSAFE/RESOURCE_LIMIT/CONTENT_MISMATCH/RESOURCE_MISSING/IO_FAILURE/SNAPSHOT_CHANGED/DEADLINE_EXCEEDED/SOURCE_UNVERIFIED，B2a不发PHYSICAL_ACCEPTED。对全包bytes、目录清点及跨依赖闭包/最终一致性，以B2b/B4后续总事务包装；B2a单件原语不能被当整包接纳或实际授权。

## 测试出口与验收边界

一次标准C++20 定向目标 (test_engineering_asset_rooted_read_linux) 在真实可用Linux隔离目录，复用实际B1源码及两异质工程候选6真实资源；本地正例只确认rooted fd文件字节与B1摘要严格一致，非生产来源许可。负例：root fd不合格、未资格化FS、路径词法、空/缺失、父级逃逸、最终/中间symlink、mount crossing、hardlink、FIFO/目录、单件/累计预算、文件截断/增量、变更后身份或digest失败、根原路径重命名/替换（B2a预期：pinned根仍限制读旧对象、不逃逸；不能宣称能发现根登记路径替换或整个命名空间不变，根登记/撤销复核留B2b NOT VERIFIED）、资源替换及读后元数据变化、deadline预算测试（不以mock证明底层可中断）。全部失败不给上层部分bytes；无任何工程/资产仓变更、不连接组织服务/用户设备。运行实际条件不足的受限主体、真实根授权/撤销、完整目录闭包、Windows与生产发行路径保留NOT VERIFIED。无需重复执行B1原85/85与旧record全套；仅在本切片依赖改动/正式CI必要时运行受影响门禁。

### 已实际观测到的最小内核探针（非产品源码/非真实权限验收）

云端Linux6.18.64 x86_64 / uid1000 / CapEff 0 / 自有隔离ext4私有临时目录、nodev，临时目录自动清理。使用实际syscall openat2、真实文件与链接、实际路径replace、真实已有proc挂载边界，未操作块设备、未更改挂载，不连接真实业务根。输出原始可见执行日志复制SHA256 a2fd4d426bcb380d0fea9994aa8b7ed570cd25671c4120bb982f03b761316e8f 如下；这是工具终端输出的去敏复制，不冒称生产候选/原始制品日志。只证明选用原语有可行性，不能证明生产读完整事务、实际来源授权、真实跨平台/目标设备资格。

~~~text
PASS native ext4 test root nodev
REJECT ../outside.json EXDEV 18
PASS escape BENEATH
REJECT filelink ELOOP 40
PASS final symlink denied
REJECT dirlink/outside.json ELOOP 40
PASS intermediate symlink denied
PASS hard link denied from opened fd nlink
PASS FIFO nonblock open then reject by fstat
PASS ordinary file held
actual bytes hash cea23dd4b87e8b00d19fb9ccaaef93e97353c7353e2070f3baf05aeb3995dff4
PASS held fd unaffected by path swap; not proof unchanged namespace
PASS new name resolves substitute (never reopen for verify)
PASS pinned root unaffected by name replacement; root registry identity recheck still needed
REJECT proc EXDEV 18
PASS NO_XDEV crosses existing proc mount rejected
isolated kernel feasibility only 11 / 11
~~~

## 排期与开发容量

#74 现有实际 0.20h/剩3.92h；B2a估算上限3.5h，使用既有余量，不增加任务、重复估算或Local用量。12/29 S01原生挂起action2744记录24原任务19done/5pause、原实耗7.65h/余6.5h；其后原生保真移动已批准条件承接#10/#13至S02，原ID/SR47/32/负责人/暂停/实耗.46/.40和剩余1/1h以及实际开始均保留，分别计划1/7与1/8，真实#50/#51+R08前置不变。原生列表回读S02共17项，6wait/0doing，Cloud余38.42h、Local4.5h（合计42.92h，列表显示42.9），本期真实1.25h，S02原生总实耗显示2.1h含旧期历史.86h不能重复计入本期；Cloud 63h容量减38.42h+1.25h后余23.33h。Local4.5/4.5h、Human0。S01现22项、19done/3pause、0doing，剩4.5h等待Human R08；不无条件移入。当前12/29、B2a若获批准，按S02合理排期及原生恢复后实施，保留#74状态，不能因其完成而虚关闭#74。B2b真实来源授信与目录事务无法以B2原5h初估减去B2a 3.5h作为完整承诺；保留A1.3的其他阶段总框架Cloud约19h、Local约5h仅旧初估（包含已实施B1约4h初估），真实B2b/Windows/B4/C必须根据实际权威提供方、合格环境及边界重新估算与审签，不在S02已满Local容量中擅排。UI-first门禁始终不影响独立平台低层工作，但不允许借此开发Designer真实业务。

## 请求 Human

仅审定B2a上列内部Linux持柄、安全读取与局部一致性原语的实现和限定测试；不批准真实来源/授权配置、Windows资格、目录闭包/整包接纳、业务API、生产部署、B2b及后续B/C；最终任何代码另走精确develop-only审批，不授权合并本设计或发布。

## 相关文档与追踪

- [原生任务#74](https://openhuayan.chandao.net/task-view-74.html)、[SR13](https://openhuayan.chandao.net/story-view-13.html)、[Case39](https://openhuayan.chandao.net/testcase-view-39.html)
- A1.3 精确批准：[PR3137](https://github.com/skawu/huayan/pull/3137)，B1精确合入：[PR3138](https://github.com/skawu/huayan/pull/3138)
- Linux openat2、fstat、fstatvfs、open系统调用语义为真实实现依据；本文以实际隔离探针为可行性证据，不将单次结果外推为目标平台认证。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-12-29 | B2a 独立低层持柄读取技术合同及真实可行性证据 | 架构负责人 | 草稿 |
