// #1177 新建点位垂直切片：applyUiProjectionPatch 的 tags 收敛回归。
//
// 背景（Owner 提交 b4b7be46 / projectdocumentcontroller.cpp +9 行）：
// tags 是 Designer-owned 工程事实（canonical content.data.tags），与 pages 同级，
// 随保存补丁进入编辑文档；saveEditingProject → saveProject 经 mergeDesignerOwnedDataFromUi
// 将其合并进 content.data，不另建事实源。applyUiProjectionPatch 仅在 UI 显式携带
// project.tags 键时写入，未携带则保持权威原值（与 pages 补丁语义一致）。
//
// 本测试为纯 C++ 单元（QCoreApplication），直接驱动真实 ProjectDocumentController，
// 断言上述两个分支，不依赖 QML/UI 或桌面。
#include <QCoreApplication>
#include <QVariantMap>
#include <QVariantList>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cstdio>
#include "projectdocumentcontroller.h"

static int g_failures = 0;
static void check(bool ok, const QString& what) {
    if (ok) std::printf("PASS: %s\n", qPrintable(what));
    else { std::printf("FAIL: %s\n", qPrintable(what)); ++g_failures; }
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    ProjectDocumentController controller;

    // 最小编辑会话文档：一个含 items 的页面（便于同时验证 pages 补丁跳过与 tags 收敛）。
    QVariantMap page;
    page.insert(QStringLiteral("id"), QStringLiteral("canvas"));
    page.insert(QStringLiteral("items"), QVariantList() << QVariantMap{{QStringLiteral("id"), QStringLiteral("w1")}});
    QVariantMap project;
    project.insert(QStringLiteral("pages"), QVariantList() << page);
    // canonical 契约要求 metadata.name 非空（saveProject 会据此校验，缺失即拒收）。
    QVariantMap meta;
    meta.insert(QStringLiteral("name"), QStringLiteral("roundtrip-probe"));
    QVariantMap doc;
    doc.insert(QStringLiteral("project"), project);
    doc.insert(QStringLiteral("metadata"), meta);
    check(controller.beginEditing(doc), "beginEditing establishes editing session");

    // 分支一：UI 投影仅携带 tags（不含 pages），应只收敛 tags，不动 pages 结构。
    QVariantList tags;
    tags << QVariantMap{{QStringLiteral("name"), QStringLiteral("pressure")},
                        {QStringLiteral("dataType"), QStringLiteral("double")}}
         << QVariantMap{{QStringLiteral("name"), QStringLiteral("motor_status")},
                        {QStringLiteral("dataType"), QStringLiteral("int")}};
    QVariantMap uiProject;
    uiProject.insert(QStringLiteral("tags"), tags);
    QVariantMap uiDoc;
    uiDoc.insert(QStringLiteral("project"), uiProject);

    const int rev = controller.editingRevision();
    check(controller.applyUiProjectionPatch(uiDoc, rev),
          "applyUiProjectionPatch with tags returns true (matching revision)");

    const QVariantMap edited = controller.editingDocument();
    const QVariantMap editedProj = edited.value(QStringLiteral("project")).toMap();
    const QVariantList gotTags = editedProj.value(QStringLiteral("tags")).toList();
    check(gotTags.size() == 2
          && gotTags.at(0).toMap().value(QStringLiteral("name")).toString() == QStringLiteral("pressure")
          && gotTags.at(1).toMap().value(QStringLiteral("name")).toString() == QStringLiteral("motor_status"),
          "tags converged into editing document (single canonical authority, not a second fact source)");

    // 分支二：UI 未携带 tags 键时，权威原值须保持，不被清空/误写（陈旧投影不可覆盖）。
    QVariantMap uiDoc2;
    uiDoc2.insert(QStringLiteral("project"), QVariantMap());  // 无 tags 键
    check(controller.applyUiProjectionPatch(uiDoc2, controller.editingRevision()),
          "applyUiProjectionPatch without tags key returns true");
    const QVariantList gotTags2 = controller.editingDocument().value(QStringLiteral("project")).toMap()
                                      .value(QStringLiteral("tags")).toList();
    check(gotTags2.size() == 2,
          "tags preserved when UI omits tags key (authority not overwritten by stale projection)");

    // 完整往返：saveEditingProject → saveProject 经 mergeDesignerOwnedDataFromUi 把 tags
    // 合并进 canonical content.data → loadProject 重开读回，验证收敛到唯一持久化权威。
    const QString tmp = QDir::tempPath() + QStringLiteral("/huayan_tags_roundtrip.hy");
    QFile::remove(tmp);
    check(controller.saveEditingProject(tmp),
          "saveEditingProject persists editing document (with tags) to canonical file");
    const QVariantMap reloaded = controller.loadProject(tmp);
    // loadProject 返回的 canonicalContent.data 是 JSON 文本（非嵌套 map），需解析后断言。
    const QString dataJson = reloaded.value(QStringLiteral("canonicalContent")).toMap()
                                 .value(QStringLiteral("data")).toString();
    const QJsonObject dataObj = QJsonDocument::fromJson(dataJson.toUtf8()).object();
    const QJsonArray rtTags = dataObj.value(QStringLiteral("tags")).toArray();
    check(rtTags.size() == 2
          && rtTags.at(0).toObject().value(QStringLiteral("name")).toString() == QStringLiteral("pressure")
          && rtTags.at(1).toObject().value(QStringLiteral("name")).toString() == QStringLiteral("motor_status"),
          "tags converged into canonical content.data.tags after save+reload (single authority, no second fact source)");
    QFile::remove(tmp);

    std::printf("\nTAGS-CONVERGENCE: %s\n", g_failures == 0 ? "ALL PASS" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}
