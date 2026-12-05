#pragma once

// #983 / #1177 阶段②：Runtime「打开工程」运行时摄取薄壳。
//
// 冻结边界（与 #983 一致）：本类**不**引入第二个工程读取/解析入口——它只复用
// #983 批准的唯一 canonical 加载链（`loadRuntimeProjectFromCanonicalPath`）与
// 只读派生视图（`runtimeProjectView`），把加载结果投影为 QML 消费的 QVariantMap。
// canonical 契约（fail-closed / 不回落 legacy / 唯一 Authority）由被复用的函数
// 保证，本类零重解释、零第二持久化根。

#include <QObject>
#include <QVariantMap>
#include <QString>

#include <filesystem>

namespace huayan::runtime {

class RuntimeProjectLoader : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap projectDocument READ projectDocument NOTIFY projectDocumentChanged)
    Q_PROPERTY(QString loadState READ loadState NOTIFY stateChanged)
    Q_PROPERTY(QString loadMessage READ loadMessage NOTIFY stateChanged)
    Q_PROPERTY(QString loadDetail READ loadDetail NOTIFY stateChanged)
    Q_PROPERTY(bool ok READ ok NOTIFY stateChanged)

public:
    // In a PRODUCTION Runtime caller passes false: QML cannot load unsigned .hy
    // through FileDialog while the CLI --project/--package paths are blocked.
    explicit RuntimeProjectLoader(QObject* parent = nullptr,
                                  bool allowCanonicalPreview = true);

    /// 从指定路径加载 committed canonical 工程并投影为 Runtime 视图。
    /// 失败时返回空 map 且 ok()==false（fail-closed，绝不回落 legacy）。
    Q_INVOKABLE QVariantMap loadFromPath(const QString& path);

    QVariantMap projectDocument() const { return m_projectDocument; }
    QString loadState() const { return m_loadState; }
    QString loadMessage() const { return m_loadMessage; }
    QString loadDetail() const { return m_loadDetail; }
    bool ok() const { return m_ok; }

signals:
    void projectDocumentChanged();
    void stateChanged();

private:
    static std::filesystem::path toFilesystemPath(const QString& path);

    QVariantMap m_projectDocument;
    QString m_loadState;
    QString m_loadMessage;
    QString m_loadDetail;
    bool m_ok = false;
    const bool m_allowCanonicalPreview = true;
};

}  // namespace huayan::runtime
