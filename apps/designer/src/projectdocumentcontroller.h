#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <memory>
#include <string>

// 前向声明（避免在 Qt 头文件中暴露完整依赖链）
namespace huayan::application::engineering { class IProjectService; }
namespace huayan::infrastructure::engineering { class ProjectRepository; class AssetRepository; }

/// @brief 工程文档控制器 — 离线模式下的工程 CRUD 桥接
///
/// V0.2 重构：由纯文件读写改为调用 IProjectService 接口（嵌入 ProjectServiceImpl）。
/// 内部持有 shared_ptr<IProjectService> 和 shared_ptr<ProjectRepository>，
/// 通过 Qt ↔ std 适配层将 QVariantMap 转换为领域模型后调用服务方法。
class ProjectDocumentController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit ProjectDocumentController(QObject *parent = nullptr);
    ~ProjectDocumentController() override;

    // ── 离线工程 CRUD ──
    Q_INVOKABLE bool saveProject(const QString &filePath, const QVariantMap &document);
    Q_INVOKABLE bool exportProject(const QString &filePath, const QVariantMap &document);
    Q_INVOKABLE QVariantMap loadProject(const QString &filePath);
    Q_INVOKABLE QVariantList componentMetadataCatalog() const;
    Q_INVOKABLE QVariantMap componentMetadataFor(const QString &type) const;

    // ── 新增：工程版本管理（委托给 IProjectService） ──
    Q_INVOKABLE QVariantMap createProject(const QString &name, const QString &description, const QString &createdBy);
    Q_INVOKABLE QVariantList listProjects();
    Q_INVOKABLE QVariantMap getProject(const QString &projectId);
    Q_INVOKABLE QVariantMap updateProjectModel(const QString &projectId, const QVariantMap &model, int baseRevision, const QString &changedBy, const QString &changeSummary);
    Q_INVOKABLE QVariantMap validateProject(const QString &projectId);
    Q_INVOKABLE QVariantMap generateSnapshot(const QString &projectId);
    Q_INVOKABLE QVariantMap archiveProject(const QString &projectId);

    // ── 资产目录桥接 ──
    Q_INVOKABLE QVariantList listAssets();
    Q_INVOKABLE QVariantMap getAsset(const QString &assetId);

    QString lastError() const;

signals:
    void lastErrorChanged();
    void projectSaved(const QString &projectId);
    void projectLoaded(const QString &projectId);
    void validationCompleted(const QString &projectId, const QVariantMap &result);

private:
    void setLastError(const QString &message);
    void ensureService();
    void initService();

    // Qt ↔ std 适配
    static std::string toStd(const QString &q);
    static QString fromStd(const std::string &s);

    QString m_lastError;
    std::shared_ptr<huayan::application::engineering::IProjectService> m_projectService;
    std::shared_ptr<huayan::infrastructure::engineering::ProjectRepository> m_repository;
    std::shared_ptr<huayan::infrastructure::engineering::AssetRepository> m_assetRepository;
};
