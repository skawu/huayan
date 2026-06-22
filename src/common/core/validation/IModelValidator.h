#ifndef HUAYAN_CORE_VALIDATION_IMODELVALIDATOR_H
#define HUAYAN_CORE_VALIDATION_IMODELVALIDATOR_H

#include <QList>
#include <QString>
#include <QStringList>

// ── Forward declarations ──
// IModelValidator uses forward declarations to avoid coupling to concrete model types.
// Concrete implementations include the full model headers.
struct ValidationResult;
class ProjectModel;
class ProjectDocument;
class ProjectTagModel;
class PageModel;
class AlarmRule;
class TrendConfig;
class DataSourceNode;

/// @brief 模型验证器抽象接口
///
/// 纯虚接口，将所有项目模型验证操作抽象为可替换的策略。
/// 实现者通过继承此接口提供具体的验证规则。
///
/// 参考实现: ProjectValidator
class IModelValidator
{
public:
    virtual ~IModelValidator() = default;

    /// @brief 校验完整工程模型
    virtual ValidationResult validate(const ProjectModel &project) = 0;

    /// @brief 校验工程文档（含 metadata / project 两层）
    virtual ValidationResult validateDocument(const ProjectDocument &document) = 0;

    /// @brief 校验 tags 列表
    virtual ValidationResult validateTags(const QList<ProjectTagModel> &tags) = 0;

    /// @brief 校验 pages 列表（含 items / bindings / actions）
    virtual ValidationResult validatePages(const QList<PageModel> &pages) = 0;

    /// @brief 校验单个页面
    virtual ValidationResult validatePage(const PageModel &page) = 0;

    /// @brief 校验 alarm 规则
    virtual ValidationResult validateAlarmRules(const QList<AlarmRule> &rules) = 0;

    /// @brief 校验 trend 配置
    virtual ValidationResult validateTrendConfigs(const QList<TrendConfig> &configs) = 0;

    /// @brief 校验数据源
    virtual ValidationResult validateDataSources(const QList<DataSourceNode> &nodes) = 0;

    /// @brief 获取允许的 tag dataType 列表
    virtual QStringList allowedTagDataTypes() = 0;

    /// @brief 获取允许的 action type 列表
    virtual QStringList allowedActionTypes() = 0;

    /// @brief 获取允许的数据源类型列表
    virtual QStringList allowedDataSourceTypes() = 0;
};

#endif // HUAYAN_CORE_VALIDATION_IMODELVALIDATOR_H
