// Designer 工程文档持久化边界：把 QML 的 QVariantMap 投影组装为 canonical 文档，
// 并只经 IProjectService / ProjectRepository 的 path-targeted seam 原子提交。
// 本文件是 UI 与工程事实源之间唯一的写入适配层；失败与恢复语义由
// persistenceState/lastError 承载，调用方不得自行判断提交是否落地。

#include "projectdocumentcontroller.h"
#include "hypageactionedit.h"
#include "objectdraftediting.h"
#include "applicationdraftediting.h"
#include "assetupgradeimpact.h"
#include "runtimepackageexporter.h"
#include "FormalRuntimePackageProducer.h"
#include "ReleaseAuthority.h"
#include "runtime_native/RuntimePackageAdmission.h"
#include "runtime_native/FormalRuntimeProjection.h"
#include "core/metadata/componentmetadata.h"
#include "core/services/hyalarmcondition.h"
#include <QLocale>
#include <cmath>

#include <filesystem>
#include <mutex>
#include <limits>

// 标准 C++ 后台服务依赖
#include <huayan/application/engineering/IProjectRepository.h>
#include <huayan/application/engineering/IProjectService.h>
#include <huayan/infrastructure/engineering/LegacyProjectConverter.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
// #1222 D2/D5：Designer 只消费 ProjectRepository 的正式 path-targeted seam。
// 不再 include test-only `ProjectRepositoryCompatProbe.h`，也不再自行编排
// serialize + physical commit（避免第二 persistence orchestration owner）。

// F4 的确定性形状分类 / IdentityMap 构造需要读取 legacy JSON DOM
#include <rapidjson/document.h>
// P0-4：权威 content.presentation 解析需原样保留数组/对象子结构
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <huayan/infrastructure/engineering/AssetRepository.h>
#include <huayan/application/assets/DesignerAssetCatalog.h>
#include "hydesignerassetpackagecatalog.h"
#include <huayan/application/assets/ComponentInstanceMaterializer.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QUuid>
#include "ProjectServiceImpl.h"
#include "AssetServiceImpl.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QThreadPool>
#include <QSet>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QSysInfo>
#include <QVariant>
#include <QString>
#include <QUrl>
#include <QUuid>
#include <algorithm>
#include <map>

#include <chrono>

namespace {

using huayan::application::engineering::ProjectWriteOutcome;

// #1177 projectSettings 部署目标：唯一合法的三个选项（与 HyProjectPanel.targetOptions 对齐）。
// 严格 fail-closed：仅接受 QString 且精确匹配其一；整数/空串/未知枚举一律不合法，
// 绝不用 toString() 把非字符串隐式转换成合法值，也不把未知字符串写进 canonical。
bool isValidDesignerTarget(const QVariant &value)
{
    if (value.metaType().id() != QMetaType::QString)
        return false;
    static const QStringList kAllowed{
        QStringLiteral("Designer"),
        QStringLiteral("Runtime Preview"),
        QStringLiteral("Touch HMI")};
    return kAllowed.contains(value.toString());
}

// #1177 旧工程 Theme 数据兼容：UI 只有在用户明确改过 Theme 时才提交
// {designerThemeIndex: 0..2}。索引必须是整型且在 projectSettings 三个选项范围内；
// 字符串/浮点/越界一律不构成合法编辑，禁止写入 canonical。
bool isThemePatchObject(const QVariant &value)
{
    if (value.metaType().id() != QMetaType::QVariantMap)
        return false;
    const QVariantMap patch = value.toMap();
    // UI 的受控补丁只含 designerThemeIndex 一个键；含 designerTarget 等的完整
    // theme 对象是工程事实而非补丁，二者必须区分，否则首次保存会被误判为补丁。
    return patch.size() == 1 && patch.contains(QStringLiteral("designerThemeIndex"));
}

// 索引本身合法（对象可含 designerTarget 等其它字段，editing 权威里就是完整对象）。
bool hasValidDesignerThemeIndex(const QVariant &value)
{
    if (value.metaType().id() != QMetaType::QVariantMap)
        return false;
    const QVariantMap theme = value.toMap();
    if (!theme.contains(QStringLiteral("designerThemeIndex")))
        return false;
    const QVariant index = theme.value(QStringLiteral("designerThemeIndex"));
    switch (index.metaType().id()) {
    case QMetaType::Int:
    case QMetaType::LongLong:
    case QMetaType::UInt:
    case QMetaType::ULongLong:
        break;
    default:
        return false;
    }
    bool ok = false;
    const qlonglong n = index.toLongLong(&ok);
    return ok && n >= 0 && n <= 2;
}

bool isValidDesignerThemePatch(const QVariant &value)
{
    return isThemePatchObject(value) && hasValidDesignerThemeIndex(value);
}

// B3（ADR-HY-012）：优先从安装目录下的 builtin 工业资产包离线解析目录快照，
// 多包加载（ADR-HY-012 / 路线图①「加载用户/行业资产包」）：扫描安装布局下
// assets/primitives/<industry>/catalog.json 的每个子目录作为一个 builtin 资产包，
// 离线解析后合并为单一只读目录投影；任一包解析/校验失败仅跳过该包。
// 包根候选复用 ComponentMetadataRegistry / WidgetMetaRegistry 的 4 级 appDir 策略。
QStringList resolveIndustrialAssetPackageDirs()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList baseCandidates = {
        appDir,
        QDir(appDir).filePath(QStringLiteral("..")),
        QDir(appDir).filePath(QStringLiteral("../..")),
        QDir(appDir).filePath(QStringLiteral("../../..")),
    };
    QStringList result;
    for (const auto& base : baseCandidates) {
        const QDir primitivesDir(QDir(base).filePath(QStringLiteral("assets/primitives")));
        if (!primitivesDir.exists()) {
            continue;
        }
        for (const auto& sub : primitivesDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QString pkgDir = primitivesDir.filePath(sub);
            if (QFile::exists(QDir(pkgDir).filePath(QStringLiteral("catalog.json")))) {
                const QString abs = QDir(pkgDir).canonicalPath();
                if (!abs.isEmpty() && !result.contains(abs)) {
                    result.append(abs);
                }
            }
        }
    }
    return result;
}

huayan::application::assets::DesignerAssetCatalogSnapshot resolveIndustrialAssetPackageCatalog(const QStringList& packageDirs,
    huayan::designer::assetimpact::ConflictKeys* componentConflicts = nullptr)
{
    huayan::application::assets::DesignerAssetCatalogSnapshot merged;
    for (const auto& dir : packageDirs) {
        if (auto pkg = huayan::designer::assets::makeDesignerAssetCatalogSnapshotFromPackage(dir)) {
            for (const auto& c : pkg->components) {
                merged.components.push_back(c);
            }
            for (const auto& k : pkg->kits) {
                merged.kits.push_back(k);
            }
            for (const auto& t : pkg->templates) {
                merged.templates.push_back(t);
            }
        }
    }
    const auto collapse = [](auto& entries) {
        for (const auto& key : huayan::application::assets::collapseVerifiedCatalogEntries(entries)) {
            qWarning() << "[AssetPackage] conflicting asset identity rejected:"
                       << QString::fromStdString(key.first) << QString::fromStdString(key.second);
        }
    };
    if (componentConflicts) {
        const auto keys = huayan::application::assets::collapseVerifiedCatalogEntries(merged.components);
        componentConflicts->insert(keys.begin(), keys.end());
    } else collapse(merged.components);
    collapse(merged.kits);
    collapse(merged.templates);
    return merged;
}

/// #1222 / HR-06：三态 → 应用层持久化状态的唯一映射。
///
/// `OutcomeUnknownRecoveryRequired` **绝不**降级为普通失败：它必须落到
/// `RecoveryRequired`，使 QML 能区分「确定未提交（可安全重试）」与
/// 「提交点可能已越过（须恢复流程）」。见 HR-02 blocker 1 / blocker 2。
constexpr bool isCommitUncommitted(ProjectWriteOutcome outcome) noexcept
{
    return outcome == ProjectWriteOutcome::PreCommitFailure;
}

constexpr bool isCommitOutcomeUnknown(ProjectWriteOutcome outcome) noexcept
{
    return outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 F1（P0 数据正确性）：QML QVariantMap → canonical ProjectModel
//
//  Round-1 缺陷：`saveProjectModelCanonical` 接收 `model` 却传
//  `ProjectModel{}` 给 `saveProjectModelStable`，而该 API **确实**使用传入
//  model（`doc.model = model; encodeModelToContent(doc)`）——因此会把空模型
//  持久化到 canonical content，造成用户编辑的静默数据丢失（HR-01
//  「fake-success empty project」）。
//
//  本段是 ONE 显式映射：按与 `encodeModelToContent`（M1~M6）一致的字段名做
//  **有界**读取；缺失字段保持默认空值，**不推断、不发明**工程事实。仅做
//  QML 值 → domain 结构的机械搬运，不承担语义决策。
// ───────────────────────────────────────────────────────────────────
std::string qs(const QVariant& v)
{
    return v.toString().toStdString();
}

/// std::string → QString（canonical → QML 方向）。
/// 不能复用 controller 的 private static `fromStd`（匿名命名空间不可见）。
QString qf(const std::string& s)
{
    return QString::fromStdString(s);
}

// Windows 上 std::filesystem::path(std::string) 按 ANSI 代码页解释字节，
// 而 QString::toStdString() 是 UTF-8：中文路径会变成乱码导致工程打不开。
// 统一用宽字符构造路径；非 Windows 平台用 UTF-8 字节。
std::filesystem::path toFsPath(const QString& q)
{
#ifdef _WIN32
    return std::filesystem::path(q.toStdWString());
#else
    const QByteArray utf8 = q.toUtf8();
    return std::filesystem::path(std::string(utf8.constData(), utf8.size()));
#endif
}

std::vector<std::string> stringList(const QVariant& v)
{
    std::vector<std::string> out;
    const QVariantList list = v.toList();
    out.reserve(static_cast<std::size_t>(list.size()));
    for (const QVariant& item : list) {
        out.push_back(qs(item));
    }
    return out;
}

std::vector<QVariantMap> mapList(const QVariant& v)
{
    std::vector<QVariantMap> out;
    const QVariantList list = v.toList();
    out.reserve(static_cast<std::size_t>(list.size()));
    for (const QVariant& item : list) {
        out.push_back(item.toMap());
    }
    return out;
}

huayan::domain::engineering::ProjectModel toCanonicalModel(const QVariantMap& model)
{
    // 注意：全局作用域存在同名 legacy Qt 类型 `ProjectModel`（core/project），
    // 因此此处一律显式限定 `huayan::domain::engineering::`。
    namespace de = huayan::domain::engineering;

    de::ProjectModel out;

    for (const QVariantMap& m : mapList(model.value("objects"))) {
        de::ModelObject o;
        o.id       = qs(m.value("id"));
        o.name     = qs(m.value("name"));
        o.type     = qs(m.value("type"));
        o.parentId = qs(m.value("parentId"));
        out.objects.push_back(std::move(o));
    }
    for (const QVariantMap& m : mapList(model.value("tagBindings"))) {
        de::ModelTagBinding b;
        b.tagId        = qs(m.value("tagId"));
        b.objectId     = qs(m.value("objectId"));
        b.propertyName = qs(m.value("propertyName"));
        b.adapterId    = qs(m.value("adapterId"));
        out.tagBindings.push_back(std::move(b));
    }
    for (const QVariantMap& m : mapList(model.value("pages"))) {
        de::ModelPage p;
        p.id           = qs(m.value("id"));
        p.title        = qs(m.value("title"));
        p.layoutPath   = qs(m.value("layoutPath"));
        p.componentIds = stringList(m.value("componentIds"));
        out.pages.push_back(std::move(p));
    }
    for (const QVariantMap& m : mapList(model.value("actions"))) {
        de::ModelAction a;
        a.id         = qs(m.value("id"));
        a.name       = qs(m.value("name"));
        a.actionType = qs(m.value("actionType"));
        a.targetId   = qs(m.value("targetId"));
        out.actions.push_back(std::move(a));
    }
    for (const QVariantMap& m : mapList(model.value("rules"))) {
        de::ModelRule r;
        r.id         = qs(m.value("id"));
        r.name       = qs(m.value("name"));
        r.ruleType   = qs(m.value("ruleType"));
        r.expression = qs(m.value("expression"));
        out.rules.push_back(std::move(r));
    }
    for (const QVariantMap& m : mapList(model.value("alarms"))) {
        de::ModelAlarm a;
        a.id          = qs(m.value("id"));
        a.name        = qs(m.value("name"));
        a.sourceTagId = qs(m.value("sourceTagId"));
        a.condition   = qs(m.value("condition"));
        a.severity    = qs(m.value("severity"));
        out.alarms.push_back(std::move(a));
    }
    for (const QVariantMap& m : mapList(model.value("trendConfigs"))) {
        de::ModelTrendConfig t;
        t.id                 = qs(m.value("id"));
        t.tagId              = qs(m.value("tagId"));
        t.sampleIntervalMs   = m.value("sampleIntervalMs", 1000).toInt();
        t.retentionPeriodSec = m.value("retentionPeriodSec", 3600).toInt();
        out.trendConfigs.push_back(std::move(t));
    }
    for (const QVariantMap& m : mapList(model.value("adapterMappings"))) {
        de::AdapterMapping a;
        a.adapterId    = qs(m.value("adapterId"));
        a.protocol     = qs(m.value("protocol"));
        a.mappedTagIds = stringList(m.value("mappedTagIds"));
        out.adapterMappings.push_back(std::move(a));
    }

    return out;
}

/// 用于 F1/F2 的「是否为空模型」判定：空模型提交属数据丢失风险，
/// 需显式拒绝而非静默写入空 content。
bool isEmptyModel(const huayan::domain::engineering::ProjectModel& m) noexcept
{
    return m.objects.empty() && m.tagBindings.empty() && m.pages.empty()
        && m.actions.empty() && m.rules.empty() && m.alarms.empty()
        && m.trendConfigs.empty() && m.adapterMappings.empty();
}

// ───────────────────────────────────────────────────────────────────
//  #1222 F4（修正）：canonical 形状的**确定性**判据（不试错、不靠异常回退）
//
//  canonical ProjectDocument 1.0.0 root 是严格 7 envelopes 中的
//  `schemaVersion + metadata + revision + content`（见
//  `ProjectRepository::serializeProject`）。而历史 Qt wrapper 使用
//  `documentVersion` / `documentType` / `project`。
//
//  Round-2 check 曾把 `documentVersion`/`documentType` 当作 canonical 标志，
//  属**判据反转**：合法 wrapper 会被误判为 canonical-shaped、canonical 读取
//  失败后被提前拒绝而到不了 #960。现改为：
//    * canonicalShaped  := 含 `schemaVersion` 且含 `content`
//    * historicalWrapper := 含 `documentVersion` 或 `documentType` 或 `project`
// ───────────────────────────────────────────────────────────────────
bool looksLikeCanonicalDocument(const std::string& json)
{
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) {
        return false;
    }
    // #1222 Round-3 finding 4：canonical 判据**不得过窄**，但也**不得过宽**。
    //
    // 判据以 **canonical 专属 envelope** 为准：`metadata` / `revision` / `content`
    // 三者是 canonical root 独有（legacy bare/wrapper 都不使用这些键）。
    // 只要出现其中**任一**即视为 canonical-shaped ⇒ 其后校验失败必须在
    // canonical 错误态 fail-closed，**绝不**回落 legacy 重解释（否则缺一个
    // envelope 的损坏 canonical 会被当旧格式接受）。
    //
    // 注意：**不能**用 `schemaVersion` 作判据——legacy 文档同样带
    // `schemaVersion`（#960 矩阵的 required legacy 字段），单独使用会把合法
    // legacy 误判为 canonical（Round-2 曾犯的镜像错误）。
    if (d.HasMember("metadata") || d.HasMember("revision")
        || d.HasMember("content")) {
        return true;
    }
    // `schemaVersion` 仅在**同时**具备另一 canonical 特征时才作为佐证：
    // 缺 `projectId`/`pages`（legacy 主体字段）而带 `schemaVersion` 的输入
    // 更可能是损坏 canonical，仍按 canonical-shaped fail-closed。
    const bool hasLegacyBody = d.HasMember("projectId") || d.HasMember("pages")
        || d.HasMember("project") || d.HasMember("documentVersion")
        || d.HasMember("documentType");
    return d.HasMember("schemaVersion") && !hasLegacyBody;
}

/// 支持的 legacy 输入形状（bare / historical Qt wrapper）。
bool looksLikeLegacyProject(const std::string& json)
{
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) {
        return false;
    }
    // bare legacy：顶层直接是 legacy project（`projectId` + `pages`）。
    const bool bare = d.HasMember("projectId")
        && d.HasMember("pages");
    // historical Qt wrapper：`project` 嵌套 + `documentVersion`/`documentType`。
    const bool wrapper = d.HasMember("project")
        || d.HasMember("documentVersion") || d.HasMember("documentType");
    return bare || wrapper;
}

/// 历史 Qt wrapper 标志（`documentVersion` / `documentType` / `project`）。
bool looksLikeHistoricalQtWrapper(const std::string& json)
{
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) {
        return false;
    }
    return d.HasMember("documentVersion") || d.HasMember("documentType")
        || d.HasMember("project");
}

// ───────────────────────────────────────────────────────────────────
//  #1222 Round-3 P0-5：canonical 输入的**确定性**失败分类（UX 稳定）
//
//  canonical-shaped 输入在 canonical 校验失败后必须落到**确定**的错误态：
//    * `unsupportedVersion` —— 携带可识别的 `schemaVersion` 且 != "1.0.0"
//      （未来/不支持版本；既不当作损坏，也绝不回落 legacy 重解释）；
//    * `invalidOrCorrupt`  —— 损坏 / 缺 envelope / 字段类型错误，或无法解析但
//      文本仍携带 canonical 专属标志（同属 canonical 错误态）；
//    * `notCanonical`      —— 不携带任何 canonical 专属标志（交 legacy 形状分类）。
// ───────────────────────────────────────────────────────────────────
enum class CanonicalInputClass { NotCanonical, UnsupportedVersion, InvalidOrCorrupt };

CanonicalInputClass classifyCanonicalInput(const std::string& json, QString* versionOut)
{
    rapidjson::Document d;
    if (d.Parse(json.c_str(), json.size()).HasParseError() || !d.IsObject()) {
        // 无法解析（或根不是对象）：文本仍携带 canonical 专属 envelope ⇒
        // 损坏 canonical，必须在 canonical 错误态 fail-closed。
        if (json.find("\"metadata\"") != std::string::npos
            || json.find("\"revision\"") != std::string::npos
            || json.find("\"content\"") != std::string::npos) {
            return CanonicalInputClass::InvalidOrCorrupt;
        }
        return CanonicalInputClass::NotCanonical;
    }
    const bool canonicalShaped = d.HasMember("metadata") || d.HasMember("revision")
        || d.HasMember("content");
    if (!canonicalShaped) {
        return CanonicalInputClass::NotCanonical;
    }
    // canonical-shaped ⇒ `schemaVersion` 必须存在且为字符串，否则损坏。
    if (!d.HasMember("schemaVersion") || !d["schemaVersion"].IsString()) {
        return CanonicalInputClass::InvalidOrCorrupt;
    }
    const std::string version(d["schemaVersion"].GetString(),
                              d["schemaVersion"].GetStringLength());
    if (version != "1.0.0") {
        if (versionOut != nullptr) {
            *versionOut = QString::fromUtf8(version.c_str(),
                                            static_cast<int>(version.size()));
        }
        return CanonicalInputClass::UnsupportedVersion;
    }
    // schemaVersion=1.0.0 仍无法通过 canonical 校验 ⇒ 缺 envelope / 类型错误 /
    // 语义无效：确定性归为损坏，不回落 legacy。
    return CanonicalInputClass::InvalidOrCorrupt;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 F4：确定性 legacy 形状分类（不试错、不猜测）
//
//  HR-02 冻结：「canonical-shaped invalid input never falls back to legacy;
//  distinguish HistoricalQtWrapper vs BareLegacyProjectV0」。
//  调用方向已先尝试 canonical 解析；本函数只在 canonical 解析**失败**后运行，
//  因此只需区分两种 legacy 形状。
// ───────────────────────────────────────────────────────────────────
huayan::infrastructure::engineering::LegacySourceShape
classifyLegacyShape(const std::string& json)
{
    using huayan::infrastructure::engineering::LegacySourceShape;
    // 单一确定性判据：根对象是否含嵌套 `"project"` 键（历史 Qt wrapper 特征）。
    // 使用不受格式影响的扫描：解析失败或不可判定时按 BareLegacyProjectV0，
    // 由其后的 converter 做确定性拒绝（而非在此发明第三种形状）。
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) {
        return LegacySourceShape::BareLegacyProjectV0;
    }
    if (d.HasMember("project") && d["project"].IsObject()) {
        return LegacySourceShape::HistoricalQtWrapper;
    }
    return LegacySourceShape::BareLegacyProjectV0;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 F4：构造显式 IdentityMap
//
//  HR-02：「build one explicit Project/Page IdentityMap for the migration
//  attempt」。target 必须是 **canonical CanonicalId**（小写 RFC 9562 UUID）——
//  故此处仅对**非 canonical** 的 legacy id 生成 canonical 目标（使用 domain
//  自身的 `generateCanonicalId`，不发明 id 规则）；已是 canonical 的 id 保持
//  identity-preserving，由 converter 自行判定 IDENTITY_PRESERVED。
//  不 slug、不 hash、不静默替换。
// ───────────────────────────────────────────────────────────────────
std::vector<huayan::infrastructure::engineering::LegacyIdentityMapping>
buildExplicitIdentityMap(const std::string& json,
                         huayan::infrastructure::engineering::LegacySourceShape shape)
{
    using huayan::infrastructure::engineering::LegacyIdentityMapping;
    using huayan::infrastructure::engineering::LegacySourceShape;
    using huayan::domain::engineering::generateCanonicalId;
    using huayan::domain::engineering::isCanonicalId;

    std::vector<LegacyIdentityMapping> map;
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) {
        return map;
    }

    // 定位 legacy project 主体（wrapper 形状下位于嵌套 `project`）。
    const rapidjson::Value* root = &d;
    if (shape == LegacySourceShape::HistoricalQtWrapper
        && d.HasMember("project") && d["project"].IsObject()) {
        root = &d["project"];
    }

    // project 身份：legacy `projectId` → canonical UUID（非 canonical 时）。
    if (root->HasMember("projectId") && (*root)["projectId"].IsString()) {
        const std::string legacyId = (*root)["projectId"].GetString();
        if (!legacyId.empty() && !isCanonicalId(legacyId)) {
            map.push_back({legacyId, generateCanonicalId().value, "project"});
        }
    }
    // page 身份：逐页复用既有 id；非 canonical 时映射到新 canonical UUID
    // （IdentityMap(page) rewrite per item id）。
    if (root->HasMember("pages") && (*root)["pages"].IsArray()) {
        for (const auto& p : (*root)["pages"].GetArray()) {
            if (p.IsObject() && p.HasMember("id") && p["id"].IsString()) {
                const std::string pageId = p["id"].GetString();
                if (!pageId.empty() && !isCanonicalId(pageId)) {
                    map.push_back({pageId, generateCanonicalId().value, "page"});
                }
            }
        }
    }
    return map;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 F2：canonical ProjectDocument → QML QVariantMap（载入方向）
//
//  与 `toCanonicalModel` 严格互逆：使 ordinary open 读到的 canonical 文档
//  能在 QML 侧得到与既有 legacy 读取一致的形状（project.pages / objects /
//  schemaVersion / metadata 等），从而无需改动 QML 消费代码。
// ───────────────────────────────────────────────────────────────────
// #1222 Round-3 P0-4 前向声明（定义见文件末尾匿名命名空间内）。
QVariantList parsePresentationPages(const QString& presentationJson);
QVariantMap parsePresentationFacts(const QString& presentationJson);
// #1222 Round-3 Convergence F3：opaque slot owning-domain 事实投影（前向声明）。
QVariantMap parseOwnedSlotFacts(const QString& slotJson,
                                const char* const* ownedKeys, std::size_t keyCount);

QVariantMap canonicalDocumentToQt(
    const huayan::domain::engineering::ProjectDocument& doc)
{
    QVariantMap project;
    // #1222 Round-3 blocker 3：Project 身份必须投影出去，否则 QML 的下一次保存
    // 拿不到 projectId ⇒ 身份丢失（并触发普通保存铸新身份）。
    project["projectId"] = qf(doc.metadata.id.value);
    project["schemaVersion"] = qf(doc.schemaVersion);
    project["name"] = qf(doc.metadata.name);
    project["description"] = qf(doc.metadata.description);
    // QML 侧消费字符串时间戳；canonical 存 int64 epoch 秒，此处转换。
    project["createdAt"] = QString::number(doc.metadata.createdAt);
    project["modifiedAt"] = QString::number(doc.metadata.updatedAt);
    project["version"] = qf(doc.metadata.version);

    QVariantList objects;
    for (const auto& o : doc.model.objects) {
        QVariantMap m;
        m["id"] = qf(o.id);
        m["name"] = qf(o.name);
        m["type"] = qf(o.type);
        m["parentId"] = qf(o.parentId);
        objects.append(m);
    }
    project["objects"] = objects;

    // #1222 Round-3 P0-4：pages **优先取自权威 `content.presentation`**
    // （真实 QML canvas 事实），仅在无法解析时才回落到兼容镜像 `doc.model.pages`
    // （lossy：只有 id/title/layoutPath/componentIds，不含完整 items）。
    QVariantList pages;
    const QVariantList authoritativePages =
        parsePresentationPages(qf(doc.content.presentation));
    if (!authoritativePages.isEmpty()) {
        pages = authoritativePages;
    } else {
        for (const auto& p : doc.model.pages) {
            QVariantMap m;
            m["id"] = qf(p.id);
            m["title"] = qf(p.title);
            m["layoutPath"] = qf(p.layoutPath);
            QVariantList ids;
            for (const auto& c : p.componentIds) ids.append(qf(c));
            m["componentIds"] = ids;
            pages.append(m);
        }
    }
    project["pages"] = pages;

    // #1222 Round-3 P0-4：从权威 presentation 提取 entryPageId / designResolution /
    // theme，供真实 QML canvas 使用（不再只依赖 lossy 派生 model）。
    {
        const QVariantMap presentationFacts =
            parsePresentationFacts(qf(doc.content.presentation));
        if (presentationFacts.contains(QStringLiteral("entryPageId"))) {
            project["entryPageId"] =
                presentationFacts.value(QStringLiteral("entryPageId"));
        } else if (!pages.isEmpty()) {
            project["entryPageId"] =
                pages.first().toMap().value(QStringLiteral("id"));
        }
        if (presentationFacts.contains(QStringLiteral("designResolution"))) {
            project["designResolution"] =
                presentationFacts.value(QStringLiteral("designResolution"));
        }
        if (presentationFacts.contains(QStringLiteral("theme"))) {
            project["theme"] = presentationFacts.value(QStringLiteral("theme"));
        }
        if (presentationFacts.contains(QStringLiteral("target"))) {
            project["target"] = presentationFacts.value(QStringLiteral("target"));
        }
    }

    // #1222 Round-3 Convergence（HR-05 F3）：canonical owning domain
    // （`content.data` / `content.monitoring`）的 Designer-owned 事实必须**确定性投影**
    // 进真实 UI 状态，而不是只靠兼容镜像 ProjectModel。`tags`/`dataSources`/
    // `alarmRules`/`trendConfigs` 以结构化值抵达 UI（缺失即不出现，不发明默认值）。
    {
        static const char* kDataOwned[] = {"tags", "dataSources"};
        const QVariantMap dataFacts =
            parseOwnedSlotFacts(qf(doc.content.data), kDataOwned, 2);
        for (auto it = dataFacts.constBegin(); it != dataFacts.constEnd(); ++it) {
            project[it.key()] = it.value();
        }
        static const char* kMonitoringOwned[] = {"alarmRules", "trendConfigs"};
        const QVariantMap monitoringFacts =
            parseOwnedSlotFacts(qf(doc.content.monitoring), kMonitoringOwned, 2);
        for (auto it = monitoringFacts.constBegin(); it != monitoringFacts.constEnd(); ++it) {
            project[it.key()] = it.value();
        }
    }

    QVariantList tagBindings;
    for (const auto& b : doc.model.tagBindings) {
        QVariantMap m;
        m["tagId"] = qf(b.tagId);
        m["objectId"] = qf(b.objectId);
        m["propertyName"] = qf(b.propertyName);
        m["adapterId"] = qf(b.adapterId);
        tagBindings.append(m);
    }
    project["tagBindings"] = tagBindings;

    // #1222 R3：必须投影**全部**已映射的 ProjectModel 域，否则 open→edit→save
    // 会因下一轮 toCanonicalModel 读到空值而**擦除**这些 canonical 域。
    QVariantList actions;
    for (const auto& a : doc.model.actions) {
        QVariantMap m;
        m["id"] = qf(a.id);
        m["name"] = qf(a.name);
        m["actionType"] = qf(a.actionType);
        m["targetId"] = qf(a.targetId);
        actions.append(m);
    }
    project["actions"] = actions;

    QVariantList rules;
    for (const auto& r : doc.model.rules) {
        QVariantMap m;
        m["id"] = qf(r.id);
        m["name"] = qf(r.name);
        m["ruleType"] = qf(r.ruleType);
        m["expression"] = qf(r.expression);
        rules.append(m);
    }
    project["rules"] = rules;

    QVariantList alarms;
    for (const auto& a : doc.model.alarms) {
        QVariantMap m;
        m["id"] = qf(a.id);
        m["name"] = qf(a.name);
        m["sourceTagId"] = qf(a.sourceTagId);
        m["condition"] = qf(a.condition);
        m["severity"] = qf(a.severity);
        alarms.append(m);
    }
    project["alarms"] = alarms;

    QVariantList trendConfigs;
    for (const auto& t : doc.model.trendConfigs) {
        QVariantMap m;
        m["id"] = qf(t.id);
        m["tagId"] = qf(t.tagId);
        m["sampleIntervalMs"] = t.sampleIntervalMs;
        m["retentionPeriodSec"] = t.retentionPeriodSec;
        trendConfigs.append(m);
    }
    project["trendConfigs"] = trendConfigs;

    QVariantList adapterMappings;
    for (const auto& a : doc.model.adapterMappings) {
        QVariantMap m;
        m["adapterId"] = qf(a.adapterId);
        m["protocol"] = qf(a.protocol);
        QVariantList ids;
        for (const auto& t : a.mappedTagIds) ids.append(qf(t));
        m["mappedTagIds"] = ids;
        adapterMappings.append(m);
    }
    project["adapterMappings"] = adapterMappings;

    QVariantMap out;
    out["project"] = project;
    out["documentVersion"] = qf(doc.schemaVersion);
    out["documentType"] = QStringLiteral("huayan-project");
    // #1222 Round-3 blocker 3：把 canonical `content` 的权威 envelopes 原样投影，
    // 使真实 presentation/data/monitoring 事实（含完整 pages/items）经
    // C++→QML→save 流不丢失——canonical content 是权威真值，兼容镜像
    // （derived ProjectModel）只作补充。普通保存时该 content 会被原样回写。
    // 12 个 canonical slot 必须全部原样进入编辑会话；只投影 6 个会让
    // behavior/semantics 等在 open→edit→save 时被当作缺失而擦除。
    QVariantMap content;
    for (const char* slot : huayan::domain::engineering::EngineeringContent::kCanonicalSlotNames) {
        const QByteArray key = QByteArray(slot);
        const std::string* source = nullptr;
        if (key == "settings") source = &doc.content.settings;
        else if (key == "definitions") source = &doc.content.definitions;
        else if (key == "objects") source = &doc.content.objects;
        else if (key == "applications") source = &doc.content.applications;
        else if (key == "presentation") source = &doc.content.presentation;
        else if (key == "data") source = &doc.content.data;
        else if (key == "behavior") source = &doc.content.behavior;
        else if (key == "monitoring") source = &doc.content.monitoring;
        else if (key == "semantics") source = &doc.content.semantics;
        else if (key == "resources") source = &doc.content.resources;
        else if (key == "releaseConfig") source = &doc.content.releaseConfig;
        else if (key == "provenance") source = &doc.content.provenance;
        if (source && !source->empty()) content[QString::fromLatin1(slot)] = qf(*source);
    }
    out["canonicalContent"] = content;
    return out;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 Round-3 P0-4/P0-3：canonical JSON ↔ QVariant **忠实**互转
//
//  QML canvas 消费的是结构化 pages/items（`loadComponents(page.items)` 逐项
//  读取 geometry/properties/bindings/actions），因此权威 presentation 必须以
//  **结构化 QVariant** 抵达 QML，而不能只是 JSON 文本；反向（保存）同样需要把
//  UI 的结构化编辑序列化回 canonical JSON。两侧都只做忠实转换：不发明、不推断、
//  不丢字段（未知/opaque key 原样往返）。
// ───────────────────────────────────────────────────────────────────
bool parseExactNonNegativeRevisionSequence(const QByteArray& bytes, qint64& out)
{
    rapidjson::Document doc;
    if (doc.Parse(bytes.constData(), bytes.size()).HasParseError() || !doc.IsObject())
        return false;
    if (!doc.HasMember("revision") || !doc["revision"].IsObject())
        return false;
    const rapidjson::Value& rev = doc["revision"];
    if (!rev.HasMember("sequence")) return false;
    const rapidjson::Value& seq = rev["sequence"];
    if (seq.IsInt()) out = seq.GetInt();
    else if (seq.IsUint()) out = static_cast<qint64>(seq.GetUint());
    else if (seq.IsInt64()) out = seq.GetInt64();
    else if (seq.IsUint64()) {
        if (seq.GetUint64() > static_cast<std::uint64_t>(std::numeric_limits<qint64>::max()))
            return false;
        out = static_cast<qint64>(seq.GetUint64());
    } else return false;
    return out >= 0;
}

QVariant jsonValueToVariant(const rapidjson::Value& v)
{
    if (v.IsString()) {
        return QString::fromUtf8(v.GetString(),
                                 static_cast<int>(v.GetStringLength()));
    }
    if (v.IsBool()) {
        return v.GetBool();
    }
    if (v.IsInt()) {
        return v.GetInt();
    }
    if (v.IsInt64()) {
        return QVariant::fromValue(v.GetInt64());
    }
    if (v.IsUint()) {
        return static_cast<uint>(v.GetUint());
    }
    if (v.IsUint64()) {
        return QVariant::fromValue(v.GetUint64());
    }
    if (v.IsDouble()) {
        return v.GetDouble();
    }
    if (v.IsArray()) {
        QVariantList list;
        for (const auto& e : v.GetArray()) {
            list.append(jsonValueToVariant(e));
        }
        return list;
    }
    if (v.IsObject()) {
        QVariantMap map;
        for (auto it = v.MemberBegin(); it != v.MemberEnd(); ++it) {
            map[QString::fromUtf8(it->name.GetString(),
                                  static_cast<int>(it->name.GetStringLength()))]
                = jsonValueToVariant(it->value);
        }
        return map;
    }
    return QVariant();
}

void variantToJsonValue(const QVariant& value, rapidjson::Value& out,
                        rapidjson::Document::AllocatorType& alloc)
{
    switch (value.typeId()) {
    case QMetaType::Bool:
        out.SetBool(value.toBool());
        return;
    case QMetaType::Int:
        out.SetInt(value.toInt());
        return;
    case QMetaType::UInt:
        out.SetUint(value.toUInt());
        return;
    case QMetaType::LongLong:
        out.SetInt64(static_cast<int64_t>(value.toLongLong()));
        return;
    case QMetaType::ULongLong:
        out.SetUint64(static_cast<uint64_t>(value.toULongLong()));
        return;
    case QMetaType::Double:
        out.SetDouble(value.toDouble());
        return;
    case QMetaType::QString: {
        const QByteArray b = value.toString().toUtf8();
        out.SetString(b.constData(), static_cast<rapidjson::SizeType>(b.size()),
                      alloc);
        return;
    }
    case QMetaType::QVariantList: {
        out.SetArray();
        const QVariantList list = value.toList();
        for (const QVariant& e : list) {
            rapidjson::Value item;
            variantToJsonValue(e, item, alloc);
            out.PushBack(item, alloc);
        }
        return;
    }
    case QMetaType::QVariantMap: {
        out.SetObject();
        const QVariantMap map = value.toMap();
        for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
            const QByteArray k = it.key().toUtf8();
            rapidjson::Value key(k.constData(),
                                 static_cast<rapidjson::SizeType>(k.size()), alloc);
            rapidjson::Value member;
            variantToJsonValue(it.value(), member, alloc);
            out.AddMember(key, member, alloc);
        }
        return;
    }
    default:
        break;
    }
    if (value.isNull()) {
        out.SetNull();
        return;
    }
    // 其它类型一律按字符串忠实落盘（绝不为未知类型静默丢字段）。
    const QByteArray b = value.toString().toUtf8();
    out.SetString(b.constData(), static_cast<rapidjson::SizeType>(b.size()), alloc);
}

// ───────────────────────────────────────────────────────────────────
//  #1222 Round-3 P0-3：从 canonical Authority 出发合并 Designer-owned 编辑
//
//  既有 canonical 目标的 `presentation` 是**权威基底**；这里只把 QML 当前状态
//  中 Designer 拥有的事实合并进去（page 级 key 以 UI 为准，`items` 整组由 UI
//  拥有），并**完整保留** canonical 中未被 UI 表示的部分：`data`/`monitoring`/
//  `objects` 等无关 slot、opaque/未知 key、以及本次未被编辑的 page 及其 items。
//  既**不**采用「陈旧 canonical 快照」（丢弃用户编辑），也**不**用 lossy 派生
//  ProjectModel 覆盖 canonical。
// ───────────────────────────────────────────────────────────────────
// #1177 ENG-P0：绑定编辑落盘——把画布 item 的「简单绑定 bindings」（bindings 绑定面板经壳共享
// objectBindings 写入的 objectId→Tag 数组）合并进「正式 bindingModels」（运行时消费的权威绑定
// 集合）。这样用户在 bindings 面板创建的 Tag 绑定，保存后也进入 canonical 正式绑定集合，经重开/导出
// 被运行时加载并驱动控件；而非仅停留在 Designer 内部的简单 bindings。
// 合并规则：按 targetProperty 对齐——正式 bindingModels 优先保留其 id（避免重开产生重复模型）；
// 简单 bindings 以同 targetProperty 覆盖（用户最后经 bindings 编辑的绑定为权威）；简单绑定独有的
// targetProperty 追加为正式模型（id 采用 deriveBindingModels 约定 widgetId-binding-<targetProperty>）。
// 不改动既有 bindings 字段（向后兼容），亦不删除任何正式模型。
static void foldItemSimpleBindingsIntoBindingModels(
    rapidjson::Value& item, rapidjson::Document::AllocatorType& alloc)
{
    if (!item.IsObject())
        return;
    if (!item.HasMember("bindings") || !item["bindings"].IsArray())
        return;

    rapidjson::Value* bm = item.HasMember("bindingModels") ? &item["bindingModels"] : nullptr;
    if (!bm || !bm->IsArray()) {
        item.AddMember(rapidjson::Value("bindingModels", alloc),
                       rapidjson::Value(rapidjson::kArrayType), alloc);
        bm = &item["bindingModels"];
    }

    std::map<QString, rapidjson::SizeType> byTarget;
    for (rapidjson::SizeType i = 0; i < bm->Size(); ++i) {
        const rapidjson::Value& m = (*bm)[i];
        if (m.IsObject() && m.HasMember("targetProperty") && m["targetProperty"].IsString()) {
            byTarget[QString::fromUtf8(m["targetProperty"].GetString(),
                                       static_cast<int>(m["targetProperty"].GetStringLength()))] = i;
        }
    }

    const QString widgetId =
        (item.HasMember("id") && item["id"].IsString())
            ? QString::fromUtf8(item["id"].GetString(),
                                static_cast<int>(item["id"].GetStringLength()))
            : QStringLiteral("widget");

    // 简单绑定会覆盖的已知键：复制既有正式模型时跳过，稍后显式设置，避免重复成员断言。
    // #3073：enabled / transformExpression 是「正式 bindingModels 拥有、而简单 bindings
    // 投影通常不含」的字段。若列入覆盖键，会在复制既有正式模型时被跳过、再被下方
    // 无条件默认值覆盖，导致 enabled=false 被翻转为 true、transform 被清空。
    // 故二者不列入覆盖键（从既有正式模型原样保留），仅在简单绑定**显式**提供时才覆盖。
    auto isOverriddenKey = [](const QString& mk) {
        return mk == QStringLiteral("id") || mk == QStringLiteral("sourceType") ||
               mk == QStringLiteral("sourceRef") || mk == QStringLiteral("sourcePath") ||
               mk == QStringLiteral("targetProperty") || mk == QStringLiteral("options");
    };

    auto setStr = [&](rapidjson::Value& model, const char* key, const QString& val) {
        rapidjson::Value k(key, alloc);
        const QByteArray vb = val.toUtf8();
        rapidjson::Value v(vb.constData(), static_cast<rapidjson::SizeType>(vb.size()), alloc);
        if (model.HasMember(k)) model[k] = v;
        else model.AddMember(k, v, alloc);
    };

    for (const rapidjson::Value& sb : item["bindings"].GetArray()) {
        if (!sb.IsObject())
            continue;
        if (!sb.HasMember("targetProperty") || !sb["targetProperty"].IsString())
            continue;
        const QString tp = QString::fromUtf8(sb["targetProperty"].GetString(),
                                            static_cast<int>(sb["targetProperty"].GetStringLength()));

        rapidjson::Value model(rapidjson::kObjectType);
        // 复制既有正式模型全部未知/非覆盖字段（保留 transform / options 未知键 / 继承语义 / 未知扩展）。
        if (byTarget.count(tp)) {
            const rapidjson::Value& existing = (*bm)[byTarget[tp]];
            for (auto it = existing.MemberBegin(); it != existing.MemberEnd(); ++it) {
                const QString mk = QString::fromUtf8(it->name.GetString(),
                    static_cast<int>(it->name.GetStringLength()));
                if (isOverriddenKey(mk)) continue;
                rapidjson::Value ck; ck.CopyFrom(it->name, alloc);
                rapidjson::Value cv; cv.CopyFrom(it->value, alloc);
                model.AddMember(ck, cv, alloc);
            }
        }

        // id：保留既有，否则派生（避免重开产生重复模型）。
        QString mid;
        if (byTarget.count(tp)) {
            const rapidjson::Value& existing = (*bm)[byTarget[tp]];
            if (existing.HasMember("id") && existing["id"].IsString())
                mid = QString::fromUtf8(existing["id"].GetString(),
                                        static_cast<int>(existing["id"].GetStringLength()));
        }
        if (mid.isEmpty()) mid = widgetId + QStringLiteral("-binding-") + tp;
        setStr(model, "id", mid);

        QString srcType = (sb.HasMember("sourceType") && sb["sourceType"].IsString())
            ? QString::fromUtf8(sb["sourceType"].GetString(), static_cast<int>(sb["sourceType"].GetStringLength()))
            : QStringLiteral("tag");
        setStr(model, "sourceType", srcType);
        QString srcRef = (sb.HasMember("sourceRef") && sb["sourceRef"].IsString())
            ? QString::fromUtf8(sb["sourceRef"].GetString(), static_cast<int>(sb["sourceRef"].GetStringLength()))
            : QString();
        setStr(model, "sourceRef", srcRef);
        // An omitted overlay path preserves the existing formal path.
        // An explicitly empty path has always meant the Tag's value in Runtime.
        QString srcPath = QStringLiteral("value");
        if (sb.HasMember("sourcePath") && sb["sourcePath"].IsString()) {
            srcPath = QString::fromUtf8(sb["sourcePath"].GetString(),
                                        static_cast<int>(sb["sourcePath"].GetStringLength()));
        } else if (byTarget.count(tp)) {
            const rapidjson::Value& existing = (*bm)[byTarget[tp]];
            if (existing.HasMember("sourcePath") && existing["sourcePath"].IsString())
                srcPath = QString::fromUtf8(existing["sourcePath"].GetString(),
                                           static_cast<int>(existing["sourcePath"].GetStringLength()));
        }
        if (srcPath.isEmpty()) srcPath = QStringLiteral("value");
        setStr(model, "sourcePath", srcPath);
        setStr(model, "targetProperty", tp);
        // 仅当简单绑定显式提供 transformExpression 时才覆盖；否则保留正式模型的原值。
        if (sb.HasMember("transformExpression") && sb["transformExpression"].IsString()) {
            const QString tfExpr = QString::fromUtf8(
                sb["transformExpression"].GetString(),
                static_cast<int>(sb["transformExpression"].GetStringLength()));
            setStr(model, "transformExpression", tfExpr);
        }
        // enabled：简单绑定显式提供时以此为准；否则保留既有正式模型的值。
        // 既无显式值、也无既有模型（全新绑定）时默认启用，保持与新建绑定约定一致。
        if (sb.HasMember("enabled") && sb["enabled"].IsBool()) {
            const bool enabled = sb["enabled"].GetBool();
            rapidjson::Value k("enabled", alloc); rapidjson::Value v(enabled);
            if (model.HasMember(k)) model[k] = v; else model.AddMember(k, v, alloc);
        } else if (!byTarget.count(tp)) {
            rapidjson::Value k("enabled", alloc); rapidjson::Value v(true);
            model.AddMember(k, v, alloc);
        }

        // options：保留既有选项未知键，仅覆盖简单绑定提供的 fallback/valueType。
        rapidjson::Value opts(rapidjson::kObjectType);
        if (byTarget.count(tp)) {
            const rapidjson::Value& existing = (*bm)[byTarget[tp]];
            if (existing.HasMember("options") && existing["options"].IsObject())
                for (auto it = existing["options"].MemberBegin(); it != existing["options"].MemberEnd(); ++it) {
                    rapidjson::Value ck; ck.CopyFrom(it->name, alloc);
                    rapidjson::Value cv; cv.CopyFrom(it->value, alloc);
                    opts.AddMember(ck, cv, alloc);
                }
        }
        // #3073 R2 BLOCKER 1：回退值是 JSON 原生类型（number / bool / string），
        // 不能只按字符串复制，否则数值 0、浮点与布尔会在落盘时被静默丢弃或退化成字符串。
        // 直接按 rapidjson 原类型 CopyFrom，保持与 UI 正式类型约束一致。
        const auto addOptValue = [&](const char* key, const char* srcKey) {
            if (!sb.HasMember(srcKey) || sb[srcKey].IsNull()) return;
            rapidjson::Value v; v.CopyFrom(sb[srcKey], alloc);
            rapidjson::Value k(key, alloc);
            if (opts.HasMember(k)) opts[k] = v; else opts.AddMember(k, v, alloc);
        };
        // #3073 R3：与 QML mergeBindingsForSave 同一契约。options.valueType 是正式类型
        // 事实源，写入的 fallback 必须与之兼容；否则「valueType=double + fallback="5"」
        // 会形成自相矛盾的 canonical 数据。无 valueType 时不施加约束；空串是用户显式清空的
        // 哨兵值，按放行处理。显式提供的 valueType 优先于继承值。
        const auto readFormalValueType = [&]() -> QString {
            rapidjson::Value kv("valueType", alloc);
            // 生效类型：显式提供的 valueType 优先，否则继承既有正式 options.valueType。
            if (sb.HasMember(kv) && sb[kv].IsString())
                return QString::fromUtf8(sb[kv].GetString(), static_cast<int>(sb[kv].GetStringLength()));
            if (opts.HasMember(kv) && opts[kv].IsString())
                return QString::fromUtf8(opts[kv].GetString(), static_cast<int>(opts[kv].GetStringLength()));
            return QString();
        };
        const auto fallbackMatchesFormalType = [&](const rapidjson::Value& v) -> bool {
            // fallback 只接受 JSON 标量原生类型；数组/对象不是合法回退值，一律拒绝。
            if (!(v.IsString() || v.IsBool() || v.IsNumber() || v.IsNull())) return false;
            const QString vt = readFormalValueType().toLower();
            if (vt.isEmpty() || v.IsNull()) return true;
            if (v.IsString() && v.GetStringLength() == 0) return true;   // 显式清空哨兵
            if (vt == QStringLiteral("bool") || vt == QStringLiteral("boolean")) return v.IsBool();
            if (vt == QStringLiteral("string") || vt == QStringLiteral("text")) return v.IsString();
            if (vt == QStringLiteral("double") || vt == QStringLiteral("float") ||
                vt == QStringLiteral("number") || vt == QStringLiteral("real") ||
                vt == QStringLiteral("int") || vt == QStringLiteral("integer") ||
                vt == QStringLiteral("long") || vt == QStringLiteral("short")) return v.IsNumber();
            return true;   // 未知 valueType 不施加约束
        };
        // #3073 R3：valueType 与 fallback 作为「原子对」判定。候选 fallback 取本次简单绑定
        // 提供的值（没有则沿用既有 options.fallback）；只有兼容时才同时写入两者，避免
        // 「只改类型却留下不兼容旧值」或「只写坏值」形成自相矛盾的 canonical 数据。
        const char* fallbackKey = nullptr;
        if (sb.HasMember("fallbackValue")) fallbackKey = "fallbackValue";
        else if (sb.HasMember("fallback")) fallbackKey = "fallback";
        rapidjson::Value fkExisting("fallback", alloc);
        const rapidjson::Value* candidate = nullptr;
        if (fallbackKey) candidate = &sb[fallbackKey];
        else if (opts.HasMember(fkExisting)) candidate = &opts[fkExisting];
        const bool compatible = candidate == nullptr || fallbackMatchesFormalType(*candidate);
        if (compatible) {
            if (sb.HasMember("valueType")) addOptValue("valueType", "valueType");
            if (fallbackKey) {
                addOptValue("fallbackValue", fallbackKey);
                addOptValue("fallback", fallbackKey);
            }
        }
        { rapidjson::Value k("options", alloc);
          if (model.HasMember(k)) model[k] = opts; else model.AddMember(k, opts, alloc); }

        if (byTarget.count(tp))
            (*bm)[byTarget[tp]] = model;   // 覆盖既有正式模型（保留位置与未知字段）
        else
            bm->PushBack(model, alloc);    // 追加 bindings 新增绑定
    }
}

void mergeUiPageIntoCanonicalPage(rapidjson::Value& page,
                                  const QVariantMap& uiPage,
                                  rapidjson::Document::AllocatorType& alloc)
{
    // #1177 P0-B #2：items 按 objectId 逐对象合并，保留 canonical 中 UI 未表示的字段
    // （未知扩展字段等）；UI 删除的项移除，UI 新增的项追加。整组替换会丢失 item 级未知字段。
    auto itemsIt = uiPage.constFind(QStringLiteral("items"));
    if (itemsIt != uiPage.constEnd()) {
        const QVariantList uiItems = itemsIt.value().toList();
        rapidjson::Value mergedItems(rapidjson::kArrayType);
        for (const QVariant& v : uiItems) {
            const QVariantMap uiItem = v.toMap();
            const QString id = uiItem.value(QStringLiteral("id")).toString();
            rapidjson::Value merged(rapidjson::kObjectType);
            // 以 canonical 中同 id 项为基底（保留未知字段），再用 UI 项覆盖。
            if (!id.isEmpty() && page.HasMember("items") && page["items"].IsArray()) {
                for (auto& c : page["items"].GetArray()) {
                    if (c.IsObject() && c.HasMember("id") && c["id"].IsString()
                            && id == QString::fromUtf8(c["id"].GetString(),
                                    static_cast<int>(c["id"].GetStringLength()))) {
                        for (auto itc = c.MemberBegin(); itc != c.MemberEnd(); ++itc) {
                            rapidjson::Value ck; ck.CopyFrom(itc->name, alloc);
                            rapidjson::Value cv; cv.CopyFrom(itc->value, alloc);
                            merged.AddMember(ck, cv, alloc);
                        }
                        break;
                    }
                }
            }
            // UI 项覆盖（含 Designer-owned 键：width/height/properties/bindingModels…）。
            for (auto it = uiItem.constBegin(); it != uiItem.constEnd(); ++it) {
                const QByteArray k = it.key().toUtf8();
                rapidjson::Value member; variantToJsonValue(it.value(), member, alloc);
                rapidjson::Value key(k.constData(),
                                     static_cast<rapidjson::SizeType>(k.size()), alloc);
                if (merged.HasMember(key)) merged[key] = member;
                else merged.AddMember(key, member, alloc);
            }
            // #1177 P0-3：剔除纯内部辅助字段，禁止 loadedBoundTps/loadedBindingModels/
            // _loadedBoundTps 等进入 canonical 项（仅为内存态合并辅助，非持久化契约）。
            for (const char* internalKey : { "loadedBoundTps", "loadedBindingModels", "_loadedBoundTps" }) {
                rapidjson::Value ik(internalKey, alloc);
                if (merged.HasMember(ik)) merged.RemoveMember(ik);
            }
            mergedItems.PushBack(merged, alloc);
        }
        rapidjson::Value keyItems("items", alloc);
        if (page.HasMember("items")) page["items"] = mergedItems;
        else page.AddMember(keyItems, mergedItems, alloc);
    }
    // 其余 page 级键：UI 覆盖 canonical；UI 未表示键逐字保留（未知字段不丢）。
    for (auto it = uiPage.constBegin(); it != uiPage.constEnd(); ++it) {
        if (it.key() == QStringLiteral("items")) continue;
        const QByteArray k = it.key().toUtf8();
        rapidjson::Value member; variantToJsonValue(it.value(), member, alloc);
        if (page.HasMember(k.constData())) {
            page[k.constData()] = member;   // Designer 拥有该 key ⇒ 以 UI 为准
        } else {
            rapidjson::Value key(k.constData(),
                                 static_cast<rapidjson::SizeType>(k.size()), alloc);
            page.AddMember(key, member, alloc);
        }
    }
    // #1177 ENG-P0：item 级简单 bindings → 正式 bindingModels 合并（绑定编辑落盘）。
    if (page.HasMember("items") && page["items"].IsArray()) {
        for (auto& it : page["items"].GetArray()) {
            if (it.IsObject())
                foldItemSimpleBindingsIntoBindingModels(it, alloc);
        }
    }
}

std::string mergeUiEditsIntoCanonicalPresentation(const std::string& canonicalJson,
                                                  const QVariantMap& projectMap,
                                                  const QStringList& explicitlyDeletedPageIds)
{
    rapidjson::Document base;
    const bool parsed = !base.Parse(canonicalJson.c_str(), canonicalJson.size()).HasParseError()
                        && base.IsObject();
    if (!parsed) {
        if (!canonicalJson.empty()) {
            // 已有 canonical 事实但不可解析 ⇒ 原样返回（fail-safe：绝不发明/覆盖权威事实）。
            return canonicalJson;
        }
        // 首个保存（无 canonical 基底）⇒ 以空对象为基底，由 UI 事实建立富 canonical 内容。
        base.SetObject();
    }
    rapidjson::Document::AllocatorType& alloc = base.GetAllocator();

    // 1) 项目级 Designer-owned 事实：仅当 UI 显式携带且非空时才覆盖。
    // `target`（部署目标：Designer / Runtime Preview / Touch HMI）与 theme/resolution
    // 同为 presentation slot 的项目级事实，走同一受控写入链，不新建事实源。
    static const char* kProjectFacts[] = {"entryPageId", "designResolution", "theme", "target"};
    // 瞬态 UI 意图标记：用户在 projectSettings 真正改过 Theme 才为 true；不进入 canonical。
    const bool themeExplicit = projectMap.contains(QStringLiteral("themeEdited"))
        && projectMap.value(QStringLiteral("themeEdited")).toBool();
    const QVariantList uiPages = projectMap.value(QStringLiteral("pages")).toList();

    // 2) page 级合并：以 canonical 基底为准；同 id 的 UI page 合并进去，
    //    UI 新增 page 追加；canonical 有而 UI 没有的 page 原样保留。
    if (!base.HasMember("pages") || !base["pages"].IsArray()) {
        base.AddMember("pages", rapidjson::Value(rapidjson::kArrayType), alloc);
    }
    rapidjson::Value& pages = base["pages"];
    // A partial UI projection is never a deletion command. Only page IDs
    // removed via the current editing authority may be deleted from disk.
    for (rapidjson::SizeType i = pages.Size(); i > 0; --i) {
        const auto& page = pages[i - 1];
        if (!page.IsObject() || !page.HasMember("id") || !page["id"].IsString())
            continue;
        const QString pageId = QString::fromUtf8(page["id"].GetString(),
            static_cast<int>(page["id"].GetStringLength()));
        if (explicitlyDeletedPageIds.contains(pageId))
            pages.Erase(pages.Begin() + (i - 1));
    }
    if (!uiPages.isEmpty()) {
        for (const QVariant& entry : uiPages) {
            const QVariantMap uiPage = entry.toMap();
            if (uiPage.isEmpty()) {
                continue;
            }
            const QString uiId = uiPage.value(QStringLiteral("id")).toString();
            bool merged = false;
            for (auto& page : pages.GetArray()) {
                if (!page.IsObject()) {
                    continue;
                }
                const bool sameId =
                    !uiId.isEmpty() && page.HasMember("id") && page["id"].IsString()
                    && uiId == QString::fromUtf8(
                           page["id"].GetString(),
                           static_cast<int>(page["id"].GetStringLength()));
                if (sameId) {
                    mergeUiPageIntoCanonicalPage(page, uiPage, alloc);
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                rapidjson::Value page(rapidjson::kObjectType);
                mergeUiPageIntoCanonicalPage(page, uiPage, alloc);
                pages.PushBack(page, alloc);
            }
        }
    }

    for (const char* fact : kProjectFacts) {
        const QString key = QString::fromLatin1(fact);
        if (!projectMap.contains(key)) {
            continue;   // UI 未表示该事实 ⇒ 保留 canonical（不发明默认值）
        }
        const QVariant uiValue = projectMap.value(key);
        if (!uiValue.isValid() || uiValue.isNull()) {
            continue;
        }
        if (uiValue.metaType().id() == QMetaType::QString
            && uiValue.toString().isEmpty()) {
            continue;   // 空串不构成 UI 事实 ⇒ 保留 canonical
        }
        // target 是受枚举约束的项目事实：非字符串/未知枚举不得写入 canonical，
        // 防止经 saveProject 直写路径绕过 applyUiProjectionPatch 的校验。
        if (key == QStringLiteral("target") && !isValidDesignerTarget(uiValue)) {
            continue;
        }
        // theme 保型：只有【用户明确编辑过 Theme 的合法补丁】才可能写入。
        // 历史工程 theme 可能是字符串/数组/null，普通保存必须原样保留，
        // 不得被 {designerThemeIndex:0} 暗中整值替换成对象（受控迁移另议）。
        if (key == QStringLiteral("theme")) {
            if (base.HasMember("theme")) {
                // legacy 字符串/数组/null：忠实保留原类型与原值，普通保存不得迁移。
                if (!base["theme"].IsObject()) {
                    continue;
                }
                // 已有结构化对象：只有【用户显式编辑 + 合法索引】才逐字段合并。
                // 此处 uiValue 可能是 editing 权威里已合并的完整 theme 对象。
                if (!themeExplicit || !hasValidDesignerThemeIndex(uiValue)) {
                    continue;
                }
                QVariantMap merged = jsonValueToVariant(base["theme"]).toMap();
                const QVariantMap uiTheme = uiValue.toMap();
                for (auto it = uiTheme.cbegin(); it != uiTheme.cend(); ++it)
                    merged.insert(it.key(), it.value());
                rapidjson::Value mergedMember;
                variantToJsonValue(QVariant(merged), mergedMember, alloc);
                base["theme"] = mergedMember;
                continue;
            }
            // canonical 尚无 theme：首次保存可忠实建立工程事实（字符串/数组/完整对象）。
            // 单字段补丁形态则必须有显式用户编辑意图，否则无关保存会凭空发明 theme。
            if (isThemePatchObject(uiValue)
                && (!themeExplicit || !isValidDesignerThemePatch(uiValue))) {
                continue;
            }
        }
        rapidjson::Value member;
        variantToJsonValue(uiValue, member, alloc);
        if (base.HasMember(fact)) {
            base[fact] = member;
        } else {
            const QByteArray keyBytes(fact);
            rapidjson::Value k(keyBytes.constData(),
                               static_cast<rapidjson::SizeType>(keyBytes.size()), alloc);
            base.AddMember(k, member, alloc);
        }
    }

    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    base.Accept(writer);
    return std::string(buf.GetString(), buf.GetSize());
}

// ───────────────────────────────────────────────────────────────────
//  #1222 Round-3 Convergence（HR-05 F2）：Designer-owned owning-domain 键的
//  key-level 合并
//
//  `data` / `monitoring` 是 opaque JSON-object slot；只有**已批准的
//  Designer-owned 键**可由 UI 覆盖（data: `tags`/`dataSources`；
//  monitoring: `alarmRules`/`trendConfigs`），同 slot 内其它未知键必须逐字保留
//  （既不改名也不删除）。canonical 基底为空（首个保存）时以空对象为基底，
//  由 UI 事实建立富 canonical 内容；已有事实但不可解析时原样返回（fail-safe）。
// ───────────────────────────────────────────────────────────────────
std::string mergeOwnedKeysIntoCanonicalSlot(const std::string& canonicalJson,
                                            const QVariantMap& uiMap,
                                            const char* const* ownedKeys,
                                            std::size_t keyCount)
{
    rapidjson::Document base;
    const bool parsed = !base.Parse(canonicalJson.c_str(), canonicalJson.size()).HasParseError()
                        && base.IsObject();
    if (!parsed) {
        if (!canonicalJson.empty()) {
            return canonicalJson;   // 已有权威事实但不可解析 ⇒ 不覆盖
        }
        base.SetObject();
    }
    rapidjson::Document::AllocatorType& alloc = base.GetAllocator();
    for (std::size_t i = 0; i < keyCount; ++i) {
        const char* key = ownedKeys[i];
        const QString qkey = QString::fromLatin1(key);
        if (!uiMap.contains(qkey)) {
            continue;   // UI 未表示该 owning-domain 键 ⇒ 保留 canonical
        }
        const QVariant value = uiMap.value(qkey);
        if (!value.isValid() || value.isNull()) {
            continue;
        }
        rapidjson::Value member;
        variantToJsonValue(value, member, alloc);
        if (base.HasMember(key)) {
            base[key] = member;
        } else {
            const QByteArray keyBytes(key);
            rapidjson::Value k(keyBytes.constData(),
                               static_cast<rapidjson::SizeType>(keyBytes.size()), alloc);
            base.AddMember(k, member, alloc);
        }
    }
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    base.Accept(writer);
    return std::string(buf.GetString(), buf.GetSize());
}

/// `content.data` 的 Designer-owned 键合并（HR-05 F2）。
std::string mergeDesignerOwnedDataFromUi(const std::string& canonicalJson,
                                         const QVariantMap& uiMap)
{
    static const char* kDataOwnedKeys[] = {"tags", "dataSources"};
    return mergeOwnedKeysIntoCanonicalSlot(canonicalJson, uiMap, kDataOwnedKeys, 2);
}

/// `content.monitoring` 的 Designer-owned 键合并（HR-05 F2）。
std::string mergeDesignerOwnedMonitoringFromUi(const std::string& canonicalJson,
                                               const QVariantMap& uiMap)
{
    static const char* kMonitoringOwnedKeys[] = {"alarmRules", "trendConfigs"};
    return mergeOwnedKeysIntoCanonicalSlot(canonicalJson, uiMap, kMonitoringOwnedKeys, 2);
}

// ───────────────────────────────────────────────────────────────────
//  #1222 Round-3 P0-4：权威 `content.presentation` 解析
//
//  canonical slot 形如 `{"pages":[{"id":..,"title":..,"layoutPath":..,
//  "items":[..],"componentIds":[..]}]}`（见 #960/#2684 encodeModelToContent
//  的 singleKeySlot）。本段只做**忠实投影**：把权威 JSON 原样转为 QVariant，
//  不发明/不推断，使真实 widget/page/theme/resolution 事实抵达 QML canvas。
// ───────────────────────────────────────────────────────────────────
QVariantList parsePresentationPages(const QString& presentationJson)
{
    QVariantList out;
    if (presentationJson.isEmpty()) {
        return out;
    }
    rapidjson::Document d;
    const QByteArray utf8 = presentationJson.toUtf8();
    if (d.Parse(utf8.constData()).HasParseError() || !d.IsObject()) {
        return out;
    }
    if (!d.HasMember("pages") || !d["pages"].IsArray()) {
        return out;
    }
    for (const auto& p : d["pages"].GetArray()) {
        if (!p.IsObject()) {
            continue;
        }
        QVariantMap m;
        for (auto it = p.MemberBegin(); it != p.MemberEnd(); ++it) {
            const QString key = QString::fromUtf8(it->name.GetString(),
                                                  static_cast<int>(it->name.GetStringLength()));
            if (it->value.IsString()) {
                m[key] = QString::fromUtf8(it->value.GetString(),
                                           static_cast<int>(it->value.GetStringLength()));
            } else if (it->value.IsInt64()) {
                m[key] = QVariant::fromValue(it->value.GetInt64());
            } else if (it->value.IsInt()) {
                m[key] = it->value.GetInt();
            } else if (it->value.IsBool()) {
                m[key] = it->value.GetBool();
            } else if (it->value.IsDouble()) {
                m[key] = it->value.GetDouble();
            } else if (it->value.IsArray() || it->value.IsObject()) {
                // #1222 Round-3 P0-4（真实 canvas 要求）：复合值（含 `items`、
                // 每个 widget 的 geometry/properties/bindings/actions）必须
                // **结构化**抵达 QML —— 真实 canvas 以 `loadComponents(page.items)`
                // 逐项读取 widget 事实，JSON 文本会让 canvas 拿不到任何 item。
                m[key] = jsonValueToVariant(it->value);
            }
        }
        if (!m.isEmpty()) {
            out.append(m);
        }
    }
    return out;
}

/// 提取 opaque slot（`data` / `monitoring`）中指定 owning-domain 键的事实。
/// 只取给定键，按 JSON 类型忠实转换（字符串/数字/布尔/数组/对象）；缺失即不出现。
QVariantMap parseOwnedSlotFacts(const QString& slotJson,
                                const char* const* ownedKeys, std::size_t keyCount)
{
    QVariantMap out;
    if (slotJson.isEmpty()) {
        return out;
    }
    rapidjson::Document d;
    const QByteArray utf8 = slotJson.toUtf8();
    if (d.Parse(utf8.constData()).HasParseError() || !d.IsObject()) {
        return out;
    }
    for (std::size_t i = 0; i < keyCount; ++i) {
        const char* key = ownedKeys[i];
        if (!d.HasMember(key) || d[key].IsNull()) {
            continue;
        }
        out[QString::fromLatin1(key)] = jsonValueToVariant(d[key]);
    }
    return out;
}

/// 提取 presentation 层的项目级事实：entryPageId / designResolution / theme / target。
/// 这些键与 `pages` 并列位于同一 slot；缺失则不出现在返回 map 中（不发明默认值）。
QVariantMap parsePresentationFacts(const QString& presentationJson)
{
    QVariantMap out;
    if (presentationJson.isEmpty()) {
        return out;
    }
    rapidjson::Document d;
    const QByteArray utf8 = presentationJson.toUtf8();
    if (d.Parse(utf8.constData()).HasParseError() || !d.IsObject()) {
        return out;
    }
    if (d.HasMember("entryPageId") && d["entryPageId"].IsString()) {
        out["entryPageId"] = QString::fromUtf8(
            d["entryPageId"].GetString(),
            static_cast<int>(d["entryPageId"].GetStringLength()));
    }
    if (d.HasMember("designResolution") && d["designResolution"].IsObject()) {
        QVariantMap res;
        const auto& r = d["designResolution"];
        if (r.HasMember("width") && r["width"].IsInt()) {
            res["width"] = r["width"].GetInt();
        }
        if (r.HasMember("height") && r["height"].IsInt()) {
            res["height"] = r["height"].GetInt();
        }
        if (!res.isEmpty()) {
            out["designResolution"] = res;
        }
    }
    if (d.HasMember("theme")) {
        // 忠实投影：字符串主题名保持字符串，结构化主题（对象/数组）保持结构化，
        // 使真实 QML canvas 拿到与权威 presentation 同形的主题事实。
        out["theme"] = jsonValueToVariant(d["theme"]);
    }
    if (d.HasMember("target") && d["target"].IsString()) {
        // 部署目标为受枚举约束的字符串项目事实。缺失/非字符串/未知枚举一律不出现，
        // 不发明默认值；UI 侧据此保持"未显式选择"状态，不静默重写 canonical。
        const QString target = QString::fromUtf8(
            d["target"].GetString(),
            static_cast<int>(d["target"].GetStringLength()));
        if (isValidDesignerTarget(QVariant(target)))
            out["target"] = target;
    }
    return out;
}

}  // namespace

QString persistenceStateToken(PersistenceState state)
{
    switch (state) {
    case PersistenceState::CanonicalOpened:           return QStringLiteral("canonical-opened");
    case PersistenceState::LegacyMigrationRequired:   return QStringLiteral("legacy-migration-required");
    case PersistenceState::IdentityMappingRequired:   return QStringLiteral("identity-mapping-required");
    case PersistenceState::IdentityMappingConflict:   return QStringLiteral("identity-mapping-conflict");
    case PersistenceState::DeploymentMigrationRequired: return QStringLiteral("deployment-migration-required");
    case PersistenceState::UnsupportedVersion:        return QStringLiteral("unsupported-version");
    case PersistenceState::InvalidOrCorruptProject:   return QStringLiteral("invalid-or-corrupt-project");
    case PersistenceState::IoOrPrecommitFailure:      return QStringLiteral("io-or-known-precommit-failure");
    case PersistenceState::RecoveryRequired:          return QStringLiteral("recovery-required");
    }
    return QStringLiteral("invalid-or-corrupt-project");
}

ProjectDocumentController::ProjectDocumentController(QObject *parent)
    : QObject(parent)
{
}

ProjectDocumentController::~ProjectDocumentController()
{
    // The worker captures only shared state. Drop queued paths on destruction;
    // an in-flight OS file operation cannot be cancelled portably.
    if (m_recentProbeState) {
        std::lock_guard<std::mutex> lock(m_recentProbeState->mutex);
        ++m_recentProbeState->generation;
        m_recentProbeState->pending.clear();
        m_recentProbeState->completed.clear();
    }
}


// ───────────────────────────────────────────────────────────
//  服务初始化（懒加载）
// ───────────────────────────────────────────────────────────

void ProjectDocumentController::ensureService()
{
    // 已注入测试 repository 时不再初始化生产存储根。
    if (m_repository) {
        return;
    }
    if (!m_projectService) initService();
}

void ProjectDocumentController::setRepositoryForTesting(
    std::shared_ptr<huayan::infrastructure::engineering::ProjectRepository> repository)
{
    m_repository = std::move(repository);
}

void ProjectDocumentController::initService()
{
    // 存储根目录：默认 ~/.huayan/。Qt 返回 Unicode 用户主目录，
    // 统一经 toFsPath() 转换；不能把 Windows 窄字节 USERPROFILE
    // 直接交给 std::filesystem::path（非 ASCII 用户名会损坏）。
    // HUAYAN_HOME_DIR 是隔离测试/profiles 的显式存储根覆写（普通用户不设置），
    // 不改变任何工程事实或canonical契约。
    const QByteArray homeOverride = qgetenv("HUAYAN_HOME_DIR");
    const QString homeDir = homeOverride.isEmpty()
        ? QDir::homePath()
        : QString::fromUtf8(homeOverride.constData());
    const std::filesystem::path homeRoot = toFsPath(homeDir) / ".huayan";

    // 初始化工程 repository
    auto projectRoot = homeRoot / "engineering-projects";
    m_repository = std::make_shared<huayan::infrastructure::engineering::ProjectRepository>(projectRoot);

    // 初始化资产 repository
    auto assetRoot = homeRoot / "engineering-assets";
    m_assetRepository = std::make_shared<huayan::infrastructure::engineering::AssetRepository>(assetRoot);

    // 离线模式：repository 即服务，不初始化 service 层
    m_projectService.reset();
}

// ───────────────────────────────────────────────────────────
//  兼容 V0.1：文件读写方法
//
//  #1222 F2：ordinary save/load 收敛到 canonical 路径。
//  Round-1 只有新增的 `saveProjectModelCanonical` 走 canonical，而 QML
//  ordinary 路径（DesignerLogic.saveProjectToPath → saveProject）仍走旧 Qt
//  writer `ProjectFileReader::writeProjectDocument`，即「新增平行方法 ≠ 收敛」。
//  现在 ordinary save 直接经 canonical 提交原语落盘；legacy 解析仅用于
//  **读入 legacy 输入**，不再作为 ordinary save 的写入权威。
// ───────────────────────────────────────────────────────────

bool ProjectDocumentController::saveProject(const QString &filePath, const QVariantMap &document)
{
    // QML 传入的 document 形如 { project: { pages: [...], ... }, metadata: {...} }。
    const QVariantMap projectMap =
        document.contains(QStringLiteral("project"))
            ? document.value(QStringLiteral("project")).toMap()
            : document;

    // 1) 组装 canonical 文档。 #1222 R6：空工程合法，不再以「模型非空」拒绝保存。
    //
    //  #1222 Round-3 Convergence（HR-05 F1/F2/F4）：
    //   * **既有 canonical 目标** ⇒ candidate 必须从**目标上完整读回的 canonical
    //     文档**出发（保留 settings/definitions/applications/behavior/semantics/
    //     resources/releaseConfig/provenance 以及 root references/validation/
    //     extensions），再只更新 Designer-owned 键——绝不用「四 slot 传输」重建
    //     根事实，也绝不让未被表示的事实被静默擦除；
    //   * **首个保存**（无既有目标）⇒ 由 C++ canonical adapter 依 UI 事实建立富
    //     canonical 内容（pages/items/theme/designResolution/entryPageId +
    //     data/monitoring owning-domain 键），不退化为 lossy ProjectModel-only。
    using huayan::infrastructure::engineering::ProjectRepository;
    const auto targetPath = toFsPath(filePath);

    ::huayan::domain::engineering::ProjectDocument canonical;
    canonical.model = toCanonicalModel(projectMap);   // 兼容镜像（非持久化权威）

    const std::optional<::huayan::domain::engineering::ProjectDocument> baseline =
        ProjectRepository::readDocumentFromPath(targetPath);
    const bool hasExistingTarget = baseline.has_value();
    // A first save of the authority-owned editing session has no on-disk
    // predecessor. Its explicit seed carries the edited domain and siblings.
    // The repository still rejects an occupied invalid target at commit.
    const bool firstEditingSave = !hasExistingTarget && m_authorizedEditingSave;
    const QVariantMap canonicalContent =
        document.value(QStringLiteral("canonicalContent")).toMap();

    // ordinary save 一律以 **canonical content 为权威**（既非陈旧快照，也非 lossy model）。
    const bool canonicalContentAuthoritative = true;

    if (hasExistingTarget) {
        canonical = *baseline;                        // 全量 canonical 基线（含全部 slot 与 root facts）
        canonical.model = toCanonicalModel(projectMap);
    } else {
        // 首个保存（Convergence F4）：先经**仓库唯一 encoder/decoder** 把 ProjectModel
        // 域（objects / data / behavior / monitoring 等）编码进 canonical content，
        // 再叠加本次由 UI 建立的富 Designer-owned 事实（pages/items/theme/
        // designResolution + data/monitoring owning keys）。既不采用只含 lossy
        // ProjectModel 的路径，也不在 Designer 侧重造第二 encoder。
        // 明确携带且可解析的 canonical slot 是本次首存的基底；兼容模型投影只能
        // 补齐未提供的域，不能让空模型数组覆盖真实 seed 内容。
        QStringList explicitSlots;
        for (const char* candidate : huayan::domain::engineering::EngineeringContent::kCanonicalSlotNames) {
            const QString key = QString::fromLatin1(candidate);
            if (!canonicalContent.contains(key)) continue;
            const QVariant explicitValue = canonicalContent.value(key);
            if (explicitValue.metaType().id() != QMetaType::QString) continue;
            QJsonObject parsedExplicit;
            if (!huayan::designer::objectdraft::parseSlot(
                    explicitValue.toString().toStdString(), &parsedExplicit))
                continue;
            explicitSlots.append(key);
        }
        bool modelEncoded = false;
        try {
            const std::string encoded =
                ProjectRepository::serializeProjectWithModel(canonical);
            // 首次保存时内存头尚无真实 id/name/revisionId；不能把这份不完整头交给
            // 严格磁盘 Reader。只取唯一编码器已写好的 canonical content 投影，
            // 不复制编码逻辑、不铸临时身份/修订，也不丢 behavior 等非四 slot 域。
            QJsonParseError parseError;
            const QJsonDocument encodedDocument = QJsonDocument::fromJson(
                QByteArray::fromStdString(encoded), &parseError);
            if (parseError.error == QJsonParseError::NoError && encodedDocument.isObject()) {
                const QJsonObject contentObject = encodedDocument.object()
                    .value(QStringLiteral("content")).toObject();
                if (!contentObject.isEmpty()) {
                    const QStringList slotKeys{
                        QStringLiteral("settings"), QStringLiteral("definitions"),
                        QStringLiteral("objects"), QStringLiteral("applications"),
                        QStringLiteral("presentation"), QStringLiteral("data"),
                        QStringLiteral("behavior"), QStringLiteral("monitoring"),
                        QStringLiteral("semantics"), QStringLiteral("resources"),
                        QStringLiteral("releaseConfig"), QStringLiteral("provenance")};
                    for (const QString& key : slotKeys) {
                        if (!contentObject.contains(key)) continue;
                        // 唯一 encoder 的 objects/data 仅含兼容 model 键（objects、
                        // tagBindings、adapterMappings），不含受并发校验保护的 instances/
                        // objectMemberConnections。首存必须保留这些独立事实；definitions/
                        // applications 仍由专用编辑路径负责。
                        if (key == QStringLiteral("definitions") || key == QStringLiteral("applications"))
                            continue;
                        const QByteArray slotBytes = QJsonDocument(
                            contentObject.value(key).toObject()).toJson(QJsonDocument::Compact);
                        const std::string encodedSlot = slotBytes.toStdString();
                        if (encodedSlot.empty() || encodedSlot == "{}") continue;
                        if (explicitSlots.contains(key)) continue;  // 显式 seed 优先于模型投影
                        std::string* dst = nullptr;
                        if (key == QStringLiteral("settings")) dst = &canonical.content.settings;
                        else if (key == QStringLiteral("definitions")) dst = &canonical.content.definitions;
                        else if (key == QStringLiteral("objects")) dst = &canonical.content.objects;
                        else if (key == QStringLiteral("applications")) dst = &canonical.content.applications;
                        else if (key == QStringLiteral("presentation")) dst = &canonical.content.presentation;
                        else if (key == QStringLiteral("data")) dst = &canonical.content.data;
                        else if (key == QStringLiteral("behavior")) dst = &canonical.content.behavior;
                        else if (key == QStringLiteral("monitoring")) dst = &canonical.content.monitoring;
                        else if (key == QStringLiteral("semantics")) dst = &canonical.content.semantics;
                        else if (key == QStringLiteral("resources")) dst = &canonical.content.resources;
                        else if (key == QStringLiteral("releaseConfig")) dst = &canonical.content.releaseConfig;
                        else if (key == QStringLiteral("provenance")) dst = &canonical.content.provenance;
                        if (!dst) continue;
                        // 编码器未覆盖的 slot 必须保留种子/UI 已携带的非空事实，不能清空。
                        if (!dst->empty() && *dst != "{}") continue;
                        *dst = encodedSlot;
                    }
                    modelEncoded = true;
                }
            }
        } catch (const std::exception&) {
            modelEncoded = false;   // fail-safe：退回 QML 携带的 canonicalContent 基底
        }
        // QML 携带的 canonicalContent（若有）只用于补齐 model 未覆盖的空 slot。
        // 种子/UI 携带的 12 个 canonical slot 全部参与补齐：behavior/semantics 等
        // 不属于四 slot fallback 的域也必须保留，不能因首次保存而丢失。
        const char* kCarriedSlots[] = {
            "settings", "definitions", "objects", "applications",
            "presentation", "data", "behavior", "monitoring",
            "semantics", "resources", "releaseConfig", "provenance"};
        for (const char* slot : kCarriedSlots) {
            const QString key = QString::fromLatin1(slot);
            // 只跳过确有待合并编辑的受保护 slot：不能先把编辑态全量写入
            // canonical 而覆盖 mergeEditedSubkey 的原始签名。未编辑的显式种子
            // 则必须正常保留，避免首次保存丢失对象、数据或定义事实。
            if (!firstEditingSave &&
                ((key == QStringLiteral("definitions") &&
                    (m_objectTypesDirty || m_applicationDefinitionsDirty ||
                     (m_hasLoadedDefinitions && m_userComponentTypesDirty))) ||
                 (key == QStringLiteral("objects") && m_objectInstancesDirty) ||
                 (key == QStringLiteral("applications") && m_applicationInstancesDirty) ||
                 (key == QStringLiteral("data") && m_measurementConnectionsDirty)))
                continue;
            if ((key == QStringLiteral("definitions") || key == QStringLiteral("objects") ||
                 key == QStringLiteral("applications") || key == QStringLiteral("data")) &&
                !explicitSlots.contains(key))
                continue;
            std::string* dst = nullptr;
            if (key == QStringLiteral("settings")) dst = &canonical.content.settings;
            else if (key == QStringLiteral("definitions")) dst = &canonical.content.definitions;
            else if (key == QStringLiteral("objects")) dst = &canonical.content.objects;
            else if (key == QStringLiteral("applications")) dst = &canonical.content.applications;
            else if (key == QStringLiteral("presentation")) dst = &canonical.content.presentation;
            else if (key == QStringLiteral("data")) dst = &canonical.content.data;
            else if (key == QStringLiteral("behavior")) dst = &canonical.content.behavior;
            else if (key == QStringLiteral("monitoring")) dst = &canonical.content.monitoring;
            else if (key == QStringLiteral("semantics")) dst = &canonical.content.semantics;
            else if (key == QStringLiteral("resources")) dst = &canonical.content.resources;
            else if (key == QStringLiteral("releaseConfig")) dst = &canonical.content.releaseConfig;
            else if (key == QStringLiteral("provenance")) dst = &canonical.content.provenance;
            if (dst == nullptr) {
                continue;
            }
            const bool slotEmpty = dst->empty() || *dst == "{}";
            if (canonicalContent.contains(key)
                    && (explicitSlots.contains(key) || !modelEncoded || slotEmpty)) {
                *dst = qs(canonicalContent.value(key));
            }
        }
    }

    // #1222 Round-3 P0-3 + Convergence F2：从 canonical Authority 出发，只合并
    // Designer-owned 键（presentation：page/items/theme/designResolution/entryPageId；
    // data：tags/dataSources；monitoring：alarmRules/trendConfigs），同 slot 内
    // 未知/opaque 键与全部非拥有 slot、root canonical facts 逐字保留。
    canonical.content.presentation = mergeUiEditsIntoCanonicalPresentation(
        canonical.content.presentation, projectMap,
        m_authorizedEditingSave ? m_deletedEditingPageIds : QStringList{});
    // If this session created a point together with an object-member
    // connection, reject intervening edits to the canonical point catalog.
    if (m_measurementConnectionsDirty && !firstEditingSave) {
        namespace dr = huayan::designer::objectdraft;
        QJsonObject diskData;
        if (!dr::parseSlot(canonical.content.data, &diskData) ||
            dr::subkeySignature(diskData, QStringLiteral("tags")) !=
                m_tagDefinitionsBaseline) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_TAGS_CONCURRENT_CHANGE"));
            return false;
        }
    }
    canonical.content.data =
        mergeDesignerOwnedDataFromUi(canonical.content.data, projectMap);
    canonical.content.monitoring =
        mergeDesignerOwnedMonitoringFromUi(canonical.content.monitoring, projectMap);
    if (canonical.content.objects.empty()) {
        canonical.content.objects = "{}";   // opaque slot 的 canonical 空值
    }

    const QVariantMap meta = document.value(QStringLiteral("metadata")).toMap();
    // #1177 P0-B #1：UI 未提供的元数据字段必须保留 canonical 基线值，不得清零/清空。
    // （QML 画布保存只携带 projectId/name/pages，绝不能因此把描述/创建/更新时间覆盖为空或 0）。
    const QVariant uiName = projectMap.contains(QStringLiteral("name"))
        ? projectMap.value(QStringLiteral("name")) : meta.value(QStringLiteral("name"));
    if (!uiName.toString().isEmpty()) canonical.metadata.name = qs(uiName);
    const QVariant uiDesc = projectMap.contains(QStringLiteral("description"))
        ? projectMap.value(QStringLiteral("description")) : meta.value(QStringLiteral("description"));
    if (uiDesc.isValid() && !uiDesc.isNull() && !uiDesc.toString().isEmpty())
        canonical.metadata.description = qs(uiDesc.toString());
    // createdAt 是创建时间，不随保存改变；仅当 UI 显式提供非零值才覆盖基线。
    const qint64 uiCreated = projectMap.contains(QStringLiteral("createdAt"))
        ? projectMap.value(QStringLiteral("createdAt")).toLongLong()
        : meta.value(QStringLiteral("createdAt")).toLongLong();
    if (uiCreated > 0) canonical.metadata.createdAt = uiCreated;
    // updatedAt 随保存推进；UI 未提供则取当前时间（不为 0/空），避免静默归零。
    const qint64 uiModified = projectMap.contains(QStringLiteral("modifiedAt"))
        ? projectMap.value(QStringLiteral("modifiedAt")).toLongLong()
        : meta.value(QStringLiteral("modifiedAt")).toLongLong();
    canonical.metadata.updatedAt =
        (uiModified > 0) ? uiModified : QDateTime::currentSecsSinceEpoch();

    // #1222 R2：canonical 身份必须来自**授权来源**（QML 已在 canonical 打开时
    // 获得 `projectId`），**绝不用 slug/name/path 推断**。
    // 缺失时留空，由 path-targeted seam 依目标文件的实际前序状态决定
    // （既有目标保留身份；首次提交铸新身份）——避免在 controller 侧提前
    // 铸 id 而破坏 revision 链（Round-3 blocker）。
    canonical.metadata.id.value = qs(projectMap.value(QStringLiteral("projectId")));

    // #1222 Round-3：revision 链（revisionId/sequence/parentRevision/
    // sourceRevision）由 `commitDocumentToPath` 的 candidate-before-commit
    // 语义统一推进，controller 只提供提交者与摘要事实，**不**自行铸 revision。
    canonical.revision.committedBy = qs(
        projectMap.value(QStringLiteral("author")));
    if (canonical.revision.committedBy.empty()) {
        canonical.revision.committedBy = "designer";
    }
    canonical.revision.changeSummary =
        QStringLiteral("Designer ordinary save").toStdString();

    // #1222 F5/R6：canonical schemaVersion 由 C++ 权威决定（QML 已退役该声明）。
    canonical.schemaVersion = "1.0.0";

    // #1222 R6/Round-3：此处只校验**调用方可负责**的部分（名称 + schemaVersion）。
    // 身份（metadata.id）由 path-targeted seam 依据目标前序状态建立
    // （既有目标保留身份；首次提交铸新身份），故不在此提前判定 id ——
    // 否则首次保存会被误判契约无效（Round-3 实测）。
    if (canonical.metadata.name.empty()) {
        setLastError(QStringLiteral("PROJECT_CANONICAL_CONTRACT_INVALID"));
        setPersistenceState(
            PersistenceState::InvalidOrCorruptProject,
            QStringLiteral("assembled document violates canonical contract (name)"));
        return false;
    }

    // 2) 经 ProjectRepository 的**唯一** path-targeted seam 原子提交。
    //    #1177 模型创作：本工程正式拥有的可复用类型（content.definitions）由控制器内存权威
    //    写出——仅当已加载过工程（新建或打开）且用户确有增删（dirty）时才覆盖基线 definitions，
    //    否则保留基线 definitions 原值，避免无编辑时把既有 definitions 改写（破坏非拥有 slot 保真）。
    if (m_hasLoadedDefinitions && m_userComponentTypesDirty) {
        const std::string merged = serializeUserComponentTypes(canonical.content.definitions);
        if (merged.empty()) {
            setLastError(QStringLiteral("PROJECT_DEFINITIONS_INVALID"));
            return false;  // Never replace an unreadable definitions slot with componentTypes alone.
        }
        canonical.content.definitions = merged;
    }
    if (m_objectTypesDirty || m_objectInstancesDirty ||
        m_applicationDefinitionsDirty || m_applicationInstancesDirty ||
        m_measurementConnectionsDirty) {
        namespace draft = huayan::designer::objectdraft;
        QString mergeError;
        auto mergeOwnedSubkey = [&](std::string *slot, const QString &slotName,
                                    const QString &key, const QByteArray &original) {
            if (!firstEditingSave)
                return draft::mergeEditedSubkey(slot, document, slotName, key, original, &mergeError);
            // On a new target the authoritative explicit seed already carries
            // the edited subkey. Retain siblings; validate the edited array
            // through the same merge routine. Never take this path for an
            // existing canonical target or an ordinary caller-provided map.
            QJsonObject seed;
            if (!draft::parseSlot(*slot, &seed)) {
                mergeError = QStringLiteral("INVALID_CANONICAL_OBJECT_SLOT");
                return false;
            }
            return draft::mergeEditedSubkey(slot, document, slotName, key,
                                           draft::subkeySignature(seed, key), &mergeError);
        };
        if (m_objectTypesDirty &&
            !mergeOwnedSubkey(&canonical.content.definitions,
                                     QStringLiteral("definitions"), QStringLiteral("objectTypes"),
                                     m_objectTypesBaseline)) {
            setLastError(mergeError);
            return false;
        }
        if (m_objectInstancesDirty &&
            !mergeOwnedSubkey(&canonical.content.objects,
                                     QStringLiteral("objects"), QStringLiteral("instances"),
                                     m_objectInstancesBaseline)) {
            setLastError(mergeError);
            return false;
        }
        if (m_applicationDefinitionsDirty &&
            !mergeOwnedSubkey(&canonical.content.definitions,
                                     QStringLiteral("definitions"),
                                     QStringLiteral("applicationDefinitions"),
                                     m_applicationDefinitionsBaseline)) {
            setLastError(mergeError);
            return false;
        }
        if (m_applicationInstancesDirty &&
            !mergeOwnedSubkey(&canonical.content.applications,
                                     QStringLiteral("applications"),
                                     QStringLiteral("applicationInstances"),
                                     m_applicationInstancesBaseline)) {
            setLastError(mergeError);
            return false;
        }
        if (m_measurementConnectionsDirty &&
            !mergeOwnedSubkey(&canonical.content.data,
                                     QStringLiteral("data"),
                                     QStringLiteral("objectMemberConnections"),
                                     m_measurementConnectionsBaseline)) {
            setLastError(mergeError);
            return false;
        }
    }

    // Check both sides of the application identity/member graph whenever an
    // owned subkey can change one of its references. This includes object-only
    // saves: a concurrent change to the other subkey may leave a dangling role
    // even if this session never edited application or measurement records.
    // Projects without application facts are explicitly accepted by the validator.
    if ((m_objectTypesDirty || m_objectInstancesDirty ||
         m_applicationDefinitionsDirty || m_applicationInstancesDirty || m_measurementConnectionsDirty) &&
        !huayan::designer::applicationdraft::validApplicationGraph(canonical.content)) {
        setLastError(QStringLiteral("APPLICATION_MODEL_REFERENCE_INVALID"));
        return false;
    }

    //    Designer 不再自行编排 serialize+commit+decode（D2/D5）；ordinary save 始终
    //    提交由 C++ canonical adapter 组装的 content 权威（既有目标基于完整读回的
    //    权威事实，首个保存建立富 Designer-owned 事实）。
    const auto outcome = ProjectRepository::commitDocumentToPath(canonical, targetPath);

    if (outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired) {
        setLastError(QStringLiteral("PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED"));
        setPersistenceState(
            PersistenceState::RecoveryRequired,
            QStringLiteral("path-targeted canonical commit outcome unknown"));
        return false;
    }
    if (outcome == ProjectWriteOutcome::PreCommitFailure) {
        setLastError(QStringLiteral("PROJECT_COMMIT_PRECOMMIT_FAILURE"));
        setPersistenceState(
            PersistenceState::IoOrPrecommitFailure,
            QStringLiteral("path-targeted canonical commit pre-commit failure"));
        return false;
    }

    setLastError(QString());
    setPersistenceState(PersistenceState::CanonicalOpened);
    return true;
}

QString ProjectDocumentController::recentProjectDefaultPath(const QString &projectId) const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // A legacy history record is untrusted navigation data, not a path component.
    if (base.isEmpty() || projectId.isEmpty() || projectId.contains(QLatin1Char('/'))
        || projectId.contains(QLatin1Char('\\')) || projectId.contains(QLatin1Char(':'))
        || projectId == QStringLiteral(".")
        || projectId == QStringLiteral("..")) return {};
    return base + QStringLiteral("/huayan/designer/") + projectId + QStringLiteral(".hy");
}

QString ProjectDocumentController::projectFilePath(const QString &projectId) const
{
    const QString base =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString dir = base + QStringLiteral("/huayan/designer");
    QDir().mkpath(dir);
    return dir + QStringLiteral("/") + projectId + QStringLiteral(".hy");
}

bool ProjectDocumentController::exportProject(const QString &filePath, const QVariantMap &document)
{
    QVariantMap exportDocument = document;

    QVariantMap metadata = exportDocument.value(QStringLiteral("metadata")).toMap();
    metadata.insert(QStringLiteral("exportTimestamp"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    metadata.insert(QStringLiteral("exportVersion"), QStringLiteral("V0.3.2.0"));
    metadata.insert(QStringLiteral("exportFormat"), QStringLiteral("hyr"));
    metadata.insert(QStringLiteral("exportDocumentType"), QStringLiteral("huayan-runtime-package"));
    metadata.insert(QStringLiteral("targetPlatform"), QSysInfo::prettyProductName());
    metadata.insert(QStringLiteral("targetArch"), QSysInfo::buildCpuArchitecture());
    metadata.insert(QStringLiteral("targetKernelType"), QSysInfo::kernelType());
    metadata.insert(QStringLiteral("targetKernelVersion"), QSysInfo::kernelVersion());

    exportDocument.insert(QStringLiteral("documentType"), QStringLiteral("huayan-export"));
    exportDocument.insert(QStringLiteral("metadata"), metadata);

    QVariantMap projectMap = exportDocument.contains(QStringLiteral("project"))
        ? exportDocument.value(QStringLiteral("project")).toMap()
        : exportDocument;

    ::huayan::domain::engineering::ProjectDocument canonical;
    canonical.model = toCanonicalModel(projectMap);
    canonical.metadata.name = qs(projectMap.value(QStringLiteral("name")));
    canonical.metadata.description = qs(projectMap.value(QStringLiteral("description")));
    canonical.metadata.id.value = qs(projectMap.value(QStringLiteral("projectId")));
    canonical.metadata.createdAt = projectMap.value(QStringLiteral("createdAt")).toLongLong();
    canonical.metadata.updatedAt = projectMap.value(QStringLiteral("modifiedAt")).toLongLong();
    canonical.schemaVersion = "1.0.0";
    // 导出专属元数据（canonical metadata 为冻结字段，不承载导出键）落入 extensions 透明保留
    canonical.extensions["export"] =
        QJsonDocument::fromVariant(metadata).toJson(QJsonDocument::Compact).toStdString();

    // #973：统一走 ProjectRepository 唯一 serializer，不再使用 legacy ProjectFileReader
    const std::string json =
        ::huayan::infrastructure::engineering::ProjectRepository::serializeProjectWithModel(canonical);
    QFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setLastError(QStringLiteral("PROJECT_EXPORT_FILE_OPEN_FAILED"));
        return false;
    }
    outFile.write(QByteArray::fromStdString(json));
    outFile.close();

    setLastError(QString());
    return true;
}

QVariantMap ProjectDocumentController::exportEngineeringCopy(const QString &sourcePath,
                                                             const QString &targetPath)
{
    // #1177：真实导出「已保存 canonical 工程文档的字节级副本」。
    // 边界：不是 RuntimePackage（无 manifest / contentHash / 签名 / Admission），
    // 也不复用 exportProject（后者经 toCanonicalModel 重建会丢 canonical slots）。
    QVariantMap result;
    result.insert(QStringLiteral("ok"), false);
    result.insert(QStringLiteral("path"), targetPath);
    result.insert(QStringLiteral("documentType"), QStringLiteral("huayan-engineering-copy"));

    // fail-closed：源必须是唯一 canonical reader 认可的工程文档。
    const auto canonical = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(sourcePath));
    if (!canonical.has_value()) {
        const QString err = QStringLiteral("源工程不是有效 canonical 文档，拒绝导出");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }

    QFile src(sourcePath);
    if (!src.open(QIODevice::ReadOnly)) {
        const QString err = QStringLiteral("无法读取源工程文件");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }
    const QByteArray bytes = src.readAll();
    src.close();
    if (bytes.isEmpty()) {
        const QString err = QStringLiteral("源工程文件为空，拒绝导出");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }

    // 原子提交：QSaveFile 避免半文件；写完再计算真实摘要。
    QSaveFile out(targetPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const QString err = QStringLiteral("无法写入目标文件");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }
    if (out.write(bytes) != bytes.size() || !out.commit()) {
        const QString err = QStringLiteral("导出提交失败");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }

    result.insert(QStringLiteral("ok"), true);
    result.insert(QStringLiteral("bytes"), qlonglong(bytes.size()));
    result.insert(QStringLiteral("sha256"),
                  QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()));
    result.insert(QStringLiteral("schemaVersion"), QString::fromStdString(canonical->schemaVersion));
    result.insert(QStringLiteral("projectId"), QString::fromStdString(canonical->metadata.id.value));
    setLastError(QString());
    return result;
}

QVariantMap ProjectDocumentController::exportRuntimePackage(const QString &sourcePath,
                                                          const QString &outPath)
{
    // #1177：兼容试验 JSON 导出，不是正式签发目录包；CLI 和 UI 共用本入口。
    QVariantMap result;
    result.insert(QStringLiteral("ok"), false);
    result.insert(QStringLiteral("path"), outPath);
    result.insert(QStringLiteral("documentType"), QStringLiteral("huayan-runtime-package"));

    const auto canonical = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(sourcePath));
    if (!canonical.has_value()) {
        const QString err = QStringLiteral("PROJECT_CANONICAL_INVALID: 源工程不是有效 canonical 文档，拒绝试验导出");
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }

    QFile src(sourcePath);
    if (!src.open(QIODevice::ReadOnly)) {
        const QString err = QStringLiteral("无法读取源工程文件：") + sourcePath;
        result.insert(QStringLiteral("error"), err);
        setLastError(err);
        return result;
    }
    const QByteArray raw = src.readAll();
    src.close();
    if (huayan::designer::hasUnprojectedIndustrialObjects(
            QJsonDocument::fromJson(raw).object())) {
        const QString error = QStringLiteral(
            "工程包含未完成的工业对象类型/实例草稿；必须完成成员解析、数据映射和运行投影后才能构建 RuntimePackage");
        result.insert(QStringLiteral("errorCode"), QStringLiteral("OBJECT_MODEL_DRAFT_UNPUBLISHABLE"));
        result.insert(QStringLiteral("error"), error);
        setLastError(error);
        return result;
    }

    const auto pr = huayan::designer::buildRuntimePackage(raw, outPath, sourcePath);
    if (!pr.ok) {
        result.insert(QStringLiteral("error"), pr.error);
        setLastError(pr.error);
        return result;
    }
    result.insert(QStringLiteral("ok"), true);
    result.insert(QStringLiteral("size"), pr.size);
    result.insert(QStringLiteral("contentHash"), pr.contentHash);
    setLastError(QString());
    return result;
}

QVariantMap ProjectDocumentController::publishFormalPackage(const QString &sourcePath,
                                                           const QString &outDir,
                                                           const QString &publishedBy)
{
    // P0-B1: the current UI has only an unverified local actor label, not an
    // independent ReleaseApproval. Deny signing until a trusted approval source
    // is integrated; never convert publishedBy into decision=approved.
    Q_UNUSED(sourcePath);
    Q_UNUSED(publishedBy);
    QVariantMap result;
    result.insert(QStringLiteral("ok"), false);
    result.insert(QStringLiteral("packageDir"), outDir);
    result.insert(QStringLiteral("errorCode"), QStringLiteral("RELEASE_APPROVAL_REQUIRED"));
    const QString error = QStringLiteral(
        "正式发布等待经核验的批准记录；本地操作者名称不能作为发布授权");
    result.insert(QStringLiteral("error"), error);
    setLastError(error);
    return result;
}

QVariantMap ProjectDocumentController::checkReleaseProjection(const QString &sourcePath)
{
    QVariantMap result{{QStringLiteral("ok"), false}};
    QFile file(sourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.insert(QStringLiteral("errorCode"), QStringLiteral("PACKAGE_PARAM_ERROR"));
        result.insert(QStringLiteral("error"), QStringLiteral("无法读取已保存工程：") + sourcePath);
        return result;
    }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        result.insert(QStringLiteral("errorCode"), QStringLiteral("PACKAGE_PARAM_ERROR"));
        result.insert(QStringLiteral("error"), QStringLiteral("无法完整读取已保存工程"));
        return result;
    }
    huayan::infrastructure::runtime::RuntimeFormalProjectionResult projection;
    const std::string source = bytes.toStdString();
    if (!huayan::infrastructure::runtime::checkFormalRuntimeProjection(source, projection)) {
        result.insert(QStringLiteral("errorCode"), QString::fromStdString(projection.errorCode));
        result.insert(QStringLiteral("error"), QString::fromStdString(projection.errorMessage));
        return result;
    }
    result.insert(QStringLiteral("projectId"), QString::fromStdString(projection.checkedProjectId));
    result.insert(QStringLiteral("revisionId"), QString::fromStdString(projection.checkedRevisionId));
    // A decimal string preserves uint64 identity through QML/JavaScript.
    result.insert(QStringLiteral("revisionSequence"), QString::fromStdString(projection.checkedRevisionSequence));
    result.insert(QStringLiteral("sourceDigest"), QString::fromStdString(
        huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source)));
    result.insert(QStringLiteral("ok"), true);
    return result;
}

QVariantMap ProjectDocumentController::publishSignedRuntimePackage(
    const QString &sourcePath, const QString &outDir, const QString &bundlePath)
{
    // B3 (PR #3097): real publish publish. Designer is VERIFY-ONLY: it consumes a
    // release bundle minted by the separate controlled signer (--sign-release),
    // never loads a signing private key, and never treats a local operator label
    // as an approval. All trust comes from signatures verifiable with the embedded
    // PUBLIC keys plus the independent native RuntimePackageAdmission.
    QVariantMap result;
    result.insert(QStringLiteral("ok"), false);
    result.insert(QStringLiteral("packageDir"), outDir);

    const auto fail = [&](const QString &code, const QString &message) {
        result.insert(QStringLiteral("errorCode"), code);
        result.insert(QStringLiteral("error"), message);
        setLastError(message);
        return result;
    };

    QFile sourceFile(sourcePath);
    if (!sourceFile.open(QIODevice::ReadOnly)) {
        return fail(QStringLiteral("PACKAGE_PARAM_ERROR"),
                    QStringLiteral("无法读取源工程文件：") + sourcePath);
    }
    const QByteArray sourceBytes = sourceFile.readAll();
    if (sourceFile.error() != QFileDevice::NoError) {
        return fail(QStringLiteral("PACKAGE_PARAM_ERROR"),
                    QStringLiteral("无法完整读取源工程文件"));
    }
    const std::string source = sourceBytes.toStdString();
    sourceFile.close();
    if (huayan::designer::hasUnprojectedIndustrialObjects(
            QJsonDocument::fromJson(QByteArray::fromStdString(source)).object())) {
        return fail(QStringLiteral("OBJECT_MODEL_DRAFT_UNPUBLISHABLE"),
                    QStringLiteral("工业对象模型仍为草稿，缺少运行投影与成员绑定校验，禁止正式发布"));
    }

    QFile bundleFile(bundlePath);
    if (!bundleFile.open(QIODevice::ReadOnly)) {
        return fail(QStringLiteral("RELEASE_BUNDLE_INVALID"),
                    QStringLiteral("无法读取已签名发布 bundle：") + bundlePath);
    }
    const QByteArray bundleBytes = bundleFile.readAll();
    if (bundleFile.error() != QFileDevice::NoError) {
        return fail(QStringLiteral("RELEASE_BUNDLE_INVALID"),
                    QStringLiteral("无法完整读取已签名发布 bundle"));
    }
    bundleFile.close();
    const QJsonDocument doc = QJsonDocument::fromJson(bundleBytes);
    if (doc.isNull() || !doc.isObject()) {
        return fail(QStringLiteral("RELEASE_BUNDLE_INVALID"),
                    QStringLiteral("发布 bundle JSON 格式无效"));
    }
    qint64 exactSequence = 0;
    if (!parseExactNonNegativeRevisionSequence(bundleBytes, exactSequence)) {
        return fail(QStringLiteral("RELEASE_BUNDLE_INVALID"),
                    QStringLiteral("发布 bundle 的 revision.sequence 不是精确非负 64 位整数"));
    }
    const QJsonObject root = doc.object();
    const QJsonObject rev = root.value(QStringLiteral("revision")).toObject();
    const QJsonObject app = root.value(QStringLiteral("approval")).toObject();
    if (rev.isEmpty() || app.isEmpty()) {
        return fail(QStringLiteral("RELEASE_BUNDLE_INVALID"),
                    QStringLiteral("发布 bundle 缺少 revision/approval 事实"));
    }
    const auto s = [](const QJsonObject &o, const QString &k) {
        return o.value(k).toString().toStdString();
    };

    huayan::service::engineeringpackage::ReleaseAuthorityBundle bundle;
    bundle.revision.projectId = s(rev, QStringLiteral("projectId"));
    bundle.revision.revisionId = s(rev, QStringLiteral("revisionId"));
    bundle.revision.sequence = static_cast<std::uint64_t>(exactSequence);
    bundle.revision.committedAt = s(rev, QStringLiteral("committedAt"));
    bundle.revision.committedBy = s(rev, QStringLiteral("committedBy"));
    bundle.revision.sourceDigest = s(rev, QStringLiteral("sourceDigest"));
    bundle.revisionSignature = s(root, QStringLiteral("revisionSignature"));
    bundle.approval.projectId = s(app, QStringLiteral("projectId"));
    bundle.approval.revisionId = s(app, QStringLiteral("revisionId"));
    bundle.approval.sourceDigest = s(app, QStringLiteral("sourceDigest"));
    bundle.approval.approver = s(app, QStringLiteral("approver"));
    bundle.approval.decision = s(app, QStringLiteral("decision"));
    bundle.approval.authorityId = s(app, QStringLiteral("authorityId"));
    bundle.approvalSignature = s(root, QStringLiteral("approvalSignature"));

    // (1) Independent verify-only: PUBLIC key, no signing key loaded anywhere here.
    if (!huayan::service::engineeringpackage::ReleaseAuthority::verify(bundle)) {
        return fail(QStringLiteral("RELEASE_AUTHORITY_UNVERIFIED"),
                    QStringLiteral("发布 bundle 签名无效或修订/审批未绑定同一工程"));
    }
    // (2) Bind signed facts to the ACTUAL source being published (replay guard).
    const std::string sourceDigest =
        huayan::service::engineeringpackage::ReleaseAuthority::canonicalSourceDigest(source);
    rapidjson::Document srcDoc;
    srcDoc.Parse(source.data(), source.size());
    if (srcDoc.HasParseError() || !srcDoc.IsObject()
        || !srcDoc.HasMember("metadata") || !srcDoc["metadata"].IsObject()
        || !srcDoc.HasMember("revision") || !srcDoc["revision"].IsObject()
        || !srcDoc["metadata"].HasMember("id") || !srcDoc["metadata"]["id"].IsString()
        || !srcDoc["revision"].HasMember("revisionId")
        || !srcDoc["revision"]["revisionId"].IsString()) {
        return fail(QStringLiteral("RELEASE_BUNDLE_REPLAY"),
                    QStringLiteral("无法从工程源派生身份，拒绝发布"));
    }
    const std::string projectId(srcDoc["metadata"]["id"].GetString(),
                                srcDoc["metadata"]["id"].GetStringLength());
    const std::string revisionId(srcDoc["revision"]["revisionId"].GetString(),
                                 srcDoc["revision"]["revisionId"].GetStringLength());
    qint64 sourceSequence = 0;
    if (!parseExactNonNegativeRevisionSequence(sourceBytes, sourceSequence)
        || sourceSequence != exactSequence
        || bundle.revision.projectId != projectId || bundle.revision.revisionId != revisionId
        || bundle.revision.sourceDigest != sourceDigest) {
        return fail(QStringLiteral("RELEASE_BUNDLE_REPLAY"),
                    QStringLiteral("签名 bundle 与当前工程修订/内容不一致，拒绝发布"));
    }

    // (3) Producer freezes the signed facts into the formal #2966 directory package.
    huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
    const auto produced = producer.produceFromSource(
        source, toFsPath(outDir), QStringLiteral("designer-p23").toStdString(),
        bundle);
    if (!produced.ok) {
        return fail(QString::fromStdString(
                        produced.errorCode.empty() ? "PACKAGE_FORMAL_BUILD_FAILED"
                                                    : produced.errorCode),
                    QString::fromStdString(produced.error));
    }

    // (4) Independent native admission re-verifies the embedded signed baseline.
    const auto admitted = huayan::infrastructure::runtime::RuntimePackageAdmission().admit(
        toFsPath(outDir));
    if (!admitted.admitted || !admitted.package.has_value()) {
        QString diag;
        for (const auto &d : admitted.diagnostics) {
            if (!diag.isEmpty()) diag += QStringLiteral("; ");
            diag += QString::fromStdString(d.code) + QStringLiteral(": ")
                    + QString::fromStdString(d.message);
        }
        return fail(QStringLiteral("PACKAGE_NOT_ADMITTED"),
                    QStringLiteral("运行包已生成但未通过接纳校验，保留输出目录：") + outDir + QStringLiteral("；") + diag);
    }
    if (admitted.package->packageId != produced.packageId ||
        admitted.package->packageDigest != produced.packageDigest) {
        return fail(QStringLiteral("PACKAGE_ADMISSION_IDENTITY_MISMATCH"),
                    QStringLiteral("生成包与接纳包身份不一致，禁止报告发布成功；保留目录：") + outDir);
    }

    result.insert(QStringLiteral("ok"), true);
    result.insert(QStringLiteral("packageDir"), QString::fromStdString(produced.packageDir));
    result.insert(QStringLiteral("packageId"), QString::fromStdString(produced.packageId));
    result.insert(QStringLiteral("packageDigest"), QString::fromStdString(produced.packageDigest));
    result.insert(QStringLiteral("releaseBaselineId"),
                  QString::fromStdString(produced.releaseBaselineId));
    setLastError(QString());
    return result;
}

QVariantMap ProjectDocumentController::loadProject(const QString &filePath)
{
    // #1222 F2/F4：ordinary open 收敛到 canonical seam，且**确定性分类**——
    // canonical-shaped 但无效/未来版本/损坏的输入必须在其 canonical 错误态
    // fail-closed，**绝不**回落 legacy 重解释（HR-02 冻结红线）。
    QFile source(filePath);
    if (!source.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // #1177 决策①：新建工程尚未首次保存（文件不存在）时，若该路径正是当前编辑会话的
        // 工程，则返回会话文档——使新建时播种的默认画面在画布可见，同时保持
        //「新建只分配身份、首次保存才落盘」的既有契约（不在此创建文件）。
        if (hasEditingSession()) {
            const QString editingId = m_editingDocument.value(QStringLiteral("project"))
                                          .toMap()
                                          .value(QStringLiteral("projectId"))
                                          .toString();
            // Only the exact, not-yet-persisted new-project path may read
            // from the editing session. A missing or unreadable unrelated
            // path containing the project ID must remain a failed open.
            if (!editingId.isEmpty() && !source.exists()
                && QDir::cleanPath(filePath) == QDir::cleanPath(projectFilePath(editingId))) {
                setLastError(QString());
                return m_editingDocument;
            }
        }
        setLastError(QStringLiteral("cannot open project file"));
        setPersistenceState(PersistenceState::IoOrPrecommitFailure);
        return {};
    }
    const std::string json = source.readAll().toStdString();
    source.close();

    // 1) 确定性输入分类（#1222 P0-5 + Round-3 Convergence F1）：canonical failure 的
    //    fail-closed 语义在 `loadProject()` / `openProjectCanonical()` **两路径完全共享**
    //    ——带 canonical 专属 marker 的截断/损坏 JSON、缺 envelope、字段类型错误一律
    //    `invalid-or-corrupt-project`；未来/不支持 `schemaVersion` 一律
    //    `unsupported-version`；两者都**绝不**回落 legacy 重解释。
    QString canonicalVersion;
    const CanonicalInputClass inputClass =
        classifyCanonicalInput(json, &canonicalVersion);

    // 2) canonical seam 读取（唯一 reader + 唯一 model 解码）。
    //    #1222 R6：canonical 有效性由 **contract（schemaVersion/revision/metadata）
    //    判定**，**不再**用「模型非空」当有效性或防丢失代理——空工程是合法项目。
    const auto canonical = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(filePath));
    if (canonical.has_value()) {
        setLastError(QString());
        setPersistenceState(PersistenceState::CanonicalOpened);
        loadUserComponentTypesFromCanonical(canonical->content.definitions);
        return canonicalDocumentToQt(*canonical);
    }

    // 3) canonical failure ⇒ 必须在 canonical 错误态 fail-closed（确定性分类）。
    if (inputClass == CanonicalInputClass::UnsupportedVersion) {
        setLastError(QStringLiteral("PROJECT_CANONICAL_UNSUPPORTED_VERSION"));
        setPersistenceState(
            PersistenceState::UnsupportedVersion,
            QStringLiteral("canonical schemaVersion %1 is not supported by this "
                           "Designer; refusing legacy reinterpretation")
                .arg(canonicalVersion));
        return {};
    }
    if (inputClass == CanonicalInputClass::InvalidOrCorrupt) {
        setLastError(QStringLiteral("PROJECT_CANONICAL_INVALID"));
        setPersistenceState(
            PersistenceState::InvalidOrCorruptProject,
            QStringLiteral("canonical input failed canonical validation; "
                           "refusing legacy reinterpretation"));
        return {};
    }

    // 4) 非 canonical 形状 ⇒ legacy 输入。
    //    #1222 Round-3 finding 2：ordinary open **不得**经历史 Qt reader 读入并
    //    把 legacy 内容交给 QML —— 那会让 legacy 工程在未经
    //    `convert -> atomic commit -> reopen/verify` 前变为可编辑，违反 HR-06
    //    红线「blocked migration writable session = 0」。
    //    因此这里**只做 legacy 形状检测**（形状分类，供 UX 提示），
    //    只返回待迁移状态，**不返回任何工程内容**。
    if (looksLikeLegacyProject(json)) {
        setLastError(QString());
        setPersistenceState(PersistenceState::LegacyMigrationRequired);
        QVariantMap pending;
        pending["persistenceState"] =
            persistenceStateToken(PersistenceState::LegacyMigrationRequired);
        pending["migrated"] = false;
        pending["migrationPending"] = true;
        pending["legacyPath"] = filePath;
        pending["migrationSourceKind"] = (looksLikeHistoricalQtWrapper(json)
                                              ? QStringLiteral("historical-qt-wrapper")
                                              : QStringLiteral("bare-legacy-project"));
        // 显式无工程内容：调用方据此进入「转换并打开 / 取消」UX。
        return pending;
    }

    setLastError(QStringLiteral("PROJECT_UNRECOGNIZED_INPUT"));
    setPersistenceState(
        PersistenceState::InvalidOrCorruptProject,
        QStringLiteral("input is neither canonical nor supported legacy"));
    return {};
}

QVariantList ProjectDocumentController::componentMetadataCatalog() const
{
    return ComponentMetadataRegistry::builtins().allMetadata();
}

QVariantMap ProjectDocumentController::componentMetadataFor(const QString &type) const
{
    const ComponentMetadataRegistry &registry = ComponentMetadataRegistry::builtins();
    if (!registry.contains(type)) return {};
    return registry.metadataFor(type).toVariantMap();
}

// ───────────────────────────────────────────────────────────
//  #1177 组态编辑：当前编辑工程文档的单一内存权威
//  QML 只做投影；所有属性/绑定编辑与保存都经此处，避免各页自造长期工程副本。
// ───────────────────────────────────────────────────────────
namespace {
// 按稳定 objectId 合并：以权威基线为底保留未知扩展字段，仅用 UI 投影提供的键覆盖。
// dropMissing=true：投影未提到的对象视为用户删除（画布同步）；
// dropMissing=false：保留基线中未提到的对象（保存补丁，防止陈旧缓存误删并发新增）。
QVariantList mergeItemsById(const QVariantList &baseline, const QVariantList &incoming,
                            bool dropMissing)
{
    QMap<QString, QVariantMap> baseById;
    for (const QVariant &bv : baseline) {
        const QVariantMap m = bv.toMap();
        const QString id = m.value(QStringLiteral("id")).toString();
        if (!id.isEmpty()) baseById.insert(id, m);
    }
    QVariantList out;
    QList<QString> seen;
    for (const QVariant &iv : incoming) {
        const QVariantMap in = iv.toMap();
        const QString id = in.value(QStringLiteral("id")).toString();
        QVariantMap merged = baseById.value(id);
        for (auto it = in.constBegin(); it != in.constEnd(); ++it) {
            const QString k = it.key();
            if (k == QStringLiteral("loadedBoundTps") ||
                k == QStringLiteral("loadedBindingModels"))
                continue;   // QML 内部辅助字段不进入工程权威
            merged.insert(k, it.value());
        }
        if (!id.isEmpty()) seen.append(id);
        out.append(merged);
    }
    if (!dropMissing) {
        for (const QVariant &bv : baseline) {
            const QString id = bv.toMap().value(QStringLiteral("id")).toString();
            if (!seen.contains(id)) out.append(bv);
        }
    }
    return out;
}

// 保存专用补丁：QML 只被允许提交它独有的编辑投影（objectBindings 合并结果）。
// 几何/属性/颜色/类型/未知扩展一律以 Controller 权威为准，防止陈旧 QML 缓存
// （尤其画布被 Loader 卸载后）在保存时把已改过的属性反向覆盖。
QVariantList mergeBindingProjectionById(const QVariantList &baseline,
                                        const QVariantList &incoming)
{
    QMap<QString, QVariantMap> projById;
    for (const QVariant &iv : incoming) {
        const QVariantMap m = iv.toMap();
        const QString id = m.value(QStringLiteral("id")).toString();
        if (!id.isEmpty()) projById.insert(id, m);
    }
    QVariantList out;
    for (const QVariant &bv : baseline) {
        QVariantMap item = bv.toMap();
        const QString id = item.value(QStringLiteral("id")).toString();
        if (projById.contains(id)) {
            const QVariantMap p = projById.value(id);
            if (p.contains(QStringLiteral("bindings")))
                item.insert(QStringLiteral("bindings"), p.value(QStringLiteral("bindings")));
            if (p.contains(QStringLiteral("bindingModels")))
                item.insert(QStringLiteral("bindingModels"), p.value(QStringLiteral("bindingModels")));
        }
        out.append(item);
    }
    return out;
}
} // namespace

QVariantList ProjectDocumentController::editingObjectTypes() const
{
    QJsonObject definitions;
    if (!huayan::designer::objectdraft::sessionSlot(
            m_editingDocument, QStringLiteral("definitions"), &definitions)) return {};
    return definitions.value(QStringLiteral("objectTypes")).toArray().toVariantList();
}

QVariantList ProjectDocumentController::editingObjectInstances() const
{
    QJsonObject objects;
    if (!huayan::designer::objectdraft::sessionSlot(
            m_editingDocument, QStringLiteral("objects"), &objects)) return {};
    return objects.value(QStringLiteral("instances")).toArray().toVariantList();
}

QVariantMap ProjectDocumentController::createEditingObjectTypeDraft(
    const QVariantMap &definition, int expectedRevision)
{
    namespace draft = huayan::designer::objectdraft;
    namespace model = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("OBJECT_TYPE_STALE_EDITING_REVISION"));
        return {};
    }
    QJsonObject slot;
    if (!draft::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &slot)) {
        setLastError(QStringLiteral("INVALID_CANONICAL_DEFINITIONS"));
        return {};
    }
    const QJsonValue previous = slot.value(QStringLiteral("objectTypes"));
    if (!previous.isUndefined() && !previous.isArray()) {
        setLastError(QStringLiteral("OBJECT_TYPES_ARRAY_INVALID"));
        return {};
    }

    const QJsonObject request = QJsonObject::fromVariantMap(definition);
    QJsonObject normalized;
    const QString id = request.value(QStringLiteral("id")).toString();
    normalized.insert(QStringLiteral("id"), id.isEmpty()
        ? QString::fromStdString(model::generateCanonicalId().value) : id);
    normalized.insert(QStringLiteral("name"), request.value(QStringLiteral("name")));
    normalized.insert(QStringLiteral("version"),
                      request.value(QStringLiteral("version")).toString(QStringLiteral("1.0.0")));
    normalized.insert(QStringLiteral("kind"), QStringLiteral("atomic"));
    normalized.insert(QStringLiteral("status"), QStringLiteral("draft"));
    if (request.contains(QStringLiteral("description")))
        normalized.insert(QStringLiteral("description"), request.value(QStringLiteral("description")));
    const QJsonValue rawMembers = request.value(QStringLiteral("members"));
    if (!rawMembers.isArray()) {
        setLastError(QStringLiteral("OBJECT_TYPE_MEMBERS_REQUIRED"));
        return {};
    }
    QJsonArray members;
    for (const auto &v : rawMembers.toArray()) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("OBJECT_TYPE_MEMBER_INVALID"));
            return {};
        }
        const QJsonObject raw = v.toObject();
        QJsonObject member;
        const QString mid = raw.value(QStringLiteral("id")).toString();
        member.insert(QStringLiteral("id"), mid.isEmpty()
            ? QString::fromStdString(model::generateCanonicalId().value) : mid);
        member.insert(QStringLiteral("name"), raw.value(QStringLiteral("name")));
        member.insert(QStringLiteral("category"), raw.value(QStringLiteral("category")));
        member.insert(QStringLiteral("valueType"), raw.value(QStringLiteral("valueType")));
        if (!raw.value(QStringLiteral("configurable")).isBool()) {
            setLastError(QStringLiteral("OBJECT_MEMBER_CONFIGURABLE_REQUIRED"));
            return {};
        }
        member.insert(QStringLiteral("configurable"), raw.value(QStringLiteral("configurable")));
        if (raw.contains(QStringLiteral("required"))) {
            if (!raw.value(QStringLiteral("required")).isBool()) {
                setLastError(QStringLiteral("OBJECT_MEMBER_REQUIRED_FLAG_INVALID"));
                return {};
            }
            member.insert(QStringLiteral("required"), raw.value(QStringLiteral("required")));
        }
        if (raw.contains(QStringLiteral("unit")))
            member.insert(QStringLiteral("unit"), raw.value(QStringLiteral("unit")));
        if (raw.contains(QStringLiteral("defaultValue")))
            member.insert(QStringLiteral("defaultValue"), raw.value(QStringLiteral("defaultValue")));
        if (raw.contains(QStringLiteral("description")))
            member.insert(QStringLiteral("description"), raw.value(QStringLiteral("description")));
        members.append(member);
    }
    normalized.insert(QStringLiteral("members"), members);
    model::ObjectTypeDefinition parsed;
    if (!draft::parseObjectType(normalized, &parsed)) {
        setLastError(QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID"));
        return {};
    }

    QJsonArray types = previous.toArray();
    for (const QJsonValue &v : types) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("OBJECT_TYPES_EXISTING_INVALID"));
            return {};
        }
        const auto other = v.toObject();
        if (other.value(QStringLiteral("id")) == normalized.value(QStringLiteral("id")) &&
            other.value(QStringLiteral("version")) == normalized.value(QStringLiteral("version"))) {
            setLastError(QStringLiteral("OBJECT_TYPE_VERSION_EXISTS"));
            return {};
        }
    }
    types.append(normalized);
    slot.insert(QStringLiteral("objectTypes"), types);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("definitions"), slot);
    m_objectTypesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return normalized.toVariantMap();
}

QVariantMap ProjectDocumentController::instantiateEditingObjectDraft(
    const QString &typeId, const QString &typeVersion, const QString &name,
    const QVariantMap &parameterOverrides, int expectedRevision)
{
    namespace draft = huayan::designer::objectdraft;
    namespace model = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("OBJECT_INSTANCE_STALE_EDITING_REVISION"));
        return {};
    }
    QJsonObject definitions;
    QJsonObject objects;
    if (!draft::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !draft::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)) {
        setLastError(QStringLiteral("INVALID_CANONICAL_OBJECT_MODEL"));
        return {};
    }
    if (!definitions.value(QStringLiteral("objectTypes")).isArray()) {
        setLastError(QStringLiteral("OBJECT_TYPE_NOT_DEFINED"));
        return {};
    }
    const QJsonValue original = objects.value(QStringLiteral("instances"));
    if (!original.isUndefined() && !original.isArray()) {
        setLastError(QStringLiteral("OBJECT_INSTANCES_ARRAY_INVALID"));
        return {};
    }

    model::ObjectTypeDefinition resolved;
    bool found = false;
    for (const QJsonValue &v : definitions.value(QStringLiteral("objectTypes")).toArray()) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID"));
            return {};
        }
        const QJsonObject candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")).toString() == typeId &&
            candidate.value(QStringLiteral("version")).toString() == typeVersion) {
            if (found || !draft::parseObjectType(candidate, &resolved)) {
                setLastError(QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID"));
                return {};
            }
            found = true;
        }
    }
    if (!found) {
        setLastError(QStringLiteral("OBJECT_TYPE_VERSION_NOT_FOUND"));
        return {};
    }
    model::IndustrialObjectInstance instance;
    instance.id = model::generateCanonicalId();
    instance.typeRef = {resolved.id, resolved.version};
    instance.name = name.toStdString();
    QJsonObject serializedValues;
    const QJsonObject values = QJsonObject::fromVariantMap(parameterOverrides);
    for (auto it = values.begin(); it != values.end(); ++it) {
        bool memberFound = false;
        for (const auto &m : resolved.members) {
            if (m.id.value != it.key().toStdString()) continue;
            memberFound = true;
            const auto scalar = draft::readScalar(it.value(), m.valueType);
            if (!scalar) {
                setLastError(QStringLiteral("OBJECT_INSTANCE_PARAMETER_TYPE_INVALID"));
                return {};
            }
            instance.parameterValues.emplace(m.id.value, *scalar);
            serializedValues.insert(it.key(), draft::scalarToJson(*scalar));
            break;
        }
        if (!memberFound) {
            setLastError(QStringLiteral("OBJECT_INSTANCE_UNKNOWN_MEMBER"));
            return {};
        }
    }
    QVariantList warnings;
    for (const auto &issue : model::validateObjectInstance(resolved, instance)) {
        if (issue.code != "required-config-missing") {
            setLastError(QString::fromStdString(issue.code));
            return {};
        }
        warnings.append(QVariantMap{
            {QStringLiteral("code"), QString::fromStdString(issue.code)},
            {QStringLiteral("memberId"), QString::fromStdString(issue.memberId)}});
    }

    QJsonObject item;
    item.insert(QStringLiteral("id"), QString::fromStdString(instance.id.value));
    item.insert(QStringLiteral("name"), name);
    item.insert(QStringLiteral("status"), QStringLiteral("draft"));
    QJsonObject ref;
    ref.insert(QStringLiteral("id"), typeId);
    ref.insert(QStringLiteral("version"), typeVersion);
    item.insert(QStringLiteral("typeRef"), ref);
    item.insert(QStringLiteral("parameterValues"), serializedValues);
    QJsonArray instances = original.toArray();
    instances.append(item);
    objects.insert(QStringLiteral("instances"), instances);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("objects"), objects);
    m_objectInstancesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QVariantMap result = item.toVariantMap();
    result.insert(QStringLiteral("warnings"), warnings);
    return result;
}

QVariantMap ProjectDocumentController::reuseObjectInstanceDraft(
    const QString &sourceObjectId, const QString &applicationInstanceId,
    const QString &roleId, const QString &pageId, const QString &newName,
    const QVariantMap &parameterOverrides, int expectedRevision)
{
    return reuseObjectInstanceDraftNamed(sourceObjectId, applicationInstanceId,
        roleId, pageId, newName, parameterOverrides, QVariantMap(), expectedRevision);
}

QVariantMap ProjectDocumentController::reuseObjectInstanceDraftNamed(
    const QString &sourceObjectId, const QString &applicationInstanceId,
    const QString &roleId, const QString &pageId, const QString &newName,
    const QVariantMap &parameterOverrides, const QVariantMap &pointNameOverrides,
    int expectedRevision)
{
    namespace draft = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("REUSE_STALE_REVISION"));
        return {};
    }
    const QString name = newName.trimmed();
    if (sourceObjectId.isEmpty() || applicationInstanceId.isEmpty() || roleId.isEmpty()
            || name.isEmpty()) {
        setLastError(QStringLiteral("REUSE_TARGET_REQUIRED"));
        return {};
    }

    QJsonObject objects, definitions, applications, data;
    if (!draft::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)
            || !draft::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions)
            || !draft::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications)
            || !draft::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("REUSE_MODEL_INVALID"));
        return {};
    }

    const auto findById = [](const QJsonArray &array, const QString &id) -> QJsonObject {
        for (const QJsonValue &v : array) {
            if (v.isObject() && v.toObject().value(QStringLiteral("id")).toString() == id)
                return v.toObject();
        }
        return {};
    };

    const QJsonArray sourceInstances = objects.value(QStringLiteral("instances")).toArray();
    const QJsonObject source = findById(sourceInstances, sourceObjectId);
    if (source.isEmpty()) {
        setLastError(QStringLiteral("REUSE_SOURCE_OBJECT"));
        return {};
    }
    for (const QJsonValue &v : sourceInstances) {
        if (v.toObject().value(QStringLiteral("name")).toString() == name) {
            setLastError(QStringLiteral("REUSE_NAME"));
            return {};
        }
    }

    const QJsonArray appInstances = applications.value(QStringLiteral("applicationInstances")).toArray();
    QJsonObject app = findById(appInstances, applicationInstanceId);
    if (app.isEmpty()) {
        setLastError(QStringLiteral("REUSE_APPLICATION"));
        return {};
    }
    const QJsonObject appRef = app.value(QStringLiteral("definitionRef")).toObject();
    const QJsonObject appDef = huayan::designer::applicationdraft::findExactDefinition(
        definitions.value(QStringLiteral("applicationDefinitions")).toArray(), appRef);
    QJsonObject role;
    for (const QJsonValue &rv : appDef.value(QStringLiteral("roles")).toArray()) {
        if (rv.toObject().value(QStringLiteral("id")).toString() == roleId) {
            role = rv.toObject();
            break;
        }
    }
    if (role.isEmpty() || role.value(QStringLiteral("typeRef")).toObject()
            != source.value(QStringLiteral("typeRef")).toObject()) {
        setLastError(QStringLiteral("REUSE_ROLE_TYPE"));
        return {};
    }
    int assigned = 0;
    for (const QJsonValue &av : app.value(QStringLiteral("roleAssignments")).toArray()) {
        if (av.toObject().value(QStringLiteral("roleId")).toString() == roleId) ++assigned;
    }
    const int capacity = role.value(QStringLiteral("max")).toInt(0);
    if (capacity > 0 && assigned >= capacity) {
        setLastError(QStringLiteral("REUSE_ROLE_CAPACITY"));
        return {};
    }

    const QVariantMap originalProject = m_editingDocument.value(QStringLiteral("project")).toMap();
    QVariantList pages = originalProject.value(QStringLiteral("pages")).toList();
    int pageIndex = -1;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages.at(i).toMap().value(QStringLiteral("id")).toString() == pageId) {
            pageIndex = i;
            break;
        }
    }
    // Empty pageId intentionally requests model-only reuse. A nonempty
    // stale target must not silently turn visual reuse into model-only reuse.
    if (!pageId.isEmpty() && pageIndex < 0) {
        setLastError(QStringLiteral("REUSE_TARGET_PAGE_NOT_FOUND"));
        return {};
    }

    const auto newId = []() { return QUuid::createUuid().toString(QUuid::WithoutBraces); };
    const QString objectId = newId();
    const QString assignmentId = newId();

    QJsonObject newInstance = source;
    newInstance.insert(QStringLiteral("id"), objectId);
    newInstance.insert(QStringLiteral("name"), name);
    newInstance.insert(QStringLiteral("status"), QStringLiteral("draft"));
    QJsonObject parameters = source.value(QStringLiteral("parameterValues")).toObject();
    const QJsonObject sourceTypeRef = source.value(QStringLiteral("typeRef")).toObject();
    for (auto it = parameterOverrides.constBegin(); it != parameterOverrides.constEnd(); ++it) {
        bool configurable = false;
        QString valueType;
        for (const QJsonValue& tv : definitions.value(QStringLiteral("objectTypes")).toArray()) {
            const QJsonObject td = tv.toObject();
            if (td.value(QStringLiteral("id")) != sourceTypeRef.value(QStringLiteral("id"))
                    || td.value(QStringLiteral("version")) != sourceTypeRef.value(QStringLiteral("version")))
                continue;
            for (const QJsonValue& mv : td.value(QStringLiteral("members")).toArray()) {
                const QJsonObject md = mv.toObject();
                if (md.value(QStringLiteral("id")).toString() != it.key()) continue;
                configurable = md.value(QStringLiteral("configurable")).toBool(false)
                    && md.value(QStringLiteral("category")).toString() != QStringLiteral("measurement");
                valueType = md.value(QStringLiteral("valueType")).toString();
                break;
            }
            break;
        }
        if (!configurable) { setLastError(QStringLiteral("REUSE_PARAMETER_NOT_CONFIGURABLE")); return {}; }
        const int kind = it.value().metaType().id();
        const bool typeOk = (valueType == QStringLiteral("number")
                                && (kind == QMetaType::Double || kind == QMetaType::Int))
            || (valueType == QStringLiteral("integer")
                                && (kind == QMetaType::LongLong || kind == QMetaType::Int))
            || (valueType == QStringLiteral("boolean") && kind == QMetaType::Bool)
            || (valueType == QStringLiteral("string") && kind == QMetaType::QString);
        if (!typeOk) { setLastError(QStringLiteral("REUSE_PARAMETER_TYPE")); return {}; }
        parameters.insert(it.key(), QJsonValue::fromVariant(it.value()));
    }
    newInstance.insert(QStringLiteral("parameterValues"), parameters);
    QJsonArray newInstances = sourceInstances;
    newInstances.append(newInstance);
    objects.insert(QStringLiteral("instances"), newInstances);

    QJsonArray assignments = app.value(QStringLiteral("roleAssignments")).toArray();
    QJsonObject assignment;
    assignment.insert(QStringLiteral("id"), assignmentId);
    assignment.insert(QStringLiteral("roleId"), roleId);
    assignment.insert(QStringLiteral("objectInstanceId"), objectId);
    assignments.append(assignment);
    app.insert(QStringLiteral("roleAssignments"), assignments);
    QJsonArray newApps = appInstances;
    for (int i = 0; i < newApps.size(); ++i) {
        if (newApps.at(i).toObject().value(QStringLiteral("id")).toString() == applicationInstanceId)
            newApps[i] = app;
    }
    applications.insert(QStringLiteral("applicationInstances"), newApps);

    // 只复制 Read/Unresolved 的设计期连接；采集路径、观测值、质量不复制。
    const QJsonArray oldConnections = data.value(QStringLiteral("objectMemberConnections")).toArray();
    QJsonArray newConnections = oldConnections;
    QVariantList tags = originalProject.value(QStringLiteral("tags")).toList();
    QVariantList createdTags;
    QSet<QString> usedTagNames;
    for (const QVariant& tv : tags)
        usedTagNames.insert(tv.toMap().value(QStringLiteral("name")).toString().trimmed());
    QHash<QString, QString> connectionMap;
    QStringList connectionIds;
    for (const QJsonValue &cv : oldConnections) {
        const QJsonObject c = cv.toObject();
        if (c.value(QStringLiteral("applicationInstanceId")).toString() != applicationInstanceId
                || c.value(QStringLiteral("target")).toObject()
                       .value(QStringLiteral("objectInstanceId")).toString() != sourceObjectId)
            continue;
        if (c.value(QStringLiteral("direction")).toString() != QStringLiteral("Read")
                || c.value(QStringLiteral("resolution")).toString() != QStringLiteral("Unresolved")) {
            // 已配置/写入/表达式连接不能静默跳过，否则产生半复用与悬空表现引用。
            setLastError(QStringLiteral("REUSE_CONNECTION_UNSUPPORTED"));
            return {};
        }
        const QString pointId = newId();
        const QString connectionId = newId();
        QJsonObject pointSource;
        pointSource.insert(QStringLiteral("kind"), QStringLiteral("projectPoint"));
        pointSource.insert(QStringLiteral("pointId"), pointId);
        QJsonObject target = c.value(QStringLiteral("target")).toObject();
        target.insert(QStringLiteral("objectInstanceId"), objectId);
        QJsonObject copied;
        copied.insert(QStringLiteral("id"), connectionId);
        copied.insert(QStringLiteral("applicationInstanceId"), applicationInstanceId);
        copied.insert(QStringLiteral("roleAssignmentId"), assignmentId);
        copied.insert(QStringLiteral("source"), pointSource);
        copied.insert(QStringLiteral("target"), target);
        copied.insert(QStringLiteral("direction"), QStringLiteral("Read"));
        copied.insert(QStringLiteral("formation"), QStringLiteral("Direct"));
        copied.insert(QStringLiteral("resolution"), QStringLiteral("Unresolved"));
        newConnections.append(copied);
        connectionMap.insert(c.value(QStringLiteral("id")).toString(), connectionId);
        connectionIds.append(connectionId);
        const QString memberForPoint = c.value(QStringLiteral("target")).toObject()
            .value(QStringLiteral("memberId")).toString();
        QString pointType;
        QString pointUnit;
        QString memberName;
        const QJsonObject typeRef = source.value(QStringLiteral("typeRef")).toObject();
        for (const QJsonValue& tv : definitions.value(QStringLiteral("objectTypes")).toArray()) {
            const QJsonObject def = tv.toObject();
            if (def.value(QStringLiteral("id")) != typeRef.value(QStringLiteral("id"))
                    || def.value(QStringLiteral("version")) != typeRef.value(QStringLiteral("version")))
                continue;
            for (const QJsonValue& mv : def.value(QStringLiteral("members")).toArray()) {
                const QJsonObject md = mv.toObject();
                if (md.value(QStringLiteral("id")).toString() != memberForPoint) continue;
                const QString memberType = md.value(QStringLiteral("valueType")).toString();
                if (memberType == QStringLiteral("number")) pointType = QStringLiteral("double");
                else if (memberType == QStringLiteral("integer")) pointType = QStringLiteral("int");
                else if (memberType == QStringLiteral("boolean")) pointType = QStringLiteral("bool");
                else if (memberType == QStringLiteral("string")) pointType = QStringLiteral("string");
                pointUnit = md.value(QStringLiteral("unit")).toString();
                memberName = md.value(QStringLiteral("name")).toString();
                break;
            }
            break;
        }
        if (pointType.isEmpty()) {
            setLastError(QStringLiteral("REUSE_POINT_TYPE_UNKNOWN"));
            return {};
        }
        const QString label = memberName.isEmpty() ? QStringLiteral("成员") : memberName;
        const QString baseName = name + QStringLiteral(".") + label;
        const QString requestedName = pointNameOverrides.value(c.value(QStringLiteral("id")).toString()).toString().trimmed();
        QString pointName;
        if (requestedName.isEmpty()) {
            pointName = baseName;
            for (int suffix = 2; usedTagNames.contains(pointName); ++suffix)
                pointName = baseName + QStringLiteral(".") + QString::number(suffix);
        } else {
            // 用户显式输入冲突必须整份拒绝，不能静默加后缀改变其命名意图。
            if (usedTagNames.contains(requestedName)) {
                setLastError(QStringLiteral("REUSE_POINT_NAME_EXISTS"));
                return {};
            }
            pointName = requestedName;
        }
        usedTagNames.insert(pointName);
        QVariantMap tag;
        tag.insert(QStringLiteral("id"), pointId);
        tag.insert(QStringLiteral("name"), pointName);
        tag.insert(QStringLiteral("dataType"), pointType);
        if (!pointUnit.isEmpty()) tag.insert(QStringLiteral("unit"), pointUnit);
        tags.append(tag);
        createdTags.append(tag);
    }
    // A name override belongs to one of the connections actually copied.
    // A stale dialog selection must not silently fall back to a generated name.
    for (auto it = pointNameOverrides.constBegin(); it != pointNameOverrides.constEnd(); ++it) {
        if (!connectionMap.contains(it.key())) {
            setLastError(QStringLiteral("REUSE_POINT_OVERRIDE_NOT_FOUND"));
            return {};
        }
    }
    data.insert(QStringLiteral("objectMemberConnections"), newConnections);
    QJsonArray dataTags = data.value(QStringLiteral("tags")).toArray();
    for (const QVariant& tag : createdTags) dataTags.append(QJsonValue::fromVariant(tag));
    data.insert(QStringLiteral("tags"), dataTags);

    QVariantMap newProject = originalProject;
    newProject.insert(QStringLiteral("tags"), tags);
    QStringList widgetIds;
    if (pageIndex >= 0) {
    QVariantMap page = pages.at(pageIndex).toMap();
    QVariantList items = page.value(QStringLiteral("items")).toList();
    const int originalCount = items.size();
    int pageWidth = page.value(QStringLiteral("width")).toInt();
    int pageHeight = page.value(QStringLiteral("height")).toInt();
    if (pageWidth <= 0) pageWidth = 1920;
    if (pageHeight <= 0) pageHeight = 1080;
    auto overlapsExisting = [&items](qint64 x, qint64 y, qint64 w, qint64 h) {
        for (const QVariant& iv : items) {
            const QVariantMap im = iv.toMap();
            const qint64 ix = im.value(QStringLiteral("x")).toInt();
            const qint64 iy = im.value(QStringLiteral("y")).toInt();
            qint64 iw = im.value(QStringLiteral("width")).toInt();
            qint64 ih = im.value(QStringLiteral("height")).toInt();
            if (iw <= 0) iw = 160;
            if (ih <= 0) ih = 120;
            if (x < ix + iw && x + w > ix && y < iy + ih && y + h > iy) return true;
        }
        return false;
    };
    for (int i = 0; i < originalCount; ++i) {
        QVariantMap item = items.at(i).toMap();
        bool selected = item.value(QStringLiteral("objectRef")).toString() == sourceObjectId;
        if (!selected) {
            for (const QVariant& rv : item.value(QStringLiteral("memberPresentationRefs")).toList()) {
                if (connectionMap.contains(rv.toMap().value(QStringLiteral("connectionId")).toString())) {
                    selected = true;
                    break;
                }
            }
        }
        if (!selected) continue;
        QVariantMap copied = item;
        const QString widgetId = newId();
        int w = item.value(QStringLiteral("width")).toInt();
        int h = item.value(QStringLiteral("height")).toInt();
        if (w <= 0) w = 160;
        if (h <= 0) h = 120;
        qint64 nx = qint64(item.value(QStringLiteral("x")).toInt()) + w + 24;
        qint64 ny = item.value(QStringLiteral("y")).toInt();
        if (nx + w > pageWidth) {
            nx = item.value(QStringLiteral("x")).toInt();
            ny += qint64(h) + 24;
        }
        if (nx < 0 || ny < 0 || nx + w > pageWidth || ny + h > pageHeight
                || overlapsExisting(nx, ny, w, h)) {
            // 与旧图元或已复制图元相交时按网格寻找空位；无空位则整份拒绝。
            bool found = false;
            for (qint64 gy = 24; gy + h <= pageHeight && !found; gy += qint64(h) + 24) {
                for (qint64 gx = 24; gx + w <= pageWidth; gx += qint64(w) + 24) {
                    if (!overlapsExisting(gx, gy, w, h)) {
                        nx = gx; ny = gy; found = true; break;
                    }
                }
            }
            if (!found) {
                setLastError(QStringLiteral("REUSE_NO_FREE_PLACEMENT"));
                return {};
            }
        }
        copied.insert(QStringLiteral("id"), widgetId);
        copied.insert(QStringLiteral("objectRef"), objectId);
        copied.insert(QStringLiteral("label"), name);
        copied.insert(QStringLiteral("x"), static_cast<int>(nx));
        copied.insert(QStringLiteral("y"), static_cast<int>(ny));
        QVariantList refs = copied.value(QStringLiteral("memberPresentationRefs")).toList();
        for (int j = 0; j < refs.size(); ++j) {
            QVariantMap ref = refs.at(j).toMap();
            const QString mapped = connectionMap.value(ref.value(QStringLiteral("connectionId")).toString());
            if (!mapped.isEmpty()) {
                ref.insert(QStringLiteral("id"), newId());
                ref.insert(QStringLiteral("connectionId"), mapped);
                ref.insert(QStringLiteral("objectInstanceId"), objectId);
            } else if (!ref.value(QStringLiteral("connectionId")).toString().isEmpty()) {
                // 未映射的成员引用不能原样保留，否则新对象仍指向旧连接。
                setLastError(QStringLiteral("REUSE_UNMAPPED_MEMBER_REFERENCE"));
                return {};
            }
            refs[j] = ref;
        }
        copied.insert(QStringLiteral("memberPresentationRefs"), refs);
        // 混合普通 tag 绑定与成员引用不属于当前支持的同型复用范围；
        // 整份拒绝，不静默删除用户已有绑定。
        // The editor overlay can contain a new Tag reference before save folds
        // it into bindingModels. Check both representations before copying.
        for (const QString &key : {QStringLiteral("bindingModels"), QStringLiteral("bindings")}) {
            const QVariant value = copied.value(key);
            // Reject legacy nonempty maps rather than copying unresolved/shared sources.
            if (value.isValid() && value.metaType().id() != QMetaType::QVariantList
                    && !(value.metaType().id() == QMetaType::QVariantMap && value.toMap().isEmpty())) {
                setLastError(QStringLiteral("REUSE_MIXED_TAG_REFERENCE"));
                return {};
            }
            for (const QVariant& bv : value.toList()) {
                if (!bv.toMap().value(QStringLiteral("sourceRef")).toString().isEmpty()) {
                    setLastError(QStringLiteral("REUSE_MIXED_TAG_REFERENCE"));
                    return {};
                }
            }
        }
        items.append(copied);
        widgetIds.append(widgetId);
    }
    page.insert(QStringLiteral("items"), items);
    pages[pageIndex] = page;
    }
    newProject.insert(QStringLiteral("pages"), pages);

    m_editingDocument.insert(QStringLiteral("project"), newProject);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("objects"), objects);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("applications"), applications);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    // 标记真实被修改的 subkey；不能重置基线，否则本次新增对象/连接保存时被当作未修改。
    m_objectInstancesDirty = true;
    m_applicationInstancesDirty = true;
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());

    QVariantMap result;
    result.insert(QStringLiteral("id"), objectId);
    result.insert(QStringLiteral("objectId"), objectId);
    result.insert(QStringLiteral("assignmentId"), assignmentId);
    result.insert(QStringLiteral("widgetIds"), widgetIds);
    result.insert(QStringLiteral("connectionIds"), connectionIds);
    return result;
}

QVariantMap ProjectDocumentController::updateEditingObjectInstanceDraft(
    const QString &instanceId, const QVariantMap &parameterOverrides, int expectedRevision)
{
    namespace draft = huayan::designer::objectdraft;
    namespace model = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("OBJECT_INSTANCE_STALE_EDITING_REVISION"));
        return {};
    }
    if (instanceId.trimmed().isEmpty()) {
        setLastError(QStringLiteral("OBJECT_INSTANCE_ID_REQUIRED"));
        return {};
    }
    QJsonObject definitions, objects;
    if (!draft::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !draft::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)) {
        setLastError(QStringLiteral("INVALID_CANONICAL_OBJECT_MODEL"));
        return {};
    }
    QJsonArray instances = objects.value(QStringLiteral("instances")).toArray();
    int target = -1;
    for (int i = 0; i < instances.size(); ++i) {
        if (instances.at(i).toObject().value(QStringLiteral("id")).toString() == instanceId) {
            target = i; break;
        }
    }
    if (target < 0) {
        setLastError(QStringLiteral("OBJECT_INSTANCE_NOT_FOUND"));
        return {};
    }
    const QJsonObject item = instances.at(target).toObject();
    const QJsonObject ref = item.value(QStringLiteral("typeRef")).toObject();
    const QString typeId = ref.value(QStringLiteral("id")).toString();
    const QString typeVersion = ref.value(QStringLiteral("version")).toString();

    // 定义身份按 (id, version) 精确解析；解析不到就拒绝编辑，绝不回退到别的版本。
    model::ObjectTypeDefinition resolved;
    bool found = false;
    for (const QJsonValue &v : definitions.value(QStringLiteral("objectTypes")).toArray()) {
        if (!v.isObject()) continue;
        const QJsonObject candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")).toString() == typeId &&
            candidate.value(QStringLiteral("version")).toString() == typeVersion) {
            if (found || !draft::parseObjectType(candidate, &resolved)) {
                setLastError(QStringLiteral("OBJECT_TYPE_CONTRACT_INVALID"));
                return {};
            }
            found = true;
        }
    }
    if (!found) {
        setLastError(QStringLiteral("OBJECT_TYPE_VERSION_NOT_FOUND"));
        return {};
    }

    const QJsonObject oldValues = item.value(QStringLiteral("parameterValues")).toObject();
    QJsonObject serializedValues = oldValues;
    const QJsonObject values = QJsonObject::fromVariantMap(parameterOverrides);
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        const model::ObjectMemberDefinition *member = nullptr;
        for (const auto &m : resolved.members)
            if (m.id.value == it.key().toStdString()) { member = &m; break; }
        if (!member) {
            setLastError(QStringLiteral("OBJECT_INSTANCE_UNKNOWN_MEMBER"));
            return {};
        }
        // 测量/不可配置项不得作为工程参数写入（防止把运行值伪装成设计参数）。
        if (!member->configurable ||
            member->category == model::ObjectMemberCategory::Measurement) {
            setLastError(QStringLiteral("OBJECT_INSTANCE_MEMBER_NOT_CONFIGURABLE"));
            return {};
        }
        const auto scalar = draft::readScalar(it.value(), member->valueType);
        if (!scalar) {
            setLastError(QStringLiteral("OBJECT_INSTANCE_PARAMETER_TYPE_INVALID"));
            return {};
        }
        serializedValues.insert(it.key(), draft::scalarToJson(*scalar));
    }

    QJsonObject updated = item;
    updated.insert(QStringLiteral("parameterValues"), serializedValues);
    instances.replace(target, updated);
    objects.insert(QStringLiteral("instances"), instances);
    draft::setSessionSlot(&m_editingDocument, QStringLiteral("objects"), objects);
    m_objectInstancesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return updated.toVariantMap();
}

QVariantList ProjectDocumentController::editingApplicationDefinitions() const
{
    QJsonObject definitions;
    if (!huayan::designer::objectdraft::sessionSlot(
            m_editingDocument, QStringLiteral("definitions"), &definitions)) return {};
    return definitions.value(QStringLiteral("applicationDefinitions")).toArray().toVariantList();
}

QVariantList ProjectDocumentController::editingApplicationInstances() const
{
    QJsonObject applications;
    if (!huayan::designer::objectdraft::sessionSlot(
            m_editingDocument, QStringLiteral("applications"), &applications)) return {};
    return applications.value(QStringLiteral("applicationInstances")).toArray().toVariantList();
}

QVariantMap ProjectDocumentController::createEditingApplicationDefinitionDraft(
    const QVariantMap &definition, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("APPLICATION_STALE_EDITING_REVISION"));
        return {};
    }
    QJsonObject definitions;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions)) {
        setLastError(QStringLiteral("APPLICATION_DEFINITIONS_SLOT_INVALID"));
        return {};
    }
    const auto existing = definitions.value(QStringLiteral("applicationDefinitions"));
    const auto objectTypes = definitions.value(QStringLiteral("objectTypes"));
    if ((!existing.isUndefined() && !existing.isArray()) || !objectTypes.isArray()) {
        setLastError(QStringLiteral("APPLICATION_DEFINITION_INPUT_INVALID"));
        return {};
    }
    const auto requested = QJsonObject::fromVariantMap(definition);
    QJsonObject normalized;
    normalized.insert(QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value));
    normalized.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
    normalized.insert(QStringLiteral("name"), requested.value(QStringLiteral("name")));
    normalized.insert(QStringLiteral("status"), QStringLiteral("draft"));
    const auto inputRoles = requested.value(QStringLiteral("roles"));
    if (!inputRoles.isArray() || inputRoles.toArray().isEmpty()) {
        setLastError(QStringLiteral("APPLICATION_ROLES_REQUIRED"));
        return {};
    }
    QJsonArray roles;
    for (const auto &v : inputRoles.toArray()) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("APPLICATION_ROLE_INVALID"));
            return {};
        }
        const auto inputRole = v.toObject();
        const auto ref = inputRole.value(QStringLiteral("typeRef")).toObject();
        if (!ad::resolvesDraftType(objectTypes.toArray(), ref)) {
            setLastError(QStringLiteral("APPLICATION_ROLE_TYPE_UNRESOLVED"));
            return {};
        }
        QJsonObject role;
        role.insert(QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value));
        role.insert(QStringLiteral("name"), inputRole.value(QStringLiteral("name")));
        role.insert(QStringLiteral("typeRef"), ref);
        role.insert(QStringLiteral("min"), inputRole.value(QStringLiteral("min")));
        role.insert(QStringLiteral("max"), inputRole.value(QStringLiteral("max")));
        roles.append(role);
    }
    normalized.insert(QStringLiteral("roles"), roles);
    if (!ad::isDraftDefinition(normalized)) {
        setLastError(QStringLiteral("APPLICATION_DEFINITION_CONTRACT_INVALID"));
        return {};
    }
    QJsonArray updated = existing.toArray();
    updated.append(normalized);
    definitions.insert(QStringLiteral("applicationDefinitions"), updated);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("definitions"), definitions);
    m_applicationDefinitionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return normalized.toVariantMap();
}

QVariantMap ProjectDocumentController::instantiateEditingApplicationDraft(
    const QString &definitionId, const QString &version, const QString &name,
    int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("APPLICATION_STALE_EDITING_REVISION"));
        return {};
    }
    if (name.trimmed().isEmpty()) {
        setLastError(QStringLiteral("APPLICATION_INSTANCE_NAME_REQUIRED"));
        return {};
    }
    QJsonObject definitions, applications;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications)) {
        setLastError(QStringLiteral("APPLICATION_MODEL_SLOT_INVALID"));
        return {};
    }
    const auto defined = definitions.value(QStringLiteral("applicationDefinitions"));
    const auto instances = applications.value(QStringLiteral("applicationInstances"));
    if (!defined.isArray() || (!instances.isUndefined() && !instances.isArray())) {
        setLastError(QStringLiteral("APPLICATION_MODEL_STRUCTURE_INVALID"));
        return {};
    }
    const QJsonObject ref{{QStringLiteral("id"), definitionId},
                          {QStringLiteral("version"), version}};
    const auto resolvedDefinition = ad::findExactDefinition(defined.toArray(), ref);
    if (!ad::resolvesDraftDefinition(resolvedDefinition,
            definitions.value(QStringLiteral("objectTypes")).toArray())) {
        setLastError(QStringLiteral("APPLICATION_DEFINITION_VERSION_UNRESOLVED"));
        return {};
    }
    QJsonObject instance;
    instance.insert(QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value));
    instance.insert(QStringLiteral("name"), name.trimmed());
    instance.insert(QStringLiteral("status"), QStringLiteral("draft"));
    instance.insert(QStringLiteral("definitionRef"), ref);
    instance.insert(QStringLiteral("roleAssignments"), QJsonArray());
    QJsonArray updated = instances.toArray();
    updated.append(instance);
    applications.insert(QStringLiteral("applicationInstances"), updated);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("applications"), applications);
    m_applicationInstancesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return instance.toVariantMap();
}

QVariantMap ProjectDocumentController::assignEditingObjectToApplicationRole(
    const QString &applicationId, const QString &roleId, const QString &objectInstanceId,
    int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("APPLICATION_STALE_EDITING_REVISION"));
        return {};
    }
    QJsonObject definitions, applications, objects;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)) {
        setLastError(QStringLiteral("APPLICATION_MODEL_SLOT_INVALID"));
        return {};
    }
    const auto defined = definitions.value(QStringLiteral("applicationDefinitions"));
    const auto current = applications.value(QStringLiteral("applicationInstances"));
    const auto availableObjects = objects.value(QStringLiteral("instances"));
    if (!defined.isArray() || !current.isArray() || !availableObjects.isArray()) {
        setLastError(QStringLiteral("APPLICATION_MODEL_STRUCTURE_INVALID"));
        return {};
    }
    const auto app = ad::findInstance(current.toArray(), applicationId);
    const auto object = ad::findInstance(availableObjects.toArray(), objectInstanceId);
    if (app.isEmpty() || object.isEmpty()) {
        setLastError(QStringLiteral("APPLICATION_OR_OBJECT_NOT_FOUND"));
        return {};
    }
    const auto definition = ad::findExactDefinition(
        defined.toArray(), app.value(QStringLiteral("definitionRef")).toObject());
    if (definition.isEmpty()) {
        setLastError(QStringLiteral("APPLICATION_DEFINITION_UNRESOLVED"));
        return {};
    }
    QJsonObject role;
    int matches = 0;
    for (const auto &v : definition.value(QStringLiteral("roles")).toArray()) {
        const auto r = v.toObject();
        if (r.value(QStringLiteral("id")).toString() == roleId) {
            role = r;
            ++matches;
        }
    }
    if (matches != 1 || object.value(QStringLiteral("typeRef")).toObject() !=
            role.value(QStringLiteral("typeRef")).toObject()) {
        setLastError(QStringLiteral("APPLICATION_ROLE_OBJECT_TYPE_MISMATCH"));
        return {};
    }
    const auto inputAssignments = app.value(QStringLiteral("roleAssignments"));
    if (!ad::validApplicationAssignments(app, definition,
            definitions.value(QStringLiteral("objectTypes")).toArray(), availableObjects.toArray())) {
        setLastError(QStringLiteral("APPLICATION_ASSIGNMENTS_INVALID"));
        return {};
    }
    int roleCount = 0;
    for (const auto &v : inputAssignments.toArray()) {
        const auto existing = v.toObject();
        if (existing.value(QStringLiteral("roleId")).toString() == roleId) {
            if (existing.value(QStringLiteral("objectInstanceId")).toString() ==
                    objectInstanceId) {
                setLastError(QStringLiteral("APPLICATION_ROLE_DUPLICATE_ASSIGNMENT"));
                return {};
            }
            ++roleCount;
        }
    }
    if (roleCount >= role.value(QStringLiteral("max")).toInt()) {
        setLastError(QStringLiteral("APPLICATION_ROLE_CAPACITY_EXCEEDED"));
        return {};
    }
    QJsonObject assignment{
        {QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value)},
        {QStringLiteral("roleId"), roleId},
        {QStringLiteral("objectInstanceId"), objectInstanceId}
    };
    QJsonArray assignments = inputAssignments.toArray();
    assignments.append(assignment);
    QJsonArray updated;
    for (const auto &v : current.toArray()) {
        auto entry = v.toObject();
        if (entry.value(QStringLiteral("id")).toString() == applicationId)
            entry.insert(QStringLiteral("roleAssignments"), assignments);
        updated.append(entry);
    }
    applications.insert(QStringLiteral("applicationInstances"), updated);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("applications"), applications);
    m_applicationInstancesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return assignment.toVariantMap();
}

QVariantMap ProjectDocumentController::createEditingMonitoringApplicationDraft(
    const QString &name, const QString &objectInstanceId, int maxObjects,
    int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("APPLICATION_STALE_EDITING_REVISION"));
        return {};
    }
    if (name.trimmed().isEmpty() || maxObjects < 1 || maxObjects > 100000) {
        setLastError(QStringLiteral("APPLICATION_SETUP_INVALID"));
        return {};
    }
    QJsonObject definitions, applications, objects;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)) {
        setLastError(QStringLiteral("APPLICATION_MODEL_SLOT_INVALID"));
        return {};
    }
    const QJsonValue existingDefs = definitions.value(QStringLiteral("applicationDefinitions"));
    const QJsonValue existingApps = applications.value(QStringLiteral("applicationInstances"));
    const QJsonValue types = definitions.value(QStringLiteral("objectTypes"));
    const QJsonValue objectInstances = objects.value(QStringLiteral("instances"));
    if ((!existingDefs.isUndefined() && !existingDefs.isArray()) ||
        (!existingApps.isUndefined() && !existingApps.isArray()) ||
        !types.isArray() || !objectInstances.isArray()) {
        setLastError(QStringLiteral("APPLICATION_MODEL_STRUCTURE_INVALID"));
        return {};
    }
    const QJsonObject object = ad::findInstance(objectInstances.toArray(), objectInstanceId);
    const QJsonObject typeRef = object.value(QStringLiteral("typeRef")).toObject();
    if (object.isEmpty() || !ad::resolvesDraftType(types.toArray(), typeRef)) {
        setLastError(QStringLiteral("APPLICATION_TARGET_OBJECT_UNRESOLVED"));
        return {};
    }
    const QString roleId = QString::fromStdString(eng::generateCanonicalId().value);
    const QString definitionId = QString::fromStdString(eng::generateCanonicalId().value);
    const QString applicationId = QString::fromStdString(eng::generateCanonicalId().value);
    const QString assignmentId = QString::fromStdString(eng::generateCanonicalId().value);
    const QJsonObject role{
        {QStringLiteral("id"), roleId},
        {QStringLiteral("name"), QStringLiteral("监控对象")},
        {QStringLiteral("typeRef"), typeRef},
        {QStringLiteral("min"), 1},
        {QStringLiteral("max"), maxObjects}
    };
    const QJsonObject definition{
        {QStringLiteral("id"), definitionId},
        {QStringLiteral("name"), name.trimmed()},
        {QStringLiteral("version"), QStringLiteral("1.0.0")},
        {QStringLiteral("status"), QStringLiteral("draft")},
        {QStringLiteral("roles"), QJsonArray{role}}
    };
    if (!ad::isDraftDefinition(definition)) {
        setLastError(QStringLiteral("APPLICATION_DEFINITION_CONTRACT_INVALID"));
        return {};
    }
    const QJsonObject ref{{QStringLiteral("id"), definitionId},
                          {QStringLiteral("version"), QStringLiteral("1.0.0")}};
    const QJsonObject assignment{
        {QStringLiteral("id"), assignmentId},
        {QStringLiteral("roleId"), roleId},
        {QStringLiteral("objectInstanceId"), objectInstanceId}
    };
    const QJsonObject application{
        {QStringLiteral("id"), applicationId},
        {QStringLiteral("name"), name.trimmed()},
        {QStringLiteral("status"), QStringLiteral("draft")},
        {QStringLiteral("definitionRef"), ref},
        {QStringLiteral("roleAssignments"), QJsonArray{assignment}}
    };
    // Stage both slots first; publish one authority mutation and one revision.
    QJsonArray defs = existingDefs.toArray();
    QJsonArray apps = existingApps.toArray();
    defs.append(definition);
    apps.append(application);
    definitions.insert(QStringLiteral("applicationDefinitions"), defs);
    applications.insert(QStringLiteral("applicationInstances"), apps);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("definitions"), definitions);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("applications"), applications);
    m_applicationDefinitionsDirty = true;
    m_applicationInstancesDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QVariantMap result = application.toVariantMap();
    result.insert(QStringLiteral("roleId"), roleId);
    result.insert(QStringLiteral("applicationDefinitionId"), definitionId);
    return result;
}

QVariantList ProjectDocumentController::editingMeasurementConnections() const
{
    QJsonObject data;
    if (!huayan::designer::objectdraft::sessionSlot(
            m_editingDocument, QStringLiteral("data"), &data)) return {};
    return data.value(QStringLiteral("objectMemberConnections")).toArray().toVariantList();
}

QVariantList ProjectDocumentController::editingMemberPresentationRefs() const
{
    // 权威投影：遍历当前工程的全部页面/图元，返回带 pageId/widgetId 的稳定引用。
    // QML 不再用 lastCanvasWidgets（只代表最近画布）猜测工程级统计。
    QVariantList out;
    const QVariantMap project = m_editingDocument.value(QStringLiteral("project")).toMap();
    const QVariantList pages = project.value(QStringLiteral("pages")).toList();
    for (const QVariant &pv : pages) {
        const QVariantMap page = pv.toMap();
        const QString pageId = page.value(QStringLiteral("id")).toString();
        const QVariantList items = page.value(QStringLiteral("items")).toList();
        for (const QVariant &iv : items) {
            const QVariantMap item = iv.toMap();
            const QVariantList refs = item.value(QStringLiteral("memberPresentationRefs")).toList();
            for (const QVariant &rv : refs) {
                QVariantMap ref = rv.toMap();
                ref.insert(QStringLiteral("pageId"), pageId);
                ref.insert(QStringLiteral("widgetId"), item.value(QStringLiteral("id")).toString());
                ref.insert(QStringLiteral("widgetTitle"), item.value(QStringLiteral("properties")).toMap()
                           .value(QStringLiteral("title")).toString());
                out.append(ref);
            }
        }
    }
    return out;
}

QVariantMap ProjectDocumentController::attachEditingMemberToWidgetDraft(
    const QString &pageId, const QString &widgetId,
    const QString &targetProperty, const QString &connectionId,
    int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_STALE_REVISION"));
        return {};
    }
    const QString property = targetProperty.trimmed();
    if (pageId.isEmpty() || widgetId.isEmpty() || property.isEmpty() ||
        connectionId.isEmpty()) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_TARGET_REQUIRED"));
        return {};
    }

    // The connection is the one engineering fact that identifies the
    // application, role, object instance, concrete type version and member.
    QJsonObject data;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_DATA_INVALID"));
        return {};
    }
    const QJsonValue entries = data.value(QStringLiteral("objectMemberConnections"));
    if (!entries.isArray()) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_CONNECTIONS_UNAVAILABLE"));
        return {};
    }
    QJsonObject connection;
    int connectionMatches = 0;
    for (const QJsonValue &v : entries.toArray()) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("PRESENTATION_MEMBER_CONNECTION_INVALID"));
            return {};
        }
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")).toString() == connectionId) {
            connection = candidate;
            ++connectionMatches;
        }
    }
    if (connectionMatches != 1 ||
        connection.value(QStringLiteral("resolution")).toString() != QStringLiteral("Unresolved") ||
        connection.value(QStringLiteral("direction")).toString() != QStringLiteral("Read")) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_CONNECTION_NOT_DRAFT_READ"));
        return {};
    }

    // Recheck the stable endpoint against the same engineering authority;
    // never trust a connection ID alone if its target has become dangling.
    QJsonObject definitions, applications, objects;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects)) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_MODEL_INVALID"));
        return {};
    }
    const auto target = connection.value(QStringLiteral("target")).toObject();
    const QString objectId = target.value(QStringLiteral("objectInstanceId")).toString();
    const QString memberId = target.value(QStringLiteral("memberId")).toString();
    const auto object = ad::findInstance(
        objects.value(QStringLiteral("instances")).toArray(), objectId);
    const auto app = ad::findInstance(
        applications.value(QStringLiteral("applicationInstances")).toArray(),
        connection.value(QStringLiteral("applicationInstanceId")).toString());
    const auto appDef = ad::findExactDefinition(
        definitions.value(QStringLiteral("applicationDefinitions")).toArray(),
        app.value(QStringLiteral("definitionRef")).toObject());
    if (object.isEmpty() || app.isEmpty() || appDef.isEmpty() ||
        target.value(QStringLiteral("typeVersion")) !=
            object.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("version"))) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_OBJECT_UNRESOLVED"));
        return {};
    }
    bool assignmentResolved = false;
    for (const auto &a : app.value(QStringLiteral("roleAssignments")).toArray()) {
        const auto assignment = a.toObject();
        if (assignment.value(QStringLiteral("id")) !=
                connection.value(QStringLiteral("roleAssignmentId")) ||
            assignment.value(QStringLiteral("objectInstanceId")).toString() != objectId)
            continue;
        for (const auto &r : appDef.value(QStringLiteral("roles")).toArray()) {
            const auto role = r.toObject();
            if (role.value(QStringLiteral("id")) == assignment.value(QStringLiteral("roleId")) &&
                role.value(QStringLiteral("typeRef")).toObject() ==
                    object.value(QStringLiteral("typeRef")).toObject())
                assignmentResolved = true;
        }
    }
    if (!assignmentResolved) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_ROLE_UNRESOLVED"));
        return {};
    }
    bool memberResolved = false;
    QString memberValueType;
    for (const auto &tv : definitions.value(QStringLiteral("objectTypes")).toArray()) {
        const auto type = tv.toObject();
        if (type.value(QStringLiteral("id")) !=
                object.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("id")) ||
            type.value(QStringLiteral("version")) !=
                object.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("version")))
            continue;
        eng::ObjectTypeDefinition parsed;
        if (!dr::parseObjectType(type, &parsed)) continue;
        for (const auto &member : parsed.members)
            if (member.id.value == memberId.toStdString() &&
                member.category == eng::ObjectMemberCategory::Measurement) {
                memberResolved = true;
                switch (member.valueType) {
                case eng::ObjectValueType::Number: memberValueType = QStringLiteral("number"); break;
                case eng::ObjectValueType::Integer: memberValueType = QStringLiteral("integer"); break;
                case eng::ObjectValueType::Boolean: memberValueType = QStringLiteral("boolean"); break;
                case eng::ObjectValueType::String: memberValueType = QStringLiteral("string"); break;
                default: memberValueType.clear(); break;
                }
            }
    }
    if (!memberResolved) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_DEFINITION_UNRESOLVED"));
        return {};
    }

    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    int widgetMatches = 0;
    QVariantMap authored;
    for (int pi = 0; pi < pages.size(); ++pi) {
        QVariantMap page = pages.at(pi).toMap();
        if (page.value(QStringLiteral("id")).toString() != pageId) continue;
        QVariantList items = page.value(QStringLiteral("items")).toList();
        for (int wi = 0; wi < items.size(); ++wi) {
            QVariantMap item = items.at(wi).toMap();
            if (item.value(QStringLiteral("id")).toString() != widgetId) continue;
            ++widgetMatches;
            // 目标属性准入（复核 7119151238）：属性必须属于该组件的真实可绑定
            // schema，且值类型与工业成员兼容；不存在/不可绑定/类型不兼容一律拒绝。
            {
                const QString widgetType = item.value(QStringLiteral("type")).toString();
                const QVariantMap schema = componentSchemaFor(widgetType);
                const QVariantList schemaProps = schema.value(QStringLiteral("properties")).toList();
                if (schemaProps.isEmpty()) {
                    setLastError(QStringLiteral("PRESENTATION_MEMBER_WIDGET_SCHEMA_UNAVAILABLE"));
                    return {};
                }
                bool propertyAllowed = false;
                bool typeCompatible = memberValueType.isEmpty();
                for (const QVariant &sv : schemaProps) {
                    const QVariantMap sp = sv.toMap();
                    if (sp.value(QStringLiteral("id")).toString() != property) continue;
                    const QString kind = sp.value(QStringLiteral("kind")).toString();
                    if (kind == QLatin1String("editable")) continue;  // 仅可绑定属性准入
                    propertyAllowed = true;
                    const QString pt = sp.value(QStringLiteral("valueType")).toString();
                    typeCompatible = (pt == memberValueType)
                        || (pt == QLatin1String("double") && memberValueType == QLatin1String("number"))
                        || (pt == QLatin1String("int") && memberValueType == QLatin1String("integer"))
                        // 工业资产 schema 用 bool，工业对象成员契约用 boolean；
                        // 与 double/number、int/integer 同样是同一标量的两种拼写。
                        || (pt == QLatin1String("bool") && memberValueType == QLatin1String("boolean"))
                        // 工业资产的 bindable 插槽声明为 tag（未指定标量），实际类型由
                        // 所连接的工程成员决定；不能把通用绑定插槽误判为类型不匹配。
                        || pt == QLatin1String("tag");
                    break;
                }
                if (!propertyAllowed) {
                    setLastError(QStringLiteral("PRESENTATION_MEMBER_PROPERTY_NOT_BINDABLE"));
                    return {};
                }
                if (!typeCompatible) {
                    setLastError(QStringLiteral("PRESENTATION_MEMBER_PROPERTY_TYPE_INCOMPATIBLE"));
                    return {};
                }
            }
            const QVariant old = item.value(QStringLiteral("memberPresentationRefs"));
            if (old.isValid() && !old.canConvert<QVariantList>()) {
                setLastError(QStringLiteral("PRESENTATION_MEMBER_REFS_INVALID"));
                return {};
            }
            QVariantList refs = old.toList();
            for (const auto &ref : refs) {
                const QVariantMap r = ref.toMap();
                if (r.value(QStringLiteral("targetProperty")).toString() == property) {
                    setLastError(QStringLiteral("PRESENTATION_MEMBER_PROPERTY_ALREADY_USED"));
                    return {};
                }
            }
            // 跨表示同目标冲突：普通绑定已占用该属性时，不静默并入成员引用来源，
            // 原子拒绝并要求用户先显式解除其一（#2917 双泵实证）。不删除既有工程事实。
            for (const QVariant &bv : item.value(QStringLiteral("bindingModels")).toList()) {
                if (bv.toMap().value(QStringLiteral("targetProperty")).toString() == property) {
                    setLastError(QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT"));
                    return {};
                }
            }
            const QVariant simpleBindings = item.value(QStringLiteral("bindings"));
            if (simpleBindings.metaType().id() == QMetaType::QVariantMap) {
                if (simpleBindings.toMap().contains(property)) {
                    setLastError(QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT"));
                    return {};
                }
            } else if (simpleBindings.metaType().id() == QMetaType::QVariantList) {
                for (const QVariant &sv : simpleBindings.toList()) {
                    if (sv.toMap().value(QStringLiteral("targetProperty")).toString() == property) {
                        setLastError(QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT"));
                        return {};
                    }
                }
            }
            // This is a design reference, not bindingModels. Runtime cannot
            // render it as a Good sample before the authoritative projection exists.
            authored = QVariantMap{
                {QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value)},
                {QStringLiteral("targetProperty"), property},
                {QStringLiteral("connectionId"), connectionId},
                {QStringLiteral("objectInstanceId"), objectId},
                {QStringLiteral("memberId"), memberId},
                {QStringLiteral("status"), QStringLiteral("draft")}
            };
            refs.append(authored);
            item.insert(QStringLiteral("memberPresentationRefs"), refs);
            items[wi] = item;
            page.insert(QStringLiteral("items"), items);
            pages[pi] = page;
        }
    }
    if (widgetMatches != 1 || authored.isEmpty()) {
        setLastError(QStringLiteral("PRESENTATION_MEMBER_WIDGET_NOT_UNIQUE"));
        return {};
    }
    project.insert(QStringLiteral("pages"), pages);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return authored;
}

QVariantMap ProjectDocumentController::resolveEditingBindingSourceConflict(
    const QString &pageId, const QString &widgetId,
    const QString &targetProperty, const QString &mode,
    const QString &bindingId, const QString &refId, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("BINDING_CONFLICT_STALE_REVISION"));
        return {};
    }
    const QString property = targetProperty.trimmed();
    const bool keepTag = mode == QLatin1String("keepTag");
    const bool keepMember = mode == QLatin1String("keepMember");
    if (pageId.isEmpty() || widgetId.isEmpty() || property.isEmpty()
            || bindingId.isEmpty() || refId.isEmpty() || (!keepTag && !keepMember)) {
        setLastError(QStringLiteral("BINDING_CONFLICT_REQUEST_INVALID"));
        return {};
    }

    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    int pageMatches = 0;
    int widgetMatches = 0;
    QVariantMap widget;
    for (int pi = 0; pi < pages.size(); ++pi) {
        QVariantMap page = pages.at(pi).toMap();
        const bool targetPage = page.value(QStringLiteral("id")).toString() == pageId;
        if (targetPage) ++pageMatches;
        const QVariantList items = page.value(QStringLiteral("items")).toList();
        for (const QVariant &iv : items) {
            QVariantMap item = iv.toMap();
            // widgetId 是工程级身份（Shell overlay 按 widgetId 全局索引），跨页重复即歧义，
            // 不能只在指定页计数而放过其他页面的同名图元。
            if (item.value(QStringLiteral("id")).toString() != widgetId) continue;
            ++widgetMatches;
            if (targetPage) widget = item;
        }
    }
    if (pageMatches != 1 || widgetMatches != 1) {
        setLastError(QStringLiteral("BINDING_CONFLICT_TARGET_NOT_UNIQUE"));
        return {};
    }

    // 两类表示都必须是数组；bindings 允许兼容的空 map，但不允许非空 map 的旧格式，
    // 不借 toList() 空结果静默丢失来源或复制共享来源。
    const QVariant modelsV = widget.value(QStringLiteral("bindingModels"));
    const QVariant refsV = widget.value(QStringLiteral("memberPresentationRefs"));
    const QVariant simpleV = widget.value(QStringLiteral("bindings"));
    if (!modelsV.isValid() || !refsV.isValid()
            || modelsV.metaType().id() != QMetaType::QVariantList
            || refsV.metaType().id() != QMetaType::QVariantList) {
        setLastError(QStringLiteral("BINDING_CONFLICT_REPRESENTATION_INVALID"));
        return {};
    }
    // simple 兼容表示只允许：缺失、空 map、或数组；string/number 等非兼容形态不得静默当空。
    if (simpleV.isValid() && simpleV.metaType().id() != QMetaType::QVariantList
            && simpleV.metaType().id() != QMetaType::QVariantMap) {
        setLastError(QStringLiteral("BINDING_CONFLICT_REPRESENTATION_INVALID"));
        return {};
    }
    if (simpleV.isValid() && simpleV.metaType().id() == QMetaType::QVariantMap
            && !simpleV.toMap().isEmpty()) {
        setLastError(QStringLiteral("BINDING_CONFLICT_LEGACY_MAP_REJECTED"));
        return {};
    }

    QVariantList models = modelsV.toList();
    QVariantList refs = refsV.toList();
    QVariantList simple = simpleV.metaType().id() == QMetaType::QVariantList ? simpleV.toList() : QVariantList();
    auto rowsFor = [&property](const QVariantList &rows) {
        QVariantList out;
        for (const QVariant &rv : rows) {
            QVariantMap r = rv.toMap();
            if (r.value(QStringLiteral("targetProperty")).toString() == property)
                out.append(r);
        }
        return out;
    };
    const QVariantList propModels = rowsFor(models);
    const QVariantList propRefs = rowsFor(refs);
    const QVariantList propSimple = rowsFor(simple);
    if (propModels.size() != 1 || propRefs.size() != 1 || propSimple.size() > 1) {
        setLastError(QStringLiteral("BINDING_CONFLICT_NOT_UNIQUE"));
        return {};
    }
    const QVariantMap model = propModels.first().toMap();
    const QVariantMap ref = propRefs.first().toMap();
    if (model.value(QStringLiteral("id")).toString() != bindingId
            || ref.value(QStringLiteral("id")).toString() != refId) {
        setLastError(QStringLiteral("BINDING_CONFLICT_ID_MISMATCH"));
        return {};
    }
    if (model.value(QStringLiteral("sourceType")).toString() != QLatin1String("tag")) {
        setLastError(QStringLiteral("BINDING_CONFLICT_UNSUPPORTED_SOURCE"));
        return {};
    }
    const QString tagName = model.value(QStringLiteral("sourceRef")).toString();
    const QVariantList tags = project.value(QStringLiteral("tags")).toList();
    int tagMatches = 0;
    for (const QVariant &tv : tags)
        if (tv.toMap().value(QStringLiteral("name")).toString() == tagName) ++tagMatches;
    if (tagName.isEmpty() || tagMatches != 1) {
        setLastError(QStringLiteral("BINDING_CONFLICT_TAG_UNRESOLVED"));
        return {};
    }
    // R2 保守收口：simple 兼容投影是保存时会折回正式绑定的第二表示，其
    // transformExpression/valueType/options.fallback 等字段无法用逐字段比较可靠证明
    // 与正式绑定完全等价（字符串兜底会混淆类型/精度）。按 7611438417 的允许路径，
    // 目标属性只要存在非空 simple 投影即拒绝此次冲突裁决，要求用户先走统一保存链
    // 收敛为单一正式来源，不再猜测等价；空/缺失 simple 仍可走下面的单事务。
    if (!propSimple.isEmpty()) {
        setLastError(QStringLiteral("BINDING_CONFLICT_SIMPLE_PROJECTION_REQUIRES_SAVE"));
        return {};
    }

    // 成员引用必须是尚未配置的只读 Direct 草稿连接，且目标与引用自身一致。
    QJsonObject data;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("BINDING_CONFLICT_DATA_INVALID"));
        return {};
    }
    const QString connectionId = ref.value(QStringLiteral("connectionId")).toString();
    QJsonValue matchedConnection;
    int connectionMatches = 0;
    for (const QJsonValue &cv : data.value(QStringLiteral("objectMemberConnections")).toArray()) {
        if (cv.isObject() && cv.toObject().value(QStringLiteral("id")).toString() == connectionId) {
            matchedConnection = cv;
            ++connectionMatches;
        }
    }
    if (connectionMatches != 1 || !matchedConnection.isObject()) {
        setLastError(QStringLiteral("BINDING_CONFLICT_CONNECTION_UNRESOLVED"));
        return {};
    }
    const QJsonObject connection = matchedConnection.toObject();
    const QJsonObject target = connection.value(QStringLiteral("target")).toObject();
    if (connection.value(QStringLiteral("direction")).toString() != QLatin1String("Read")
            || connection.value(QStringLiteral("resolution")).toString() != QLatin1String("Unresolved")
            || connection.value(QStringLiteral("formation")).toString() != QLatin1String("Direct")
            || target.value(QStringLiteral("objectInstanceId")).toString()
                    != ref.value(QStringLiteral("objectInstanceId")).toString()
            || target.value(QStringLiteral("memberId")).toString()
                    != ref.value(QStringLiteral("memberId")).toString()) {
        setLastError(QStringLiteral("BINDING_CONFLICT_MEMBER_UNSUPPORTED"));
        return {};
    }

    // keepMember 时若该图元来自资产目录且处于继承态，无法证明删除普通覆盖后
    // 回退值保真，拒绝并交由完整继承分析流程，不暗中禁用继承。
    // Canvas 对缺失 inherit 默认按 true 处理（继承态），故缺字段同样必须保守拒绝，
    // 不能用 toBool() 的缺值 false 误判为非继承而放行。
    if (keepMember
            && (widget.contains(QStringLiteral("fromAssetCatalog"))
                || widget.contains(QStringLiteral("assetSource"))
                || widget.contains(QStringLiteral("sourceVersion")))
            && (!widget.contains(QStringLiteral("inherit"))
                || widget.value(QStringLiteral("inherit")).toBool())) {
        setLastError(QStringLiteral("BINDING_CONFLICT_INHERITED_DEFAULT_REQUIRES_ANALYSIS"));
        return {};
    }

    // 全部校验通过后只改目标属性来源，不触碰共享 connection/point/对象/其他引用。
    QVariantList nextModels, nextRefs, nextSimple;
    for (const QVariant &mv : models)
        if (mv.toMap().value(QStringLiteral("id")).toString() != bindingId
                || mv.toMap().value(QStringLiteral("targetProperty")).toString() != property)
            nextModels.append(mv);
    for (const QVariant &rv : refs)
        if (rv.toMap().value(QStringLiteral("id")).toString() != refId
                || rv.toMap().value(QStringLiteral("targetProperty")).toString() != property)
            nextRefs.append(rv);
    for (const QVariant &sv : simple)
        if (sv.toMap().value(QStringLiteral("targetProperty")).toString() != property)
            nextSimple.append(sv);
    if (keepTag) {
        widget.insert(QStringLiteral("memberPresentationRefs"), nextRefs);
    } else {
        widget.insert(QStringLiteral("bindingModels"), nextModels);
        widget.insert(QStringLiteral("bindings"), nextSimple);
    }

    for (int pi = 0; pi < pages.size(); ++pi) {
        QVariantMap page = pages.at(pi).toMap();
        if (page.value(QStringLiteral("id")).toString() != pageId) continue;
        QVariantList items = page.value(QStringLiteral("items")).toList();
        for (int wi = 0; wi < items.size(); ++wi) {
            if (items.at(wi).toMap().value(QStringLiteral("id")).toString() != widgetId) continue;
            items[wi] = widget;
        }
        page.insert(QStringLiteral("items"), items);
        pages[pi] = page;
    }
    project.insert(QStringLiteral("pages"), pages);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QVariantMap receipt;
    receipt.insert(QStringLiteral("ok"), true);
    receipt.insert(QStringLiteral("pageId"), pageId);
    receipt.insert(QStringLiteral("widgetId"), widgetId);
    receipt.insert(QStringLiteral("targetProperty"), property);
    receipt.insert(QStringLiteral("mode"), mode);
    receipt.insert(QStringLiteral("revision"), m_editingRevision);
    return receipt;
}

QVariantMap ProjectDocumentController::createEditingMeasurementConnectionDraft(
    const QString &applicationId, const QString &objectInstanceId,
    const QString &memberId, const QString &pointName, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    namespace ad = huayan::designer::applicationdraft;
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_STALE_EDITING_REVISION"));
        return {};
    }
    const QString point = pointName.trimmed();
    if (point.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_POINT_NAME_REQUIRED"));
        return {};
    }
    QJsonObject definitions, objects, applications, data;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications) ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_SLOT_INVALID"));
        return {};
    }
    const QJsonValue typeDefs = definitions.value(QStringLiteral("objectTypes"));
    const QJsonValue objectInstances = objects.value(QStringLiteral("instances"));
    const QJsonValue appDefs = definitions.value(QStringLiteral("applicationDefinitions"));
    const QJsonValue appInstances = applications.value(QStringLiteral("applicationInstances"));
    const QJsonValue existingConnections = data.value(QStringLiteral("objectMemberConnections"));
    if (!typeDefs.isArray() || !objectInstances.isArray() || !appDefs.isArray() ||
        !appInstances.isArray() ||
        (!existingConnections.isUndefined() && !existingConnections.isArray())) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_STRUCTURE_INVALID"));
        return {};
    }
    const QJsonObject object = ad::findInstance(objectInstances.toArray(), objectInstanceId);
    const QJsonObject application = ad::findInstance(appInstances.toArray(), applicationId);
    if (object.isEmpty() || application.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_TARGET_NOT_FOUND"));
        return {};
    }
    const QJsonObject typeRef = object.value(QStringLiteral("typeRef")).toObject();
    const QJsonObject appDef = ad::findExactDefinition(
        appDefs.toArray(), application.value(QStringLiteral("definitionRef")).toObject());
    if (appDef.isEmpty() || !ad::resolvesDraftType(typeDefs.toArray(), typeRef)) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_DEFINITION_UNRESOLVED"));
        return {};
    }
    QString assignmentId;
    int assignmentCount = 0;
    const QJsonArray assignments = application.value(QStringLiteral("roleAssignments")).toArray();
    if (!ad::validApplicationAssignments(application, appDef, typeDefs.toArray(), objectInstances.toArray())) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_ROLE_BINDINGS_INVALID"));
        return {};
    }
    for (const auto &v : assignments) {
        const QJsonObject assignment = v.toObject();
        if (assignment.value(QStringLiteral("objectInstanceId")).toString() != objectInstanceId)
            continue;
        for (const auto &rv : appDef.value(QStringLiteral("roles")).toArray()) {
            const auto r = rv.toObject();
            if (r.value(QStringLiteral("id")) == assignment.value(QStringLiteral("roleId"))
                && r.value(QStringLiteral("typeRef")).toObject() == typeRef) {
                assignmentId = assignment.value(QStringLiteral("id")).toString();
                ++assignmentCount;
            }
        }
    }
    // Ambiguity is not a valid source of engineering member identity.
    if (assignmentCount != 1 || !ad::isUuid(QJsonValue(assignmentId))) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_ROLE_UNRESOLVED"));
        return {};
    }

    eng::ObjectTypeDefinition resolvedType;
    int typesMatched = 0;
    for (const auto &v : typeDefs.toArray()) {
        const auto candidate = v.toObject();
        if (candidate.value(QStringLiteral("id")) == typeRef.value(QStringLiteral("id")) &&
            candidate.value(QStringLiteral("version")) == typeRef.value(QStringLiteral("version"))) {
            if (!dr::parseObjectType(candidate, &resolvedType)) {
                setLastError(QStringLiteral("MEMBER_CONNECTION_TYPE_INVALID"));
                return {};
            }
            ++typesMatched;
        }
    }
    if (typesMatched != 1) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_TYPE_AMBIGUOUS"));
        return {};
    }
    const eng::ObjectMemberDefinition *member = nullptr;
    for (const auto &m : resolvedType.members) {
        if (m.id.value == memberId.toStdString()) {
            member = &m;
            break;
        }
    }
    if (!member || member->category != eng::ObjectMemberCategory::Measurement) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_NOT_MEASUREMENT"));
        return {};
    }
    QVariantMap project = m_editingDocument.value(QStringLiteral("project")).toMap();
    QVariantList tags = project.value(QStringLiteral("tags")).toList();
    for (const auto &v : tags) {
        if (v.toMap().value(QStringLiteral("name")).toString() == point) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_POINT_NAME_EXISTS"));
            return {};
        }
    }
    for (const auto &v : existingConnections.toArray()) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_EXISTING_INVALID"));
            return {};
        }
        const auto other = v.toObject();
        const auto endpoint = other.value(QStringLiteral("target")).toObject();
        if (other.value(QStringLiteral("applicationInstanceId")).toString() == applicationId &&
            endpoint.value(QStringLiteral("objectInstanceId")).toString() == objectInstanceId &&
            endpoint.value(QStringLiteral("memberId")).toString() == memberId) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_ALREADY_EXISTS"));
            return {};
        }
    }
    const QString pointId = QString::fromStdString(eng::generateCanonicalId().value);
    const QString connectionId = QString::fromStdString(eng::generateCanonicalId().value);
    QString dataType = QStringLiteral("double");
    if (member->valueType == eng::ObjectValueType::Integer) dataType = QStringLiteral("int");
    else if (member->valueType == eng::ObjectValueType::Boolean) dataType = QStringLiteral("bool");
    else if (member->valueType == eng::ObjectValueType::String) dataType = QStringLiteral("string");
    QVariantMap tag{{QStringLiteral("id"), pointId},
                    {QStringLiteral("name"), point},
                    {QStringLiteral("dataType"), dataType},
                    {QStringLiteral("unit"), QString::fromStdString(member->unit)}};
    tags.append(tag);
    project.insert(QStringLiteral("tags"), tags);
    QJsonObject source{
        {QStringLiteral("kind"), QStringLiteral("projectPoint")},
        {QStringLiteral("pointId"), pointId}
    };
    QJsonObject target{
        {QStringLiteral("objectInstanceId"), objectInstanceId},
        {QStringLiteral("memberId"), memberId},
        {QStringLiteral("typeVersion"), typeRef.value(QStringLiteral("version"))}
    };
    QJsonObject connection{
        {QStringLiteral("id"), connectionId},
        {QStringLiteral("applicationInstanceId"), applicationId},
        {QStringLiteral("roleAssignmentId"), assignmentId},
        {QStringLiteral("source"), source},
        {QStringLiteral("target"), target},
        {QStringLiteral("direction"), QStringLiteral("Read")},
        {QStringLiteral("formation"), QStringLiteral("Direct")},
        {QStringLiteral("resolution"), QStringLiteral("Unresolved")}
    };
    QJsonArray connections = existingConnections.toArray();
    connections.append(connection);
    data.insert(QStringLiteral("objectMemberConnections"), connections);
    // The Qt editing projection and the canonical data-slot projection must
    // agree *before* commit. Otherwise after the first save a later connection
    // would falsely fail the tag-subkey optimistic-concurrency check.
    data.insert(QStringLiteral("tags"), QJsonArray::fromVariantList(tags));

    // Two related facts staged before the one authority notification. The new
    // point is a DESIGN definition; no sample value, source timestamp or quality.
    m_editingDocument.insert(QStringLiteral("project"),
                             QVariantMap(project));
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QVariantMap result = connection.toVariantMap();
    result.insert(QStringLiteral("point"), tag);
    return result;
}

QVariantMap ProjectDocumentController::updateEditingMeasurementConnectionDraft(
    const QString &connectionId, const QString &pointName, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_STALE_EDITING_REVISION"));
        return {};
    }
    const QString point = pointName.trimmed();
    if (connectionId.isEmpty() || point.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_TARGET_REQUIRED"));
        return {};
    }
    QJsonObject data;
    QVariantMap project = m_editingDocument.value(QStringLiteral("project")).toMap();
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_SLOT_INVALID"));
        return {};
    }
    const QJsonValue entries = data.value(QStringLiteral("objectMemberConnections"));
    if (!entries.isArray()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_CONNECTIONS_UNAVAILABLE"));
        return {};
    }
    QJsonArray connections = entries.toArray();
    int matches = 0;
    QString pointId;
    for (int i = 0; i < connections.size(); ++i) {
        if (!connections.at(i).isObject()) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_EXISTING_INVALID"));
            return {};
        }
        QJsonObject c = connections.at(i).toObject();
        if (c.value(QStringLiteral("id")).toString() != connectionId) continue;
        ++matches;
        pointId = c.value(QStringLiteral("source")).toObject()
            .value(QStringLiteral("pointId")).toString();
    }
    if (matches != 1 || pointId.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_NOT_FOUND"));
        return {};
    }
    QVariantList tags = project.value(QStringLiteral("tags")).toList();
    int tagMatches = 0;
    for (int i = 0; i < tags.size(); ++i) {
        QVariantMap t = tags.at(i).toMap();
        if (t.value(QStringLiteral("id")).toString() != pointId) continue;
        ++tagMatches;
        if (t.value(QStringLiteral("name")).toString() != point) {
            for (const QVariant &other : tags) {
                if (other.toMap().value(QStringLiteral("id")).toString() != pointId
                    && other.toMap().value(QStringLiteral("name")).toString() == point) {
                    setLastError(QStringLiteral("MEMBER_CONNECTION_POINT_NAME_EXISTS"));
                    return {};
                }
            }
            t.insert(QStringLiteral("name"), point);
            tags[i] = t;
        }
    }
    if (tagMatches != 1) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_POINT_UNRESOLVED"));
        return {};
    }
    // 连接端点/方向/解析保持 draft 契约不变，只更新用户可编辑的点位名。
    project.insert(QStringLiteral("tags"), tags);
    data.insert(QStringLiteral("tags"), QJsonArray::fromVariantList(tags));
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    m_editingDocument.insert(QStringLiteral("project"), project);
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QJsonObject result;
    result.insert(QStringLiteral("id"), connectionId);
    result.insert(QStringLiteral("pointName"), point);
    result.insert(QStringLiteral("pointId"), pointId);
    return result.toVariantMap();
}

QVariantMap ProjectDocumentController::configureEditingConnectionSource(
    const QString &connectionId, const QString &dataSourceId,
    const QString &tagPath, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("MEMBER_SOURCE_STALE_EDITING_REVISION"));
        return {};
    }
    const QString sourceId = dataSourceId.trimmed();
    const QString path = tagPath.trimmed();
    if (connectionId.isEmpty() || sourceId.isEmpty() || path.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_SOURCE_IDENTITY_REQUIRED"));
        return {};
    }
    // 点位路径是 MQTT wire 的 tagPath（topic = huayan/v1/tags/<tagPath>）；
    // 不允许通配符/空白/斜杠，避免把无效路径当真实来源配置。
    if (path.contains(QLatin1Char(' ')) || path.contains(QLatin1Char('/'))
        || path.contains(QLatin1Char('#')) || path.contains(QLatin1Char('+'))) {
        setLastError(QStringLiteral("MEMBER_SOURCE_TAG_PATH_INVALID"));
        return {};
    }
    // 数据源必须是已启用的 MQTT 定义；Designer 不创建连接/凭据，不宣称已连接。
    const QVariantList sources = m_editingDocument.value(QStringLiteral("project"))
        .toMap().value(QStringLiteral("dataSources")).toList();
    int sourceMatches = 0;
    for (const QVariant &v : sources) {
        const QVariantMap s = v.toMap();
        if (s.value(QStringLiteral("id")).toString() != sourceId) continue;
        ++sourceMatches;
        if (s.value(QStringLiteral("type")).toString() != QLatin1String("mqtt")
            || !s.value(QStringLiteral("enabled")).toBool()
            || s.value(QStringLiteral("config")).toMap()
                   .value(QStringLiteral("host")).toString().trimmed().isEmpty()) {
            setLastError(QStringLiteral("MEMBER_SOURCE_NOT_MQTT_READY"));
            return {};
        }
    }
    if (sourceMatches != 1) {
        setLastError(QStringLiteral("MEMBER_SOURCE_NOT_FOUND"));
        return {};
    }
    QJsonObject data;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("MEMBER_SOURCE_DATA_SLOT_INVALID"));
        return {};
    }
    const QJsonValue entries = data.value(QStringLiteral("objectMemberConnections"));
    if (!entries.isArray()) {
        setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTIONS_UNAVAILABLE"));
        return {};
    }
    QJsonArray connections = entries.toArray();
    int matchIndex = -1;
    for (int i = 0; i < connections.size(); ++i) {
        const QJsonObject c = connections.at(i).toObject();
        if (c.value(QStringLiteral("id")).toString() != connectionId) continue;
        if (matchIndex >= 0) {
            setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTION_AMBIGUOUS"));
            return {};
        }
        matchIndex = i;
    }
    if (matchIndex < 0) {
        setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTION_NOT_FOUND"));
        return {};
    }
    // 两台泵的来源身份必须独立：同一 (dataSourceId, tagPath) 不得被另一条连接占用。
    for (int i = 0; i < connections.size(); ++i) {
        if (i == matchIndex) continue;
        const QJsonObject src = connections.at(i).toObject()
            .value(QStringLiteral("source")).toObject();
        if (src.value(QStringLiteral("dataSourceId")).toString() == sourceId
            && src.value(QStringLiteral("tagPath")).toString() == path) {
            setLastError(QStringLiteral("MEMBER_SOURCE_ALREADY_USED"));
            return {};
        }
    }
    QJsonObject connection = connections.at(matchIndex).toObject();
    QJsonObject source = connection.value(QStringLiteral("source")).toObject();
    // 只配置来源身份；pointId 与 resolution 保持不变（配置有效 != 已连接/有现场值）。
    source.insert(QStringLiteral("dataSourceId"), sourceId);
    source.insert(QStringLiteral("tagPath"), path);
    source.insert(QStringLiteral("protocol"), QStringLiteral("mqtt"));
    connection.insert(QStringLiteral("source"), source);
    connections.replace(matchIndex, connection);
    data.insert(QStringLiteral("objectMemberConnections"), connections);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    QVariantMap result = source.toVariantMap();
    result.insert(QStringLiteral("connectionId"), connectionId);
    result.insert(QStringLiteral("resolution"),
        connection.value(QStringLiteral("resolution")).toString(QStringLiteral("Unresolved")));
    return result;
}

bool ProjectDocumentController::clearEditingConnectionSource(
    const QString &connectionId, int expectedRevision)
{
    namespace dr = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("MEMBER_SOURCE_STALE_EDITING_REVISION"));
        return false;
    }
    QJsonObject data;
    if (connectionId.isEmpty() ||
        !dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)
        || !data.value(QStringLiteral("objectMemberConnections")).isArray()) {
        setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTIONS_UNAVAILABLE"));
        return false;
    }
    QJsonArray connections = data.value(QStringLiteral("objectMemberConnections")).toArray();
    int index = -1;
    for (int i = 0; i < connections.size(); ++i) {
        if (!connections.at(i).isObject()) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_EXISTING_INVALID"));
            return false;
        }
        if (connections.at(i).toObject().value(QStringLiteral("id")).toString() != connectionId)
            continue;
        if (index >= 0) {
            setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTION_AMBIGUOUS"));
            return false;
        }
        index = i;
    }
    if (index < 0) {
        setLastError(QStringLiteral("MEMBER_SOURCE_CONNECTION_NOT_FOUND"));
        return false;
    }
    QJsonObject connection = connections.at(index).toObject();
    QJsonObject source = connection.value(QStringLiteral("source")).toObject();
    if (source.value(QStringLiteral("kind")).toString() != QLatin1String("projectPoint")
        || source.value(QStringLiteral("pointId")).toString().isEmpty()
        || connection.value(QStringLiteral("resolution")).toString() != QLatin1String("Unresolved")
        || (source.value(QStringLiteral("dataSourceId")).toString().isEmpty()
            && source.value(QStringLiteral("tagPath")).toString().isEmpty()
            && source.value(QStringLiteral("protocol")).toString().isEmpty())) {
        setLastError(QStringLiteral("MEMBER_SOURCE_NOT_CONFIGURED_OR_INVALID"));
        return false;
    }
    // This removes ONLY acquisition configuration. Keep source.pointId,
    // connection.id, target identity, and all off-page presentation references.
    source.remove(QStringLiteral("dataSourceId"));
    source.remove(QStringLiteral("tagPath"));
    source.remove(QStringLiteral("protocol"));
    connection.insert(QStringLiteral("source"), source);
    connections.replace(index, connection);
    data.insert(QStringLiteral("objectMemberConnections"), connections);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return true;
}

namespace {
bool normalizeBindingsForValidation(const QVariant &bindings, QVariantList &out);
QStringList dataSourceSuppliedTags(const QVariantMap &source, bool *valid = nullptr);
} // namespace

bool ProjectDocumentController::removeEditingMeasurementConnectionDraft(
    const QString &connectionId, int expectedRevision,
    bool confirmPresentationRemoval)
{
    namespace dr = huayan::designer::objectdraft;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_STALE_EDITING_REVISION"));
        return false;
    }
    if (connectionId.isEmpty()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_TARGET_REQUIRED"));
        return false;
    }
    QJsonObject data;
    if (!dr::sessionSlot(m_editingDocument, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_SLOT_INVALID"));
        return false;
    }
    const QJsonValue entries = data.value(QStringLiteral("objectMemberConnections"));
    if (!entries.isArray()) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_CONNECTIONS_UNAVAILABLE"));
        return false;
    }
    QJsonArray connections = entries.toArray();
    int matches = 0;
    QString pointId;
    for (const QJsonValue &v : connections) {
        if (!v.isObject()) {
            setLastError(QStringLiteral("MEMBER_CONNECTION_EXISTING_INVALID"));
            return false;
        }
        const QJsonObject c = v.toObject();
        if (c.value(QStringLiteral("id")).toString() == connectionId) {
            ++matches;
            pointId = c.value(QStringLiteral("source")).toObject()
                .value(QStringLiteral("pointId")).toString();
        }
    }
    if (matches != 1) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_NOT_FOUND"));
        return false;
    }
    QJsonArray kept;
    for (const QJsonValue &v : connections)
        if (v.toObject().value(QStringLiteral("id")).toString() != connectionId) kept.append(v);
    data.insert(QStringLiteral("objectMemberConnections"), kept);

    // 表现引用必须同步清理，避免悬空 connectionId（authority 一致性）。
    QVariantMap project = m_editingDocument.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    int removedRefs = 0;
    for (int pi = 0; pi < pages.size(); ++pi) {
        QVariantMap page = pages.at(pi).toMap();
        QVariantList items = page.value(QStringLiteral("items")).toList();
        for (int wi = 0; wi < items.size(); ++wi) {
            QVariantMap item = items.at(wi).toMap();
            const QVariantList refs = item.value(QStringLiteral("memberPresentationRefs")).toList();
            QVariantList keptRefs;
            for (const QVariant &rv : refs) {
                if (rv.toMap().value(QStringLiteral("connectionId")).toString() == connectionId)
                    ++removedRefs;
                else keptRefs.append(rv);
            }
            if (keptRefs.size() != refs.size()) {
                item.insert(QStringLiteral("memberPresentationRefs"), keptRefs);
                items[wi] = item;
            }
        }
        page.insert(QStringLiteral("items"), items);
        pages[pi] = page;
    }
    // We have only altered local copies so far. Confirm destructive removal
    // before committing any slot, point, or page change.
    if (removedRefs > 0 && !confirmPresentationRemoval) {
        setLastError(QStringLiteral("MEMBER_CONNECTION_HAS_PRESENTATION_REFERENCES"));
        return false;
    }
    project.insert(QStringLiteral("pages"), pages);
    // 独立点位只在「无人再引用」时删除：其它连接仍引用同一 pointId 时保留，
    // 或该点位名仍被画面 bindingModels / Shell 绑定投影引用时保留。
    // 防止删除一台泵的连接误删另一台泵共享的数据来源或已有正式绑定。
    bool stillReferenced = false;
    for (const QJsonValue &v : kept) {
        if (v.toObject().value(QStringLiteral("source")).toObject()
                .value(QStringLiteral("pointId")).toString() == pointId) {
            stillReferenced = true;
            break;
        }
    }
    QString pointName;
    int matchingIds = 0;
    QVariantList tagsAll = project.value(QStringLiteral("tags")).toList();
    for (const QVariant &t : tagsAll)
        if (t.toMap().value(QStringLiteral("id")).toString() == pointId) {
            pointName = t.toMap().value(QStringLiteral("name")).toString();
            ++matchingIds;
        }
    int matchingNames = 0;
    for (const QVariant &t : tagsAll)
        if (t.toMap().value(QStringLiteral("name")).toString() == pointName)
            ++matchingNames;
    if (matchingIds != 1 || matchingNames != 1) stillReferenced = true;
    if (!stillReferenced && !pointName.isEmpty()) {
        for (const QVariant &pv : pages) {
            const QVariantList its = pv.toMap().value(QStringLiteral("items")).toList();
            for (const QVariant &iv : its) {
                const QVariantMap item = iv.toMap();
                QVariantList models;
                if (!normalizeBindingsForValidation(item.value(QStringLiteral("bindingModels")), models)
                    || !normalizeBindingsForValidation(item.value(QStringLiteral("bindings")), models)) {
                    // Cannot prove that incompatible persisted bindings are unreferenced.
                    stillReferenced = true;
                    continue;
                }
                for (const QVariant &bv : models) {
                    const QVariantMap bm = bv.toMap();
                    if (bm.value(QStringLiteral("sourceRef")).toString() == pointName
                        || bm.value(QStringLiteral("tag")).toString() == pointName)
                        stillReferenced = true;
                }
            }
        }
        for (const QVariant &source : project.value(QStringLiteral("dataSources")).toList()) {
            const QVariantMap definition = source.toMap();
            if (dataSourceSuppliedTags(definition).contains(pointName))
                stillReferenced = true;
            const QVariant mappings = definition.value(QStringLiteral("tagMappings"));
            if (mappings.isValid() && !mappings.canConvert<QVariantList>()) {
                stillReferenced = true;
                continue;
            }
            for (const QVariant &entry : mappings.toList()) {
                if (entry.metaType().id() != QMetaType::QVariantMap) {
                    QJsonParseError error;
                    const auto parsed = QJsonDocument::fromJson(entry.toByteArray(), &error);
                    if (error.error != QJsonParseError::NoError || !parsed.isObject())
                        stillReferenced = true;
                }
            }
        }
    }
    // Unknown/missing point name cannot prove it is safe to recycle the point.
    if (pointName.isEmpty()) stillReferenced = true;
    QVariantList tags = tagsAll;
    if (!stillReferenced) {
        QVariantList keptTags;
        for (const QVariant &t : tags)
            if (t.toMap().value(QStringLiteral("id")).toString() != pointId) keptTags.append(t);
        tags = keptTags;
    }
    project.insert(QStringLiteral("tags"), tags);
    data.insert(QStringLiteral("tags"), QJsonArray::fromVariantList(tags));

    m_editingDocument.insert(QStringLiteral("project"), project);
    dr::setSessionSlot(&m_editingDocument, QStringLiteral("data"), data);
    m_measurementConnectionsDirty = true;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return true;
}

void ProjectDocumentController::resetObjectDraftEditingBaseline()
{
    namespace draft = huayan::designer::objectdraft;
    QJsonObject definitions;
    QJsonObject objects;
    QJsonObject applications;
    QJsonObject data;
    // An invalid slot is never silently rewritten; the editing commands and
    // writer will reject it before they mutate the canonical document.
    (void)draft::sessionSlot(m_editingDocument, QStringLiteral("definitions"), &definitions);
    (void)draft::sessionSlot(m_editingDocument, QStringLiteral("objects"), &objects);
    (void)draft::sessionSlot(m_editingDocument, QStringLiteral("applications"), &applications);
    (void)draft::sessionSlot(m_editingDocument, QStringLiteral("data"), &data);
    m_measurementConnectionsBaseline = draft::subkeySignature(
        data, QStringLiteral("objectMemberConnections"));
    m_tagDefinitionsBaseline = draft::subkeySignature(data, QStringLiteral("tags"));
    m_measurementConnectionsDirty = false;
    m_applicationDefinitionsBaseline = draft::subkeySignature(
        definitions, QStringLiteral("applicationDefinitions"));
    m_applicationInstancesBaseline = draft::subkeySignature(
        applications, QStringLiteral("applicationInstances"));
    m_applicationDefinitionsDirty = false;
    m_applicationInstancesDirty = false;
    m_objectTypesBaseline = draft::subkeySignature(definitions, QStringLiteral("objectTypes"));
    m_objectInstancesBaseline = draft::subkeySignature(objects, QStringLiteral("instances"));
    m_objectTypesDirty = false;
    m_objectInstancesDirty = false;
}

bool ProjectDocumentController::beginEditing(const QVariantMap &document)
{
    if (document.isEmpty() || !document.contains(QStringLiteral("project"))) {
        setLastError(QStringLiteral("编辑会话需要有效的工程文档"));
        return false;
    }
    m_deletedEditingPageIds.clear();
    m_editingDocument = document;
    ++m_editingSessionGeneration;
    resetObjectDraftEditingBaseline();
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

bool ProjectDocumentController::replaceEditingDocument(const QVariantMap &document)
{
    if (document.isEmpty() || !document.contains(QStringLiteral("project"))) return false;
    m_deletedEditingPageIds.clear();
    m_editingDocument = document;
    ++m_editingSessionGeneration;
    resetObjectDraftEditingBaseline();
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

void ProjectDocumentController::endEditing()
{
    if (m_editingDocument.isEmpty()) return;
    m_deletedEditingPageIds.clear();
    m_editingDocument.clear();
    ++m_editingSessionGeneration;
    resetObjectDraftEditingBaseline();
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
}

QVariantMap ProjectDocumentController::editingItem(const QString &objectId) const
{
    if (objectId.isEmpty() || !hasEditingSession()) return {};
    const QVariantList pages = m_editingDocument.value(QStringLiteral("project")).toMap()
                                   .value(QStringLiteral("pages")).toList();
    for (const QVariant &pv : pages) {
        const QVariantList items = pv.toMap().value(QStringLiteral("items")).toList();
        for (const QVariant &iv : items) {
            const QVariantMap item = iv.toMap();
            if (item.value(QStringLiteral("id")).toString() == objectId) return item;
        }
    }
    return {};
}

QString ProjectDocumentController::allocateEditingItemId() const
{
    QString id;
    do {
        id = QString::fromStdString(huayan::domain::engineering::generateCanonicalId().value);
    } while (!editingItem(id).isEmpty());
    return id;
}

namespace {
QByteArray kitDocumentDigest(const QVariantMap &document)
{
    return QCryptographicHash::hash(
        QJsonDocument::fromVariant(document).toJson(QJsonDocument::Compact),
        QCryptographicHash::Sha256).toHex();
}

int uniqueKitPageIndex(const QVariantList &pages, const QString &pageId)
{
    int index = -1;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages.at(i).toMap().value(QStringLiteral("id")).toString() != pageId)
            continue;
        if (index >= 0) return -1;
        index = i;
    }
    return index;
}

QVariantMap uniqueKitAsset(const QVariantList &assets, const QString &id, const QString &version)
{
    QVariantMap result;
    for (const QVariant &value : assets) {
        const QVariantMap asset = value.toMap();
        if (asset.value(QStringLiteral("id")).toString() != id ||
            asset.value(QStringLiteral("version")).toString() != version) continue;
        if (!result.isEmpty()) return {};
        result = asset;
    }
    return result;
}
}

QVariantMap ProjectDocumentController::insertEditingAssetKit(
    const QString &pageId, const QString &kitId, const QString &kitVersion,
    const QString &instanceName, int x, int y, int expectedRevision)
{
    const auto fail = [this](const QString &message) -> QVariantMap {
        setLastError(message);
        return {};
    };
    if (!hasEditingSession() || expectedRevision != m_editingRevision ||
        pageId.isEmpty() || kitId.isEmpty() || kitVersion.isEmpty())
        return fail(QStringLiteral("套件插入失败：工程、画面或修订已变化"));
    const QString name = instanceName.trimmed();
    if (name.isEmpty() || name.size() > 80)
        return fail(QStringLiteral("请输入有效的套件实例名称（1–80 个字符）"));
    for (const QChar ch : name)
        if (!ch.isPrint()) return fail(QStringLiteral("实例名称包含无效字符"));

    const QVariantMap catalog = assetCatalog();
    const QVariantMap kit = uniqueKitAsset(catalog.value(QStringLiteral("kits")).toList(),
                                          kitId, kitVersion);
    if (kit.isEmpty()) return fail(QStringLiteral("套件标识或版本不唯一、不可用"));
    const QVariantList ids = kit.value(QStringLiteral("componentIds")).toList();
    const QVariantList versions = kit.value(QStringLiteral("componentVersions")).toList();
    if (ids.isEmpty() || ids.size() != versions.size())
        return fail(QStringLiteral("套件组件清单或精确版本无效"));
    if (!kit.value(QStringLiteral("alarmRules")).toList().isEmpty() ||
        !kit.value(QStringLiteral("trendConfigs")).toList().isEmpty())
        return fail(QStringLiteral("该套件含尚未支持的告警或趋势模板，请先单独插入所需组件"));

    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    const int pageIndex = uniqueKitPageIndex(pages, pageId);
    if (pageIndex < 0) return fail(QStringLiteral("目标画面不存在或标识重复"));
    QVariantMap page = pages.at(pageIndex).toMap();
    const int pageWidth = page.value(QStringLiteral("width")).toInt();
    const int pageHeight = page.value(QStringLiteral("height")).toInt();
    if (pageWidth <= 0 || pageHeight <= 0)
        return fail(QStringLiteral("目标画面尺寸无效"));
    const QVariantList allAssets = catalog.value(QStringLiteral("components")).toList();
    QVariantList components;
    int columnWidth[2] = {0, 0};
    QList<int> rowHeights;
    const int gap = 24;
    for (int i = 0; i < ids.size(); ++i) {
        const QVariantMap component = uniqueKitAsset(allAssets, ids.at(i).toString(),
                                                    versions.at(i).toString());
        if (component.isEmpty() || component.value(QStringLiteral("type")).toString().isEmpty() ||
            component.value(QStringLiteral("designerEntryUri")).toString().isEmpty() ||
            component.value(QStringLiteral("runtimeEntryUri")).toString().isEmpty())
            return fail(QStringLiteral("套件组件版本或入口不可用"));
        // Do not infer mappings from similarly named project tags.
        if (!component.value(QStringLiteral("bindingModels")).toList().isEmpty())
            return fail(QStringLiteral("该套件含未明确映射的默认绑定，请先单独插入所需组件"));
        const int w = component.value(QStringLiteral("defaultWidth")).toInt();
        const int h = component.value(QStringLiteral("defaultHeight")).toInt();
        if (w <= 0 || h <= 0 || w > pageWidth || h > pageHeight)
            return fail(QStringLiteral("组件尺寸超出目标画面"));
        columnWidth[i % 2] = std::max(columnWidth[i % 2], w);
        if (i % 2 == 0) rowHeights.append(h);
        else rowHeights.last() = std::max(rowHeights.last(), h);
        components.append(component);
    }
    const qint64 kitWidth = qint64(columnWidth[0]) + columnWidth[1] +
                            (columnWidth[1] > 0 ? gap : 0);
    qint64 kitHeight = -gap;
    for (const int height : rowHeights) kitHeight += qint64(height) + gap;
    if (kitWidth > pageWidth || kitHeight > pageHeight)
        return fail(QStringLiteral("套件整体尺寸超出目标画面"));
    const int startX = std::clamp(x, 0, pageWidth - int(kitWidth));
    const int startY = std::clamp(y, 0, pageHeight - int(kitHeight));

    QSet<QString> usedIds;
    for (const QVariant &p : pages) {
        for (const QVariant &v : p.toMap().value(QStringLiteral("items")).toList()) {
            const QString id = v.toMap().value(QStringLiteral("id")).toString();
            if (id.isEmpty() || usedIds.contains(id))
                return fail(QStringLiteral("工程已有空白或重复图元标识，请先修正"));
            usedIds.insert(id);
        }
    }
    QVariantList tags = project.value(QStringLiteral("tags")).toList();
    QSet<QString> tagNames;
    for (const QVariant &v : tags) {
        const QVariantMap tag = v.toMap();
        tagNames.insert(tag.value(QStringLiteral("name")).toString());
        usedIds.insert(tag.value(QStringLiteral("id")).toString());
    }
    const auto newId = [&usedIds]() {
        QString id;
        do {
            id = QString::fromStdString(huayan::domain::engineering::generateCanonicalId().value);
        } while (usedIds.contains(id));
        usedIds.insert(id);
        return id;
    };
    QVariantList addedTags;
    const QVariantList templates = kit.value(QStringLiteral("tagTemplates")).toList();
    for (const QVariant &v : templates) {
        const QVariantMap t = v.toMap();
        const QString suffix = t.value(QStringLiteral("id")).toString().trimmed();
        const QString tagName = name + QLatin1Char('.') + suffix;
        const QString type = t.value(QStringLiteral("valueType")).toString();
        if (suffix.isEmpty() || tagNames.contains(tagName) ||
            (type != QLatin1String("double") && type != QLatin1String("int") &&
             type != QLatin1String("bool") && type != QLatin1String("string")))
            return fail(QStringLiteral("点位模板无效或实例名称已占用：%1").arg(tagName));
        tagNames.insert(tagName);
        QVariantMap tag{
            {QStringLiteral("id"), newId()},
            {QStringLiteral("name"), tagName},
            {QStringLiteral("dataType"), type},
            {QStringLiteral("unit"), t.value(QStringLiteral("unit")).toString()},
            {QStringLiteral("description"), t.value(QStringLiteral("name")).toString()}
        };
        addedTags.append(tag);
    }

    const QString groupId = QStringLiteral("kitgrp-") + newId();
    QVariantList addedItems;
    int rowY = startY;
    for (int i = 0; i < components.size(); ++i) {
        const QVariantMap component = components.at(i).toMap();
        const QString label = name + QStringLiteral(" · ") +
                              component.value(QStringLiteral("name")).toString();
        QVariantMap item{
            {QStringLiteral("id"), newId()},
            {QStringLiteral("type"), component.value(QStringLiteral("type"))},
            {QStringLiteral("label"), label},
            {QStringLiteral("x"), startX + (i % 2 ? columnWidth[0] + gap : 0)},
            {QStringLiteral("y"), rowY},
            {QStringLiteral("width"), component.value(QStringLiteral("defaultWidth"))},
            {QStringLiteral("height"), component.value(QStringLiteral("defaultHeight"))},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("assetId"), component.value(QStringLiteral("id"))},
            {QStringLiteral("componentType"), component.value(QStringLiteral("type"))},
            {QStringLiteral("sourceVersion"), component.value(QStringLiteral("version"))},
            {QStringLiteral("assetSource"), QStringLiteral("installed")},
            {QStringLiteral("designerEntryUri"), component.value(QStringLiteral("designerEntryUri"))},
            {QStringLiteral("runtimeEntryUri"), component.value(QStringLiteral("runtimeEntryUri"))},
            {QStringLiteral("kitId"), kitId},
            {QStringLiteral("groupId"), groupId},
            {QStringLiteral("inherit"), false},
            {QStringLiteral("properties"), QVariantMap{
                {QStringLiteral("title"), label},
                {QStringLiteral("unitName"), name}}},
            {QStringLiteral("bindableProperties"), component.value(QStringLiteral("bindablePropertyIds")).toList()},
            {QStringLiteral("bindings"), QVariantList{}},
            {QStringLiteral("bindingModels"), QVariantList{}}
        };
        addedItems.append(item);
        if (i % 2 == 1) rowY += rowHeights.at(i / 2) + gap;
    }
    const bool hadItems = page.contains(QStringLiteral("items"));
    const bool hadTags = project.contains(QStringLiteral("tags"));
    QVariantList items = page.value(QStringLiteral("items")).toList();
    items.append(addedItems);
    tags.append(addedTags);
    page.insert(QStringLiteral("items"), items);
    pages[pageIndex] = page;
    project.insert(QStringLiteral("pages"), pages);
    project.insert(QStringLiteral("tags"), tags);
    doc.insert(QStringLiteral("project"), project);

    const QVariantMap receipt{
        {QStringLiteral("pageId"), pageId},
        {QStringLiteral("groupId"), groupId},
        {QStringLiteral("kitId"), kitId},
        {QStringLiteral("kitVersion"), kitVersion},
        {QStringLiteral("hadItems"), hadItems},
        {QStringLiteral("hadTags"), hadTags},
        {QStringLiteral("items"), addedItems},
        {QStringLiteral("tags"), addedTags},
        {QStringLiteral("beforeDigest"), QString::fromLatin1(kitDocumentDigest(m_editingDocument))},
        {QStringLiteral("afterDigest"), QString::fromLatin1(kitDocumentDigest(doc))}
    };
    // All preflight checks precede the only authoritative write.
    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return receipt;
}

bool ProjectDocumentController::applyEditingAssetKitHistory(
    const QVariantMap &receipt, bool redo, int expectedRevision)
{
    const auto fail = [this]() {
        setLastError(QStringLiteral("无法撤销或重做套件：工程或点位引用已变化"));
        return false;
    };
    if (!hasEditingSession() || expectedRevision != m_editingRevision) return fail();
    const QString before = receipt.value(QStringLiteral("beforeDigest")).toString();
    const QString after = receipt.value(QStringLiteral("afterDigest")).toString();
    if (before.size() != 64 || after.size() != 64 ||
        kitDocumentDigest(m_editingDocument) != (redo ? before : after).toLatin1())
        return fail();
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    const int pageIndex = uniqueKitPageIndex(pages, receipt.value(QStringLiteral("pageId")).toString());
    const QVariantList addedItems = receipt.value(QStringLiteral("items")).toList();
    const QVariantList addedTags = receipt.value(QStringLiteral("tags")).toList();
    if (pageIndex < 0 || addedItems.isEmpty()) return fail();
    QVariantMap page = pages.at(pageIndex).toMap();
    QVariantList items = page.value(QStringLiteral("items")).toList();
    QVariantList tags = project.value(QStringLiteral("tags")).toList();
    if (redo) {
        // A previous history entry does not authorize a missing or changed asset.
        const QVariantMap catalog = assetCatalog();
        const QVariantMap kit = uniqueKitAsset(catalog.value(QStringLiteral("kits")).toList(),
            receipt.value(QStringLiteral("kitId")).toString(),
            receipt.value(QStringLiteral("kitVersion")).toString());
        if (kit.isEmpty()) return fail();
        const QVariantList components = catalog.value(QStringLiteral("components")).toList();
        for (const QVariant &value : addedItems) {
            const QVariantMap item = value.toMap();
            const QVariantMap component = uniqueKitAsset(components,
                item.value(QStringLiteral("assetId")).toString(),
                item.value(QStringLiteral("sourceVersion")).toString());
            if (component.isEmpty() ||
                component.value(QStringLiteral("type")) != item.value(QStringLiteral("type")) ||
                component.value(QStringLiteral("designerEntryUri")) != item.value(QStringLiteral("designerEntryUri")) ||
                component.value(QStringLiteral("runtimeEntryUri")) != item.value(QStringLiteral("runtimeEntryUri")) ||
                !component.value(QStringLiteral("bindingModels")).toList().isEmpty()) return fail();
        }
        items.append(addedItems);
        tags.append(addedTags);
    } else {
        // Refuse intervening edits/references; only remove the exact appended batch.
        if (items.size() < addedItems.size() || tags.size() < addedTags.size() ||
            items.mid(items.size() - addedItems.size()) != addedItems ||
            tags.mid(tags.size() - addedTags.size()) != addedTags) return fail();
        for (qsizetype i = 0; i < addedItems.size(); ++i) items.removeLast();
        for (qsizetype i = 0; i < addedTags.size(); ++i) tags.removeLast();
    }
    if (!redo && !receipt.value(QStringLiteral("hadItems")).toBool())
        page.remove(QStringLiteral("items"));
    else
        page.insert(QStringLiteral("items"), items);
    pages[pageIndex] = page;
    project.insert(QStringLiteral("pages"), pages);
    if (!redo && !receipt.value(QStringLiteral("hadTags")).toBool())
        project.remove(QStringLiteral("tags"));
    else
        project.insert(QStringLiteral("tags"), tags);
    doc.insert(QStringLiteral("project"), project);
    if (kitDocumentDigest(doc) != (redo ? after : before).toLatin1()) return fail();

    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

QVariantMap ProjectDocumentController::commitEditingCanvasItems(
    const QString &pageId, const QVariantList &items, int expectedRevision)
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision || pageId.isEmpty()) {
        setLastError(QStringLiteral("画布或工程修订已变化"));
        return {};
    }
    const QVariantMap before = m_editingDocument;
    const QVariantList beforePages = before.value(QStringLiteral("project")).toMap()
        .value(QStringLiteral("pages")).toList();
    const int index = uniqueKitPageIndex(beforePages, pageId);
    if (index < 0) {
        setLastError(QStringLiteral("画面不存在或标识不唯一"));
        return {};
    }
    const QVariantMap beforePage = beforePages.at(index).toMap();
    // Only this explicit user edit may clear a page. Generic projection sync
    // retains its existing empty-page protection.
    const bool ok = items.isEmpty() ? clearEditingPageItems(pageId, expectedRevision)
                                    : syncEditingPageItems(pageId, items, expectedRevision);
    if (!ok) return {};
    const QVariantMap afterPage = m_editingDocument.value(QStringLiteral("project")).toMap()
        .value(QStringLiteral("pages")).toList().at(index).toMap();
    setLastError(QString());
    return {
        {QStringLiteral("pageId"), pageId},
        {QStringLiteral("beforePresent"), beforePage.contains(QStringLiteral("items"))},
        {QStringLiteral("afterPresent"), afterPage.contains(QStringLiteral("items"))},
        {QStringLiteral("beforeItems"), beforePage.value(QStringLiteral("items")).toList()},
        {QStringLiteral("afterItems"), afterPage.value(QStringLiteral("items")).toList()},
        {QStringLiteral("beforeDigest"), QString::fromLatin1(kitDocumentDigest(before))},
        {QStringLiteral("afterDigest"), QString::fromLatin1(kitDocumentDigest(m_editingDocument))}
    };
}

bool ProjectDocumentController::applyEditingCanvasHistory(
    const QVariantMap &receipt, bool redo, int expectedRevision)
{
    const auto fail = [this]() {
        setLastError(QStringLiteral("无法撤销或重做：工程内容已变化"));
        return false;
    };
    if (!hasEditingSession() || expectedRevision != m_editingRevision) return fail();
    const QString before = receipt.value(QStringLiteral("beforeDigest")).toString();
    const QString after = receipt.value(QStringLiteral("afterDigest")).toString();
    if (before.size() != 64 || after.size() != 64 ||
        kitDocumentDigest(m_editingDocument) != (redo ? before : after).toLatin1())
        return fail();
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    const int index = uniqueKitPageIndex(pages, receipt.value(QStringLiteral("pageId")).toString());
    if (index < 0) return fail();
    QVariantMap page = pages.at(index).toMap();
    const QVariantList items = receipt.value(redo ? QStringLiteral("afterItems")
                                                : QStringLiteral("beforeItems")).toList();
    const bool present = receipt.value(redo ? QStringLiteral("afterPresent")
                                           : QStringLiteral("beforePresent")).toBool();
    QSet<QString> occupied;
    for (int i = 0; i < pages.size(); ++i) {
        if (i == index) continue;
        for (const QVariant &v : pages.at(i).toMap().value(QStringLiteral("items")).toList())
            occupied.insert(v.toMap().value(QStringLiteral("id")).toString());
    }
    for (const QVariant &v : items) {
        const QString id = v.toMap().value(QStringLiteral("id")).toString();
        if (id.isEmpty() || occupied.contains(id)) return fail();
        occupied.insert(id);
    }
    if (present) page.insert(QStringLiteral("items"), items);
    else page.remove(QStringLiteral("items"));
    pages[index] = page;
    project.insert(QStringLiteral("pages"), pages);
    doc.insert(QStringLiteral("project"), project);
    if (kitDocumentDigest(doc) != (redo ? after : before).toLatin1()) return fail();
    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

bool ProjectDocumentController::updateEditingItem(const QString &objectId, const QVariantMap &patch)
{
    if (objectId.isEmpty() || patch.isEmpty() || !hasEditingSession()) return false;
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    bool found = false;
    for (int pi = 0; pi < pages.size() && !found; ++pi) {
        QVariantMap page = pages.at(pi).toMap();
        QVariantList items = page.value(QStringLiteral("items")).toList();
        for (int ii = 0; ii < items.size(); ++ii) {
            QVariantMap item = items.at(ii).toMap();
            if (item.value(QStringLiteral("id")).toString() != objectId) continue;
            for (auto it = patch.constBegin(); it != patch.constEnd(); ++it)
                item.insert(it.key(), it.value());
            items[ii] = item;
            page.insert(QStringLiteral("items"), items);
            pages[pi] = page;
            found = true;
            break;
        }
    }
    if (!found) return false;
    project.insert(QStringLiteral("pages"), pages);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

QVariantMap ProjectDocumentController::editingPageActionContext(const QString &projectId,
                                                                const QString &objectId) const
{
    using namespace huayan::designer::pageaction;
    if (!hasEditingSession() || projectId.isEmpty()) return {};
    const QVariantMap project = m_editingDocument.value("project").toMap();
    if (project.value("projectId").toString() != projectId) return {};
    const auto pages = project.value("pages").toList();
    const auto selection = selectItem(pages, objectId);
    if (selection.page < 0) return {};
    return editingPageActionContextInPage(projectId, pages[selection.page].toMap().value("id").toString(), objectId);
}

QVariantMap ProjectDocumentController::editingPageActionContextInPage(const QString &projectId,
    const QString &ownerPageId, const QString &objectId) const
{
    using namespace huayan::designer::pageaction;
    if (!hasEditingSession() || projectId.isEmpty() || ownerPageId.isEmpty()) return {};
    const QVariantMap project = m_editingDocument.value("project").toMap();
    if (project.value("projectId").toString() != projectId) return {};
    const auto pages = project.value("pages").toList();
    const auto selection = selectItem(pages, objectId, ownerPageId);
    if (selection.page < 0 || !uniquePage(pages, ownerPageId)) return {};
    const auto ownerPage = pages[selection.page].toMap();
    const auto item = ownerPage.value("items").toList()[selection.item].toMap();
    const QString type = item.value("type").toString();
    // The existing registry is the Runtime metadata contract. No synthetic triggers.
    componentSchemaFor(type); // ensures the registered asset catalog is initialized
    const auto &registry = ComponentMetadataRegistry::builtins();
    const auto triggers = registry.contains(type)
        ? navigationTriggers(type, registry.metadataFor(type).actions) : QStringList{};
    QVariantList targets;
    for (const auto &v : pages) {
        const auto page = v.toMap();
        const QString id = page.value("id").toString();
        if (!uniquePage(pages, id)) continue;
        targets.append(QVariantMap{{"id", id},
            {"label", page.value("title", id).toString() + QStringLiteral(" · ") + id}});
    }
    QVariantList entries;
    const auto rawModels = item.value("actionModels");
    const auto rawLegacy = item.value("actions");
    const bool editableDocument = (!rawModels.isValid() || rawModels.metaType().id() == QMetaType::QVariantList)
        && (!rawLegacy.isValid() || rawLegacy.metaType().id() == QMetaType::QVariantMap);
    const auto models = rawModels.toList();
    const auto legacy = rawLegacy.toMap();
    auto append = [&](const QString &trigger, const QVariantMap &spec, bool unique, bool structured) {
        const QString target = pageId(spec, structured);
        const bool navigation = isNavigation(spec);
        QVariantMap previousLegacy;
        const bool legacySafe = !structured || !legacy.contains(trigger)
            || (legacySpec(legacy.value(trigger), previousLegacy) && isNavigation(previousLegacy) && enabled(previousLegacy));
        entries.append(QVariantMap{{"trigger", trigger}, {"type", actionType(spec)},
            {"pageId", target}, {"editable", editableDocument && legacySafe && navigation && enabled(spec) && unique && triggers.contains(trigger)},
            {"valid", navigation && uniquePage(pages, target)}, {"enabled", enabled(spec)}});
    };
    if (!models.isEmpty()) {
        for (const auto &v : models) {
            const auto spec = v.toMap();
            const QString trigger = spec.value("trigger").toString();
            int count = 0;
            for (const auto &other : models)
                if (other.toMap().value("trigger").toString() == trigger) ++count;
            append(trigger, spec, count == 1, true);
        }
    } else {
        for (auto it = legacy.cbegin(); it != legacy.cend(); ++it) {
            QVariantMap spec;
            if (legacySpec(it.value(), spec)) append(it.key(), spec, true, false);
            else entries.append(QVariantMap{{"trigger", it.key()}, {"type", QStringLiteral("组合动作")},
                                            {"editable", false}, {"valid", false}});
        }
    }
    return {{"objectId", objectId}, {"ownerPageId", ownerPageId}, {"projectId", projectId}, {"revision", m_editingRevision},
            {"pages", targets}, {"triggers", triggers}, {"entries", entries}, {"editableDocument", editableDocument}};
}

bool ProjectDocumentController::editPageNavigationAction(const QString &projectId,
    const QString &objectId, const QString &trigger, const QString &targetPageId,
    bool remove, int expectedRevision)
{
    using namespace huayan::designer::pageaction;
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("工程修订已变化，请重新选择图元和目标页面"));
        return false;
    }
    const auto context = editingPageActionContext(projectId, objectId);
    if (context.isEmpty()) {
        setLastError(QStringLiteral("当前工程或图元无效或归属不唯一"));
        return false;
    }
    return editPageNavigationActionInPage(projectId, context.value("ownerPageId").toString(),
            objectId, trigger, targetPageId, remove, expectedRevision);
}

bool ProjectDocumentController::editPageNavigationActionInPage(const QString &projectId,
    const QString &ownerPageId, const QString &objectId, const QString &trigger,
    const QString &targetPageId, bool remove, int expectedRevision)
{
    using namespace huayan::designer::pageaction;
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("工程修订已变化，请重新选择图元和目标页面"));
        return false;
    }
    const auto context = editingPageActionContextInPage(projectId, ownerPageId, objectId);
    if (context.isEmpty() || !context.value("triggers").toStringList().contains(trigger)) {
        setLastError(QStringLiteral("当前工程或图元无效，或该触发器不支持页面跳转"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    auto project = doc.value("project").toMap();
    auto pages = project.value("pages").toList();
    if (!remove && !uniquePage(pages, targetPageId)) {
        setLastError(QStringLiteral("目标页面不存在或标识不唯一"));
        return false;
    }
    const auto selection = selectItem(pages, objectId, ownerPageId);
    if (selection.page < 0) return false;
    auto ownerPage = pages[selection.page].toMap();
    auto items = ownerPage.value("items").toList();
    auto item = items[selection.item].toMap();
    QString error;
    if (!edit(item, trigger, targetPageId, remove, error)) {
        setLastError(error);
        return false;
    }
    items[selection.item] = item;
    ownerPage["items"] = items;
    pages[selection.page] = ownerPage;
    project["pages"] = pages;
    doc["project"] = project;
    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

bool ProjectDocumentController::syncEditingPageItems(const QString &pageId,
                                                    const QVariantList &items,
                                                    int expectedRevision)
{
    if (!hasEditingSession()) return false;
    // 陈旧/并发投影一律拒绝，禁止用旧画布快照覆盖期间发生的属性或 Binding 编辑。
    if (expectedRevision >= 0 && expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画布投影已过期，请刷新后重试（避免覆盖并发编辑）"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    int target = -1;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages.at(i).toMap().value(QStringLiteral("id")).toString() == pageId) {
            target = i;
            break;
        }
    }
    if (target < 0) {
        setLastError(QStringLiteral("工程画面标识不匹配，拒绝写入"));
        return false;
    }
    QVariantMap page = pages.at(target).toMap();
    const QVariantList baselineItems = page.value(QStringLiteral("items")).toList();
    // fail-closed：权威页有对象但投影为空时，通常是画布尚未加载/被 Loader 卸载，
    // 不能据此清空整页。用户主动删空由显式 objectId 删除路径处理。
    if (items.isEmpty() && !baselineItems.isEmpty()) {
        setLastError(QStringLiteral("投影为空但页面仍有对象，拒绝清空（画布可能未加载）"));
        return false;
    }
    // The item identity is project-wide, not just local to the active canvas.
    QSet<QString> occupiedIds;
    for (int i = 0; i < pages.size(); ++i) {
        if (i == target) continue;
        for (const QVariant &v : pages.at(i).toMap().value(QStringLiteral("items")).toList())
            occupiedIds.insert(v.toMap().value(QStringLiteral("id")).toString());
    }
    for (const QVariant &v : items) {
        const QString id = v.toMap().value(QStringLiteral("id")).toString();
        if (id.isEmpty() || occupiedIds.contains(id)) {
            setLastError(QStringLiteral("图元标识为空或跨画面重复，拒绝写入"));
            return false;
        }
        occupiedIds.insert(id);
    }
    // 按稳定 ID 增量合并：保留权威中该对象的未知扩展字段，投影未提到的对象视为删除。
    page.insert(QStringLiteral("items"),
                mergeItemsById(baselineItems, items, true));
    pages[target] = page;
    project.insert(QStringLiteral("pages"), pages);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

bool ProjectDocumentController::clearEditingPageItems(const QString &pageId, int expectedRevision)
{
    if (!hasEditingSession() || pageId.isEmpty()) {
        setLastError(QStringLiteral("没有可编辑的工程画面"));
        return false;
    }
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画布投影已过期，拒绝删除组件"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    for (int i = 0; i < pages.size(); ++i) {
        QVariantMap page = pages.at(i).toMap();
        if (page.value(QStringLiteral("id")).toString() != pageId) continue;
        if (page.value(QStringLiteral("items")).toList().isEmpty())
            return true;
        page.insert(QStringLiteral("items"), QVariantList{});
        pages[i] = page;
        project.insert(QStringLiteral("pages"), pages);
        doc.insert(QStringLiteral("project"), project);
        m_editingDocument = doc;
        ++m_editingRevision;
        emit editingRevisionChanged();
        emit editingDocumentChanged();
        setLastError(QString());
        return true;
    }
    setLastError(QStringLiteral("待清空的工程画面不存在"));
    return false;
}

QVariantMap ProjectDocumentController::addEditingPage(const QString &title, int expectedRevision)
{
    if (!hasEditingSession()) {
        setLastError(QStringLiteral("请先打开工程，才能新增画面"));
        return {};
    }
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画面列表已变化，请刷新后重试"));
        return {};
    }
    const QString label = title.trimmed();
    if (label.isEmpty()) {
        setLastError(QStringLiteral("画面名称不能为空"));
        return {};
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    QString pageId;
    do {
        pageId = QStringLiteral("page-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    } while (std::any_of(pages.cbegin(), pages.cend(), [&pageId](const QVariant &item) {
        return item.toMap().value(QStringLiteral("id")).toString() == pageId;
    }));
    const QVariantMap page{{QStringLiteral("id"), pageId},
                           {QStringLiteral("title"), label},
                           {QStringLiteral("items"), QVariantList{}}};
    const bool wasEmpty = pages.isEmpty();
    pages.append(page);
    project.insert(QStringLiteral("pages"), pages);
    // A newly created first screen must be the document's entry page.
    if (wasEmpty)
        project.insert(QStringLiteral("entryPageId"), pageId);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return page;
}

QVariantMap ProjectDocumentController::duplicateEditingPage(const QString &sourcePageId,
                                                              int expectedRevision)
{
    if (!hasEditingSession() || sourcePageId.isEmpty()) {
        setLastError(QStringLiteral("未选择有效工程画面"));
        return {};
    }
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画面列表已变化，请刷新后重试"));
        return {};
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    int sourceIndex = -1;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages.at(i).toMap().value(QStringLiteral("id")).toString() == sourcePageId) {
            sourceIndex = i;
            break;
        }
    }
    if (sourceIndex < 0) {
        setLastError(QStringLiteral("要复制的画面不存在"));
        return {};
    }
    QVariantMap source = pages.at(sourceIndex).toMap();

    // 新页面稳定 ID（避免与现有页面冲突）。
    QString pageId;
    do {
        pageId = QStringLiteral("page-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    } while (std::any_of(pages.cbegin(), pages.cend(), [&pageId](const QVariant &item) {
        return item.toMap().value(QStringLiteral("id")).toString() == pageId;
    }));

    // 图元整体复制但重新分配对象身份，避免与源画面 id 冲突；Binding 来源（sourceRef/
    // targetProperty）保持原样——它们指向点位而非对象身份，复制后仍然有效。
    QVariantList newItems;
    const QVariantList sourceItems = source.value(QStringLiteral("items")).toList();
    newItems.reserve(sourceItems.size());
    for (const QVariant &itemVar : sourceItems) {
        QVariantMap item = itemVar.toMap();
        item.insert(QStringLiteral("id"),
                    QStringLiteral("obj-") + QUuid::createUuid().toString(QUuid::WithoutBraces));
        newItems.append(item);
    }

    QVariantMap copy = source;
    const QString sourceTitle = source.value(QStringLiteral("title")).toString();
    copy.insert(QStringLiteral("id"), pageId);
    copy.insert(QStringLiteral("title"), sourceTitle.isEmpty()
                    ? QStringLiteral("画面副本") : sourceTitle + QStringLiteral(" 副本"));
    copy.insert(QStringLiteral("items"), newItems);

    pages.insert(sourceIndex + 1, copy);
    project.insert(QStringLiteral("pages"), pages);
    // 不改动 entryPageId：复制画面绝不覆盖当前默认画面。
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return copy;
}

bool ProjectDocumentController::removeEditingPage(const QString &pageId, int expectedRevision)
{
    if (!hasEditingSession() || pageId.isEmpty()) {
        setLastError(QStringLiteral("未选择有效工程画面"));
        return false;
    }
    if (expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画面列表已变化，请刷新后重试"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    if (pages.size() <= 1) {
        setLastError(QStringLiteral("必须保留至少一个画面"));
        return false;
    }
    int index = -1;
    for (int i = 0; i < pages.size(); ++i) {
        if (pages.at(i).toMap().value(QStringLiteral("id")).toString() == pageId) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        setLastError(QStringLiteral("待删除画面不存在"));
        return false;
    }
    pages.removeAt(index);
    if (!m_deletedEditingPageIds.contains(pageId))
        m_deletedEditingPageIds.append(pageId);
    project.insert(QStringLiteral("pages"), pages);
    // Do not leave a dangling presentation entry-page reference.
    if (project.value(QStringLiteral("entryPageId")).toString() == pageId)
        project.insert(QStringLiteral("entryPageId"),
                       pages.first().toMap().value(QStringLiteral("id")));
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

bool ProjectDocumentController::renameEditingPage(const QString &pageId,
                                                  const QString &title,
                                                  int expectedRevision)
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画面列表已变化，请刷新后重试"));
        return false;
    }
    const QString label = title.trimmed();
    if (label.isEmpty()) {
        setLastError(QStringLiteral("画面名称不能为空"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    for (int i = 0; i < pages.size(); ++i) {
        QVariantMap page = pages.at(i).toMap();
        if (page.value(QStringLiteral("id")).toString() != pageId) continue;
        if (page.value(QStringLiteral("title")).toString() == label) return true;
        page.insert(QStringLiteral("title"), label);
        pages[i] = page;
        project.insert(QStringLiteral("pages"), pages);
        doc.insert(QStringLiteral("project"), project);
        m_editingDocument = doc;
        ++m_editingRevision;
        emit editingRevisionChanged();
        emit editingDocumentChanged();
        return true;
    }
    setLastError(QStringLiteral("待重命名画面不存在"));
    return false;
}

bool ProjectDocumentController::setEditingEntryPage(const QString &pageId,
                                                    int expectedRevision)
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("画面列表已变化，请刷新后重试"));
        return false;
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    const QVariantList pages = project.value(QStringLiteral("pages")).toList();
    bool found = false;
    for (const QVariant &page : pages) {
        if (page.toMap().value(QStringLiteral("id")).toString() == pageId) {
            found = true;
            break;
        }
    }
    if (!found) {
        setLastError(QStringLiteral("起始画面不存在"));
        return false;
    }
    if (project.value(QStringLiteral("entryPageId")).toString() == pageId) return true;
    project.insert(QStringLiteral("entryPageId"), pageId);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return true;
}

QVariantMap ProjectDocumentController::addEditingDataSource(int expectedRevision)
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("数据源编辑会话已变化，请刷新后重试"));
        return {};
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList sources = project.value(QStringLiteral("dataSources")).toList();
    QString id;
    do {
        id = QStringLiteral("ds-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    } while (std::any_of(sources.cbegin(), sources.cend(), [&id](const QVariant &v) {
        return v.toMap().value(QStringLiteral("id")).toString() == id;
    }));
    // No network connection or credential is implied by a design-time definition.
    const QVariantMap created{
        {QStringLiteral("id"), id},
        {QStringLiteral("label"), QStringLiteral("新数据源")},
        {QStringLiteral("type"), QStringLiteral("mqtt")},
        {QStringLiteral("enabled"), false},
        {QStringLiteral("config"), QVariantMap{
            {QStringLiteral("host"), QString()},
            {QStringLiteral("port"), 1883}}},
        {QStringLiteral("tagMappings"), QVariantList{}}};
    sources.append(created);
    project.insert(QStringLiteral("dataSources"), sources);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return created;
}


namespace {

// 只读规范化：把 bindingModels / bindings 的三种合法持久化形状统一投影为
// [{targetProperty, sourceRef|tag, ...}]，供校验与删除引用保护共同消费。
// 不写回、不删除原字段，不把旧 map 当作可执行正式 Binding。
// 返回 false 表示遇到不支持的 map value 类型，调用方须 fail-closed。
bool normalizeBindingsForValidation(const QVariant &bindings, QVariantList &out)
{
    if (!bindings.isValid() || bindings.isNull()) return true;
    if (bindings.metaType().id() == QMetaType::QVariantList) {
        const QVariantList list = bindings.toList();
        for (const QVariant &bv : list) {
            if (bv.metaType().id() == QMetaType::QVariantMap) out.append(bv);
            else return false;
        }
        return true;
    }
    if (bindings.metaType().id() == QMetaType::QVariantMap) {
        const QVariantMap map = bindings.toMap();
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
            const QVariant &v = it.value();
            QVariantMap entry;
            if (v.metaType().id() == QMetaType::QString) {
                entry.insert(QStringLiteral("tag"), v.toString());
            } else if (v.metaType().id() == QMetaType::QVariantMap) {
                entry = v.toMap();
            } else {
                return false; // 不支持的 value 类型，fail-closed，不当空值跳过
            }
            entry.insert(QStringLiteral("targetProperty"), it.key());
            out.append(entry);
        }
        return true;
    }
    return false;
}

// 数据源 tagMappings 中实际供值的 tag 名（每项为 JSON 对象文本或 QVariantMap）。
QStringList dataSourceSuppliedTags(const QVariantMap &source, bool *valid)
{
    if (valid) *valid = true;
    QStringList out;
    const QVariant raw = source.value(QStringLiteral("tagMappings"));
    if (raw.isValid() && !raw.isNull() && raw.metaType().id() != QMetaType::QVariantList) {
        if (valid) *valid = false;
        return out;
    }
    for (const QVariant &mv : raw.toList()) {
        QString tagName;
        if (mv.metaType().id() == QMetaType::QVariantMap) {
            const auto name = mv.toMap().value(QStringLiteral("tagName"));
            if (name.metaType().id() == QMetaType::QString) tagName = name.toString();
        } else if (mv.metaType().id() == QMetaType::QString
                   || mv.metaType().id() == QMetaType::QByteArray) {
            QJsonParseError error;
            const auto mapped = QJsonDocument::fromJson(mv.toByteArray(), &error);
            if (error.error == QJsonParseError::NoError && mapped.isObject())
                tagName = mapped.object().value(QStringLiteral("tagName")).toString();
        }
        if (tagName.isEmpty()) {
            if (valid) *valid = false;
        } else if (!out.contains(tagName)) {
            out.append(tagName);
        }
    }
    return out;
}

// The batch plan is a derived, disposable document copy, never a second
// authority. Both preview and commit invoke precisely this validator.
struct DataSourceBatchPlan {
    QVariantMap document;
    QVariantMap result;
};

QVariantMap batchFailure(const QString &code, const QString &message, int index = -1,
                         const QString &sourceId = {}, const QVariantList &impacts = {})
{
    return {{QStringLiteral("ok"), false}, {QStringLiteral("code"), code},
            {QStringLiteral("message"), message}, {QStringLiteral("index"), index},
            {QStringLiteral("sourceId"), sourceId}, {QStringLiteral("impacts"), impacts},
            {QStringLiteral("changed"), false}};
}

bool optionalList(const QVariant &value)
{
    return !value.isValid() || value.isNull() || value.metaType().id() == QMetaType::QVariantList;
}

QString sourceIdentity(const QVariantMap &entry, const QString &field)
{
    const QVariant id = entry.value(field);
    return id.metaType().id() == QMetaType::QString ? id.toString() : QString();
}

// A formal member endpoint must retain its point and model member identity.
// A presentation reference is located through the existing connection ID,
// never by names or by inventing a missing target property.
bool sourceReferenceImpacts(const QVariantMap &document, const QVariantMap &source,
                            QVariantList &out)
{
    const QString sourceId = sourceIdentity(source, QStringLiteral("id"));
    bool mappingsValid = false;
    QStringList supplied = dataSourceSuppliedTags(source, &mappingsValid);
    if (!mappingsValid) return false;
    const QVariantMap project = document.value(QStringLiteral("project")).toMap();
    if (!optionalList(project.value(QStringLiteral("pages")))
        || !optionalList(project.value(QStringLiteral("tags")))) return false;
    const QVariantList pages = project.value(QStringLiteral("pages")).toList();
    const QVariantList tags = project.value(QStringLiteral("tags")).toList();

    const QVariant content = document.value(QStringLiteral("canonicalContent"));
    if (content.isValid() && !content.isNull() && content.metaType().id() != QMetaType::QVariantMap)
        return false;
    QJsonObject data;
    if (!huayan::designer::objectdraft::sessionSlot(document, QStringLiteral("data"), &data))
        return false;
    const QJsonValue connections = data.value(QStringLiteral("objectMemberConnections"));
    if (!connections.isUndefined() && !connections.isArray()) return false;
    QMap<QString, QVariantMap> members;
    QSet<QString> connectionIds;
    for (const QJsonValue &v : connections.toArray()) {
        if (!v.isObject()) return false;
        const auto c = v.toObject();
        const QString id = c.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || connectionIds.contains(id)
            || !c.value(QStringLiteral("source")).isObject()
            || !c.value(QStringLiteral("target")).isObject()) return false;
        connectionIds.insert(id);
        const auto src = c.value(QStringLiteral("source")).toObject();
        const auto target = c.value(QStringLiteral("target")).toObject();
        const auto sourceRef = src.value(QStringLiteral("dataSourceId"));
        if (!sourceRef.isUndefined() && !sourceRef.isString()) return false;
        if (sourceRef.toString() != sourceId) continue;
        const QString pointId = src.value(QStringLiteral("pointId")).toString();
        const QString objectInstanceId = target.value(QStringLiteral("objectInstanceId")).toString();
        const QString memberId = target.value(QStringLiteral("memberId")).toString();
        if (pointId.isEmpty() || objectInstanceId.isEmpty() || memberId.isEmpty()) return false;
        int matches = 0;
        QString pointName;
        for (const QVariant &tag : tags) {
            const auto point = tag.toMap();
            if (sourceIdentity(point, QStringLiteral("id")) != pointId) continue;
            ++matches;
            pointName = sourceIdentity(point, QStringLiteral("name"));
        }
        if (matches != 1 || pointName.isEmpty()) return false;
        if (!supplied.contains(pointName)) supplied.append(pointName);
        members.insert(id, {{QStringLiteral("kind"), QStringLiteral("member")},
            {QStringLiteral("sourceId"), sourceId}, {QStringLiteral("pointId"), pointId},
            {QStringLiteral("connectionId"), id}, {QStringLiteral("objectInstanceId"), objectInstanceId},
            {QStringLiteral("memberId"), memberId}});
    }

    QSet<QString> presented;
    QSet<QString> presentationIds;
    QSet<QString> pageIds;
    for (const QVariant &pv : pages) {
        if (pv.metaType().id() != QMetaType::QVariantMap) return false;
        const QVariantMap page = pv.toMap();
        const QString pageId = sourceIdentity(page, QStringLiteral("id"));
        if (pageId.isEmpty() || pageIds.contains(pageId)
            || !optionalList(page.value(QStringLiteral("items")))) return false;
        pageIds.insert(pageId);
        QSet<QString> objectIds;
        for (const QVariant &iv : page.value(QStringLiteral("items")).toList()) {
            if (iv.metaType().id() != QMetaType::QVariantMap) return false;
            const QVariantMap item = iv.toMap();
            const QString objectId = sourceIdentity(item, QStringLiteral("id"));
            // IDs are scoped to a page in the presentation contract.
            if (objectId.isEmpty() || objectIds.contains(objectId)) return false;
            objectIds.insert(objectId);
            const QVariant refs = item.value(QStringLiteral("memberPresentationRefs"));
            if (!optionalList(refs)) return false;
            for (const QVariant &rv : refs.toList()) {
                if (rv.metaType().id() != QMetaType::QVariantMap) return false;
                const QVariantMap ref = rv.toMap();
                const QString connectionId = sourceIdentity(ref, QStringLiteral("connectionId"));
                const QString refId = sourceIdentity(ref, QStringLiteral("id"));
                if (connectionId.isEmpty() || !connectionIds.contains(connectionId)
                    || refId.isEmpty() || presentationIds.contains(refId)) return false;
                presentationIds.insert(refId);
                if (!members.contains(connectionId)) continue;
                QVariantMap impact = members.value(connectionId);
                const QString property = sourceIdentity(ref, QStringLiteral("targetProperty"));
                if (property.isEmpty()
                    || sourceIdentity(ref, QStringLiteral("objectInstanceId"))
                           != impact.value(QStringLiteral("objectInstanceId")).toString()
                    || sourceIdentity(ref, QStringLiteral("memberId"))
                           != impact.value(QStringLiteral("memberId")).toString()) return false;
                impact.insert(QStringLiteral("pageId"), pageId);
                impact.insert(QStringLiteral("objectId"), objectId);
                impact.insert(QStringLiteral("targetProperty"), property);
                if (!out.contains(impact)) out.append(impact);
                presented.insert(connectionId);
            }
            QVariantList bindings;
            if (!normalizeBindingsForValidation(item.value(QStringLiteral("bindingModels")), bindings)
                || !normalizeBindingsForValidation(item.value(QStringLiteral("bindings")), bindings))
                return false;
            for (const QVariant &bv : bindings) {
                const QVariantMap binding = bv.toMap();
                const QString ref = sourceIdentity(binding, QStringLiteral("sourceRef"));
                const QString tag = sourceIdentity(binding, QStringLiteral("tag"));
                for (const QString &key : {QStringLiteral("sourceRef"), QStringLiteral("tag")}) {
                    const QVariant raw = binding.value(key);
                    if (raw.isValid() && !raw.isNull() && raw.metaType().id() != QMetaType::QString)
                        return false;
                }
                // Both persisted representations may reference a supplied tag.
                const QStringList refsToCheck{ref, tag};
                for (const QString &name : refsToCheck) {
                    if (!supplied.contains(name)) continue;
                    const QString property = sourceIdentity(binding, QStringLiteral("targetProperty"));
                    if (property.isEmpty()) return false;
                    QString pointId;
                    int pointMatches = 0;
                    for (const QVariant &tv : tags) {
                        const auto point = tv.toMap();
                        if (sourceIdentity(point, QStringLiteral("name")) != name) continue;
                        pointId = sourceIdentity(point, QStringLiteral("id"));
                        ++pointMatches;
                    }
                    if (pointMatches > 1) return false;
                    QVariantMap impact{{QStringLiteral("kind"), QStringLiteral("binding")},
                        {QStringLiteral("sourceId"), sourceId}, {QStringLiteral("pageId"), pageId},
                        {QStringLiteral("objectId"), objectId}, {QStringLiteral("targetProperty"), property}};
                    if (!pointId.isEmpty()) impact.insert(QStringLiteral("pointId"), pointId);
                    if (!out.contains(impact)) out.append(impact);
                }
            }
        }
    }
    for (auto it = members.cbegin(); it != members.cend(); ++it)
        if (!presented.contains(it.key())) out.append(it.value());
    return true;
}

bool acceptedSourceType(const QVariant &value)
{
    const QStringList types{QStringLiteral("mqtt"), QStringLiteral("modbusTcp"),
        QStringLiteral("modbusRtu"), QStringLiteral("opcua"), QStringLiteral("mock"),
        QStringLiteral("static")};
    return value.metaType().id() == QMetaType::QString && types.contains(value.toString());
}

bool sourcePortNumber(const QVariant &value, int *out)
{
    const int kind = value.metaType().id();
    if (kind != QMetaType::Int && kind != QMetaType::UInt && kind != QMetaType::LongLong
        && kind != QMetaType::ULongLong && kind != QMetaType::Double && kind != QMetaType::Float
        && kind != QMetaType::QString) return false;
    if (kind == QMetaType::QString) {
        const QString text = value.toString().trimmed();
        if (text.isEmpty() || std::any_of(text.cbegin(), text.cend(), [](QChar c) {
            return c < QLatin1Char('0') || c > QLatin1Char('9'); })) return false;
    }
    bool ok = false;
    const double port = value.toDouble(&ok);
    if (!ok || !std::isfinite(port) || std::floor(port) != port || port < 1 || port > 65535)
        return false;
    if (out) *out = static_cast<int>(port);
    return true;
}

QVariant safeSourceDiffValue(const QString &field, const QVariant &value)
{
    if (field == QStringLiteral("type") && acceptedSourceType(value)) return value;
    if (field == QStringLiteral("enabled") && value.metaType().id() == QMetaType::Bool) return value;
    int port = 0;
    if (field == QStringLiteral("config.port") && sourcePortNumber(value, &port)) return port;
    return {}; // includes all free text and malformed old scalar fields
}

// The existing single-field editor uses exactly the same accepted value set.
// No field can accept passwords, token samples or a URI with embedded credentials.
QString applySourceField(QVariantMap &source, const QString &field, const QVariant &value,
                         QVariant *before, QVariant *after)
{
    QVariantMap config = source.value(QStringLiteral("config")).toMap();
    const bool configField = field == QStringLiteral("config.host") || field == QStringLiteral("config.port");
    const QString key = configField ? field.mid(7) : field;
    *before = configField ? config.value(key) : source.value(key);
    if (field == QStringLiteral("label")) {
        if (value.metaType().id() != QMetaType::QString || value.toString().trimmed().isEmpty())
            return QStringLiteral("数据源名称不能为空");
        *after = value.toString().trimmed();
    } else if (field == QStringLiteral("config.host")) {
        if (value.metaType().id() != QMetaType::QString) return QStringLiteral("数据源地址必须是文本");
        const QString host = value.toString().trimmed();
        for (const QChar c : host)
            if (c.isSpace() || c.category() == QChar::Other_Control
                || QStringLiteral("@?#%=/\\").contains(c))
                return QStringLiteral("数据源地址不能包含路径、凭据或控制字符");
        *after = host;
    } else if (field == QStringLiteral("config.port")) {
        // The existing QML text editor supplies a decimal string; the parser
        // rejects booleans/fractions instead of silently rounding them.
        int port = 0;
        if (!sourcePortNumber(value, &port)) return QStringLiteral("端口必须为 1–65535 的整数");
        *after = port;
    } else if (field == QStringLiteral("type")) {
        if (!acceptedSourceType(value)) return QStringLiteral("未知的数据源协议类型");
        *after = value;
    } else if (field == QStringLiteral("enabled")) {
        if (value.metaType().id() != QMetaType::Bool)
            return QStringLiteral("数据源启用状态必须是布尔值");
        *after = value;
    } else {
        return QStringLiteral("不允许编辑该数据源字段");
    }
    if (configField) {
        const QVariant raw = source.value(QStringLiteral("config"));
        if (raw.isValid() && !raw.isNull() && raw.metaType().id() != QMetaType::QVariantMap)
            return QStringLiteral("数据源配置结构非法");
        config.insert(key, *after);
        source.insert(QStringLiteral("config"), config);
    } else {
        source.insert(key, *after);
    }
    return {};
}

DataSourceBatchPlan planDataSourceBatch(const QVariantMap &document,
                                        const QVariantList &changes)
{
    DataSourceBatchPlan plan;
    auto failure = [&](const QString &code, const QString &message, int index = -1,
                       const QString &sourceId = {}, const QVariantList &impacts = QVariantList{}) {
        plan.result = batchFailure(code, message, index, sourceId, impacts);
        return plan;
    };
    if (changes.isEmpty()) return failure(QStringLiteral("EMPTY_BATCH"), QStringLiteral("没有待确认的数据源修改"));
    QVariantMap project = document.value(QStringLiteral("project")).toMap();
    const QVariant rawSources = project.value(QStringLiteral("dataSources"));
    if (!optionalList(rawSources))
        return failure(QStringLiteral("SOURCE_STRUCTURE_INVALID"), QStringLiteral("数据源集合结构非法"));
    const QVariantList original = rawSources.toList();
    QVariantList working = original;
    QMap<QString, int> indexes;
    for (int i = 0; i < original.size(); ++i) {
        const QVariant v = original.at(i);
        const QString id = sourceIdentity(v.toMap(), QStringLiteral("id"));
        if (v.metaType().id() != QMetaType::QVariantMap || id.isEmpty() || indexes.contains(id))
            return failure(QStringLiteral("SOURCE_ID_AMBIGUOUS"), QStringLiteral("数据源身份缺失或重复"));
        indexes.insert(id, i);
    }
    QMap<QString, QMap<QString, int>> fields;
    QMap<QString, int> lastIndex;
    QSet<QString> removed;
    QVariantList summaries;
    QVariantList impacts;
    for (int i = 0; i < changes.size(); ++i) {
        const QVariant value = changes.at(i);
        const QVariantMap change = value.toMap();
        const QString id = sourceIdentity(change, QStringLiteral("sourceId"));
        if (value.metaType().id() != QMetaType::QVariantMap || !indexes.contains(id))
            return failure(QStringLiteral("SOURCE_NOT_FOUND"), QStringLiteral("数据源标识不存在，拒绝修改"), i);
        const bool remove = change.size() == 2
            && sourceIdentity(change, QStringLiteral("operation")) == QStringLiteral("remove");
        const QString field = sourceIdentity(change, QStringLiteral("field"));
        if (!remove && (change.size() != 3 || !change.contains(QStringLiteral("value"))
                        || !change.contains(QStringLiteral("field"))))
            return failure(QStringLiteral("CHANGE_STRUCTURE_INVALID"), QStringLiteral("数据源修改结构非法"), i, id);
        if (removed.contains(id) || (remove && fields.contains(id))
            || (!remove && fields.value(id).contains(field)))
            return failure(QStringLiteral("BATCH_CONFLICT"), QStringLiteral("同一数据源操作重复或冲突"), i, id);
        lastIndex[id] = i;
        QVariantMap detail{{QStringLiteral("sourceId"), id}};
        if (remove) {
            removed.insert(id);
            detail.insert(QStringLiteral("operation"), QStringLiteral("remove"));
            detail.insert(QStringLiteral("changed"), true);
        } else {
            const int position = indexes.value(id);
            QVariantMap source = working.at(position).toMap();
            QVariant before, after;
            const QString error = applySourceField(source, field, change.value(QStringLiteral("value")), &before, &after);
            if (!error.isEmpty())
                return failure(QStringLiteral("INVALID_SOURCE_FIELD"), error, i, id);
            fields[id].insert(field, i);
            working[position] = source;
            detail.insert(QStringLiteral("field"), field);
            detail.insert(QStringLiteral("operation"), QStringLiteral("update"));
            detail.insert(QStringLiteral("changed"), before != after);
            // Free-text labels and addresses are never echoed by the audit/preview.
            const bool redact = field == QStringLiteral("label") || field == QStringLiteral("config.host");
            detail.insert(QStringLiteral("redacted"), redact);
            const QVariant safeBefore = safeSourceDiffValue(field, before);
            const QVariant safeAfter = safeSourceDiffValue(field, after);
            if (safeBefore.isValid()) detail.insert(QStringLiteral("before"), safeBefore);
            if (safeAfter.isValid()) detail.insert(QStringLiteral("after"), safeAfter);
        }
        summaries.append(detail);
    }
    int blockedIndex = -1;
    QString blockedId;
    for (auto it = lastIndex.cbegin(); it != lastIndex.cend(); ++it) {
        const QString id = it.key();
        const QVariantMap before = original.at(indexes.value(id)).toMap();
        const QVariantMap after = working.at(indexes.value(id)).toMap();
        QVariantList related;
        if (!sourceReferenceImpacts(document, before, related))
            return failure(QStringLiteral("REFERENCE_STRUCTURE_INVALID"), QStringLiteral("关联数据结构非法，无法确认影响"), it.value(), id);
        for (const QVariant &v : related) impacts.append(v);
        if (related.isEmpty() || (before == after && !removed.contains(id))) continue;
        bool hasMember = false;
        for (const QVariant &v : related)
            if (v.toMap().value(QStringLiteral("kind")) == QStringLiteral("member")) hasMember = true;
        const auto sourceFields = fields.value(id);
        const QString priorType = before.value(QStringLiteral("type")).toString();
        const QString nextType = after.value(QStringLiteral("type")).toString();
        const QString priorHost = before.value(QStringLiteral("config")).toMap()
            .value(QStringLiteral("host")).toString().trimmed();
        const QString nextHost = after.value(QStringLiteral("config")).toMap()
            .value(QStringLiteral("host")).toString().trimmed();
        const bool memberReady = nextType == QStringLiteral("mqtt")
            && after.value(QStringLiteral("enabled")).toBool() && !nextHost.isEmpty();
        const bool disable = sourceFields.contains(QStringLiteral("enabled"))
            && !after.value(QStringLiteral("enabled")).toBool();
        // An existing mapping is not proof that its addresses/paths can be
        // converted to another protocol; do not silently change its provider.
        const bool protocolChanged = sourceFields.contains(QStringLiteral("type")) && priorType != nextType;
        const bool networkType = nextType == QStringLiteral("mqtt")
            || nextType == QStringLiteral("modbusTcp") || nextType == QStringLiteral("opcua");
        const bool lostNetworkHost = sourceFields.contains(QStringLiteral("config.host"))
            && networkType && !priorHost.isEmpty() && nextHost.isEmpty();
        if (removed.contains(id) || disable || protocolChanged || lostNetworkHost
            || (hasMember && !memberReady)) {
            int index = it.value();
            if (disable) index = sourceFields.value(QStringLiteral("enabled"));
            else if (protocolChanged) index = sourceFields.value(QStringLiteral("type"));
            else if (lostNetworkHost) index = sourceFields.value(QStringLiteral("config.host"));
            if (blockedIndex < 0 || index < blockedIndex) {
                blockedIndex = index;
                blockedId = id;
            }
        }
    }
    if (blockedIndex >= 0)
        return failure(QStringLiteral("SOURCE_REFERENCED"),
                       QStringLiteral("数据源仍被点位或成员引用，不能停用、删除或改为不可用"),
                       blockedIndex, blockedId, impacts);
    for (int i = working.size() - 1; i >= 0; --i)
        if (removed.contains(sourceIdentity(working.at(i).toMap(), QStringLiteral("id"))))
            working.removeAt(i);
    const bool changed = working != original;
    plan.result = {{QStringLiteral("ok"), true}, {QStringLiteral("changed"), changed},
                   {QStringLiteral("changes"), summaries}, {QStringLiteral("impacts"), impacts}};
    if (changed) {
        project.insert(QStringLiteral("dataSources"), working);
        plan.document = document;
        plan.document.insert(QStringLiteral("project"), project);
    }
    return plan;
}

}  // namespace

QVariantMap ProjectDocumentController::previewEditingDataSourceChanges(
    const QVariantList &changes, int expectedRevision) const
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        QVariantMap result = batchFailure(QStringLiteral("STALE_REVISION"), QStringLiteral("数据源编辑会话已变化，请刷新后重试"));
        result.insert(QStringLiteral("revision"), m_editingRevision);
        return result;
    }
    QVariantMap result = planDataSourceBatch(m_editingDocument, changes).result;
    result.insert(QStringLiteral("revision"), m_editingRevision);
    return result;
}

QVariantMap ProjectDocumentController::commitEditingDataSourceChanges(
    const QVariantList &changes, int expectedRevision)
{
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        QVariantMap result = batchFailure(QStringLiteral("STALE_REVISION"), QStringLiteral("数据源编辑会话已变化，请刷新后重试"));
        result.insert(QStringLiteral("revision"), m_editingRevision);
        return result;
    }
    DataSourceBatchPlan plan = planDataSourceBatch(m_editingDocument, changes);
    if (plan.result.value(QStringLiteral("ok")).toBool()
        && plan.result.value(QStringLiteral("changed")).toBool()) {
        m_editingDocument = std::move(plan.document);
        ++m_editingRevision;
        plan.result.insert(QStringLiteral("revision"), m_editingRevision);
        emit editingRevisionChanged();
        emit editingDocumentChanged();
        return plan.result;
    }
    plan.result.insert(QStringLiteral("revision"), m_editingRevision);
    return plan.result;
}

bool ProjectDocumentController::updateEditingDataSource(
    const QString &sourceId, const QString &field, const QVariant &value, int expectedRevision)
{
    const QVariantMap result = commitEditingDataSourceChanges(
        {QVariantMap{{QStringLiteral("sourceId"), sourceId}, {QStringLiteral("field"), field},
                     {QStringLiteral("value"), value}}}, expectedRevision);
    setLastError(result.value(QStringLiteral("message")).toString());
    return result.value(QStringLiteral("ok")).toBool();
}

bool ProjectDocumentController::removeEditingDataSource(const QString &sourceId, int expectedRevision)
{
    const QVariantMap result = commitEditingDataSourceChanges(
        {QVariantMap{{QStringLiteral("sourceId"), sourceId},
                     {QStringLiteral("operation"), QStringLiteral("remove")}}}, expectedRevision);
    setLastError(result.value(QStringLiteral("message")).toString());
    return result.value(QStringLiteral("ok")).toBool();
}

namespace {
QString alarmNumericTagType(const QVariantMap& project, const QString& name)
{
    QString result;
    int count = 0;
    for (const auto& entry : project.value(QStringLiteral("tags")).toList()) {
        const auto tag = entry.toMap();
        if (tag.value(QStringLiteral("name")).toString() == name) {
            ++count;
            result = tag.value(QStringLiteral("dataType")).toString();
        }
    }
    return count == 1 && (result == QLatin1String("int") || result == QLatin1String("double"))
        ? result : QString();
}

bool alarmNumberFromText(const QString& text, double& number)
{
    // Explicit user-entered isolated sample; never read tag.value or fallback.
    auto locale = QLocale::c();
    locale.setNumberOptions(QLocale::RejectGroupSeparator);
    bool ok = false;
    number = locale.toDouble(text.trimmed(), &ok);
    return ok && std::isfinite(number);
}

bool alarmInt64SampleFromText(const QString& text, qint64& number)
{
    // Runtime's canonical int point is Int64. Do not round a double first:
    // huge, fractional, or non-decimal input must not become a valid sample.
    const QString literal = text.trimmed();
    if (literal.isEmpty()) return false;
    const qsizetype first = (literal.front() == QLatin1Char('+')
        || literal.front() == QLatin1Char('-')) ? 1 : 0;
    if (literal.size() == first) return false;
    for (qsizetype i = first; i < literal.size(); ++i) {
        if (literal[i] < QLatin1Char('0') || literal[i] > QLatin1Char('9')) return false;
    }
    bool ok = false;
    number = literal.toLongLong(&ok, 10);
    return ok;
}
}

QVariantMap ProjectDocumentController::saveEditingAlarmCondition(
    const QString& ruleId, const QString& tagName, const QString& condition,
    const QString& thresholdText, int expectedRevision)
{
    using namespace huayan::runtime::alarm;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("规则编辑修订已失效，请重新选择"));
        return {};
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    double threshold = 0.0;
    if (alarmNumericTagType(project, tagName).isEmpty() || !basicAlarmCondition(condition)
        || !alarmNumberFromText(thresholdText, threshold)) {
        setLastError(QStringLiteral("请选择唯一数值点位、有效比较条件及有限数值阈值"));
        return {};
    }
    const QVariant oldRules = project.value(QStringLiteral("alarmRules"));
    if (oldRules.isValid() && oldRules.metaType().id() != QMetaType::QVariantList) {
        setLastError(QStringLiteral("原有规则格式不受支持，拒绝覆盖"));
        return {};
    }
    QVariantList rules = oldRules.toList();
    QVariantMap rule;
    int target = -1;
    if (ruleId.isEmpty()) {
        rule.insert(QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
        rule.insert(QStringLiteral("priority"), QStringLiteral("medium"));
        rule.insert(QStringLiteral("message"), QStringLiteral("点位条件满足"));
        rule.insert(QStringLiteral("enabled"), true);
        rule.insert(QStringLiteral("hysteresis"), 0.0);
    } else {
        for (int i = 0; i < rules.size(); ++i) {
            const QVariantMap old = rules.at(i).toMap();
            if (old.value(QStringLiteral("id")).toString() != ruleId) continue;
            if (target >= 0 || !basicAlarmCondition(old.value(QStringLiteral("condition")).toString())) {
                setLastError(QStringLiteral("规则标识重复或原有条件不支持编辑"));
                return {};
            }
            target = i;
            rule = old;
        }
        if (target < 0) {
            setLastError(QStringLiteral("规则已不存在"));
            return {};
        }
    }
    rule.insert(QStringLiteral("tagName"), tagName);
    rule.insert(QStringLiteral("condition"), condition);
    rule.insert(QStringLiteral("threshold"), threshold);
    if (target < 0) rules.append(rule);
    else rules[target] = rule;
    project.insert(QStringLiteral("alarmRules"), rules);
    doc.insert(QStringLiteral("project"), project);
    m_editingDocument = doc;
    ++m_editingRevision;
    setLastError(QString());
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    return rule;
}

QVariantMap ProjectDocumentController::trialEditingAlarmCondition(
    const QString& ruleId, const QString& sampleText, int expectedRevision) const
{
    using namespace huayan::runtime::alarm;
    QVariantMap result{{QStringLiteral("state"), QStringLiteral("unknown")},
                       {QStringLiteral("revision"), m_editingRevision},
                       {QStringLiteral("ruleId"), ruleId}};
    auto unknown = [&](const QString& reason) {
        result.insert(QStringLiteral("reason"), reason);
        return result;
    };
    if (!hasEditingSession() || expectedRevision != m_editingRevision)
        return unknown(QStringLiteral("工程或规则编辑修订已失效"));
    const QVariantMap project = m_editingDocument.value(QStringLiteral("project")).toMap();
    result.insert(QStringLiteral("projectId"), project.value(QStringLiteral("projectId")));
    QVariantMap rule;
    int count = 0;
    for (const auto& value : project.value(QStringLiteral("alarmRules")).toList()) {
        const auto candidate = value.toMap();
        if (candidate.value(QStringLiteral("id")).toString() == ruleId && !ruleId.isEmpty()) {
            ++count;
            rule = candidate;
        }
    }
    if (count != 1) return unknown(QStringLiteral("规则不存在或标识重复"));
    result.insert(QStringLiteral("tagName"), rule.value(QStringLiteral("tagName")));
    result.insert(QStringLiteral("condition"), rule.value(QStringLiteral("condition")));
    result.insert(QStringLiteral("threshold"), rule.value(QStringLiteral("threshold")));
    result.insert(QStringLiteral("sampleText"), sampleText);
    if (rule.contains(QStringLiteral("enabled")) && !rule.value(QStringLiteral("enabled")).toBool())
        return unknown(QStringLiteral("规则已停用"));
    const QString type = alarmNumericTagType(project, rule.value(QStringLiteral("tagName")).toString());
    const auto condition = basicAlarmCondition(rule.value(QStringLiteral("condition")).toString());
    const QVariant thresholdValue = rule.value(QStringLiteral("threshold"));
    const auto tid = thresholdValue.metaType().id();
    if (type.isEmpty() || !condition || (tid != QMetaType::Double && tid != QMetaType::Float
        && tid != QMetaType::Int && tid != QMetaType::UInt && tid != QMetaType::LongLong
        && tid != QMetaType::ULongLong) || !std::isfinite(thresholdValue.toDouble()))
        return unknown(QStringLiteral("规则配置缺失、类型不匹配或条件不受支持"));
    if (sampleText.trimmed().isEmpty()) return unknown(QStringLiteral("缺少人工输入的离线样本"));
    double sample = 0.0;
    if (type == QLatin1String("int")) {
        qint64 exact = 0;
        if (!alarmInt64SampleFromText(sampleText, exact))
            return unknown(QStringLiteral("样本必须为 Int64 范围内的十进制整数"));
        // AlarmService converts the typed QVariant value to double for its
        // existing six comparisons. Validate Int64 first, then mirror that
        // conversion (including representable >2^53 values). Keep sampleText
        // exact for evidence; no changes to Runtime comparator or file schema.
        sample = QVariant::fromValue(exact).toDouble();
    } else if (!alarmNumberFromText(sampleText, sample)) {
        return unknown(QStringLiteral("样本类型错误，无法按点位数据类型比较"));
    }
    const auto met = evaluateBasicAlarmCondition(*condition, sample, thresholdValue.toDouble());
    if (!met) return unknown(QStringLiteral("条件不受支持"));
    result.insert(QStringLiteral("sample"), sample);
    result.insert(QStringLiteral("state"), *met ? QStringLiteral("true") : QStringLiteral("false"));
    result.insert(QStringLiteral("reason"), *met ? QStringLiteral("条件满足") : QStringLiteral("条件不满足"));
    return result;
}

QVariantMap ProjectDocumentController::addEditingTagDraft(
    const QString &name, const QString &dataType, const QString &unit,
    const QString &description, int expectedRevision)
{
    namespace eng = huayan::domain::engineering;
    if (!hasEditingSession() || expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("TAG_STALE_EDITING_REVISION"));
        return {};
    }
    const QString tagName = name.trimmed();
    if (tagName.isEmpty()) {
        setLastError(QStringLiteral("TAG_NAME_REQUIRED"));
        return {};
    }
    const QString type = dataType.trimmed();
    if (type != QLatin1String("double") && type != QLatin1String("int")
        && type != QLatin1String("bool") && type != QLatin1String("string")) {
        setLastError(QStringLiteral("TAG_DATA_TYPE_UNSUPPORTED"));
        return {};
    }
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList tags = project.value(QStringLiteral("tags")).toList();
    for (const QVariant &v : tags)
        if (v.toMap().value(QStringLiteral("name")).toString() == tagName) {
            setLastError(QStringLiteral("TAG_NAME_EXISTS"));
            return {};
        }
    // Design-time definition: stable canonical id, no invented runtime sample value.
    QVariantMap tag{
        {QStringLiteral("id"), QString::fromStdString(eng::generateCanonicalId().value)},
        {QStringLiteral("name"), tagName},
        {QStringLiteral("dataType"), type},
        {QStringLiteral("unit"), unit},
        {QStringLiteral("description"), description}
    };
    tags.append(tag);
    // Keep the engineering view and its canonical data slot in the same
    // authority transaction. The baseline is the original opened disk tags,
    // not the changed in-memory catalog; retain it for the member save gate.
    namespace dr = huayan::designer::objectdraft;
    QJsonObject data;
    if (!dr::sessionSlot(doc, QStringLiteral("data"), &data)) {
        setLastError(QStringLiteral("TAG_DATA_SLOT_INVALID"));
        return {};
    }
    data.insert(QStringLiteral("tags"), QJsonArray::fromVariantList(tags));
    project.insert(QStringLiteral("tags"), tags);
    doc.insert(QStringLiteral("project"), project);
    dr::setSessionSlot(&doc, QStringLiteral("data"), data);
    m_editingDocument = doc;
    ++m_editingRevision;
    emit editingRevisionChanged();
    emit editingDocumentChanged();
    setLastError(QString());
    return tag;
}

QVariantMap ProjectDocumentController::addEditingTag(const QVariantMap &definition,
                                                     int expectedRevision)
{
    return addEditingTagDraft(definition.value(QStringLiteral("name")).toString(),
                              definition.value(QStringLiteral("dataType")).toString(),
                              definition.value(QStringLiteral("unit")).toString(),
                              definition.value(QStringLiteral("description")).toString(),
                              expectedRevision);
}

bool ProjectDocumentController::applyUiProjectionPatch(const QVariantMap &uiDocument,
                                                      int expectedRevision)
{
    if (!hasEditingSession()) return false;
    if (expectedRevision >= 0 && expectedRevision != m_editingRevision) {
        setLastError(QStringLiteral("保存投影已过期，请刷新后重试（避免覆盖并发编辑）"));
        return false;
    }
    const QVariantList uiPages = uiDocument.value(QStringLiteral("project")).toMap()
                                     .value(QStringLiteral("pages")).toList();
    QVariantMap doc = m_editingDocument;
    QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    QVariantList pages = project.value(QStringLiteral("pages")).toList();
    bool changed = false;
    for (const QVariant &upv : uiPages) {
        const QVariantMap up = upv.toMap();
        const QString pid = up.value(QStringLiteral("id")).toString();
        int target = -1;
        for (int i = 0; i < pages.size(); ++i) {
            if (pages.at(i).toMap().value(QStringLiteral("id")).toString() == pid) {
                target = i;
                break;
            }
        }
        // QML 只提交补丁：不得凭投影新增/替换页面结构，也不得改动 root 级工程事实；
        // 更不得让陈旧投影覆盖几何/属性/颜色/未知扩展（仅 Binding 投影可写）。
        if (target < 0 || !up.contains(QStringLiteral("items"))) continue;
        QVariantMap page = pages.at(target).toMap();
        page.insert(QStringLiteral("items"),
                    mergeBindingProjectionById(page.value(QStringLiteral("items")).toList(),
                                              up.value(QStringLiteral("items")).toList()));
        pages[target] = page;
        changed = true;
    }
    // #1177 点位定义只能通过 addEditingTagDraft/addEditingTag 走权威写接口；保存补丁不得整表
    // 回写 QML 的 projectTags 投影，否则会让缓存分叉静默抹平 canonical 事实。
    const QVariantMap uiProject = uiDocument.value(QStringLiteral("project")).toMap();
    // 部署目标（presentation slot 项目级事实）：仅当 UI 显式携带【合法枚举的
    // QString】才写入；整数/空串/未知 target 一律拒绝（保留 canonical，绝不用
    // toString() 制造合法值）。未携带 target 键时保持权威原值——这样"旧工程无
    // target、用户只改别的字段"不会发明新事实。
    if (uiProject.contains(QStringLiteral("target"))
        && isValidDesignerTarget(uiProject.value(QStringLiteral("target")))) {
        project.insert(QStringLiteral("target"), uiProject.value(QStringLiteral("target")));
        changed = true;
    }
    // theme 保型：只接受用户显式编辑产生的合法 {designerThemeIndex:0..2} 补丁。
    // 当前 editing 权威里 theme 是字符串/数组时一律拒绝（不把历史数据暗中转成对象）；
    // 缺失时允许显式补丁新建；本来是对象时字段级合并保留 designerTarget 与未知字段。
    const bool themeExplicit = uiProject.contains(QStringLiteral("themeEdited"))
        && uiProject.value(QStringLiteral("themeEdited")).toBool();
    if (themeExplicit && uiProject.contains(QStringLiteral("theme"))) {
        const QVariant uiThemeValue = uiProject.value(QStringLiteral("theme"));
        if (isValidDesignerThemePatch(uiThemeValue)) {
            const bool hasTheme = project.contains(QStringLiteral("theme"));
            const QVariant currentTheme = project.value(QStringLiteral("theme"));
            const bool currentIsObject = hasTheme && currentTheme.isValid()
                && currentTheme.metaType().id() == QMetaType::QVariantMap;
            if (!hasTheme || currentIsObject) {
                QVariantMap mergedTheme = currentIsObject ? currentTheme.toMap() : QVariantMap();
                const QVariantMap uiTheme = uiThemeValue.toMap();
                for (auto it = uiTheme.cbegin(); it != uiTheme.cend(); ++it)
                    mergedTheme.insert(it.key(), it.value());
                project.insert(QStringLiteral("theme"), mergedTheme);
                // 把用户意图标记随编辑文档带到 saveEditingProject 的 canonical 合并链，
                // 该标记是瞬态的，保存成功后由 saveEditingProject 清除。
                project.insert(QStringLiteral("themeEdited"), true);
                changed = true;
            }
            // legacy 字符串/数组 ⇒ 拒绝写入，权威原值保持不变。
        }
        // 无 index / 错类型 / 越界索引 ⇒ 非法补丁，整块忽略。
    }
    if (changed) {
        project.insert(QStringLiteral("pages"), pages);
        doc.insert(QStringLiteral("project"), project);
        m_editingDocument = doc;
        ++m_editingRevision;
    emit editingRevisionChanged();
        // 保存专用补丁：不 emit editingDocumentChanged，避免保存动作触发画布重投影 /
        // 反向同步循环。QML 缓存本就持有等价内容，落盘后自然一致。
    }
    return true;
}

bool ProjectDocumentController::saveEditingProject(const QString &filePath)
{
    if (!hasEditingSession() || filePath.isEmpty()) return false;
    // Only an authority-owned editing save may apply explicit page removals.
    m_authorizedEditingSave = true;
    const bool ok = saveProject(filePath, m_editingDocument);
    m_authorizedEditingSave = false;
    // Failed/unknown commits retain deletion intent for controlled recovery.
    if (ok) {
        m_deletedEditingPageIds.clear();
        // themeEdited 是瞬态 UI 意图标记：落盘后立即消费，避免后续无关保存再携带它。
        QVariantMap savedDoc = m_editingDocument;
        QVariantMap savedProject = savedDoc.value(QStringLiteral("project")).toMap();
        savedProject.remove(QStringLiteral("themeEdited"));
        savedDoc.insert(QStringLiteral("project"), savedProject);
        m_editingDocument = savedDoc;
        m_userComponentTypesDirty = false;
        resetObjectDraftEditingBaseline();
    }
    return ok;
}

QVariantMap ProjectDocumentController::componentSchemaFor(const QString &type) const
{
    // 正式 Designer 由 main() 加载 catalog；测试宿主等其它消费者可能未加载，
    // 这里做一次幂等兜底，保证检查器在任何宿主下都拿到真实组件属性定义。
    static bool catalogEnsured = false;
    if (!catalogEnsured) {
        ComponentMetadataRegistry::loadBuiltinAssetCatalog();
        catalogEnsured = true;
    }
    const ComponentMetadataRegistry &registry = ComponentMetadataRegistry::builtins();
    if (!registry.contains(type)) return {};
    const ComponentMetadata meta = registry.metadataFor(type);
    QVariantList props = meta.propertySchema;
    if (props.isEmpty()) {
        // 兼容未从 catalog 解析出描述的注册项：按既有 id→valueType 契约降级构造。
        auto append = [&props](const QVariantMap &m, const QString &kind) {
            for (auto it = m.constBegin(); it != m.constEnd(); ++it) {
                QVariantMap d;
                d.insert(QStringLiteral("id"), it.key());
                d.insert(QStringLiteral("name"), it.key());
                d.insert(QStringLiteral("valueType"), it.value().toString());
                d.insert(QStringLiteral("kind"), kind);
                props.append(d);
            }
        };
        append(meta.editableProperties, QStringLiteral("editable"));
        append(meta.bindableProperties, QStringLiteral("bindable"));
    }
    QVariantMap result;
    result.insert(QStringLiteral("type"), meta.type);
    result.insert(QStringLiteral("title"), meta.title);
    result.insert(QStringLiteral("properties"), props);
    return result;
}

// ───────────────────────────────────────────────────────────
//  新增：工程版本管理（委托给 Repository）
// ───────────────────────────────────────────────────────────

QVariantMap ProjectDocumentController::createProject(const QString &name, const QString &description, const QString &createdBy)
{
    try {
        ensureService();
        using namespace huayan::domain::engineering;

        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.name        = toStd(name);
        doc.metadata.description = toStd(description);
        doc.metadata.createdBy   = toStd(createdBy);
        doc.metadata.createdAt   = static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
        doc.metadata.status      = ProjectStatus::Draft;

        auto meta = m_repository->createProject(doc);

        // #1177 模型创作：新工程以空 definitions 作为权威起点，使随后用户定义的可复用类型
        // 能在首次 saveProject 经 content.definitions 落盘（不擦除既有目标 definitions）。
        m_userComponentTypes.clear();
        m_hasLoadedDefinitions = true;
        m_userComponentTypesDirty = false;
        m_objectTypesDirty = false;
        m_objectInstancesDirty = false;
        m_applicationDefinitionsDirty = false;
        m_applicationInstancesDirty = false;
        m_measurementConnectionsDirty = false;
        m_measurementConnectionsBaseline.clear();
        m_tagDefinitionsBaseline.clear();
        m_applicationDefinitionsBaseline.clear();
        m_applicationInstancesBaseline.clear();
        m_objectTypesBaseline.clear();
        m_objectInstancesBaseline.clear();

        QVariantMap result;
        result["projectId"]   = fromStd(meta.id.value);
        result["name"]        = fromStd(meta.name);
        result["status"]      = fromStd(std::string(toString(meta.status)));
        result["createdAt"]   = static_cast<qlonglong>(meta.createdAt);
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

namespace {
using TemplateIdMap = std::map<std::string, std::string>;

QString templateFreshId()
{
    using namespace huayan::domain::engineering;
    return QString::fromStdString(generateCanonicalId().value);
}

// 显式重映射引用：空引用放行；非空但无法解析则 fail-closed，绝不留下悬空身份。
bool templateMapId(const TemplateIdMap &map, const QString &oldId, QString *mapped)
{
    if (oldId.isEmpty()) return true;
    const auto it = map.find(oldId.toStdString());
    if (it == map.end()) return false;
    *mapped = QString::fromStdString(it->second);
    return true;
}

// HY-ARCH-MODEL-DESIGN-001 §22.2：为 Template 内容创建新实例身份。
// 定义身份（objectTypes/members/applicationDefinitions/roles/typeRef/memberId）
// 与表现页面/图元 id 保持稳定；实例身份按显式映射重铸并重连内部引用闭包。
// 不使用全局 UUID 替换：只处理已知身份字段，未知引用一律拒绝。
bool remapTemplateIndustrialIdentities(
    huayan::domain::engineering::ProjectDocument *doc, QString *error)
{
    using huayan::designer::objectdraft::parseSlot;
    TemplateIdMap instances, appInstances, roleAssignments, connections, points;
    const auto parse = [&](const std::string &raw, QJsonObject *out, const char *code) {
        if (!parseSlot(raw, out)) { *error = QString::fromLatin1(code); return false; }
        return true;
    };
    const auto serialize = [](const QJsonObject &o) {
        return QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString();
    };

    // 1) 对象实例：重铸实例身份；typeRef 与 parameterValues 的 member key 属定义身份。
    QJsonObject objects;
    if (!parse(doc->content.objects, &objects, "TEMPLATE_OBJECTS_SLOT_INVALID")) return false;
    if (objects.contains(QStringLiteral("instances"))) {
        QJsonArray arr = objects.value(QStringLiteral("instances")).toArray();
        for (int i = 0; i < arr.size(); ++i) {
            QJsonObject o = arr.at(i).toObject();
            const QString oldId = o.value(QStringLiteral("id")).toString();
            if (oldId.isEmpty()) continue;
            const QString newId = templateFreshId();
            instances.emplace(oldId.toStdString(), newId.toStdString());
            o.insert(QStringLiteral("id"), newId);
            arr.replace(i, o);
        }
        objects.insert(QStringLiteral("instances"), arr);
    }
    doc->content.objects = serialize(objects);

    // 2) 应用实例与角色分配：重铸实例/分配身份并重连 objectInstanceId。
    QJsonObject apps;
    if (!parse(doc->content.applications, &apps, "TEMPLATE_APPLICATIONS_SLOT_INVALID")) return false;
    if (apps.contains(QStringLiteral("applicationInstances"))) {
        QJsonArray arr = apps.value(QStringLiteral("applicationInstances")).toArray();
        for (int i = 0; i < arr.size(); ++i) {
            QJsonObject a = arr.at(i).toObject();
            const QString oldApp = a.value(QStringLiteral("id")).toString();
            if (!oldApp.isEmpty()) {
                const QString newApp = templateFreshId();
                appInstances.emplace(oldApp.toStdString(), newApp.toStdString());
                a.insert(QStringLiteral("id"), newApp);
            }
            QJsonArray ras = a.value(QStringLiteral("roleAssignments")).toArray();
            for (int j = 0; j < ras.size(); ++j) {
                QJsonObject ra = ras.at(j).toObject();
                const QString oldRa = ra.value(QStringLiteral("id")).toString();
                if (!oldRa.isEmpty()) {
                    const QString newRa = templateFreshId();
                    roleAssignments.emplace(oldRa.toStdString(), newRa.toStdString());
                    ra.insert(QStringLiteral("id"), newRa);
                }
                QString newObj;
                if (!templateMapId(instances, ra.value(QStringLiteral("objectInstanceId")).toString(), &newObj)) {
                    *error = QStringLiteral("TEMPLATE_DANGLING_ROLE_OBJECT"); return false;
                }
                if (!newObj.isEmpty()) ra.insert(QStringLiteral("objectInstanceId"), newObj);
                ras.replace(j, ra);
            }
            a.insert(QStringLiteral("roleAssignments"), ras);
            arr.replace(i, a);
        }
        apps.insert(QStringLiteral("applicationInstances"), arr);
    }
    doc->content.applications = serialize(apps);

    // 3) 数据：仅重铸工程自有带 id 点位；连接身份/对象/点位引用按映射重连。
    QJsonObject data;
    if (!parse(doc->content.data, &data, "TEMPLATE_DATA_SLOT_INVALID")) return false;
    if (data.contains(QStringLiteral("tags"))) {
        QJsonArray arr = data.value(QStringLiteral("tags")).toArray();
        for (int i = 0; i < arr.size(); ++i) {
            QJsonObject t = arr.at(i).toObject();
            const QString oldPoint = t.value(QStringLiteral("id")).toString();
            if (oldPoint.isEmpty()) continue;
            const QString newPoint = templateFreshId();
            points.emplace(oldPoint.toStdString(), newPoint.toStdString());
            t.insert(QStringLiteral("id"), newPoint);
            arr.replace(i, t);
        }
        data.insert(QStringLiteral("tags"), arr);
    }
    if (data.contains(QStringLiteral("objectMemberConnections"))) {
        QJsonArray arr = data.value(QStringLiteral("objectMemberConnections")).toArray();
        for (int i = 0; i < arr.size(); ++i) {
            QJsonObject c = arr.at(i).toObject();
            const QString oldConn = c.value(QStringLiteral("id")).toString();
            if (!oldConn.isEmpty()) {
                const QString newConn = templateFreshId();
                connections.emplace(oldConn.toStdString(), newConn.toStdString());
                c.insert(QStringLiteral("id"), newConn);
            }
            QJsonObject target = c.value(QStringLiteral("target")).toObject();
            QString newObj;
            if (!templateMapId(instances, target.value(QStringLiteral("objectInstanceId")).toString(), &newObj)) {
                *error = QStringLiteral("TEMPLATE_DANGLING_CONNECTION_OBJECT"); return false;
            }
            if (!newObj.isEmpty()) {
                target.insert(QStringLiteral("objectInstanceId"), newObj);
                c.insert(QStringLiteral("target"), target);
            }
            QJsonObject source = c.value(QStringLiteral("source")).toObject();
            if (source.value(QStringLiteral("kind")).toString() == QStringLiteral("projectPoint")) {
                QString newPoint;
                if (!templateMapId(points, source.value(QStringLiteral("pointId")).toString(), &newPoint)) {
                    *error = QStringLiteral("TEMPLATE_DANGLING_CONNECTION_POINT"); return false;
                }
                if (!newPoint.isEmpty()) {
                    source.insert(QStringLiteral("pointId"), newPoint);
                    c.insert(QStringLiteral("source"), source);
                }
            }
            arr.replace(i, c);
        }
        data.insert(QStringLiteral("objectMemberConnections"), arr);
    }
    doc->content.data = serialize(data);

    // 4) 设计期成员引用：重铸引用身份并重连连接/对象；页面与图元 id 保持不变。
    QJsonObject pres;
    if (!parse(doc->content.presentation, &pres, "TEMPLATE_PRESENTATION_SLOT_INVALID")) return false;
    if (pres.contains(QStringLiteral("pages"))) {
        QJsonArray pages = pres.value(QStringLiteral("pages")).toArray();
        for (int i = 0; i < pages.size(); ++i) {
            QJsonObject page = pages.at(i).toObject();
            QJsonArray items = page.value(QStringLiteral("items")).toArray();
            for (int j = 0; j < items.size(); ++j) {
                QJsonObject item = items.at(j).toObject();
                if (!item.contains(QStringLiteral("memberPresentationRefs"))) continue;
                QJsonArray refs = item.value(QStringLiteral("memberPresentationRefs")).toArray();
                for (int k = 0; k < refs.size(); ++k) {
                    QJsonObject ref = refs.at(k).toObject();
                    if (!ref.value(QStringLiteral("id")).toString().isEmpty())
                        ref.insert(QStringLiteral("id"), templateFreshId());
                    QString newConn;
                    if (!templateMapId(connections, ref.value(QStringLiteral("connectionId")).toString(), &newConn)) {
                        *error = QStringLiteral("TEMPLATE_DANGLING_PRESENTATION_CONNECTION"); return false;
                    }
                    if (!newConn.isEmpty()) ref.insert(QStringLiteral("connectionId"), newConn);
                    QString newObj;
                    if (!templateMapId(instances, ref.value(QStringLiteral("objectInstanceId")).toString(), &newObj)) {
                        *error = QStringLiteral("TEMPLATE_DANGLING_PRESENTATION_OBJECT"); return false;
                    }
                    if (!newObj.isEmpty()) ref.insert(QStringLiteral("objectInstanceId"), newObj);
                    refs.replace(k, ref);
                }
                item.insert(QStringLiteral("memberPresentationRefs"), refs);
                items.replace(j, item);
            }
            page.insert(QStringLiteral("items"), items);
            pages.replace(i, page);
        }
        pres.insert(QStringLiteral("pages"), pages);
    }
    doc->content.presentation = serialize(pres);

    // 5) 引用闭包检查：四个 slot 中不得残留任何旧实例/连接/点位身份。
    const QString combined = QString::fromStdString(doc->content.objects)
        + QString::fromStdString(doc->content.applications)
        + QString::fromStdString(doc->content.data)
        + QString::fromStdString(doc->content.presentation);
    for (const auto &kv : instances)
        if (combined.contains(QString::fromStdString(kv.first))) {
            *error = QStringLiteral("TEMPLATE_REFERENCE_CLOSURE_OBJECT"); return false;
        }
    for (const auto &kv : connections)
        if (combined.contains(QString::fromStdString(kv.first))) {
            *error = QStringLiteral("TEMPLATE_REFERENCE_CLOSURE_CONNECTION"); return false;
        }
    for (const auto &kv : points)
        if (combined.contains(QString::fromStdString(kv.first))) {
            *error = QStringLiteral("TEMPLATE_REFERENCE_CLOSURE_POINT"); return false;
        }
    return true;
}
} // namespace

QVariantMap ProjectDocumentController::createProjectFromTemplate(
    const QString &sourcePath, const QString &name, const QString &createdBy)
{
    using namespace huayan::domain::engineering;
    // 1) 只读读取源 canonical 样例；损坏/非 canonical fail-closed，源工程一字不改。
    const auto source = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(sourcePath));
    if (!source.has_value()) {
        setLastError(QStringLiteral("TEMPLATE_SOURCE_INVALID"));
        return {};
    }
    // 2) 前置只读干跑：先对源副本验证可重铸（引用闭包完整），全部通过才调用
    // createProject。createProject 会清空当前会话基线并登记新工程，不能在
    // 可能失败的 remap 之前执行——否则失败后旧会话与工程登记不一致。
    {
        ProjectDocument dry = *source;
        QString dryError;
        if (!remapTemplateIndustrialIdentities(&dry, &dryError)) {
            setLastError(dryError);
            setPersistenceState(PersistenceState::IoOrPrecommitFailure);
            return {};
        }
    }

    // 3) 铸造新工程身份（唯一 createProject 权威），保证不同文件、不同 identity。
    const QVariantMap cast = createProject(name, QStringLiteral("由模板创建"), createdBy);
    const QString newId = cast.value(QStringLiteral("projectId")).toString();
    if (newId.isEmpty()) return {};  // createProject 已设置 lastError
    const QString targetPath = projectFilePath(newId);

    // 4) 以源 content 为起点克隆为新工程文档，再按正式身份作用域重铸工业对象实例：
    // 定义身份与表现页面/图元 id 保留，实例/连接/点位身份与引用闭包显式重连。
    ProjectDocument doc = *source;
    QString remapError;
    if (!remapTemplateIndustrialIdentities(&doc, &remapError)) {
        setLastError(remapError);
        setPersistenceState(PersistenceState::IoOrPrecommitFailure);
        QFile::remove(targetPath);  // 干跑已通过仍失败：清理刚登记的空工程
        return {};
    }
    doc.metadata.id.value = toStd(newId);
    doc.metadata.name = toStd(name);
    doc.metadata.description = toStd(QStringLiteral("由模板创建"));
    doc.metadata.createdBy = toStd(createdBy);
    doc.metadata.status = ProjectStatus::Draft;
    doc.metadata.createdAt = static_cast<std::int64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    doc.metadata.updatedBy.clear();
    doc.metadata.updatedAt = 0;
    doc.schemaVersion = QStringLiteral("1.0.0").toStdString();
    // 修订头重铸：新工程从 sequence=0 起步，sourceRevision 指向模板源修订（不是工程 id）。
    doc.revision.revisionId = generateCanonicalId();
    doc.revision.sequence = 0;
    doc.revision.parentRevision = CanonicalId{};
    doc.revision.sourceRevision = CanonicalId{source->revision.revisionId.value};
    doc.revision.committedAt = QDateTime::currentDateTimeUtc()
        .toString(Qt::ISODateWithMs).toStdString();
    doc.revision.committedBy = toStd(createdBy);
    doc.revision.changeSummary = "create from template";
    doc.validation.reset();
    doc.revisions.clear();
    doc.revisionNumber = 0;

    // 5) 经唯一 path-targeted seam 原子提交到新工程自己的路径。
    const auto outcome = ::huayan::infrastructure::engineering::ProjectRepository::
        commitDocumentToPath(doc, toFsPath(targetPath));
    if (outcome == ::huayan::application::engineering::ProjectWriteOutcome::OutcomeUnknownRecoveryRequired) {
        setLastError(QStringLiteral("PROJECT_TEMPLATE_COMMIT_OUTCOME_UNKNOWN"));
        setPersistenceState(PersistenceState::RecoveryRequired);
        return {};
    }
    if (outcome != ::huayan::application::engineering::ProjectWriteOutcome::Committed) {
        setLastError(QStringLiteral("PROJECT_TEMPLATE_COMMIT_FAILED"));
        setPersistenceState(PersistenceState::IoOrPrecommitFailure);
        // 明确 IO/预提交失败：清理刚登记的空工程；OutcomeUnknown 不盲删，
        // 保留现场供恢复流程处理。
        QFile::remove(targetPath);
        return {};
    }
    // 6) reopen/verify：同一 seam 读回并校验身份，通过才返回可打开的新工程。
    const auto verified = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(targetPath));
    if (!verified.has_value() || verified->metadata.id.value != toStd(newId)) {
        setLastError(QStringLiteral("PROJECT_TEMPLATE_VERIFY_FAILED"));
        setPersistenceState(PersistenceState::RecoveryRequired);
        return {};
    }
    setLastError(QString());
    setPersistenceState(PersistenceState::CanonicalOpened);
    QVariantMap result;
    result["projectId"] = newId;
    result["name"] = cast.value(QStringLiteral("name")).toString();
    result["status"] = cast.value(QStringLiteral("status")).toString();
    result["path"] = targetPath;
    return result;
}

QVariantList ProjectDocumentController::listProjects()
{
    try {
        ensureService();
        auto projects = m_repository->listProjects();
        QVariantList result;
        for (const auto &p : projects) {
            QVariantMap m;
            m["projectId"]   = fromStd(p.id.value);
            m["name"]        = fromStd(p.name);
            m["description"] = fromStd(p.description);
            m["industry"]    = fromStd(p.industry);
            m["scenario"]    = fromStd(p.scenario);
            m["status"]      = fromStd(std::string(toString(p.status)));
            m["createdAt"]   = static_cast<qlonglong>(p.createdAt);
            m["updatedAt"]   = static_cast<qlonglong>(p.updatedAt);
            result.append(m);
        }
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::getProject(const QString &projectId)
{
    try {
        ensureService();
        auto doc = m_repository->getProject(toStd(projectId));
        if (!doc) {
            setLastError(QStringLiteral("PROJECT_NOT_FOUND"));
            return {};
        }
        // 简化：返回元数据
        QVariantMap result;
        result["projectId"]   = fromStd(doc->metadata.id.value);
        result["name"]        = fromStd(doc->metadata.name);
        result["description"] = fromStd(doc->metadata.description);
        result["status"]      = fromStd(std::string(toString(doc->metadata.status)));
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::updateProjectModel(
    const QString &projectId, const QVariantMap &model,
    int baseRevision, const QString &changedBy, const QString &changeSummary)
{
    try {
        ensureService();
        // 简化：QVariantMap → ProjectModel 转换在当前设计器中由 QML 侧完成
        // 这里仅通过 repository 更新修订号
        auto rev = m_repository->saveProjectModel(
            toStd(projectId),
            huayan::domain::engineering::ProjectModel{}, // 占位：实际模型由 QML 侧维护
            baseRevision,
            toStd(changedBy),
            toStd(changeSummary)
        );
        QVariantMap result;
        result["revision"] = static_cast<int>(rev);
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::validateProject(const QString &projectId)
{
    try {
        ensureService();
        auto validation = m_repository->getValidationResult(toStd(projectId));
        if (!validation) {
            // 无缓存验证结果，运行一次基础验证
            auto doc = m_repository->getProject(toStd(projectId));
            if (!doc) {
                setLastError(QStringLiteral("PROJECT_NOT_FOUND"));
                return {};
            }
            // 基础验证：工程非空即通过
            huayan::domain::engineering::ModelValidationResult vr;
            vr.projectId = toStd(projectId);
            vr.summary   = "validation passed (offline baseline)";
            m_repository->saveValidationResult(toStd(projectId), vr);
            validation = vr;
        }
        QVariantMap result;
        result["projectId"] = fromStd(validation->projectId);
        result["passed"]    = isValidationPassed(*validation);
        result["summary"]   = fromStd(validation->summary);
        emit validationCompleted(projectId, result);
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::validateDesignerDocument(const QVariantMap &document)
{
    // #1177 真实校验：只读传入的工程投影（与 saveProject 同一形状），按可诊断的
    // 规则产出阻断/警告/提示三级问题。不读 repository 缓存、不写任何状态、
    // 不产生「工程非空即通过」这类假结论。
    auto issue = [](const QString &level, const QString &code, const QString &message,
                    const QString &pageId = QString(), const QString &objectId = QString(),
                    const QString &sourceRef = QString(), const QString &targetKind = QString(),
                    const QString &targetId = QString(), const QString &targetParentId = QString()) {
        QVariantMap m;
        m.insert(QStringLiteral("level"), level);
        m.insert(QStringLiteral("code"), code);
        m.insert(QStringLiteral("message"), message);
        m.insert(QStringLiteral("pageId"), pageId);
        m.insert(QStringLiteral("objectId"), objectId);
        m.insert(QStringLiteral("sourceRef"), sourceRef);
        m.insert(QStringLiteral("targetPageId"), QStringLiteral("validation"));
        if (!targetKind.isEmpty() && !targetId.isEmpty()) {
            m.insert(QStringLiteral("targetKind"), targetKind);
            m.insert(QStringLiteral("targetId"), targetId);
            m.insert(QStringLiteral("targetParentId"), targetParentId);
        }
        return QVariant(m);
    };

    QVariantList errors;
    QVariantList warnings;
    QVariantList infos;

    const QVariantMap project = document.value(QStringLiteral("project")).toMap();
    const QVariantList pages = project.value(QStringLiteral("pages")).toList();
    const QVariantList tags = project.value(QStringLiteral("tags")).toList();
    const QVariantList validationSources = project.value(QStringLiteral("dataSources")).toList();
    // 工艺连接校验：先收集全工程稳定图元 id，允许定位被删目标的悬空连接。
    QSet<QString> allItemIds;
    for (const QVariant &pv : pages) {
        for (const QVariant &iv : pv.toMap().value(QStringLiteral("items")).toList()) {
            const QString iid = iv.toMap().value(QStringLiteral("id")).toString();
            if (!iid.isEmpty()) allItemIds.insert(iid);
        }
    }

    QJsonObject definitions;
    QJsonObject objects;
    const bool validDefinitions = huayan::designer::objectdraft::sessionSlot(
        document, QStringLiteral("definitions"), &definitions);
    const bool validObjects = huayan::designer::objectdraft::sessionSlot(
        document, QStringLiteral("objects"), &objects);
    if (!validDefinitions || !validObjects) {
        errors.append(issue(QStringLiteral("error"),
            QStringLiteral("OBJECT_MODEL_SLOT_INVALID"),
            QStringLiteral("工业对象工程域数据无效，无法安全完成校验。")));
    } else {
        const QJsonValue types = definitions.value(QStringLiteral("objectTypes"));
        const QJsonValue instances = objects.value(QStringLiteral("instances"));
        if ((!types.isUndefined() && !types.isArray()) ||
            (!instances.isUndefined() && !instances.isArray())) {
            errors.append(issue(QStringLiteral("error"),
                QStringLiteral("OBJECT_MODEL_STRUCTURE_INVALID"),
                QStringLiteral("工业对象类型或实例集合结构无效。")));
        } else if ((!types.isUndefined() && !types.toArray().isEmpty()) ||
                   (!instances.isUndefined() && !instances.toArray().isEmpty())) {
            warnings.append(issue(QStringLiteral("warning"),
                QStringLiteral("OBJECT_MODEL_DRAFT_UNPUBLISHABLE"),
                QStringLiteral("工业对象类型/实例仍为草稿；数据映射与 Runtime 投影尚未完成，工程可继续编辑但不可发布。")));
        }
    }

    // Draft applications resolve roles against concrete object/type identities,
    // not widget IDs, display names, field paths or live connectivity.
    namespace ad = huayan::designer::applicationdraft;
    namespace dr = huayan::designer::objectdraft;
    QJsonObject applications;
    const bool validApps = dr::sessionSlot(
        document, QStringLiteral("applications"), &applications);
    if (!validApps || !validDefinitions || !validObjects) {
        errors.append(issue(QStringLiteral("error"),
            QStringLiteral("APPLICATION_MODEL_SLOT_INVALID"),
            QStringLiteral("应用工程域数据无效，不能校验对象角色关系。")));
    } else {
        const auto defs = definitions.value(QStringLiteral("applicationDefinitions"));
        const auto apps = applications.value(QStringLiteral("applicationInstances"));
        const auto types = definitions.value(QStringLiteral("objectTypes"));
        const auto objs = objects.value(QStringLiteral("instances"));
        if ((!defs.isUndefined() && !defs.isArray()) ||
            (!apps.isUndefined() && !apps.isArray()) ||
            (!types.isUndefined() && !types.isArray()) ||
            (!objs.isUndefined() && !objs.isArray())) {
            errors.append(issue(QStringLiteral("error"),
                QStringLiteral("APPLICATION_STRUCTURE_INVALID"),
                QStringLiteral("工业应用定义、工程实例或对象集合结构错误。")));
        } else if ((!defs.isUndefined() && !defs.toArray().isEmpty()) ||
                   (!apps.isUndefined() && !apps.toArray().isEmpty())) {
            warnings.append(issue(QStringLiteral("warning"),
                QStringLiteral("APPLICATION_DRAFT_UNPUBLISHABLE"),
                QStringLiteral("工业应用角色分配仍是工程草稿；成员数据连接、表现引用和 Runtime 投影尚未闭环。")));
            const auto definitionsArray = defs.toArray();
            const auto appsArray = apps.toArray();
            for (const auto &defValue : definitionsArray) {
                const auto definition = defValue.toObject();
                const QJsonObject ref{{QStringLiteral("id"), definition.value(QStringLiteral("id"))},
                    {QStringLiteral("version"), definition.value(QStringLiteral("version"))}};
                if (!defValue.isObject() || ad::findExactDefinition(definitionsArray, ref).isEmpty()) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("APPLICATION_DEFINITION_INVALID"),
                        QStringLiteral("存在格式非法的工业应用定义。")));
                    continue;
                }
                for (const auto &roleValue : defValue.toObject().value(
                         QStringLiteral("roles")).toArray()) {
                    const auto role = roleValue.toObject();
                    if (!ad::resolvesDraftType(types.toArray(),
                            role.value(QStringLiteral("typeRef")).toObject())) {
                        errors.append(issue(QStringLiteral("error"),
                            QStringLiteral("APPLICATION_ROLE_TYPE_UNRESOLVED"),
                            QStringLiteral("应用角色引用的对象类型或版本无法解析。")));
                    }
                }
            }
            for (const auto &appValue : appsArray) {
                if (!appValue.isObject()) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("APPLICATION_INSTANCE_INVALID"),
                        QStringLiteral("工业应用实例记录格式无效。")));
                    continue;
                }
                const auto app = appValue.toObject();
                const auto def = ad::findExactDefinition(definitionsArray,
                    app.value(QStringLiteral("definitionRef")).toObject());
                const auto assigned = app.value(QStringLiteral("roleAssignments"));
                if (def.isEmpty() || !ad::isDraftApplicationInstance(app) ||
                    ad::findInstance(appsArray, app.value(QStringLiteral("id")).toString()).isEmpty()) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("APPLICATION_BINDING_INVALID"),
                        QStringLiteral("工业应用实例的定义版本或角色分配无效。"),
                        {}, app.value(QStringLiteral("id")).toString()));
                    continue;
                }
                for (const auto &roleValue : def.value(QStringLiteral("roles")).toArray()) {
                    const auto role = roleValue.toObject();
                    const QString roleId = role.value(QStringLiteral("id")).toString();
                    int count = 0;
                    for (const auto &assignmentValue : assigned.toArray()) {
                        const auto assignment = assignmentValue.toObject();
                        if (assignment.value(QStringLiteral("roleId")).toString() != roleId)
                            continue;
                        ++count;
                        const auto target = ad::findInstance(objs.toArray(),
                            assignment.value(QStringLiteral("objectInstanceId")).toString());
                        if (target.isEmpty() || target.value(QStringLiteral("typeRef")).toObject()
                                != role.value(QStringLiteral("typeRef")).toObject()) {
                            errors.append(issue(QStringLiteral("error"),
                                QStringLiteral("APPLICATION_ROLE_TARGET_UNRESOLVED"),
                                QStringLiteral("应用角色对应对象不存在或类型版本不匹配。"),
                                {}, app.value(QStringLiteral("id")).toString()));
                        }
                    }
                    if (count > role.value(QStringLiteral("max")).toInt()) {
                        errors.append(issue(QStringLiteral("error"),
                            QStringLiteral("APPLICATION_ROLE_CARDINALITY_EXCEEDED"),
                            QStringLiteral("工业应用对象角色超过允许数量。"),
                            {}, app.value(QStringLiteral("id")).toString()));
                    } else if (count < role.value(QStringLiteral("min")).toInt()) {
                        warnings.append(issue(QStringLiteral("warning"),
                            QStringLiteral("APPLICATION_ROLE_INCOMPLETE"),
                            QStringLiteral("工业应用尚未分配所有必需对象角色。"),
                            {}, app.value(QStringLiteral("id")).toString()));
                    }
                }
                // Assignments for roles no longer present must not disappear
                // just because the visible role list has changed.
                for (const auto &assignmentValue : assigned.toArray()) {
                    const auto assignment = assignmentValue.toObject();
                    bool roleKnown = false;
                    for (const auto &roleValue : def.value(QStringLiteral("roles")).toArray()) {
                        if (roleValue.toObject().value(QStringLiteral("id")) ==
                            assignment.value(QStringLiteral("roleId"))) {
                            roleKnown = true;
                            break;
                        }
                    }
                    if (!roleKnown) {
                        errors.append(issue(QStringLiteral("error"),
                            QStringLiteral("APPLICATION_ROLE_REFERENCE_MISSING"),
                            QStringLiteral("应用实例包含找不到定义的角色分配。"),
                            {}, app.value(QStringLiteral("id")).toString()));
                    }
                }
            }
        }
    }

    // 数据源实际供值的 tag（tagMappings.tagName），用于暴露"点位存在但没有任何
    // 数据源供值"的静默失效。Designer 新建源默认 tagMappings 为空，故仅警告，
    // 不作为阻断错误；防止把设计态合法工程误判为发布失败。
    QStringList suppliedTagNames;
    const QVariantList dataSources = project.value(QStringLiteral("dataSources")).toList();
    for (const QVariant &dsv : dataSources) {
        for (const QString &t : dataSourceSuppliedTags(dsv.toMap())) {
            if (!suppliedTagNames.contains(t)) suppliedTagNames.append(t);
        }
    }

    QStringList tagNames;
    for (const QVariant &tv : tags) {
        const QVariantMap tag = tv.toMap();
        const QString name = tag.value(QStringLiteral("name")).toString();
        if (name.isEmpty()) {
            errors.append(issue(QStringLiteral("error"), QStringLiteral("EMPTY_TAG_NAME"),
                                QStringLiteral("存在没有名称的点位定义：请填写点位名称。")));
            continue;
        }
        if (tagNames.contains(name)) {
            errors.append(issue(QStringLiteral("error"), QStringLiteral("DUPLICATE_TAG_NAME"),
                                QStringLiteral("点位名称重复：") + name));
        } else {
            tagNames.append(name);
        }
        if (tag.value(QStringLiteral("unit")).toString().isEmpty()) {
            warnings.append(issue(QStringLiteral("warning"), QStringLiteral("TAG_WITHOUT_UNIT"),
                                  QStringLiteral("点位缺少单位：") + name, {}, {}, {},
                                  QStringLiteral("point"), tag.value(QStringLiteral("id")).toString()));
        }
    }

    // A data connection is owned by the engineering application. It can only
    // reference a stable point identity and the exact instance/member identity.
    // Name-based lookups, quality guesses and fake Runtime readiness are banned.
    QJsonObject data;
    if (!dr::sessionSlot(document, QStringLiteral("data"), &data)) {
        errors.append(issue(QStringLiteral("error"),
            QStringLiteral("MEMBER_CONNECTION_DATA_SLOT_INVALID"),
            QStringLiteral("对象测量连接工程数据无法解析。")));
    } else {
        const auto rawConnections = data.value(QStringLiteral("objectMemberConnections"));
        if (!rawConnections.isUndefined() && !rawConnections.isArray()) {
            errors.append(issue(QStringLiteral("error"),
                QStringLiteral("MEMBER_CONNECTION_STRUCTURE_INVALID"),
                QStringLiteral("对象测量连接集合结构非法。")));
        } else if (rawConnections.isArray() && !rawConnections.toArray().isEmpty()) {
            QSet<QString> connectionIds;
            QSet<QString> uniqueTargets;
            QSet<QString> endpointKeys;
            for (const auto &v : rawConnections.toArray()) {
                if (!v.isObject()) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("MEMBER_CONNECTION_REFERENCE_INVALID"),
                        QStringLiteral("存在非法测量连接记录。")));
                    continue;
                }
                const auto connection = v.toObject();
                const QString id = connection.value(QStringLiteral("id")).toString();
                const QString appId = connection.value(QStringLiteral("applicationInstanceId")).toString();
                const QString assignmentId = connection.value(QStringLiteral("roleAssignmentId")).toString();
                const auto source = connection.value(QStringLiteral("source")).toObject();
                const auto target = connection.value(QStringLiteral("target")).toObject();
                const QString pointId = source.value(QStringLiteral("pointId")).toString();
                const QString objectId = target.value(QStringLiteral("objectInstanceId")).toString();
                const QString memberId = target.value(QStringLiteral("memberId")).toString();
                const QString key = appId + QStringLiteral("/") + objectId +
                                    QStringLiteral("/") + memberId;
                bool valid = ad::isUuid(QJsonValue(id)) &&
                    ad::isUuid(QJsonValue(assignmentId)) &&
                    ad::isUuid(QJsonValue(appId)) &&
                    ad::isUuid(QJsonValue(pointId)) &&
                    ad::isUuid(QJsonValue(objectId)) &&
                    ad::isUuid(QJsonValue(memberId)) &&
                    source.value(QStringLiteral("kind")).toString() == QStringLiteral("projectPoint") &&
                    connection.value(QStringLiteral("direction")).toString() == QStringLiteral("Read") &&
                    connection.value(QStringLiteral("formation")).toString() == QStringLiteral("Direct") &&
                    connection.value(QStringLiteral("resolution")).toString() == QStringLiteral("Unresolved") &&
                    !connectionIds.contains(id) && !uniqueTargets.contains(key);
                connectionIds.insert(id);
                uniqueTargets.insert(key);
                bool pointExists = false;
                for (const QVariant &pv : tags) {
                    if (pv.toMap().value(QStringLiteral("id")).toString() == pointId) {
                        pointExists = true;
                        break;
                    }
                }
                valid = valid && pointExists;
                // 设计期 MQTT 采集端点校验：来源必须仍是已启用的 MQTT 数据源，
                // 点位路径合法且同一数据源下不被两条连接复用。点位名与采集路径独立，
                // 配置有效不等于已连接（resolution 仍须 Unresolved）。
                const QString sourceId = source.value(QStringLiteral("dataSourceId")).toString();
                const QString tagPath = source.value(QStringLiteral("tagPath")).toString();
                if (!sourceId.isEmpty() || !tagPath.isEmpty()) {
                    bool endpointValid = !sourceId.isEmpty() && !tagPath.isEmpty()
                        && !tagPath.contains(QLatin1Char('/'))
                        && !tagPath.contains(QLatin1Char('#'))
                        && !tagPath.contains(QLatin1Char('+'))
                        && !tagPath.contains(QLatin1Char(' '))
                        && source.value(QStringLiteral("protocol")).toString()
                               == QLatin1String("mqtt");
                    bool sourceFound = false;
                    for (const QVariant &sv : validationSources) {
                        const QVariantMap s = sv.toMap();
                        if (s.value(QStringLiteral("id")).toString() != sourceId) continue;
                        sourceFound = true;
                        endpointValid = endpointValid
                            && s.value(QStringLiteral("type")).toString() == QLatin1String("mqtt")
                            && s.value(QStringLiteral("enabled")).toBool()
                            && !s.value(QStringLiteral("config")).toMap()
                                    .value(QStringLiteral("host")).toString().trimmed().isEmpty();
                        break;
                    }
                    endpointValid = endpointValid && sourceFound;
                    const QString endpointKey = sourceId + QLatin1Char('/') + tagPath;
                    if (endpointValid && endpointKeys.contains(endpointKey)) endpointValid = false;
                    endpointKeys.insert(endpointKey);
                    if (!endpointValid) {
                        errors.append(issue(QStringLiteral("error"),
                            QStringLiteral("MEMBER_ENDPOINT_SOURCE_INVALID"),
                            QStringLiteral("成员采集端点的数据源、点位路径无效或被复用。"),
                            {}, objectId, {}, QStringLiteral("connection"), id, objectId));
                        valid = false;
                    }
                }
                if (validDefinitions && validObjects && validApps) {
                    const auto obj = ad::findInstance(
                        objects.value(QStringLiteral("instances")).toArray(), objectId);
                    const auto app = ad::findInstance(
                        applications.value(QStringLiteral("applicationInstances")).toArray(), appId);
                    const auto appDef = ad::findExactDefinition(
                        definitions.value(QStringLiteral("applicationDefinitions")).toArray(),
                        app.value(QStringLiteral("definitionRef")).toObject());
                    valid = valid && !obj.isEmpty() && !app.isEmpty() && !appDef.isEmpty()
                        && target.value(QStringLiteral("typeVersion")) ==
                            obj.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("version"));
                    bool assigned = false;
                    if (valid) {
                        for (const auto &av : app.value(QStringLiteral("roleAssignments")).toArray()) {
                            const auto assignment = av.toObject();
                            if (assignment.value(QStringLiteral("id")).toString() == assignmentId
                                && assignment.value(QStringLiteral("objectInstanceId")).toString() == objectId) {
                                for (const auto &rv : appDef.value(QStringLiteral("roles")).toArray()) {
                                    if (rv.toObject().value(QStringLiteral("id")) ==
                                            assignment.value(QStringLiteral("roleId")) &&
                                        rv.toObject().value(QStringLiteral("typeRef")).toObject() ==
                                            obj.value(QStringLiteral("typeRef")).toObject())
                                        assigned = true;
                                }
                            }
                        }
                    }
                    valid = valid && assigned;
                    bool validMember = false;
                    if (valid) {
                        for (const auto &tv : definitions.value(QStringLiteral("objectTypes")).toArray()) {
                            const auto type = tv.toObject();
                            if (type.value(QStringLiteral("id")) !=
                                    obj.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("id")) ||
                                type.value(QStringLiteral("version")) !=
                                    obj.value(QStringLiteral("typeRef")).toObject().value(QStringLiteral("version")))
                                continue;
                            huayan::domain::engineering::ObjectTypeDefinition parsed;
                            if (!dr::parseObjectType(type, &parsed)) continue;
                            for (const auto &member : parsed.members) {
                                if (member.id.value == memberId.toStdString() &&
                                    member.category == huayan::domain::engineering::ObjectMemberCategory::Measurement)
                                    validMember = true;
                            }
                        }
                    }
                    valid = valid && validMember;
                } else {
                    valid = false;
                }
                if (!valid) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("MEMBER_CONNECTION_REFERENCE_INVALID"),
                        QStringLiteral("测量连接的工程应用、对象成员或独立点位引用无效。"),
                        {}, objectId));
                } else {
                    warnings.append(issue(QStringLiteral("warning"),
                        QStringLiteral("MEMBER_CONNECTION_UNRESOLVED"),
                        QStringLiteral("测量点位已关联对象成员，但尚未建立真实采集、时间与质量传播，运行时不得显示现场值。"),
                        {}, objectId, {}, QStringLiteral("connection"), id, objectId));
                    if (sourceId.isEmpty() && tagPath.isEmpty()) {
                        warnings.append(issue(QStringLiteral("warning"),
                            QStringLiteral("MEMBER_SOURCE_UNCONFIGURED"),
                            QStringLiteral("成员采集来源未配置；保留工程点位及画面引用，可定位后重新配置。"),
                            {}, objectId, {}, QStringLiteral("connection"), id, objectId));
                    }
                }
            }
        }
    }

    QStringList pageIds;
    int itemCount = 0;
    int unboundItems = 0;
    for (const QVariant &p : pages) {
        const QVariantMap page = p.toMap();
        const QString pageId = page.value(QStringLiteral("id")).toString();
        // 用户语言：问题文本使用画面显示名，定位仍绑定稳定 pageId。
        const QString pageTitle = page.value(QStringLiteral("title")).toString().trimmed();
        const QString pageShown = pageTitle.isEmpty()
            ? QStringLiteral("未命名画面") : pageTitle;
        if (pageId.isEmpty()) {
            errors.append(issue(QStringLiteral("error"), QStringLiteral("EMPTY_PAGE_ID"),
                                QStringLiteral("存在没有标识的画面页：无法建立稳定的页面身份。")));
        } else if (pageIds.contains(pageId)) {
            errors.append(issue(QStringLiteral("error"), QStringLiteral("DUPLICATE_PAGE_ID"),
                                QStringLiteral("画面页「%1」的标识重复，无法区分。").arg(pageShown),
                                pageId));
        } else {
            pageIds.append(pageId);
        }

        const bool hasWidth = page.contains(QStringLiteral("width"));
        const bool hasHeight = page.contains(QStringLiteral("height"));
        const int pw = page.value(QStringLiteral("width")).toInt();
        const int ph = page.value(QStringLiteral("height")).toInt();
        if ((hasWidth && pw <= 0) || (hasHeight && ph <= 0)) {
            errors.append(issue(QStringLiteral("error"), QStringLiteral("INVALID_PAGE_SIZE"),
                                QStringLiteral("画面页「%1」的尺寸设置无效。").arg(pageShown),
                                pageId));
        }

        const QVariantList items = page.value(QStringLiteral("items")).toList();
        if (items.isEmpty()) {
            warnings.append(issue(QStringLiteral("warning"), QStringLiteral("EMPTY_PAGE"),
                                  QStringLiteral("画面页「%1」还没有内容。").arg(pageShown),
                                  pageId));
        }
        QStringList itemIds;
        for (const QVariant &iv : items) {
            const QVariantMap item = iv.toMap();
            const QString itemId = item.value(QStringLiteral("id")).toString();
            ++itemCount;
            // 用户语言：问题文本使用图元显示名，定位仍绑定稳定 id。
            // 真实工程图元常用 properties.title 承载显示名（canvas 检查器也据此呈现），
            // label 可能不存在；回退到 title 避免所有校验文案退化成「未命名图元」。
            QString itemLabel = item.value(QStringLiteral("label")).toString().trimmed();
            if (itemLabel.isEmpty())
                itemLabel = item.value(QStringLiteral("properties")).toMap()
                    .value(QStringLiteral("title")).toString().trimmed();
            const QString itemShown = itemLabel.isEmpty()
                ? QStringLiteral("未命名图元") : itemLabel;
            if (itemId.isEmpty()) {
                errors.append(issue(QStringLiteral("error"), QStringLiteral("EMPTY_ITEM_ID"),
                                    QStringLiteral("画面页「%1」中存在缺少标识的图元。").arg(pageShown),
                                    pageId));
            } else if (itemIds.contains(itemId)) {
                errors.append(issue(QStringLiteral("error"), QStringLiteral("DUPLICATE_ITEM_ID"),
                                    QStringLiteral("图元「%1」的标识重复，无法区分。").arg(itemShown),
                                    pageId, itemId));
            } else {
                itemIds.append(itemId);
            }

            const int x = item.value(QStringLiteral("x")).toInt();
            const int y = item.value(QStringLiteral("y")).toInt();
            const int w = item.value(QStringLiteral("width")).toInt();
            const int h = item.value(QStringLiteral("height")).toInt();
            const bool out = (x < 0 || y < 0) || (pw > 0 && (x + w > pw))
                             || (ph > 0 && (y + h > ph));
            if (out) {
                errors.append(issue(QStringLiteral("error"), QStringLiteral("ITEM_OUT_OF_BOUNDS"),
                                    QStringLiteral("图元「%1」超出画面边界。").arg(itemShown),
                                    pageId, itemId));
            }

            // Design-time member references never provide a Runtime sample.
            // A stale connection must be shown as a broken engineering link,
            // rather than silently rendering an old sourceRef/fallback value.
            const QVariant memberRefs = item.value(QStringLiteral("memberPresentationRefs"));
            // 成员引用目标集合提升到外层：下面要与普通绑定的 targetProperty 比对，
            // 检出「同一目标属性同时有成员引用来源与普通点位绑定来源」的跨表示冲突。
            QSet<QString> referencedProperties;
            if (memberRefs.isValid() && !memberRefs.canConvert<QVariantList>()) {
                errors.append(issue(QStringLiteral("error"),
                    QStringLiteral("PRESENTATION_MEMBER_REFERENCE_INVALID"),
                    QStringLiteral("图元的工业对象成员引用结构非法。"), pageId, itemId));
            } else {
                // 成员引用的目标属性必须属于该图元真实资产的「可绑定」schema，
                // 与写入命令 attachEditingMemberToWidgetDraft 使用同一事实源。
                // 存量/导入工程不会被写入路径校验，必须在全局校验中补齐诊断，
                // 否则非法 targetProperty 会以「已关联但永不生效」的状态留在工程里。
                const QString widgetType = item.value(QStringLiteral("type")).toString();
                const QVariantMap memberRefSchema = componentSchemaFor(widgetType);
                QSet<QString> schemaBindableProperties;
                for (const QVariant &spv : memberRefSchema.value(QStringLiteral("properties")).toList()) {
                    const QVariantMap sp = spv.toMap();
                    if (sp.value(QStringLiteral("kind")).toString() == QLatin1String("editable"))
                        continue;
                    const QString spId = sp.value(QStringLiteral("id")).toString();
                    if (!spId.isEmpty()) schemaBindableProperties.insert(spId);
                }
                for (const QVariant &refValue : memberRefs.toList()) {
                    const QVariantMap ref = refValue.toMap();
                    const QString property = ref.value(QStringLiteral("targetProperty")).toString();
                    const QString connectionId = ref.value(QStringLiteral("connectionId")).toString();
                    const QString objectId = ref.value(QStringLiteral("objectInstanceId")).toString();
                    const QString memberId = ref.value(QStringLiteral("memberId")).toString();
                    bool valid = !property.isEmpty() &&
                        ad::isUuid(QJsonValue(ref.value(QStringLiteral("id")).toString())) &&
                        ad::isUuid(QJsonValue(connectionId)) &&
                        ad::isUuid(QJsonValue(objectId)) &&
                        ad::isUuid(QJsonValue(memberId)) &&
                        !referencedProperties.contains(property) &&
                        ref.value(QStringLiteral("status")).toString() == QStringLiteral("draft");
                    referencedProperties.insert(property);
                    int matches = 0;
                    for (const auto &cv : data.value(QStringLiteral("objectMemberConnections")).toArray()) {
                        const auto connection = cv.toObject();
                        if (connection.value(QStringLiteral("id")).toString() != connectionId)
                            continue;
                        ++matches;
                        const auto target = connection.value(QStringLiteral("target")).toObject();
                        if (target.value(QStringLiteral("objectInstanceId")).toString() != objectId ||
                            target.value(QStringLiteral("memberId")).toString() != memberId)
                            valid = false;
                    }
                    valid = valid && matches == 1;
                    if (!valid) {
                        errors.append(issue(QStringLiteral("error"),
                            QStringLiteral("PRESENTATION_MEMBER_REFERENCE_INVALID"),
                            QStringLiteral("图元成员引用已失效或重复，请重新关联具体工程对象测量成员。"),
                            pageId, itemId));
                    } else {
                        // 结构合法≠语义合法：目标属性必须属于真实资产的可绑定 schema。
                        // 与写入命令同一事实源，覆盖存量/导入工程的非法 targetProperty。
                        if (!schemaBindableProperties.isEmpty() &&
                            !schemaBindableProperties.contains(property)) {
                            errors.append(issue(QStringLiteral("error"),
                                QStringLiteral("PRESENTATION_MEMBER_PROPERTY_NOT_BINDABLE"),
                                QStringLiteral("图元「%1」的成员引用指向不可绑定属性「%2」，请改用该组件真实支持的属性。")
                                    .arg(itemShown, property),
                                pageId, itemId, property));
                        }
                        warnings.append(issue(QStringLiteral("warning"),
                            QStringLiteral("PRESENTATION_MEMBER_DRAFT_UNRESOLVED"),
                            QStringLiteral("图元已关联工业对象测量成员，但尚未获得有效现场数据；显示仍属于设计态。"),
                            pageId, itemId));
                    }
                }
            }

            const QVariantList bindingModels = item.value(QStringLiteral("bindingModels")).toList();
            // #1177 validation 真实分级：bindingModels / bindings 两种持久化形状
            // 都必须指向工程内存在的点位，否则该图元在 Runtime 永远取不到值。
            // 用同一只读规范化投影消费三种合法形状；不支持的 value 类型 fail-closed。
            QVariantList normalizedBindings;
            const bool bindingsShapeOk = normalizeBindingsForValidation(
                item.value(QStringLiteral("bindings")), normalizedBindings);
            if (!bindingsShapeOk) {
                errors.append(issue(QStringLiteral("error"),
                    QStringLiteral("BINDING_UNSUPPORTED_SHAPE"),
                    QStringLiteral("图元「%1」的兼容绑定含不支持的形状，无法安全校验，工程未修改。")
                        .arg(itemShown),
                    pageId, itemId));
            }
            // 合法 legacy map 绑定也是真实绑定，不得因 bindingModels 为空误报 UNBOUND。
            if (bindingModels.isEmpty() && normalizedBindings.isEmpty())
                ++unboundItems;
            QVariantList allBindings = bindingModels;
            allBindings.append(normalizedBindings);
            QSet<QString> reportedCrossSourceTargets;
            for (const QVariant &bv : allBindings) {
                const QVariantMap bm = bv.toMap();
                const QString bindTarget = bm.value(QStringLiteral("targetProperty")).toString().trimmed();
                // 跨表示同目标冲突：同一 targetProperty 既有成员引用来源又有普通绑定来源，
                // 两个来源不自动合并也不静默裁决；阻断并要求用户显式选择其一（#2917 实证）。
                if (!bindTarget.isEmpty() && referencedProperties.contains(bindTarget)
                    && !reportedCrossSourceTargets.contains(bindTarget)) {
                    reportedCrossSourceTargets.insert(bindTarget);
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT"),
                        QStringLiteral("图元「%1」的属性「%2」同时存在对象成员引用与普通点位绑定两个来源，"
                                       "请显式选择保留其一后重新校验。")
                            .arg(itemShown, bindTarget),
                        pageId, itemId, bindTarget));
                }
                const QString srcRef = bm.value(QStringLiteral("sourceRef")).toString().trimmed();
                const QString srcTag = bm.value(QStringLiteral("tag")).toString().trimmed();
                const QString src = !srcRef.isEmpty() ? srcRef : srcTag;
                if (src.isEmpty()) continue;
                if (!tagNames.contains(src)) {
                    errors.append(issue(QStringLiteral("error"),
                                        QStringLiteral("BINDING_SOURCE_NOT_FOUND"),
                                        QStringLiteral("图元「%1」的绑定引用了不存在的点位：%2")
                                            .arg(itemShown, src),
                                        pageId, itemId, src));
                } else if (!dataSources.isEmpty() && !suppliedTagNames.contains(src)) {
                    warnings.append(issue(QStringLiteral("warning"),
                                          QStringLiteral("BINDING_TAG_NO_SOURCE"),
                                          QStringLiteral("图元 %1 绑定的点位 %2 当前没有数据源供值，"
                                                         "运行时将无法取到真实数据")
                                              .arg(itemId, src),
                                          pageId, itemId, src));
                }
            }
            // 工艺连接：目标图元必须仍存在于工程中，否则连接悬空（Runtime 无拓扑）。
            for (const QVariant &cv : item.value(QStringLiteral("connections")).toList()) {
                const QVariantMap conn = cv.toMap();
                const QString toId = conn.value(QStringLiteral("toId")).toString();
                if (!toId.isEmpty() && !allItemIds.contains(toId)) {
                    errors.append(issue(QStringLiteral("error"),
                        QStringLiteral("CONNECTION_TARGET_MISSING"),
                        QStringLiteral("图元「%1」的一条工艺连接指向已不存在的图元，请删除或重连。")
                            .arg(itemShown),
                        pageId, itemId, toId));
                }
            }
        }
    }

    const QString entryPageId = project.value(QStringLiteral("entryPageId")).toString();
    if (!entryPageId.isEmpty() && !pageIds.contains(entryPageId)) {
        errors.append(issue(QStringLiteral("error"), QStringLiteral("ENTRY_PAGE_MISSING"),
                            QStringLiteral("工程指定的默认入口画面已不存在，请在画面列表重新指定入口画面。"),
                            entryPageId));
    }

    if (unboundItems > 0) {
        warnings.append(issue(QStringLiteral("warning"), QStringLiteral("UNBOUND_ITEMS"),
                              QString::number(unboundItems)
                                  + QStringLiteral(" 个图元尚未绑定点位（设计态可继续编辑）。")));
    }
    infos.append(issue(QStringLiteral("info"), QStringLiteral("SUMMARY"),
                       QStringLiteral("已校验 ") + QString::number(pages.size())
                           + QStringLiteral(" 个画面页、") + QString::number(itemCount)
                           + QStringLiteral(" 个图元、") + QString::number(tags.size())
                           + QStringLiteral(" 个点位定义；阻断 ") + QString::number(errors.size())
                           + QStringLiteral(" 项、警告 ") + QString::number(warnings.size())
                           + QStringLiteral(" 项。")));

    QVariantMap counts;
    counts.insert(QStringLiteral("pages"), int(pages.size()));
    counts.insert(QStringLiteral("items"), itemCount);
    counts.insert(QStringLiteral("tags"), int(tags.size()));

    QVariantMap result;
    result.insert(QStringLiteral("ok"), errors.isEmpty());
    result.insert(QStringLiteral("errors"), errors);
    result.insert(QStringLiteral("warnings"), warnings);
    result.insert(QStringLiteral("infos"), infos);
    result.insert(QStringLiteral("counts"), counts);
    setLastError(QString());
    return result;
}

QVariantMap ProjectDocumentController::generateSnapshot(const QString &projectId)
{
    try {
        ensureService();
        auto snap = m_repository->generateSnapshot(toStd(projectId));
        QVariantMap result;
        result["snapshotId"]  = fromStd(snap.snapshotId);
        result["projectId"]   = fromStd(snap.projectId);
        result["revision"]    = static_cast<int>(snap.revision);
        result["createdAt"]   = static_cast<qlonglong>(snap.createdAt);
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::archiveProject(const QString &projectId)
{
    try {
        ensureService();
        m_repository->archiveProject(toStd(projectId));
        QVariantMap result;
        result["projectId"] = projectId;
        result["archived"]  = true;
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

// ───────────────────────────────────────────────────────────
//  #1222：canonical 持久化 seam（消费 #2684 三态 stable API）
// ───────────────────────────────────────────────────────────

QVariantMap ProjectDocumentController::saveProjectModelCanonical(
    const QString &projectId, const QVariantMap &model,
    int baseRevision, const QString &changedBy, const QString &changeSummary)
{
    // 本方法不做 blanket catch：OutcomeUnknown 必须以 recovery-required 浮出。
    ensureService();

    // #1222 F1（P0）：必须把 QML 传入的 model 真正映射为 canonical ProjectModel。
    // Round-1 传 `ProjectModel{}` 会把空 content 持久化，静默丢失用户编辑。
    //
    // #1222 R6：**不**再把「模型非空」当作合法性/防丢失代理——空工程是合法项目。
    // 防丢失由 F1 的「真实映射」+ 契约校验（identity/revision）保证，而非拒绝空值。
    const ::huayan::domain::engineering::ProjectModel canonicalModel =
        toCanonicalModel(model);

    int64_t newRevision = 0;
    ProjectWriteOutcome outcome = ProjectWriteOutcome::PreCommitFailure;
    try {
        outcome = m_repository->saveProjectModelStable(
            toStd(projectId),
            canonicalModel,
            static_cast<int64_t>(baseRevision),
            toStd(changedBy), toStd(changeSummary),
            newRevision);
    } catch (const huayan::application::engineering::ProjectRecoveryRequiredError &e) {
        // legacy façade 抛出的 typed recovery error：保留三态语义，不得压平。
        setLastError(QStringLiteral("PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED"));
        setPersistenceState(PersistenceState::RecoveryRequired, fromStd(e.what()));
        return {};
    } catch (const std::exception &e) {
        // 版本冲突等确定性失败：可安全重试。
        setLastError(fromStd(e.what()));
        setPersistenceState(PersistenceState::IoOrPrecommitFailure, fromStd(e.what()));
        return {};
    }

    if (isCommitOutcomeUnknown(outcome)) {
        setLastError(QStringLiteral("PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED"));
        setPersistenceState(
            PersistenceState::RecoveryRequired,
            QStringLiteral("saveProjectModelStable reported OutcomeUnknownRecoveryRequired"));
        return {};
    }
    if (isCommitUncommitted(outcome)) {
        setLastError(QStringLiteral("PROJECT_COMMIT_PRECOMMIT_FAILURE"));
        setPersistenceState(
            PersistenceState::IoOrPrecommitFailure,
            QStringLiteral("saveProjectModelStable reported PreCommitFailure"));
        return {};
    }

    QVariantMap result;
    result["revision"] = static_cast<int>(newRevision);
    result["persistenceState"] = persistenceStateToken(PersistenceState::CanonicalOpened);
    setLastError(QString());
    setPersistenceState(PersistenceState::CanonicalOpened);
    return result;
}

QVariantMap ProjectDocumentController::openProjectCanonical(
    const QString &filePath)
{
    QFile sourceFile(filePath);
    if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setLastError(QStringLiteral("cannot open project file"));
        setPersistenceState(PersistenceState::IoOrPrecommitFailure);
        return {};
    }
    const std::string sourceJson = sourceFile.readAll().toStdString();
    sourceFile.close();

    // ── 1) 确定性输入分类（不靠异常试错）────────────────────────────────
    //     #1222 Round-3 P0-5 + Convergence F1：canonical failure 的 fail-closed
    //     语义与 `loadProject()` **共享同一分类**：带 canonical marker 的截断/损坏
    //     JSON、缺 envelope、类型错误 ⇒ `invalid-or-corrupt-project`；未来/不支持
    //     schemaVersion ⇒ `unsupported-version`；两者都绝不回落 legacy。
    QString canonicalVersion;
    const CanonicalInputClass inputClass =
        classifyCanonicalInput(sourceJson, &canonicalVersion);

    // canonical seam 读取（唯一 reader + 唯一 model 解码）。
    // #1222 R6：canonical 有效性由 contract 判定，空工程合法，不看模型非空。
    const auto canonical = ::huayan::infrastructure::engineering::ProjectRepository::
        readDocumentFromPath(toFsPath(filePath));
    if (canonical.has_value()) {
        setLastError(QString());
        setPersistenceState(PersistenceState::CanonicalOpened);
        QVariantMap result = canonicalDocumentToQt(*canonical);
        loadUserComponentTypesFromCanonical(canonical->content.definitions);
        result["persistenceState"] =
            persistenceStateToken(PersistenceState::CanonicalOpened);
        // second-open-no-migration：已是 canonical 的文件再次打开不得再次迁移。
        result["migrated"] = false;
        emit projectLoaded(fromStd(canonical->metadata.id.value));
        return result;
    }

    // ── 1b) canonical failure ⇒ canonical 错误态 fail-closed（确定性分类）──
    if (inputClass == CanonicalInputClass::UnsupportedVersion) {
        setLastError(QStringLiteral("PROJECT_CANONICAL_UNSUPPORTED_VERSION"));
        setPersistenceState(
            PersistenceState::UnsupportedVersion,
            QStringLiteral("canonical schemaVersion %1 is not supported by this "
                           "Designer; refusing legacy reinterpretation")
                .arg(canonicalVersion));
        return {};
    }
    if (inputClass == CanonicalInputClass::InvalidOrCorrupt) {
        setLastError(QStringLiteral("PROJECT_CANONICAL_INVALID"));
        setPersistenceState(
            PersistenceState::InvalidOrCorruptProject,
            QStringLiteral("canonical input failed canonical validation; "
                           "refusing legacy reinterpretation"));
        return {};
    }

    // ── 2) legacy 输入（HR-06 R5）：**先呈现状态，不自动迁移** ──────────
    //    ordinary open 只报告 `legacy-migration-required`，等待用户显式
    //    「转换并打开」；转换动作由 `confirmLegacyMigration()` 单独执行。
    //    此处不做任何写盘/转换/提交。
    //    Convergence F1：进入迁移态前必须**确认确实是 legacy 形状**——否则
    //    无法识别的输入按 canonical 错误态 fail-closed（不得伪装成迁移待办）。
    if (!looksLikeLegacyProject(sourceJson)) {
        setLastError(QStringLiteral("PROJECT_UNRECOGNIZED_INPUT"));
        setPersistenceState(
            PersistenceState::InvalidOrCorruptProject,
            QStringLiteral("input is neither canonical nor supported legacy"));
        return {};
    }
    setLastError(QString());
    setPersistenceState(PersistenceState::LegacyMigrationRequired);
    QVariantMap pending;
    pending["persistenceState"] =
        persistenceStateToken(PersistenceState::LegacyMigrationRequired);
    pending["migrated"] = false;
    pending["migrationPending"] = true;
    pending["legacyPath"] = filePath;
    pending["migrationSourceKind"] = (looksLikeHistoricalQtWrapper(sourceJson)
                                          ? QStringLiteral("historical-qt-wrapper")
                                          : QStringLiteral("bare-legacy-project"));
    // 不返回工程内容：迁移未确认前不得进入可编辑态。
    return pending;
}

// ───────────────────────────────────────────────────────────────────
//  #1222 R5：显式迁移确认（「转换并打开」）
//
//  仅在用户确认后调用：确定性分类 → 显式 IdentityMap → #960 调用一次 →
//  经唯一 seam 原子提交 → reopen/verify → 才允许进入可编辑态。
//  失败按 HR-06 映射到稳定状态，绝不静默成功。
// ───────────────────────────────────────────────────────────────────
QVariantMap ProjectDocumentController::confirmLegacyMigration(
    const QString &filePath, const QString &migratedBy)
{
    using huayan::infrastructure::engineering::LegacyConversionRequest;
    using huayan::infrastructure::engineering::LegacyConversionResult;
    using huayan::infrastructure::engineering::LegacyConversionStatus;
    using huayan::infrastructure::engineering::LegacyProjectConverter;
    using huayan::infrastructure::engineering::LegacySourceShape;

    QFile sourceFile(filePath);
    if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setLastError(QStringLiteral("cannot open project file"));
        setPersistenceState(PersistenceState::IoOrPrecommitFailure);
        return {};
    }
    const std::string sourceJson = sourceFile.readAll().toStdString();
    sourceFile.close();

    LegacyConversionRequest request;

    // 2a) 确定性形状分类（不猜、不试错）。
    request.shape = classifyLegacyShape(sourceJson);
    request.committedAt =
        QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString();
    request.committedBy = toStd(migratedBy);

    // 2b) 显式 IdentityMap：从 legacy 源中提取既有 page/project 身份构造映射
    //     （只复用既有 id，**不发明** id 规则）。无法构造时留空，
    //     由 converter fail-closed 到 identity-mapping-required。
    request.identityMap = buildExplicitIdentityMap(sourceJson, request.shape);

    const std::string legacyJson = sourceJson;

    // 2c) 调用 #960 converter **一次**。
    const LegacyConversionResult conversion =
        LegacyProjectConverter::convert(legacyJson, request);

    if (conversion.status == LegacyConversionStatus::Converted) {
        // 2d) 原子提交：经 ProjectRepository **唯一** path-targeted seam 写入
        //     同一 canonical 目标（同目录 canonical 文件），三态完整保留。
        const QString canonicalTarget =
            filePath + QStringLiteral(".canonical.json");

        const auto outcome =
            ::huayan::infrastructure::engineering::ProjectRepository::
                commitDocumentToPath(
                    conversion.document,
                    toFsPath(canonicalTarget));

        if (outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired) {
            setLastError(QStringLiteral("PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED"));
            setPersistenceState(PersistenceState::RecoveryRequired);
            return {};
        }
        if (outcome == ProjectWriteOutcome::PreCommitFailure) {
            setLastError(QStringLiteral("PROJECT_COMMIT_PRECOMMIT_FAILURE"));
            setPersistenceState(PersistenceState::IoOrPrecommitFailure);
            return {};
        }

        // 2e) reopen/verify：经同一 seam 重新读取并校验，验证通过才允许进入可编辑态。
        const auto verified = ::huayan::infrastructure::engineering::ProjectRepository::
            readDocumentFromPath(toFsPath(canonicalTarget));
        if (verified.has_value()) {
            loadUserComponentTypesFromCanonical(verified->content.definitions);
        }
        if (!verified.has_value()
            || verified->metadata.id.value != conversion.document.metadata.id.value) {
            // 提交已完成但无法验证：不得进入可编辑态，交由恢复流程。
            setLastError(QStringLiteral("PROJECT_MIGRATION_VERIFY_FAILED"));
            setPersistenceState(
                PersistenceState::RecoveryRequired,
                QStringLiteral("migrated canonical target could not be reopened/verified"));
            return {};
        }

        // #1222 Round-3 finding 3：转换 + 原子提交 + reopen/verify 成功后必须
        // **进入 canonical 可编辑态**（canonical-opened），并经**同一 canonical
        // 投影**返回已验证文档——不得再报 legacy-migration-required（那会让
        // 调用方以为仍在等待转换）。
        setLastError(QString());
        setPersistenceState(PersistenceState::CanonicalOpened);
        QVariantMap result = canonicalDocumentToQt(*verified);
        result["canonicalPath"] = canonicalTarget;
        result["identityMapApplied"] =
            static_cast<int>(conversion.appliedIdentityMap.size());
        result["migrated"] = true;
        result["migrationPending"] = false;
        result["persistenceState"] =
            persistenceStateToken(PersistenceState::CanonicalOpened);
        return result;
    }

    // 确定性失败：按 #960 诊断 reason 映射到 HR-06 状态，并保留稳定的
    // `path + reason + sourceIdentity + detail`（Primary UX 只消费状态 token）。
    PersistenceState failureState = PersistenceState::InvalidOrCorruptProject;
    QString failureDetail;
    QString sourceIdentity;
    for (const auto &d : conversion.diagnostics) {
        if (failureDetail.isEmpty()) {
            failureDetail = fromStd(d.path + ": " + d.reason + " | " + d.detail);
            sourceIdentity = fromStd(d.sourceIdentity);
        }
        const bool identityRelated =
            d.reason.find("identity") != std::string::npos;
        if (identityRelated && d.reason.find("conflict") != std::string::npos) {
            // duplicate / target / page mapping collision
            failureState = PersistenceState::IdentityMappingConflict;
        } else if (identityRelated
                   && d.reason.find("remap-required") != std::string::npos) {
            // #960 `identity-remap-required` ⇒ HR-06 identity-mapping-required
            failureState = PersistenceState::IdentityMappingRequired;
        } else if (identityRelated
                   && d.reason.find("required") != std::string::npos) {
            failureState = PersistenceState::IdentityMappingRequired;
        } else if (d.reason.find("deployment") != std::string::npos) {
            failureState = PersistenceState::DeploymentMigrationRequired;
        } else if (d.reason.find("unsupported") != std::string::npos
                   || d.reason.find("future") != std::string::npos) {
            failureState = PersistenceState::UnsupportedVersion;
        } else if (d.reason.find("missing-migration-commit-facts") != std::string::npos) {
            failureState = PersistenceState::IdentityMappingRequired;
        }
    }
    setLastError(QStringLiteral("LEGACY_MIGRATION_REJECTED"));
    setPersistenceState(failureState, failureDetail);
    if (!sourceIdentity.isEmpty()) {
        // 技术细节层保留来源身份，不向 Primary UX 暴露内部 token。
        m_lastErrorDetail += QStringLiteral(" | sourceIdentity=") + sourceIdentity;
    }
    return {};
}

// ───────────────────────────────────────────────────────────
//  资产目录桥接
// ───────────────────────────────────────────────────────────

QVariantList ProjectDocumentController::listAssets()
{
    try {
        ensureService();
        if (!m_assetRepository) {
            // 会话装配不完整（例如注入了 repository 但资产仓库未初始化，#2717）：
            // fail closed 并显式报错，**绝不**空指针解引用导致进程崩溃。
            setLastError(QStringLiteral(
                "asset repository is not initialized for this document session"));
            return {};
        }
        auto assets = m_assetRepository->listAssets();
        QVariantList result;
        for (const auto &a : assets) {
            QVariantMap m;
            m["assetId"]      = fromStd(a.assetId);
            m["assetName"]    = fromStd(a.assetName);
            m["assetType"]    = fromStd(a.assetType);
            m["status"]       = fromStd(a.status);
            m["assetVersion"] = fromStd(a.assetVersion);
            m["createdBy"]    = fromStd(a.metadata.createdBy);
            m["createdAt"]    = static_cast<qlonglong>(a.metadata.createdAt);
            result.append(m);
        }
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::getAsset(const QString &assetId)
{
    try {
        ensureService();
        if (!m_assetRepository) {
            // 同 listAssets()：会话未装配资产仓库时 fail closed，不做空指针解引用（#2717）。
            setLastError(QStringLiteral(
                "asset repository is not initialized for this document session"));
            return {};
        }
        auto asset = m_assetRepository->getAsset(toStd(assetId));
        if (!asset) {
            setLastError(QStringLiteral("ASSET_NOT_FOUND"));
            return {};
        }
        QVariantMap result;
        result["assetId"]      = fromStd(asset->assetId);
        result["assetName"]    = fromStd(asset->assetName);
        result["assetType"]    = fromStd(asset->assetType);
        result["status"]       = fromStd(asset->status);
        result["assetVersion"] = fromStd(asset->assetVersion);
        result["createdBy"]    = fromStd(asset->metadata.createdBy);
        result["createdAt"]    = static_cast<qlonglong>(asset->metadata.createdAt);
        setLastError(QString());
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

QVariantMap ProjectDocumentController::analyzeAssetUpgradeImpact(const QString &filePath,
    const QString &projectId, const QString &revisionId, qlonglong revisionSequence,
    const QString &assetId, const QString &fromVersion, const QString &toVersion) const
{
    const auto reject = [](const char *status) { return QVariantMap{
        {"status",QString::fromLatin1(status)}, {"readOnly",true}, {"upgradePerformed",false}}; };
    if (filePath.isEmpty()) return reject("INVALID_REQUEST");
    try {
        const auto doc = huayan::infrastructure::engineering::ProjectRepository::readDocumentFromPath(
            std::filesystem::path(filePath.toStdU16String()));
        if (!doc) return reject("INVALID_DOCUMENT");
        // No bootstrap fallback: impact analysis requires actual verified package records.
        huayan::designer::assetimpact::ConflictKeys conflicts;
        const auto snapshot = resolveIndustrialAssetPackageCatalog(resolveIndustrialAssetPackageDirs(), &conflicts);
        return huayan::designer::assetimpact::analyze(*doc, snapshot, conflicts, projectId, revisionId,
            revisionSequence, assetId, fromVersion, toVersion);
    } catch (const std::exception&) { return reject("READ_FAILED"); }
}

QVariantMap ProjectDocumentController::compareAssetRecordVersions(const QString &assetId,
    const QString &fromVersion, const QString &toVersion) const
{
    QVariantMap out{{"readOnly",true},{"upgradePerformed",false},{"source",QStringLiteral("repository-record")}};
    if (!m_assetRepository) { out.insert("status",QStringLiteral("REPOSITORY_UNAVAILABLE")); return out; }
    try {
        const auto report=m_assetRepository->inspectAssetVersions(toStd(assetId),toStd(fromVersion),toStd(toVersion));
        const auto record=[](const auto &a) { return a?QVariantMap{{"id",fromStd(a->assetId)},
            {"version",fromStd(a->assetVersion)},{"status",fromStd(a->status)},{"type",fromStd(a->assetType)}}:QVariantMap{}; };
        QVariantList risks;
        for (const auto &r:report.risks) risks.append(QVariantMap{{"severity",fromStd(r.severity)},
            {"code",fromStd(r.code)},{"identity",fromStd(r.sourceId)}});
        out.insert("status",fromStd(report.status)); out.insert("oldRecord",record(report.oldRecord));
        out.insert("proposedRecord",record(report.proposedRecord)); out.insert("payloadChanged",report.payloadChanged);
        out.insert("risks",risks); return out;
    } catch (const std::exception&) { out.insert("status",QStringLiteral("READ_FAILED")); return out; }
}

QVariantMap ProjectDocumentController::assetCatalog()
{
    try {
        const auto packageDirs = resolveIndustrialAssetPackageDirs();
        auto snapshot = resolveIndustrialAssetPackageCatalog(packageDirs);
        if (packageDirs.isEmpty()) {
            // Legacy bootstrap only when no installation package was discovered.
            // A discovered but invalid package must not silently become a different catalog.
            snapshot = huayan::application::assets::makeBuiltinDesignerAssetCatalogSnapshot();
        }

        auto toTemplate = [](const huayan::application::assets::DesignerTemplateCatalogItem &t) {
            QVariantMap m;
            m["id"]          = fromStd(t.id);
            m["key"]         = fromStd(t.key);
            m["name"]        = fromStd(t.name);
            m["version"]     = fromStd(t.version);
            m["contentSha256"] = fromStd(t.contentSha256);
            QVariantList requiredKits;
            for (const auto& id : t.requiredKits) requiredKits.append(fromStd(id));
            m["requiredKits"] = requiredKits;
            m["industry"]    = fromStd(t.industry);
            m["scenario"]    = fromStd(t.scenario);
            m["description"] = fromStd(t.description);
            m["kind"]        = fromStd(t.kind);
            m["width"]       = t.width;
            m["height"]      = t.height;
            return m;
        };
        auto toKit = [](const huayan::application::assets::DesignerKitCatalogItem &k) {
            QVariantMap m;
            m["id"]          = fromStd(k.id);
            m["name"]        = fromStd(k.name);
            m["version"]     = fromStd(k.version);
            m["industry"]    = fromStd(k.industry);
            m["scenario"]    = fromStd(k.scenario);
            m["description"] = fromStd(k.description);
            QVariantList comps;
            for (const auto &c : k.componentIds) {
                comps.append(fromStd(c));
            }
            m["componentIds"] = comps;
            // Kit 层级语义：组件钉定版本与随包标签/告警/趋势模板必须投影给 Designer，
            // 否则套件在画布上只剩平铺组件清单（HY-ARCH-MODEL-DESIGN-001 §16.4）。
            QVariantList componentVersions;
            for (const auto &v : k.componentVersions) componentVersions.append(fromStd(v));
            m["componentVersions"] = componentVersions;
            QVariantList tagTemplates;
            for (const auto &t : k.tagTemplates) {
                QVariantMap tm;
                tm["id"] = fromStd(t.id);
                tm["name"] = fromStd(t.name);
                tm["valueType"] = fromStd(t.valueType);
                tm["unit"] = fromStd(t.unit);
                tagTemplates.append(tm);
            }
            m["tagTemplates"] = tagTemplates;
            QVariantList alarmRules;
            for (const auto &a : k.alarmRules) alarmRules.append(fromStd(a));
            m["alarmRules"] = alarmRules;
            QVariantList trendConfigs;
            for (const auto &t : k.trendConfigs) trendConfigs.append(fromStd(t));
            m["trendConfigs"] = trendConfigs;
            return m;
        };
        auto toComponent = [](const huayan::application::assets::DesignerComponentCatalogItem &c) {
            QVariantMap m;
            m["id"]               = fromStd(c.id);
            m["version"]          = fromStd(c.version);
            m["type"]             = fromStd(c.type);
            m["name"]             = fromStd(c.name);
            m["category"]         = fromStd(c.category);
            m["description"]      = fromStd(c.description);
            m["designerEntryUri"] = fromStd(c.designerEntryUri);
            m["runtimeEntryUri"]  = fromStd(c.runtimeEntryUri);
            m["defaultWidth"]     = c.defaultWidth;
            m["defaultHeight"]    = c.defaultHeight;
            if (!c.verifiedDefinitionJson.empty()) {
                const auto definition = QJsonDocument::fromJson(
                    QByteArray::fromStdString(c.verifiedDefinitionJson));
                if (definition.isObject()) {
                    const auto metadata = ComponentMetadata::fromComponentJson(definition.object());
                    m["defaultProperties"] = metadata.defaultProperties;
                    m["propertySchema"] = metadata.propertySchema;
                }
            }
            QVariantList bms;
            for (const auto &bm : c.bindingModels) {
                QVariantMap b;
                b["sourceRef"]      = fromStd(bm.sourceRef);
                b["targetProperty"] = fromStd(bm.targetProperty);
                bms.append(b);
            }
            m["bindingModels"] = bms;
            if (c.bindablePropertyIds) {
                QVariantList ids;
                for (const auto& id : *c.bindablePropertyIds) ids.append(fromStd(id));
                m["bindablePropertyIds"] = ids;
            }
            return m;
        };

        QVariantMap result;
        QVariantList templates, kits, components;
        for (const auto &t : snapshot.templates) {
            templates.append(toTemplate(t));
        }
        for (const auto &k : snapshot.kits) {
            kits.append(toKit(k));
        }
        for (const auto &c : snapshot.components) {
            components.append(toComponent(c));
        }
        result["templates"]  = templates;
        result["kits"]       = kits;
        result["components"] = components;
        return result;
    } catch (const std::exception &e) {
        setLastError(QString::fromStdString(e.what()));
        return {};
    }
}

// #1177 模型驱动复用：消费 ComponentInstanceMaterializer 引擎，把"类型默认 → 实例继承 +
// 差异化覆盖"暴露给 QML。不改变 assetCatalog() 既有契约（仅加法）。类型默认与实例覆盖均来自
// 已暴露的两个来源：bindingModels 取自 assetCatalog().components，editableProperties 取自
// componentMetadataFor(type).defaultProperties；本函数只做合并，不引入第二目录。
QVariantMap ProjectDocumentController::materializeComponentInstance(
    const QVariantMap &typeEditableProperties,
    const QVariantList &typeBindingModels,
    const QVariantMap &propertyOverrides,
    const QVariantList &bindingOverrides)
{
    using huayan::application::assets::ComponentType;
    using huayan::application::assets::ComponentBindingModel;
    using huayan::application::assets::InstanceOverride;
    using huayan::application::assets::materializeInstance;
    using huayan::domain::assets::PropertyDefinition;

    ComponentType type;
    for (auto it = typeEditableProperties.begin(); it != typeEditableProperties.end(); ++it) {
        PropertyDefinition pd;
        pd.id = toStd(it.key());
        pd.defaultValue = toStd(it.value().toString());
        type.editableProperties.push_back(pd);
    }
    for (const auto &v : typeBindingModels) {
        const QVariantMap m = v.toMap();
        type.bindingModels.push_back(ComponentBindingModel{
            toStd(m.value(QStringLiteral("sourceRef")).toString()),
            toStd(m.value(QStringLiteral("targetProperty")).toString())});
    }

    InstanceOverride ov;
    for (auto it = propertyOverrides.begin(); it != propertyOverrides.end(); ++it) {
        ov.propertyOverrides[toStd(it.key())] = toStd(it.value().toString());
    }
    for (const auto &v : bindingOverrides) {
        const QVariantMap m = v.toMap();
        ov.bindingOverrides.push_back(ComponentBindingModel{
            toStd(m.value(QStringLiteral("sourceRef")).toString()),
            toStd(m.value(QStringLiteral("targetProperty")).toString())});
    }

    const auto result = materializeInstance(type, ov);

    QVariantMap out;
    QVariantMap effProps;
    for (const auto &p : result.effectiveEditableProperties) {
        effProps.insert(QString::fromStdString(p.id), QString::fromStdString(p.defaultValue));
    }
    out.insert(QStringLiteral("editableProperties"), effProps);

    QVariantList effBindings;
    for (const auto &b : result.effectiveBindings) {
        QVariantMap m;
        m.insert(QStringLiteral("sourceRef"), QString::fromStdString(b.sourceRef));
        m.insert(QStringLiteral("targetProperty"), QString::fromStdString(b.targetProperty));
        effBindings.append(m);
    }
    out.insert(QStringLiteral("bindingModels"), effBindings);
    return out;
}

// #1177 模型创作 UI：把本工程「正式拥有的本地定义」(content.definitions) 中的可复用类型
// 暴露给 QML，与 assetCatalog() 同形状，使 library 组件库可直接合并并复用实例化继承链路。
// 类型默认来自两个既暴露来源：bindingModels 由本函数随类型返回，editableProperties 默认
// 值经 defaultProperties 携带；不引入第二目录，不改 assetCatalog() 冻结契约。
QVariantMap ProjectDocumentController::userComponentCatalog() const
{
    QVariantMap out;
    out.insert(QStringLiteral("components"), m_userComponentTypes);
    return out;
}

bool ProjectDocumentController::saveUserComponentType(const QVariantMap &def)
{
    const QString id = def.value(QStringLiteral("id")).toString();
    if (id.isEmpty()) {
        setLastError(QStringLiteral("USER_COMPONENT_ID_REQUIRED"));
        return false;
    }
    // #1177 版本化模板：按 id upsert，保持内存权威；下一次 saveProject 经 content.definitions 落盘。
    // 更新既有类型且「除 version 外」的定义内容有变更时，自动升级补丁号（版本钉定/变更影响的来源）。
    QVariantMap d = def;
    for (int i = 0; i < m_userComponentTypes.size(); ++i) {
        const QVariantMap existing = m_userComponentTypes.at(i).toMap();
        if (existing.value(QStringLiteral("id")).toString() == id) {
            if (!d.contains(QStringLiteral("version")) || d.value(QStringLiteral("version")).toString().isEmpty())
                d[QStringLiteral("version")] = existing.value(QStringLiteral("version")).toString();
            QVariantMap oldContent = existing; oldContent.remove(QStringLiteral("version"));
            QVariantMap newContent = d; newContent.remove(QStringLiteral("version"));
            const bool changed = (QJsonDocument::fromVariant(oldContent).toJson(QJsonDocument::Compact)
                                 != QJsonDocument::fromVariant(newContent).toJson(QJsonDocument::Compact));
            if (changed)
                d[QStringLiteral("version")] = bumpVersionPatch(d.value(QStringLiteral("version")).toString());
            m_userComponentTypes[i] = d;
            m_userComponentTypesDirty = true;
            emit userComponentsChanged();
            setLastError(QString());
            return true;
        }
    }
    if (!d.contains(QStringLiteral("version")) || d.value(QStringLiteral("version")).toString().isEmpty())
        d[QStringLiteral("version")] = QStringLiteral("1.0.0");
    m_userComponentTypes.append(d);
    m_userComponentTypesDirty = true;
    emit userComponentsChanged();
    setLastError(QString());
    return true;
}

QString ProjectDocumentController::bumpVersionPatch(const QString &ver) const
{
    QStringList parts = ver.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    int nums[3] = { 0, 0, 0 };
    for (int i = 0; i < parts.size() && i < 3; ++i) {
        bool ok = false;
        const int n = parts.at(i).toInt(&ok);
        if (ok) nums[i] = n;
    }
    nums[2] += 1;
    return QStringLiteral("%1.%2.%3").arg(nums[0]).arg(nums[1]).arg(nums[2]);
}

bool ProjectDocumentController::removeUserComponentType(const QString &id)
{
    if (id.isEmpty()) {
        setLastError(QStringLiteral("USER_COMPONENT_ID_REQUIRED"));
        return false;
    }
    for (int i = 0; i < m_userComponentTypes.size(); ++i) {
        if (m_userComponentTypes.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
            m_userComponentTypes.removeAt(i);
            m_userComponentTypesDirty = true;
            emit userComponentsChanged();
            setLastError(QString());
            return true;
        }
    }
    setLastError(QStringLiteral("USER_COMPONENT_NOT_FOUND"));
    return false;
}

bool ProjectDocumentController::reorderUserComponentTypes(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_userComponentTypes.size() || to >= m_userComponentTypes.size()) {
        setLastError(QStringLiteral("USER_COMPONENT_INDEX_OUT_OF_RANGE"));
        return false;
    }
    if (from == to) return true;
    const QVariant moved = m_userComponentTypes.at(from);
    m_userComponentTypes.removeAt(from);
    m_userComponentTypes.insert(to, moved);
    m_userComponentTypesDirty = true;
    emit userComponentsChanged();
    setLastError(QString());
    return true;
}

int ProjectDocumentController::beginOpenTransaction()
{
    OpenTransactionSnapshot s;
    s.userComponentTypes = m_userComponentTypes;
    s.hasLoadedDefinitions = m_hasLoadedDefinitions;
    s.userComponentTypesDirty = m_userComponentTypesDirty;
    s.editingDocument = m_editingDocument;
    s.editingRevision = m_editingRevision;
    s.deletedEditingPageIds = m_deletedEditingPageIds;
    s.lastError = m_lastError;
    s.lastErrorDetail = m_lastErrorDetail;
    s.persistenceState = m_persistenceState;
    s.authorizedEditingSave = m_authorizedEditingSave;
    s.objectTypesDirty = m_objectTypesDirty;
    s.objectInstancesDirty = m_objectInstancesDirty;
    s.applicationDefinitionsDirty = m_applicationDefinitionsDirty;
    s.applicationInstancesDirty = m_applicationInstancesDirty;
    s.measurementConnectionsDirty = m_measurementConnectionsDirty;
    s.applicationDefinitionsBaseline = m_applicationDefinitionsBaseline;
    s.applicationInstancesBaseline = m_applicationInstancesBaseline;
    s.measurementConnectionsBaseline = m_measurementConnectionsBaseline;
    s.tagDefinitionsBaseline = m_tagDefinitionsBaseline;
    s.objectTypesBaseline = m_objectTypesBaseline;
    s.objectInstancesBaseline = m_objectInstancesBaseline;
    const int token = m_nextOpenTransactionToken++;
    m_openTransactions.insert(token, s);
    return token;
}

void ProjectDocumentController::commitOpenTransaction(int token)
{
    m_openTransactions.remove(token);
}

void ProjectDocumentController::rollbackOpenTransaction(int token)
{
    if (!m_openTransactions.contains(token)) return;
    const OpenTransactionSnapshot s = m_openTransactions.take(token);
    // Direct assignment only: no setLastError/setPersistenceState/saveUserComponentType.
    // Therefore no userComponentsChanged emit, no m_userComponentTypesDirty=true,
    // no lastError clearing. The caller sets its own user-facing error afterwards.
    const bool editingChanged = (m_editingDocument != s.editingDocument);
    const bool revisionChanged = (m_editingRevision != s.editingRevision);
    const bool errorChanged = (m_lastError != s.lastError)
        || (m_lastErrorDetail != s.lastErrorDetail);
    const bool persistenceChanged = (m_persistenceState != s.persistenceState);
    const bool catalogChanged = (m_userComponentTypes != s.userComponentTypes)
        || (m_hasLoadedDefinitions != s.hasLoadedDefinitions)
        || (m_userComponentTypesDirty != s.userComponentTypesDirty);
    const bool industrialChanged = (m_authorizedEditingSave != s.authorizedEditingSave)
        || (m_objectTypesDirty != s.objectTypesDirty)
        || (m_objectInstancesDirty != s.objectInstancesDirty)
        || (m_applicationDefinitionsDirty != s.applicationDefinitionsDirty)
        || (m_applicationInstancesDirty != s.applicationInstancesDirty)
        || (m_measurementConnectionsDirty != s.measurementConnectionsDirty);

    m_userComponentTypes = s.userComponentTypes;
    m_hasLoadedDefinitions = s.hasLoadedDefinitions;
    m_userComponentTypesDirty = s.userComponentTypesDirty;
    m_editingDocument = s.editingDocument;
    m_editingRevision = s.editingRevision;
    m_deletedEditingPageIds = s.deletedEditingPageIds;
    m_lastError = s.lastError;
    m_lastErrorDetail = s.lastErrorDetail;
    m_persistenceState = s.persistenceState;
    m_authorizedEditingSave = s.authorizedEditingSave;
    m_objectTypesDirty = s.objectTypesDirty;
    m_objectInstancesDirty = s.objectInstancesDirty;
    m_applicationDefinitionsDirty = s.applicationDefinitionsDirty;
    m_applicationInstancesDirty = s.applicationInstancesDirty;
    m_measurementConnectionsDirty = s.measurementConnectionsDirty;
    m_applicationDefinitionsBaseline = s.applicationDefinitionsBaseline;
    m_applicationInstancesBaseline = s.applicationInstancesBaseline;
    m_measurementConnectionsBaseline = s.measurementConnectionsBaseline;
    m_tagDefinitionsBaseline = s.tagDefinitionsBaseline;
    m_objectTypesBaseline = s.objectTypesBaseline;
    m_objectInstancesBaseline = s.objectInstancesBaseline;

    // 模型状态回滚后发真实变化的一致性通知（不抑制必要通知），
    // 但绝不把 OutcomeUnknown 的落盘恢复成"成功"。
    if (catalogChanged) emit userComponentsChanged();
    if (errorChanged) emit lastErrorChanged();
    if (persistenceChanged) emit persistenceStateChanged();
    if (editingChanged) emit editingDocumentChanged();
    if (revisionChanged) emit editingRevisionChanged();
    if (industrialChanged) emit editingDocumentChanged();
}

QString ProjectDocumentController::exportUserComponentTypes() const
{
    QJsonArray arr;
    for (const auto &v : m_userComponentTypes) {
        arr.append(QJsonValue::fromVariant(v));
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

bool ProjectDocumentController::importUserComponentTypes(const QString &json)
{
    if (json.trimmed().isEmpty()) {
        setLastError(QStringLiteral("USER_COMPONENT_IMPORT_EMPTY"));
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    if (doc.isArray()) {
        QVariantList next;
        for (const auto &v : doc.array()) next.append(v.toVariant().toMap());
        m_userComponentTypes = next;
    } else if (doc.isObject() && doc.object().value(QStringLiteral("componentTypes")).isArray()) {
        const QJsonArray arr = doc.object().value(QStringLiteral("componentTypes")).toArray();
        QVariantList next;
        for (const auto &v : arr) next.append(v.toVariant().toMap());
        m_userComponentTypes = next;
    } else {
        setLastError(QStringLiteral("USER_COMPONENT_IMPORT_INVALID_JSON"));
        return false;
    }
    for (const auto &v : m_userComponentTypes) {
        if (v.toMap().value(QStringLiteral("id")).toString().isEmpty()) {
            setLastError(QStringLiteral("USER_COMPONENT_IMPORT_MISSING_ID"));
            return false;
        }
    }
    m_userComponentTypesDirty = true;
    emit userComponentsChanged();
    setLastError(QString());
    return true;
}

bool ProjectDocumentController::writeTextFile(const QString &path, const QString &content)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setLastError(f.errorString());
        return false;
    }
    const qint64 n = f.write(content.toUtf8());
    f.close();
    if (n < 0) {
        setLastError(f.errorString());
        return false;
    }
    setLastError(QString());
    return true;
}

bool ProjectDocumentController::fileExists(const QString &filePath) const
{
    return !filePath.isEmpty() && QFileInfo::exists(filePath);
}

// File system work has no controller/session dependency and is safe on a worker.
static QVariant probeRecentFile(const QString &filePath)
{
    if (filePath.isEmpty()) return {};
    std::error_code ec;
    const auto fileStatus = std::filesystem::status(toFsPath(filePath), ec);
    if (ec) {
        if (ec == std::errc::no_such_file_or_directory) return QVariant(false);
        return {};
    }
    if (fileStatus.type() == std::filesystem::file_type::not_found) return QVariant(false);
    if (!std::filesystem::is_regular_file(fileStatus)) return {};
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QVariant(true);
}

QVariant ProjectDocumentController::recentFileAvailability(const QString &filePath) const
{
    try { return probeRecentFile(filePath); }
    catch (...) { return {}; }
}


void ProjectDocumentController::requestRecentFileProbes(int generation, const QStringList &paths)
{
    if (!m_recentProbeState) m_recentProbeState = std::make_shared<RecentProbeState>();
    const auto state = m_recentProbeState;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        // Replacement, never accumulate unbounded queued background work.
        state->generation = generation;
        state->pending = paths.mid(0, 16);
        state->completed.clear();
        if (state->running || state->pending.isEmpty()) return;
        state->running = true;
    }
    QThreadPool::globalInstance()->start([state] {
        for (;;) {
            QString path;
            int currentGeneration = 0;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->pending.isEmpty()) {
                    state->running = false;
                    return;
                }
                path = state->pending.takeFirst();
                currentGeneration = state->generation;
            }
            QVariant availability;
            try { availability = probeRecentFile(path); } catch (...) {}
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (currentGeneration == state->generation) {
                    // Explicit flags retain tri-state through QVariant/QML conversion.
                    state->completed.append(QVariantMap{
                        {QStringLiteral("path"), path},
                        {QStringLiteral("known"), availability.isValid()},
                        {QStringLiteral("available"), availability.toBool()}
                    });
                }
            }
        }
    });
}

QVariantMap ProjectDocumentController::takeRecentFileProbes()
{
    if (!m_recentProbeState)
        return {{QStringLiteral("generation"), 0}, {QStringLiteral("active"), false},
                {QStringLiteral("results"), QVariantList{}}};
    const auto state = m_recentProbeState;
    std::lock_guard<std::mutex> lock(state->mutex);
    QVariantList results;
    results.swap(state->completed);
    return {{QStringLiteral("generation"), state->generation},
            {QStringLiteral("active"), state->running},
            {QStringLiteral("results"), results}};
}

QString ProjectDocumentController::readTextFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setLastError(f.errorString());
        return QString();
    }
    const QByteArray data = f.readAll();
    f.close();
    setLastError(QString());
    return QString::fromUtf8(data);
}

void ProjectDocumentController::loadUserComponentTypesFromCanonical(const std::string &definitionsJson)
{
    m_userComponentTypes.clear();
    m_hasLoadedDefinitions = true;
    m_userComponentTypesDirty = false;
    if (definitionsJson.empty() || definitionsJson == "{}") {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(definitionsJson));
    if (!doc.isObject()) return;
    const QJsonValue types = doc.object().value(QStringLiteral("componentTypes"));
    if (!types.isArray()) return;
    for (const auto &v : types.toArray()) {
        m_userComponentTypes.append(v.toVariant().toMap());
    }
}

std::string ProjectDocumentController::serializeUserComponentTypes(
    const std::string &baselineDefinitionsJson) const
{
    // componentTypes and industrial objectTypes have different owners.
    // A component edit is a subkey patch, never a replacement for content.definitions.
    QJsonObject root;
    if (!baselineDefinitionsJson.empty()) {
        QJsonParseError parseError;
        const QJsonDocument parsed = QJsonDocument::fromJson(
            QByteArray::fromStdString(baselineDefinitionsJson), &parseError);
        if (parseError.error != QJsonParseError::NoError || !parsed.isObject())
            return {};
        root = parsed.object();
    }
    const QJsonValue existing = root.value(QStringLiteral("componentTypes"));
    if (!existing.isUndefined() && !existing.isArray())
        return {};
    QJsonArray arr;
    for (const auto &v : m_userComponentTypes)
        arr.append(QJsonValue::fromVariant(v));
    root.insert(QStringLiteral("componentTypes"), arr);
    return QJsonDocument(root).toJson(QJsonDocument::Compact).toStdString();
}

// ───────────────────────────────────────────────────────────
//  工具方法
// ───────────────────────────────────────────────────────────

QString ProjectDocumentController::lastError() const
{
    return m_lastError;
}

QString ProjectDocumentController::lastErrorDetail() const
{
    return m_lastErrorDetail;
}

QString ProjectDocumentController::persistenceState() const
{
    return persistenceStateToken(m_persistenceState);
}

bool ProjectDocumentController::recoveryRequired() const
{
    return m_persistenceState == PersistenceState::RecoveryRequired;
}

bool ProjectDocumentController::canRetrySafely() const
{
    // 仅「确定未提交」的失败可安全重试；recovery-required 明确禁止自动重试。
    return m_persistenceState == PersistenceState::IoOrPrecommitFailure;
}

void ProjectDocumentController::setLastError(const QString &message)
{
    if (m_lastError == message) return;
    m_lastError = message;
    emit lastErrorChanged();
}

void ProjectDocumentController::setPersistenceState(PersistenceState state,
                                                   const QString &detail)
{
    const bool stateChanged = (m_persistenceState != state);
    m_persistenceState = state;
    m_lastErrorDetail = detail;
    if (stateChanged) emit persistenceStateChanged();
    emit lastErrorChanged();
}

std::string ProjectDocumentController::toStd(const QString &q)
{
    return q.toStdString();
}

QString ProjectDocumentController::fromStd(const std::string &s)
{
    return QString::fromStdString(s);
}

QString ProjectDocumentController::canonicalProjectSourcePath(const QString &filePath) const
{
    const QFileInfo info(filePath);
    return info.isFile() ? info.canonicalFilePath() : QString();
}

// #1177 P0-B/P1：FileDialog 选中 url → 本地路径。在 C++ 边界用 QUrl::toLocalFile()
// 完成转换，正确解码百分号转义并兼容 Windows/macOS/Linux（含 UNC），避免 QML 手动
// 剥离 file:// 前缀导致的相对路径/转义错误（codex review P1）。
QString ProjectDocumentController::urlToLocalFile(const QString &url) const
{
    if (url.isEmpty()) return url;
    const QUrl u(url);
    if (u.isLocalFile()) {
        return u.toLocalFile();                       // 跨平台正确，自动解码 %20 等
    }
    if (u.scheme().isEmpty()) {
        // 已是裸本地路径（无 URL 方案），仅解码百分号转义后原样返回
        return QUrl::fromPercentEncoding(url.toUtf8());
    }
    // 其他方案（如 http）不应出现于文件对话框，原样返回，由上层 openProjectAt 报错
    return url;
}
