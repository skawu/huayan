// 测试用轻量工程控制器替身：暴露 Shell/画布接线所需的 API，按 U1–U3 返回
// 固定/确定性结果，验证 Shell/画布已真正消费控制器（生产环境由 main.cpp 注入真实
// ProjectDocumentController）。
//
// #1177 P0-B 真实路径对齐：本替身的 loadProject 投影结构与正式 ProjectDocumentController
// 的 canonicalDocumentToQt 一致——画面集合置于 doc.project.pages，item 尺寸/属性命名为
// width/height/properties（非画布内部模型的 w/h/componentProperties），绑定为 bindingModels。
// 这样 QML 画布的 load/save 边界（mapItems/buildItemsFromCanvas）在测试与生产中走同一代码路径。
// 另含 0/1/多对象与「字段类型错误」负向用例，使数组安全读取（readList）既有正向回归，也有负向回归。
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

    // 与真实 ProjectDocumentController 同契约：新建/打开后必须能建立编辑会话，
    // 否则 Shell 会正确提前返回而不切换页面（PageMatrix 旧替身缺此 API 造成假失败）。
    Q_INVOKABLE bool beginEditing(const QVariantMap& document) {
        m_editingDocument = document;
        if (!m_editingDocument.contains(QStringLiteral("project")))
            m_editingDocument.insert(QStringLiteral("project"), QVariantMap());
        m_editingSession = true;
        ++m_beginEditingCalls;
        return true;
    }
    Q_INVOKABLE bool hasEditingSession() const { return m_editingSession; }
    Q_INVOKABLE int beginEditingCalls() const { return m_beginEditingCalls; }
    Q_INVOKABLE int addTagCalls() const { return m_addTagCalls; }
    Q_INVOKABLE int editingRevision() const { return 1; }
    Q_INVOKABLE QVariantMap editingDocument() const {
        QVariantMap doc = m_editingDocument;
        QVariantMap project = doc.value(QStringLiteral("project")).toMap();
        project.insert(QStringLiteral("tags"), m_editingTags);
        doc.insert(QStringLiteral("project"), project);
        return doc;
    }

    Q_INVOKABLE QVariantMap addEditingTagDraft(const QString& name, const QString& dataType,
                                               const QString& unit, const QString& description,
                                               int expectedRevision) {
        QVariantMap tag;
        ++m_addTagCalls;
        if (!m_editingSession) return tag;
        tag.insert(QStringLiteral("id"), QStringLiteral("tag-") + name);
        tag.insert(QStringLiteral("name"), name);
        tag.insert(QStringLiteral("dataType"), dataType);
        tag.insert(QStringLiteral("unit"), unit);
        tag.insert(QStringLiteral("description"), description);
        m_editingTags.append(tag);
        return tag;
    }

    // 内存化保存/载入：原样保存 QML 传入的 document，载入时回放，验证画布往返契约。
    Q_INVOKABLE bool saveProject(const QString& filePath, const QVariantMap& document) {
        m_store[filePath] = document;
        return true;
    }
    Q_INVOKABLE QVariantMap currentProject() { return m_currentProject; }

    // 构造一个 canonical 形状的工程画面 item（尺寸/属性名为 width/height/properties，
    // 绑定为 bindingModels），与正式 Controller 投影一致。
    static QVariantMap makeItem(const QString& id, const QString& type, const QString& label,
                                int x, int y, int w, int h, const QString& tagRef) {
        QVariantMap props;
        props.insert(QStringLiteral("title"), label);
        props.insert(QStringLiteral("unit"), QStringLiteral("MPa"));
        props.insert(QStringLiteral("value"), 1.28);
        QVariantMap bm;
        bm.insert(QStringLiteral("id"), QStringLiteral("bm.") + id);
        bm.insert(QStringLiteral("sourceType"), QStringLiteral("tag"));
        bm.insert(QStringLiteral("sourceRef"), tagRef);
        bm.insert(QStringLiteral("sourcePath"), QStringLiteral("value"));
        bm.insert(QStringLiteral("targetProperty"), QStringLiteral("value"));
        bm.insert(QStringLiteral("enabled"), true);
        QVariantList bms; bms.append(bm);
        QVariantMap item;
        item.insert(QStringLiteral("id"), id);
        item.insert(QStringLiteral("assetId"), QStringLiteral("component.industrial.metric-card"));
        item.insert(QStringLiteral("type"), type);
        item.insert(QStringLiteral("x"), x); item.insert(QStringLiteral("y"), y);
        item.insert(QStringLiteral("width"), w); item.insert(QStringLiteral("height"), h);
        item.insert(QStringLiteral("properties"), props);
        item.insert(QStringLiteral("bindingModels"), bms);
        return item;
    }

    // 构造一个 canonical 工程文档：doc.project.{projectId,name,entryPageId,pages}。
    static QVariantMap makeDoc(const QString& filePath, const QString& name,
                               const QVariantList& items) {
        QVariantMap page;
        page.insert(QStringLiteral("id"), QStringLiteral("page-pump-station"));
        page.insert(QStringLiteral("title"), QStringLiteral("泵站监控总览"));
        page.insert(QStringLiteral("items"), items);
        QVariantList pages; pages.append(page);
        QVariantMap proj;
        proj.insert(QStringLiteral("projectId"), filePath);
        proj.insert(QStringLiteral("name"), name);
        proj.insert(QStringLiteral("status"), QStringLiteral("open"));
        proj.insert(QStringLiteral("entryPageId"), QStringLiteral("page-pump-station"));
        proj.insert(QStringLiteral("pages"), pages);
        QVariantMap doc; doc.insert(QStringLiteral("project"), proj);
        return doc;
    }

    Q_INVOKABLE QVariantMap loadProject(const QString& filePath) {
        if (m_store.contains(filePath)) {
            m_currentProject = m_store.value(filePath).value(QStringLiteral("project")).toMap();
            return m_store.value(filePath);
        }
        // 加载失败：空文档（模拟损坏/不存在的 .hy）。
        if (filePath.contains(QStringLiteral("corrupt"))) return QVariantMap();

        // 负向用例：pages 字段类型错误（非数组）→ loadCanvasLayout 应明确报错而非误判为空。
        if (filePath.contains(QStringLiteral("badpages"))) {
            QVariantMap proj;
            proj.insert(QStringLiteral("projectId"), filePath);
            proj.insert(QStringLiteral("name"), QStringLiteral("badpages"));
            proj.insert(QStringLiteral("entryPageId"), QStringLiteral("page-x"));
            proj.insert(QStringLiteral("pages"), QStringLiteral("not-an-array")); // 错误类型
            QVariantMap doc; doc.insert(QStringLiteral("project"), proj);
            m_currentProject = proj;
            return doc;
        }

        // 负向用例：item 的 items 字段类型错误（非数组）→ loadCanvasLayout 应明确报错。
        if (filePath.contains(QStringLiteral("baditems"))) {
            m_currentProject = makeDoc(filePath, QStringLiteral("baditems"),
                                      QVariantList() << QVariant(QStringLiteral("not-an-array")));
            // makeDoc 把 items 设为 QVariantList；用字符串覆盖以模拟类型错误。
            QVariantMap d = m_currentProject;
            QVariantMap p = d.value(QStringLiteral("project")).toMap();
            QVariantList pages = p.value(QStringLiteral("pages")).toList();
            if (!pages.isEmpty()) {
                QVariantMap pg = pages.at(0).toMap();
                pg.insert(QStringLiteral("items"), QStringLiteral("not-an-array"));
                pages.replace(0, pg);
            }
            p.insert(QStringLiteral("pages"), pages);
            d.insert(QStringLiteral("project"), p);
            m_currentProject = d;
            return d;
        }

        // 0 个对象用例：合法空画面 → 画布为空但页面存在（page-pump-station）。
        if (filePath.contains(QStringLiteral("empty"))) {
            QVariantMap doc = makeDoc(filePath, QStringLiteral("空工程"), QVariantList());
            m_currentProject = doc.value(QStringLiteral("project")).toMap();
            return doc;
        }

        // 1 个对象用例：单 widget（原基线形状）。
        if (filePath.contains(QStringLiteral("single"))) {
            QVariantList items;
            items.append(makeItem(QStringLiteral("widget-pressure"), QStringLiteral("IndustrialMetricCard"),
                                  QStringLiteral("出口压力"), 96, 90, 240, 120, QStringLiteral("pressure")));
            QVariantMap doc = makeDoc(filePath, QStringLiteral("单对象工程"), items);
            m_currentProject = doc.value(QStringLiteral("project")).toMap();
            return doc;
        }

        // 默认：多个真实业务对象（mirror pump-station-monitoring-canonical.hy 的 6 个对象形状）。
        QVariantList items;
        items.append(makeItem(QStringLiteral("metric-pressure"), QStringLiteral("IndustrialMetricCard"), QStringLiteral("出口压力"), 96, 90, 240, 120, QStringLiteral("pressure")));
        items.append(makeItem(QStringLiteral("metric-flow"), QStringLiteral("IndustrialMetricCard"), QStringLiteral("实时流量"), 360, 90, 240, 120, QStringLiteral("flow_rate")));
        items.append(makeItem(QStringLiteral("pump-01"), QStringLiteral("IndustrialPump"), QStringLiteral("1# 排水泵"), 690, 280, 220, 150, QStringLiteral("pressure")));
        items.append(makeItem(QStringLiteral("labeled-pressure"), QStringLiteral("IndustrialLabeledValue"), QStringLiteral("出口压力标签"), 96, 230, 240, 64, QStringLiteral("pressure")));
        items.append(makeItem(QStringLiteral("status-motor"), QStringLiteral("IndustrialStatusLight"), QStringLiteral("1#泵状态"), 690, 460, 160, 32, QStringLiteral("motor_status")));
        items.append(makeItem(QStringLiteral("quality-pressure"), QStringLiteral("IndustrialLabeledValue"), QStringLiteral("压力数据质量"), 96, 310, 240, 56, QStringLiteral("pressure")));
        QVariantMap doc = makeDoc(filePath, QStringLiteral("默认测试工程"), items);
        m_currentProject = doc.value(QStringLiteral("project")).toMap();
        return doc;
    }

private:
    QHash<QString, QVariantMap> m_store;
    QVariantMap m_currentProject;
    QVariantMap m_editingDocument;
    QVariantList m_editingTags;
    bool m_editingSession = false;
    int m_beginEditingCalls = 0;
    int m_addTagCalls = 0;
};
