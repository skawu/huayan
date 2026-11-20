// #1177 (cloud review 7009338326): P06 engineering-settings data-contract negatives.
// Drives the real ProjectDocumentController editing authority (no UI, no second
// Authority) to prove:
//   * a non-string / out-of-enum / empty target never enters the canonical fact;
//   * an explicit legal target does;
//   * theme is a structured object merged field-wise (designerTarget preserved);
//   * an old工程 with no target is not silently given one by an unrelated save;
//   * stale revisions are rejected.
// All I/O is a temp .hy; no customer data / key / host path.

#include "projectdocumentcontroller.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>
#include <QUuid>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;
void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "  [PASS] " : "  [FAIL] ") << what << "\n";
    if (!ok) ++g_failures;
}

std::filesystem::path tempHy(const char* tag)
{
    // QUuid 保证每次运行都是全新路径：rand() 未播种会跨运行重名，读到上次残留
    // （上次保存过 target），使"seed 无 target"与负例断言假失败。
    const auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-settings-") + tag + "-"
           + QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString());
    std::filesystem::create_directories(root);
    return root / "settings.hy";
}

// 基础工程：没有 target；theme 是结构化对象（含 designerTarget 与 index）。
QVariantMap baseDocument()
{
    QVariantMap page;
    page["id"] = "page-1";
    page["title"] = "Monitor";
    page["items"] = QVariantList{};
    QVariantMap project;
    project["name"] = "settings-contract";
    project["pages"] = QVariantList{page};
    QVariantMap theme;
    theme["designerTarget"] = "Designer";
    theme["designerThemeIndex"] = 0;
    project["theme"] = theme;
    QVariantMap doc;
    doc["project"] = project;
    return doc;
}

QJsonObject readPresentation(const std::filesystem::path& path)
{
    QFile f(QString::fromStdString(path.string()));
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QJsonObject doc = QJsonDocument::fromJson(f.readAll()).object();
    return doc.value("content").toObject().value("presentation").toObject();
}

bool editingHasTarget(ProjectDocumentController& c)
{
    return c.editingDocument().value("project").toMap().contains("target");
}

}  // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << "== #1177 P06 project settings data contract ==\n";

    const auto path = tempHy("contract");

    // 1) 首次保存无 target 的基础工程。
    {
        ProjectDocumentController c;
        check(c.saveProject(QString::fromStdString(path.string()), baseDocument()),
              "seed project saved");
        const QJsonObject p = readPresentation(path);
        check(!p.contains("target"), "seed .hy has NO target (old工程 shape)");
        check(p.value("theme").toObject().value("designerTarget").toString() == "Designer",
              "seed .hy theme.designerTarget present");
    }

    // 2) 非法 target 一律拒绝进入编辑文档（非字符串 / 未知枚举 / 空串）。
    {
        ProjectDocumentController c;
        const QVariantMap loaded = c.loadProject(QString::fromStdString(path.string()));
        check(c.beginEditing(loaded), "beginEditing on loaded seed");
        const int rev = c.editingRevision();

        QVariantMap d;
        QVariantMap p;
        p["target"] = 42;  // 非字符串：不得 toString() 成 "42"
        d["project"] = p;
        check(c.applyUiProjectionPatch(d, rev), "patch with int target returns (ignored)");
        check(!editingHasTarget(c), "int target rejected (no canonical fact invented)");

        p["target"] = QString("nonsense");
        d["project"] = p;
        c.applyUiProjectionPatch(d, c.editingRevision());
        check(!editingHasTarget(c), "unknown enum target rejected");

        p["target"] = QString("");
        d["project"] = p;
        c.applyUiProjectionPatch(d, c.editingRevision());
        check(!editingHasTarget(c), "empty target rejected");
    }

    // 3) 合法 target 写入；theme 字段级合并保留 designerTarget。
    {
        ProjectDocumentController c;
        const QVariantMap loaded = c.loadProject(QString::fromStdString(path.string()));
        check(c.beginEditing(loaded), "beginEditing for legal writes");

        QVariantMap p;
        p["target"] = QString("Touch HMI");
        QVariantMap theme;
        theme["designerThemeIndex"] = 2;
        p["theme"] = theme;  // 只提交改动的字段，不含 designerTarget
        QVariantMap d;
        d["project"] = p;
        check(c.applyUiProjectionPatch(d, c.editingRevision()), "legal patch applied");
        check(c.editingDocument().value("project").toMap().value("target").toString() == "Touch HMI",
              "legal target in editing document");
        check(c.saveEditingProject(QString::fromStdString(path.string())),
              "saveEditingProject wrote .hy");

        const QJsonObject pres = readPresentation(path);
        check(pres.value("target").toString() == "Touch HMI",
              ".hy presentation.target == Touch HMI");
        const QJsonObject th = pres.value("theme").toObject();
        check(th.value("designerThemeIndex").toInt() == 2,
              "theme.designerThemeIndex updated to 2");
        check(th.value("designerTarget").toString() == "Designer",
              "theme.designerTarget preserved by field-wise merge (unknown field kept)");
    }

    // 4) 缺失 target 的旧工程：只改 theme（无关编辑）保存，不得发明 target。
    {
        const auto oldPath = tempHy("missing-target");
        {
            ProjectDocumentController seed;
            seed.saveProject(QString::fromStdString(oldPath.string()), baseDocument());
        }
        ProjectDocumentController c;
        const QVariantMap loaded = c.loadProject(QString::fromStdString(oldPath.string()));
        c.beginEditing(loaded);
        QVariantMap p;
        QVariantMap theme;
        theme["designerThemeIndex"] = 1;
        p["theme"] = theme;
        QVariantMap d;
        d["project"] = p;
        c.applyUiProjectionPatch(d, c.editingRevision());
        c.saveEditingProject(QString::fromStdString(oldPath.string()));
        const QJsonObject pres = readPresentation(oldPath);
        check(!pres.contains("target"),
              "unrelated theme-only save did NOT invent target in old工程");
        check(pres.value("theme").toObject().value("designerThemeIndex").toInt() == 1,
              "theme-only save still persisted the intended theme edit");
    }

    // 5) 陈旧修订被拒绝：过期 patch 不覆盖权威。
    {
        ProjectDocumentController c;
        const QVariantMap loaded = c.loadProject(QString::fromStdString(path.string()));
        c.beginEditing(loaded);
        const int stale = c.editingRevision() - 1;
        QVariantMap p;
        p["target"] = QString("Runtime Preview");
        QVariantMap d;
        d["project"] = p;
        check(!c.applyUiProjectionPatch(d, stale), "stale revision patch rejected");
        check(c.editingDocument().value("project").toMap().value("target").toString()
                  == "Touch HMI",
              "stale patch did not overwrite authoritative target");
    }

    std::cout << (g_failures == 0 ? "PROJECT-SETTINGS-CONTRACT PASS\n"
                                  : "PROJECT-SETTINGS-CONTRACT FAIL\n");
    return g_failures == 0 ? 0 : 1;
}
