#pragma once

#include <QObject>
#include <QByteArray>
#include <QVariantList>
#include <QVariantMap>
#include <QStringList>
#include <QMap>
#include <memory>
#include <mutex>
#include <string>

// 前向声明（避免在 Qt 头文件中暴露完整依赖链）
namespace huayan::application::engineering { class IProjectService; }
namespace huayan::infrastructure::engineering { class ProjectRepository; class AssetRepository; }

/// @brief 工程文档控制器 — 离线模式下的工程 CRUD 桥接
///
/// V0.2 重构：由纯文件读写改为调用 IProjectService 接口（嵌入 ProjectServiceImpl）。
/// 内部持有 shared_ptr<IProjectService> 和 shared_ptr<ProjectRepository>，
/// 通过 Qt ↔ std 适配层将 QVariantMap 转换为领域模型后调用服务方法。
/// #1222 / HR-06：Designer 持久化 8 态 UX 契约的 canonical 枚举。
///
/// 应用层唯一状态面，Primary UX 只消费本枚举的稳定 token；技术细节
/// （path/reason/sourceIdentity/detail）在 `lastError` + `lastErrorDetail` 承载，
/// 不向 Primary UX 暴露内部实现 token。
enum class PersistenceState {
    CanonicalOpened,              ///< canonical-opened：canonical 文档已干净打开
    LegacyMigrationRequired,      ///< legacy-migration-required：需 legacy→canonical 迁移
    IdentityMappingRequired,      ///< identity-mapping-required：需授权 IdentityMap
    IdentityMappingConflict,      ///< identity-mapping-conflict：IdentityMap 冲突
    DeploymentMigrationRequired,  ///< deployment-migration-required
    UnsupportedVersion,           ///< unsupported-version
    InvalidOrCorruptProject,      ///< invalid|corrupt-project
    IoOrPrecommitFailure,         ///< io|known-precommit-failure：确定未提交，可安全重试
    RecoveryRequired,             ///< recovery-required：提交点可能已越过，禁止自动重试
};

/// 持久化状态 → 稳定 token（与 HR-06 冻结字面量一一对应）。
QString persistenceStateToken(PersistenceState state);

class ProjectDocumentController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastErrorDetail READ lastErrorDetail NOTIFY lastErrorChanged)
    Q_PROPERTY(QString persistenceState READ persistenceState NOTIFY persistenceStateChanged)
    Q_PROPERTY(bool recoveryRequired READ recoveryRequired NOTIFY persistenceStateChanged)
    Q_PROPERTY(bool canRetrySafely READ canRetrySafely NOTIFY persistenceStateChanged)
    // #1177 组态编辑：当前编辑工程文档是本会话唯一内存权威（project.pages[].items 形状）。
    // QML 只做投影与用户意图转发，不得再长期持有并反向拼装整份工程文档。
    Q_PROPERTY(QVariantMap editingDocument READ editingDocument NOTIFY editingDocumentChanged)
    Q_PROPERTY(bool hasEditingSession READ hasEditingSession NOTIFY editingDocumentChanged)
    // 每次受控变更 +1。QML 提交投影时必须携带其基于的修订号；过期投影被拒绝，
    // 防止陈旧 QML 缓存反向覆盖期间发生的属性/Binding 编辑。
    Q_PROPERTY(int editingRevision READ editingRevision NOTIFY editingRevisionChanged)
    // Session lifetime identity, independent of individual document revisions.
    Q_PROPERTY(qulonglong editingSessionGeneration READ editingSessionGeneration NOTIFY editingDocumentChanged)

public:
    explicit ProjectDocumentController(QObject *parent = nullptr);
    ~ProjectDocumentController() override;

    // ── 离线工程 CRUD ──
    // saveProject/exportProject：把 UI 投影组装为 canonical 文档并原子提交到 filePath。
    // 失败时返回 false 并更新 lastError/persistenceState；调用方必须据此区分两种失败：
    //   - IoOrPrecommitFailure：确定未提交，可安全重试（canRetrySafely == true）；
    //   - RecoveryRequired：提交结果未知，必须停止自动重试并交由用户恢复。
    // 成功不改变工程身份；既有目标保留 metadata.id，首次提交由 path-targeted seam 铸新身份。
    Q_INVOKABLE bool saveProject(const QString &filePath, const QVariantMap &document);
    Q_INVOKABLE bool exportProject(const QString &filePath, const QVariantMap &document);
    /// #1177：导出「当前已保存 canonical 工程文档的副本」（数据原样保真）。
    /// 不是 RuntimePackage：无 manifest/contentHash/签名/接纳，仅用于归档核对，
    /// 可被 Runtime `--project` 的 dev/compat 入口按内容读取。返回真实大小与 SHA-256。
    Q_INVOKABLE QVariantMap exportEngineeringCopy(const QString &sourcePath,
                                                  const QString &targetPath);
    /// #1177/#3077：把已保存 canonical 工程导出为正式 RuntimePackage
    /// （huayan-runtime-package/1.0，含 contentHash + manifestJson），供 publish 发布 UI 调用。
    /// 与 CLI --export-runtime-package 共用 buildRuntimePackage，产出逐字节一致的制品。
    /// 返回 { ok, size, contentHash, error }；解析失败/写入失败一律 fail-closed。
    Q_INVOKABLE QVariantMap exportRuntimePackage(const QString &sourcePath,
                                                 const QString &outPath);
    /// P0-F1: 正式发布（目录包）。以真实 validation blocker 阻断，调用唯一 FormalRuntimePackageProducer
    /// 生成正式 ReleaseBaseline + manifest + runtime-snapshot 目录包。返回
    /// { ok, packageDir, packageId, packageDigest, releaseBaselineId, error, errorCode, blockers }。
    Q_INVOKABLE QVariantMap publishFormalPackage(const QString &sourcePath,
                                                 const QString &outDir,
                                                 const QString &publishedBy);
    /// #1177 / PR #3097 B3: publish 正式发布（目录包）的真实正向链路。
    /// Designer 只消费由「受控签名器」在审批票验证后产出的已签名 release bundle，
    /// 用内嵌 PUBLIC key 独立验签并绑定到当前工程源（防重放），再交给同一
    /// FormalRuntimePackageProducer 冻结 #2966 目录包，最后由原生
    /// RuntimePackageAdmission 独立再接纳。Designer 全程不加载任何签名私钥。
    /// 返回 { ok, packageDir, packageId, packageDigest, releaseBaselineId, error, errorCode }。
    // Read-only check of saved bytes using the actual frozen /1 projection.
    // This is not approval, package creation, activation or a complete release check.
    Q_INVOKABLE QVariantMap checkReleaseProjection(const QString &sourcePath);
    Q_INVOKABLE QVariantMap publishSignedRuntimePackage(const QString &sourcePath,
                                                        const QString &outDir,
                                                        const QString &bundlePath);
    // loadProject：确定性分类输入；canonical-shaped 但损坏/缺 envelope/版本不支持的文档
    // fail-closed 返回空 map，绝不回退到 legacy 重解释。调用方须检查返回值与 persistenceState。
    Q_INVOKABLE QVariantMap loadProject(const QString &filePath);
    /// #1177 U3：按 projectId 解析该工程 canonical 文件的稳定落盘路径
    ///（AppData/huayan/designer/<projectId>.hy），供 Shell/画布读写用。
    Q_INVOKABLE QString projectFilePath(const QString &projectId) const;
    Q_INVOKABLE QVariantList componentMetadataCatalog() const;
    Q_INVOKABLE QVariantMap componentMetadataFor(const QString &type) const;

    // ── #1177 组态编辑：当前编辑工程文档的单一权威 ──
    // beginEditing：loadProject 成功后把整份 UI 投影交给 C++ 持有，此后所有编辑与保存
    // 都以本权威为准；QML 的 canvasWidgets / objectBindings / _loadedPages 只作投影缓存。
    Q_INVOKABLE bool beginEditing(const QVariantMap &document);
    // Industrial-object editing goes through the same revisioned ProjectDocument
    // authority as screens and bindings, not through a second QML model.
    // Only draft ObjectTypeDefinition / ObjectInstance are supported here.
    Q_INVOKABLE QVariantList editingObjectTypes() const;
    Q_INVOKABLE QVariantList editingObjectInstances() const;
    // Application definitions and engineering instances are distinct domain facts.
    // All three commands use the same expected-revision editing authority.
    Q_INVOKABLE QVariantList editingApplicationDefinitions() const;
    Q_INVOKABLE QVariantList editingApplicationInstances() const;
    Q_INVOKABLE QVariantMap createEditingApplicationDefinitionDraft(
        const QVariantMap &definition, int expectedRevision);
    Q_INVOKABLE QVariantMap instantiateEditingApplicationDraft(
        const QString &definitionId, const QString &version, const QString &name,
        int expectedRevision);
    Q_INVOKABLE QVariantMap assignEditingObjectToApplicationRole(
        const QString &applicationId, const QString &roleId,
        const QString &objectInstanceId, int expectedRevision);
    // One user operation, one editing revision: define a monitor application,
    // instantiate it and assign the first real industrial object atomically.
    Q_INVOKABLE QVariantMap createEditingMonitoringApplicationDraft(
        const QString &name, const QString &objectInstanceId,
        int maxObjects, int expectedRevision);
    // Create one stable engineering point and connect it to a measurement
    // member of an object assigned to this application. This is a design-time
    // unresolved connection, never a simulated or observed runtime value.
    Q_INVOKABLE QVariantMap createEditingMeasurementConnectionDraft(
        const QString &applicationId, const QString &objectInstanceId,
        const QString &memberId, const QString &pointName, int expectedRevision);
    Q_INVOKABLE QVariantList editingMeasurementConnections() const;
    // 按稳定 connectionId 编辑/删除设计期成员连接；点名点位可改，引用闭包与
    // 表现引用一并校验；陈旧/缺失/跨工程上下文一律拒绝（authority fail-closed）。
    Q_INVOKABLE QVariantMap updateEditingMeasurementConnectionDraft(
        const QString &connectionId, const QString &pointName, int expectedRevision);
    // 为某条成员连接配置真实 MQTT 数据来源身份 + 点位路径（tagPath）。
    // 与点位名分离：只改 connection.source 的 dataSourceId/tagPath，不动 pointId，
    // 也不置 resolution（配置有效 != 已连接/有现场值）。校验：来源存在且为已启用的
    // mqtt 源、tagPath 合法且不与另一条连接复用（两台泵来源身份必须独立）。
    Q_INVOKABLE QVariantMap configureEditingConnectionSource(
        const QString &connectionId, const QString &dataSourceId,
        const QString &tagPath, int expectedRevision);
    // Reversible source configuration removal: retain the member connection,
    // point identity and all presentation references. Never claim live data.
    Q_INVOKABLE bool clearEditingConnectionSource(
        const QString &connectionId, int expectedRevision);
    // Permanent delete requires explicit consent if presentation references
    // would also be removed. Default callers cannot silently lose references.
    Q_INVOKABLE bool removeEditingMeasurementConnectionDraft(
        const QString &connectionId, int expectedRevision,
        bool confirmPresentationRemoval = false);
    // 全工程跨页成员引用查询（权威投影）：不再由 QML 用 lastCanvasWidgets 猜测统计。
    Q_INVOKABLE QVariantList editingMemberPresentationRefs() const;
    // Bind a visual property to an already-authored application member
    // connection; never synthesize a live tag Binding or observed value.
    Q_INVOKABLE QVariantMap attachEditingMemberToWidgetDraft(
        const QString &pageId, const QString &widgetId,
        const QString &targetProperty, const QString &connectionId,
        int expectedRevision);
    // C03/C04: 同一属性同时存在普通点位绑定与设计期成员引用时，用户显式选择保留其一，
    // 在单一事务中移除另一来源并一次提交修订；取消或任一步失败保持原工程零变更。
    Q_INVOKABLE QVariantMap resolveEditingBindingSourceConflict(
        const QString &pageId, const QString &widgetId,
        const QString &targetProperty, const QString &mode,
        const QString &bindingId, const QString &refId, int expectedRevision);
    Q_INVOKABLE QVariantMap createEditingObjectTypeDraft(const QVariantMap &definition,
                                                         int expectedRevision);
    Q_INVOKABLE QVariantMap instantiateEditingObjectDraft(const QString &typeId,
                                                          const QString &typeVersion,
                                                          const QString &name,
                                                          const QVariantMap &parameterOverrides,
                                                          int expectedRevision);
    // S3 同型复用：一次受控提交生成独立新实例、角色分配、点/成员连接与画面表现引用。
    // 只继承 typeRef/memberId，不复制采集路径、观测值或质量；任一拒绝条件命中时不改权威。
    Q_INVOKABLE QVariantMap reuseObjectInstanceDraft(const QString &sourceObjectId,
                                                     const QString &applicationInstanceId,
                                                     const QString &roleId,
                                                     const QString &pageId,
                                                     const QString &newName,
                                                     const QVariantMap &parameterOverrides,
                                                     int expectedRevision);
    // 与上面同源同语义，额外接受按源连接 id 指定的新点位名称（确认前可编辑）。
    Q_INVOKABLE QVariantMap reuseObjectInstanceDraftNamed(const QString &sourceObjectId,
                                                          const QString &applicationInstanceId,
                                                          const QString &roleId,
                                                          const QString &pageId,
                                                          const QString &newName,
                                                          const QVariantMap &parameterOverrides,
                                                          const QVariantMap &pointNameOverrides,
                                                          int expectedRevision);
    // 编辑既有实例的可配置参数：绑定工程/对象/类型版本/预期修订，
    // 只允许定义许可的配置项，测量值不可写；陈旧或缺失上下文一律拒绝。
    Q_INVOKABLE QVariantMap updateEditingObjectInstanceDraft(
        const QString &instanceId, const QVariantMap &parameterOverrides, int expectedRevision);
    /// 兼容接口：仅用于会话初始化/迁移。正式保存路径禁止调用——它会整份覆盖权威。
    Q_INVOKABLE bool replaceEditingDocument(const QVariantMap &document);
    Q_INVOKABLE void endEditing();
    /// 按稳定 objectId 取当前对象的 canonical item（跨页查找，找不到返回空 map）。
    Q_INVOKABLE QVariantMap editingItem(const QString &objectId) const;
    Q_INVOKABLE QString allocateEditingItemId() const;
    // Kit insertion and its history commit the page and new independent tags together.
    // An unsupported asset or a changed document leaves the editing authority untouched.
    Q_INVOKABLE QVariantMap insertEditingAssetKit(const QString &pageId, const QString &kitId,
        const QString &kitVersion, const QString &instanceName, int x, int y, int expectedRevision);
    Q_INVOKABLE bool applyEditingAssetKitHistory(const QVariantMap &receipt, bool redo,
                                                int expectedRevision);
    // User-initiated canvas edits capture the exact canonical page items,
    // including field absence. History is conditional on the full document state.
    Q_INVOKABLE QVariantMap commitEditingCanvasItems(const QString &pageId,
        const QVariantList &items, int expectedRevision);
    Q_INVOKABLE bool applyEditingCanvasHistory(const QVariantMap &receipt, bool redo,
                                               int expectedRevision);
    /// 按 objectId 增量更新对象（patch 为 canonical item 字段，浅合并；properties 整体替换）。
    /// 成功后发 editingDocumentChanged，QML 据此刷新投影（含组件预览）。
    Q_INVOKABLE bool updateEditingItem(const QString &objectId, const QVariantMap &patch);
    /// 仅允许当前工程、唯一图元的已声明页面导航触发器；目标为唯一稳定页面 ID。
    Q_INVOKABLE QVariantMap editingPageActionContext(const QString &projectId,
                                                    const QString &objectId) const;
    Q_INVOKABLE bool editPageNavigationAction(const QString &projectId,
        const QString &objectId, const QString &trigger, const QString &targetPageId,
        bool remove, int expectedRevision);
    /// Explicit page-qualified action editing; legacy global identity remains fail-closed.
    Q_INVOKABLE QVariantMap editingPageActionContextInPage(const QString &projectId,
        const QString &ownerPageId, const QString &objectId) const;
    Q_INVOKABLE bool editPageNavigationActionInPage(const QString &projectId,
        const QString &ownerPageId, const QString &objectId, const QString &trigger,
        const QString &targetPageId, bool remove, int expectedRevision);
    /// 画布按对象稳定 ID 增量提交当前页（不再是整页无条件替换）：
    /// 以权威中同 ID item 为基线保留未知扩展字段，仅覆盖 UI 提供的键；
    /// expectedRevision 与当前修订不符时拒绝（陈旧投影 / 并发编辑冲突，fail-closed）。
    Q_INVOKABLE bool syncEditingPageItems(const QString &pageId, const QVariantList &items,
                                          int expectedRevision);
    /// Explicit user deletion of the final item on a page. A generic empty
    /// canvas projection must still be rejected by syncEditingPageItems.
    Q_INVOKABLE bool clearEditingPageItems(const QString &pageId, int expectedRevision);
    /// Canonical page lifecycle. Page identity and page list mutations are
    /// owned by the editing authority, not by temporary QML tab projections.
    /// A failed/stale operation leaves the editing document unchanged.
    Q_INVOKABLE QVariantMap addEditingPage(const QString &title, int expectedRevision);
    /// 复制一个画面为新的稳定页面：保留尺寸/图元配置与 Binding 来源，重新分配页面与图元
    /// 身份以避免冲突；不改变 entryPageId（不自动覆盖默认画面）。失败返回空 map。
    Q_INVOKABLE QVariantMap duplicateEditingPage(const QString &sourcePageId, int expectedRevision);
    Q_INVOKABLE bool removeEditingPage(const QString &pageId, int expectedRevision);
    Q_INVOKABLE bool renameEditingPage(const QString &pageId, const QString &title,
                                      int expectedRevision);
    Q_INVOKABLE bool setEditingEntryPage(const QString &pageId, int expectedRevision);
    // dataSources: data source definitions are Designer-owned content.data facts.
    // Updates target one stable source ID under the editing revision; connection
    // state and credentials are NOT created by Designer.
    Q_INVOKABLE QVariantMap addEditingDataSource(int expectedRevision);
    Q_INVOKABLE bool updateEditingDataSource(const QString &sourceId, const QString &field,
                                            const QVariant &value, int expectedRevision);
    Q_INVOKABLE bool removeEditingDataSource(const QString &sourceId, int expectedRevision);
    // Batch changes are either {sourceId, field, value} (same fields as the
    // existing editor) or {sourceId, operation: "remove"}. Preview is read-only;
    // commit revalidates against the same revision and applies once or not at all.
    // The result exposes structured, redacted differences and reference locations.
    Q_INVOKABLE QVariantMap previewEditingDataSourceChanges(
        const QVariantList &changes, int expectedRevision) const;
    Q_INVOKABLE QVariantMap commitEditingDataSourceChanges(
        const QVariantList &changes, int expectedRevision);
    // tags：Designer-owned 工程事实，QML projectTags 只读投影，不得整表回写。
    // Basic, canonical alarm condition editing and isolated trial (no live services).
    Q_INVOKABLE QVariantMap saveEditingAlarmCondition(const QString& ruleId,
        const QString& tagName, const QString& condition, const QString& thresholdText,
        int expectedRevision);
    Q_INVOKABLE QVariantMap trialEditingAlarmCondition(const QString& ruleId,
        const QString& sampleText, int expectedRevision) const;
    // 两个入口共用同一权威实现：QML 使用 addEditingTagDraft（稳定 id），
    // addEditingTag 保留 definition map 形式供契约测试与兼容调用。
    Q_INVOKABLE QVariantMap addEditingTagDraft(const QString &name, const QString &dataType,
                                               const QString &unit, const QString &description,
                                               int expectedRevision);
    Q_INVOKABLE QVariantMap addEditingTag(const QVariantMap &definition, int expectedRevision);
    /// 保存前把 QML 独有的编辑投影（尤其 objectBindings 合并出的 bindings/bindingModels）
    /// 作为受控补丁按 pageId/objectId 合并进权威；权威中 QML 未提供的页面、根字段、
    /// 对象未知扩展一律保留。expectedRevision 不符则拒绝，保存方须 fail-closed。
    Q_INVOKABLE bool applyUiProjectionPatch(const QVariantMap &uiDocument, int expectedRevision);
    /// 从权威直接落盘，不再由 QML 拼装整份 document。
    Q_INVOKABLE bool saveEditingProject(const QString &filePath);
    /// 组件属性编辑 schema：{type,title,properties:[{id,name,valueType,defaultValue,unit,kind}]}，
    /// 供右侧检查器按资产类型动态生成真实可编辑字段。
    Q_INVOKABLE QVariantMap componentSchemaFor(const QString &type) const;

    // ── 新增：工程版本管理（委托给 IProjectService） ──
    Q_INVOKABLE QVariantMap createProject(const QString &name, const QString &description, const QString &createdBy);
    /// 从随程序安装的只读 canonical 样例铸造一个**新的独立工程实例**：新身份 + 新可写路径 +
    /// 复制 content（画面/图元/绑定/模型），源工程一字不改。没有盲目全局替换 UUID：只有工程
    /// metadata 身份被重铸，页面/图元/点位 id 属于新工程内容原样保留。返回 {projectId,name,path}；
    /// 失败返回空并保留 lastError，不建立半截编辑会话。
    Q_INVOKABLE QVariantMap createProjectFromTemplate(const QString &sourcePath, const QString &name, const QString &createdBy);
    Q_INVOKABLE QVariantList listProjects();
    Q_INVOKABLE QVariantMap getProject(const QString &projectId);
    Q_INVOKABLE QVariantMap updateProjectModel(const QString &projectId, const QVariantMap &model, int baseRevision, const QString &changedBy, const QString &changeSummary);
    Q_INVOKABLE QVariantMap validateProject(const QString &projectId);
    /// #1177：Designer 生产校验的真实规则（只读 UI 工程投影，不改模型、不缓存假结果）。
    /// 返回 { ok, errors, warnings, infos, counts }；每条 issue 含
    /// level/code/message/pageId/objectId/sourceRef，供 validation 问题中心分级呈现。
    /// 与 validateProject(projectId) 的 offline baseline 分开：后者只判「工程非空」，
    /// 是发布服务缓存契约，不得当作 Designer 的校验结论。
    Q_INVOKABLE QVariantMap validateDesignerDocument(const QVariantMap &document);
    Q_INVOKABLE QVariantMap generateSnapshot(const QString &projectId);
    Q_INVOKABLE QVariantMap archiveProject(const QString &projectId);

    // ── #1222：canonical 持久化 seam（消费 #2684 三态 stable API）──
    /// canonical 保存：走 `saveProjectModelStable` 三态，不压扁 OutcomeUnknown。
    Q_INVOKABLE QVariantMap saveProjectModelCanonical(
        const QString &projectId, const QVariantMap &model, int baseRevision,
        const QString &changedBy, const QString &changeSummary);

    /// canonical 载入：canonical 输入 → 直接打开；legacy 输入 → **只报告**
    /// `legacy-migration-required`（不自动迁移、不写盘）。
    Q_INVOKABLE QVariantMap openProjectCanonical(const QString &filePath);

    /// #1222 R5：显式迁移确认（「转换并打开」）。仅在用户确认后调用，
    /// 执行 #960 转换 + 显式 IdentityMap + 原子提交 + reopen/verify。
    Q_INVOKABLE QVariantMap confirmLegacyMigration(
        const QString &filePath, const QString &migratedBy);

    // ── 资产目录桥接 ──
    Q_INVOKABLE QVariantList listAssets();
    Q_INVOKABLE QVariantMap getAsset(const QString &assetId);

    /// 暴露可复用资产目录（模板/套件/组件）给 Designer，作为“资产/构件拖拽复用”
    /// 能力（对标 LongWallMind6.0 无代码组态）的设计期入口。快照来自 canonical
    /// 工业资产 bootstrap（IndustrialAssetCatalog，最终由 ADR-HY-012 的 AssetPackage
    /// 加载链路替代）；控件现由 HyWorkspacePane → HyComponentLibraryPanel 消费。
    Q_INVOKABLE QVariantMap assetCatalog();
    // ZT-123: only inspect an explicitly identified saved canonical revision
    // and the verified installation catalog; does not mutate the edit session.
    Q_INVOKABLE QVariantMap analyzeAssetUpgradeImpact(const QString &filePath,
        const QString &projectId, const QString &revisionId, qlonglong revisionSequence,
        const QString &assetId, const QString &fromVersion, const QString &toVersion) const;
    Q_INVOKABLE QVariantMap compareAssetRecordVersions(const QString &assetId,
        const QString &fromVersion, const QString &toVersion) const;

    /// #1177 模型驱动复用：把"类型默认 → 实例继承 + 差异化覆盖"合并语义暴露给 QML。
    /// 传入类型默认 editableProperties（id->defaultValue）与 bindingModels（{sourceRef,targetProperty}），
    /// 以及实例差异化覆盖，返回有效 editableProperties / bindingModels（有效 = 类型默认 ∪ 实例覆盖）。
    /// 不改变 assetCatalog() 既有契约；本函数为增量加法，消费 ComponentInstanceMaterializer 引擎，
    /// 使画布落位的资产实例继承类型默认（而非逐 item 重写 copy-paste），并支持类型变更传播。
    Q_INVOKABLE QVariantMap materializeComponentInstance(
        const QVariantMap &typeEditableProperties,
        const QVariantList &typeBindingModels,
        const QVariantMap &propertyOverrides,
        const QVariantList &bindingOverrides);

    /// #1177 模型创作 UI（modelBrowser）：暴露本工程「正式拥有的本地定义」中的可复用类型
    /// （content.definitions 内的 componentTypes）。返回 { components: [...] }，与 assetCatalog()
    /// 同形状（id/type/name/category/defaultWidth/defaultHeight/bindingModels/defaultProperties/...），
    /// 使 library 组件库可直接合并这类用户定义类型，并复用实例化继承链路（同 B）。
    Q_INVOKABLE QVariantMap userComponentCatalog() const;
    /// 新增/更新一个用户定义可复用类型（按 id upsert）；内存权威，下一次 saveProject 经
    /// content.definitions 落盘。仅改工程本地定义，不动冻结的 assetCatalog() 输出。
    Q_INVOKABLE bool saveUserComponentType(const QVariantMap &def);
    /// 删除一个用户定义可复用类型（按 id）。
    Q_INVOKABLE bool removeUserComponentType(const QString &id);
    // #1177 模型创作 UI 打磨：拖拽排序 / 导出 / 导入 本工程用户定义类型（均为加法，不改冻结契约）。
    Q_INVOKABLE bool reorderUserComponentTypes(int from, int to);
    Q_INVOKABLE QString exportUserComponentTypes() const;
    Q_INVOKABLE bool importUserComponentTypes(const QString &json);
    // ── 工程打开事务（#1177 复核）：一次打开读取可能改用户构件目录/lastError/
    // persistenceState，而合法性核验或 beginEditing 之后才可能失败。此处在 loadProject
    // 之前快照全部易变权威状态：成功 commitOpenTransaction 丢弃快照；失败
    // rollbackOpenTransaction 无副作用地恢复（不标脏、不发 userComponentsChanged、
    // 不清空失败原因），由调用方在回滚后自行设置面向用户的错误。
    Q_INVOKABLE int beginOpenTransaction();
    Q_INVOKABLE void commitOpenTransaction(int token);
    Q_INVOKABLE void rollbackOpenTransaction(int token);
    // #1177 模型创作 UI 打磨：类型 JSON 导入/导出的本地文件读写工具（通用工具，纯本地文件）。
    Q_INVOKABLE bool writeTextFile(const QString &path, const QString &content);
    Q_INVOKABLE QString readTextFile(const QString &path);
    /// #1177 P0-B/P1：把 FileDialog 选中的 url（`file:///C:/x`、`file:///Users/x`、UNC 等）
    /// 在 C++ 边界用 QUrl::toLocalFile() 转换为本地路径，正确解码百分号转义并兼容
    /// Windows/macOS/Linux；避免在 QML 手动剥离 `file://` 前缀导致的相对路径/转义错误。
    Q_INVOKABLE QString urlToLocalFile(const QString &url) const;
    // Source identity of an existing local engineering file; empty on failure.
    Q_INVOKABLE QString canonicalProjectSourcePath(const QString &filePath) const;
    /// 只读文件存在性检查（最近工程列表标记失效文件用；无副作用、不写盘）。
    Q_INVOKABLE bool fileExists(const QString &filePath) const;
    // true: readable regular file; false: confirmed absent; invalid: uncertain/unavailable.
    Q_INVOKABLE QVariant recentFileAvailability(const QString &filePath) const;
    // Pure path projection; no mkdir or filesystem probe in recent-history refresh.
    Q_INVOKABLE QString recentProjectDefaultPath(const QString &projectId) const;
    // Bounded, single-worker asynchronous queue. Results belong to the requested generation.
    Q_INVOKABLE void requestRecentFileProbes(int generation, const QStringList &paths);
    Q_INVOKABLE QVariantMap takeRecentFileProbes();


    QVariantMap editingDocument() const { return m_editingDocument; }
    bool hasEditingSession() const { return !m_editingDocument.isEmpty(); }
    int editingRevision() const { return m_editingRevision; }
    qulonglong editingSessionGeneration() const { return m_editingSessionGeneration; }

    QString lastError() const;
    QString lastErrorDetail() const;
    QString persistenceState() const;
    bool recoveryRequired() const;
    bool canRetrySafely() const;

    /// #1222 test-only seam：注入已构造的 ProjectRepository，使持久化契约
    /// 可在不启动完整 Designer service 的情况下被验证。生产路径不使用。
    void setRepositoryForTesting(
        std::shared_ptr<huayan::infrastructure::engineering::ProjectRepository> repository);

signals:
    void lastErrorChanged();
    void persistenceStateChanged();
    void projectSaved(const QString &projectId);
    void projectLoaded(const QString &projectId);
    void validationCompleted(const QString &projectId, const QVariantMap &result);
    /// #1177 模型创作：用户定义可复用类型集合变化（modelBrowser/library 据此刷新）。
    void userComponentsChanged();
    /// 当前编辑文档发生任何增量变化时发出；QML 投影据此刷新。
    void editingDocumentChanged();
    /// 修订号变化单独通知：保存补丁等"内容等价但修订推进"的路径只发本信号，
    /// 避免保存动作触发画布重投影/反向同步循环。
    void editingRevisionChanged();

private:
    // Private state shared with the asynchronous recent-project worker.
    struct RecentProbeState {
        std::mutex mutex;
        int generation{0};
        QStringList pending;
        QVariantList completed;
        bool running{false};
    };
    std::shared_ptr<RecentProbeState> m_recentProbeState;
    struct OpenTransactionSnapshot {
        QVariantList userComponentTypes;
        bool hasLoadedDefinitions{false};
        bool userComponentTypesDirty{false};
        QVariantMap editingDocument;
        int editingRevision{0};
        QStringList deletedEditingPageIds;
        QString lastError;
        QString lastErrorDetail;
        PersistenceState persistenceState{PersistenceState::CanonicalOpened};
        // 工业模型创作状态同样会被 createProject/createProjectFromTemplate 清空。
        // 打开事务必须一并快照，失败回滚才能恢复旧工程的未保存模型编辑与基线签名。
        bool authorizedEditingSave{false};
        bool objectTypesDirty{false};
        bool objectInstancesDirty{false};
        bool applicationDefinitionsDirty{false};
        bool applicationInstancesDirty{false};
        bool measurementConnectionsDirty{false};
        QByteArray applicationDefinitionsBaseline;
        QByteArray applicationInstancesBaseline;
        QByteArray measurementConnectionsBaseline;
        QByteArray tagDefinitionsBaseline;
        QByteArray objectTypesBaseline;
        QByteArray objectInstancesBaseline;
    };
    QMap<int, OpenTransactionSnapshot> m_openTransactions;
    int m_nextOpenTransactionToken{1};

    void setLastError(const QString &message);
    void setPersistenceState(PersistenceState state, const QString &detail = QString());
    void ensureService();
    void initService();

    // Qt ↔ std 适配
    static std::string toStd(const QString &q);
    static QString fromStd(const std::string &s);

    QString m_lastError;
    QString m_lastErrorDetail;
    PersistenceState m_persistenceState = PersistenceState::CanonicalOpened;
    std::shared_ptr<huayan::application::engineering::IProjectService> m_projectService;
    std::shared_ptr<huayan::infrastructure::engineering::ProjectRepository> m_repository;
    std::shared_ptr<huayan::infrastructure::engineering::AssetRepository> m_assetRepository;

    // #1177 组态编辑：当前编辑工程的唯一内存权威（project.pages[].items 形状）。
    QVariantMap m_editingDocument;
    int m_editingRevision = 0;
    // Monotonic even if an open transaction rolls back a document revision.
    qulonglong m_editingSessionGeneration = 0;
    // Explicit page deletion is a structural user command, unlike a stale
    // UI page projection missing a page. Only a save of THIS editing authority
    // may apply these tombstones to the canonical presentation.
    QStringList m_deletedEditingPageIds;
    bool m_authorizedEditingSave = false;

    // #1177 模型创作：本工程正式拥有的本地可复用类型（content.definitions 内存权威）。
    QVariantList m_userComponentTypes;
    bool m_hasLoadedDefinitions{false};
    bool m_userComponentTypesDirty{false};
    void loadUserComponentTypesFromCanonical(const std::string &definitionsJson);
    // Exact subkey snapshots prevent overwriting concurrent changes in target .hy.
    bool m_objectTypesDirty{false};
    bool m_objectInstancesDirty{false};
    bool m_applicationDefinitionsDirty{false};
    bool m_applicationInstancesDirty{false};
    QByteArray m_applicationDefinitionsBaseline;
    QByteArray m_applicationInstancesBaseline;
    bool m_measurementConnectionsDirty{false};
    QByteArray m_measurementConnectionsBaseline;
    QByteArray m_tagDefinitionsBaseline;
    QByteArray m_objectTypesBaseline;
    QByteArray m_objectInstancesBaseline;
    void resetObjectDraftEditingBaseline();
    std::string serializeUserComponentTypes(const std::string &baselineDefinitionsJson) const;
    // #1177 版本化模板：把版本号补丁号 +1（解析失败则归零后自增）。
    QString bumpVersionPatch(const QString &ver) const;
};
