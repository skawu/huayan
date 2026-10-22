// 测试用轻量工程控制器替身：仅暴露 Shell U1 接线所需的
// listProjects/createProject/getProject，返回固定工程，验证 Shell 已真正接入控制器
// （生产环境由 main.cpp 注入真实 ProjectDocumentController）。真实持久化契约由
// Designer.Persistence.* 等目标覆盖。
#pragma once

#include <QObject>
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
};
