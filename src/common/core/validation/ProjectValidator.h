#ifndef HUAYAN_CORE_VALIDATION_PROJECTVALIDATOR_H
#define HUAYAN_CORE_VALIDATION_PROJECTVALIDATOR_H

#include "IModelValidator.h"
#include "../project/projectmodel.h"
#include "../project/projectdocument.h"

#include <QString>
#include <QStringList>
#include <QList>

/// @brief 校验结果条目
struct ValidationEntry {
    enum Severity { Error, Warning, Info };

    Severity severity = Error;
    QString section;     ///< 校验区域，如 "tags", "pages", "bindings"
    QString field;       ///< 具体字段路径
    QString message;     ///< 描述信息

    ValidationEntry() = default;
    ValidationEntry(Severity sev, const QString &sec, const QString &fld, const QString &msg)
        : severity(sev), section(sec), field(fld), message(msg) {}
};

/// @brief 校验结果容器
struct ValidationResult {
    QList<ValidationEntry> entries;

    bool hasErrors() const;
    bool hasWarnings() const;
    QStringList errorMessages() const;
    QStringList warningMessages() const;
    QStringList infoMessages() const;
    QString summary() const;
};

/// @brief 工程模型校验器
///
/// 对 ProjectModel / ProjectDocument 进行系统化结构校验，
/// 覆盖 tags / pages / bindings / actions / alarms / trends / dataSources。
///
/// 实现 IModelValidator 接口，支持多态注入。
class ProjectValidator : public IModelValidator
{
public:
    /// @brief 校验完整工程模型
    ValidationResult validate(const ProjectModel &project) override;

    /// @brief 校验工程文档（含 metadata / project 两层）
    ValidationResult validateDocument(const ProjectDocument &document) override;

    /// @brief 校验 tags 列表
    ValidationResult validateTags(const QList<ProjectTagModel> &tags) override;

    /// @brief 校验 pages 列表（含 items / bindings / actions）
    ValidationResult validatePages(const QList<PageModel> &pages) override;

    /// @brief 校验单个页面
    ValidationResult validatePage(const PageModel &page) override;

    /// @brief 校验 alarm 规则
    ValidationResult validateAlarmRules(const QList<AlarmRule> &rules) override;

    /// @brief 校验 trend 配置
    ValidationResult validateTrendConfigs(const QList<TrendConfig> &configs) override;

    /// @brief 校验数据源
    ValidationResult validateDataSources(const QList<DataSourceNode> &nodes) override;

    /// @brief 获取允许的 tag dataType 列表
    QStringList allowedTagDataTypes() override;

    /// @brief 获取允许的 action type 列表
    QStringList allowedActionTypes() override;

    /// @brief 获取允许的数据源类型列表
    QStringList allowedDataSourceTypes() override;
};

#endif // HUAYAN_CORE_VALIDATION_PROJECTVALIDATOR_H
