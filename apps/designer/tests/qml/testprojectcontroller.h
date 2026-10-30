// 测试用轻量工程控制器替身：暴露 Shell/画布接线所需的 API，按 U1–U3 返回
// 固定/确定性结果，验证 Shell/画布已真正消费控制器（生产环境由 main.cpp 注入真实
// ProjectDocumentController）。真实持久化契约由 Designer.Persistence.* 等目标覆盖。
#pragma once

#include <QObject>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>
#include <QString>

class TestProjectController : public QObject {
    Q_OBJECT
public:
    explicit TestProjectController(QObject* parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE QVariantList listProjects() {
        QVariantList l;
        QVariantMap m;
        m.insert(QStringLiteral("projectId"), QStringLiteral("test-proj-1"));
        m.insert(QStringLiteral("name"), QStringLiteral("参考泵演示工程-原型"));
        m.insert(QStringLiteral("status"), QStringLiteral("Draft"));
        l.append(m);
        return l;
    }

    Q_INVOKABLE QVariantMap createProject(const QString& name, const QString& /*description*/, const QString& /*createdBy*/) {
        QVariantMap m;
        m.insert(QStringLiteral("projectId"), QStringLiteral("test-proj-new"));
        m.insert(QStringLiteral("name"), name);
        m.insert(QStringLiteral("status"), QStringLiteral("Draft"));
        return m;
    }

    Q_INVOKABLE QVariantMap getProject(const QString& projectId) {
        QVariantMap m;
        m.insert(QStringLiteral("projectId"), projectId);
        m.insert(QStringLiteral("name"), QStringLiteral("参考泵演示工程-原型"));
        m.insert(QStringLiteral("status"), QStringLiteral("Draft"));
        return m;
    }

    // #1177 U3：按 projectId 解析确定性存储键（替身用内存表模拟 .hy 文件）。
    Q_INVOKABLE QString projectFilePath(const QString& projectId) const {
        return QStringLiteral("test-store://") + projectId + QStringLiteral(".hy");
    }

    // 内存化保存/载入：原样保存 QML 传入的 document，载入时回放，验证画布往返契约。
    Q_INVOKABLE bool saveProject(const QString& filePath, const QVariantMap& document) {
        m_store[filePath] = document;
        return true;
    }
    Q_INVOKABLE QVariantMap currentProject() { return m_currentProject; }

    Q_INVOKABLE QVariantMap loadProject(const QString& filePath) {
        if (m_store.contains(filePath)) {
            m_currentProject = m_store.value(filePath).value(QStringLiteral("project")).toMap();
            return m_store.value(filePath);
        }
        // 默认返回一个可加载工程文档，使 openProjectAt 走通完整闭环（真实实现按 path 解析 .hy）。
        QVariantMap page; page.insert(QStringLiteral("id"), QStringLiteral("P11")); page.insert(QStringLiteral("title"), QStringLiteral("主监控画面"));
        QVariantList pages; pages.append(page);
        QVariantMap proj; proj.insert(QStringLiteral("projectId"), filePath); proj.insert(QStringLiteral("name"), QStringLiteral("默认测试工程")); proj.insert(QStringLiteral("status"), QStringLiteral("open"));
        QVariantMap doc; doc.insert(QStringLiteral("project"), proj); doc.insert(QStringLiteral("pages"), pages);
        m_currentProject = proj;
        return doc;
    }

private:
    QHash<QString, QVariantMap> m_store;
    QVariantMap m_currentProject;
};
