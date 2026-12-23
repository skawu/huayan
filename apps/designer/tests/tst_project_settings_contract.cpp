// #1177 (cloud review 7009338326): projectSettings engineering-settings data-contract negatives.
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
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QDir>
#include <QStandardPaths>
#include <QString>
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

// 基础工程：没有 target；theme 可指定为任意历史形态（字符串/数组/缺失/对象），
// 用于验证旧工程不被无关保存改写。
QVariantMap baseDocumentWithTheme(const QVariant& theme, bool includeTheme)
{
    QVariantMap page;
    page["id"] = "page-1";
    page["title"] = "Monitor";
    page["items"] = QVariantList{};
    QVariantMap project;
    project["name"] = "settings-contract";
    project["pages"] = QVariantList{page};
    if (includeTheme) project["theme"] = theme;
    QVariantMap doc;
    doc["project"] = project;
    return doc;
}

QVariantMap structuredTheme()
{
    QVariantMap theme;
    theme["designerTarget"] = "Designer";
    theme["designerThemeIndex"] = 0;
    return theme;
}

QVariantMap baseDocument()
{
    return baseDocumentWithTheme(structuredTheme(), true);
}

// theme 投影补丁。explicitFlag=false 模拟旧 QML 无条件携带（用户没改 Theme）；
// true 表示用户在 projectSettings 明确切换过主题（QML 现在会同时提交 themeEdited 标记）。
QVariantMap themeOnlyPatch(const QVariant& theme, bool explicitFlag = false)
{
    QVariantMap p;
    p["theme"] = theme;
    if (explicitFlag) p["themeEdited"] = true;
    QVariantMap d;
    d["project"] = p;
    return d;
}

QVariantMap explicitThemeIndexPatch(int index)
{
    return themeOnlyPatch(QVariantMap{{QStringLiteral("designerThemeIndex"), index}}, true);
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
    std::cout << "== #1177 projectSettings project settings data contract ==\n";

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
        p["themeEdited"] = true;  // 用户在 projectSettings 明确改过 Theme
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
        p["themeEdited"] = true;   // 这是用户显式主题编辑，不是无关保存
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

    // 6) 旧工程 theme 形态保型：字符串 / 数组 / 缺失，无关保存不得改写。
    //    补丁模拟当前 QML 的无条件 {designerThemeIndex:0} 提交（用户没改 Theme）。
    struct LegacyShape {
        const char* tag;
        QVariant theme;
        bool includeTheme;
    };
    const QList<LegacyShape> legacyShapes{
        {"legacy-string", QVariant(QStringLiteral("Ocean")), true},
        {"legacy-array", QVariant(QVariantList{QStringLiteral("Ocean"), 1}), true},
        {"legacy-missing", QVariant(), false},
    };
    for (const LegacyShape& shape : legacyShapes) {
        const auto legacyPath = tempHy(shape.tag);
        {
            ProjectDocumentController seed;
            check(seed.saveProject(QString::fromStdString(legacyPath.string()),
                                   baseDocumentWithTheme(shape.theme, shape.includeTheme)),
                  QStringLiteral("seed %1 saved").arg(QLatin1String(shape.tag)).toStdString());
        }
        const QJsonValue seeded = readPresentation(legacyPath).value(QStringLiteral("theme"));
        if (std::string(shape.tag) == "legacy-string") {
            check(seeded.isString(), "seed really has STRING theme (fixture sanity)");
        } else if (std::string(shape.tag) == "legacy-array") {
            check(seeded.isArray(), "seed really has ARRAY theme (fixture sanity)");
        } else {
            check(seeded.isUndefined() || seeded.isNull(),
                  "seed really has NO theme (fixture sanity)");
        }
        QVariantMap patchTheme;
        patchTheme["designerThemeIndex"] = 0;
        {
            ProjectDocumentController c;
            const QVariantMap loaded = c.loadProject(QString::fromStdString(legacyPath.string()));
            check(c.beginEditing(loaded), "beginEditing on legacy theme project");
            check(c.applyUiProjectionPatch(themeOnlyPatch(patchTheme), c.editingRevision()),
                  "unrelated patch applied (theme carried by old QML)");
            check(c.saveEditingProject(QString::fromStdString(legacyPath.string())),
                  "saveEditingProject wrote legacy theme project");
        }
        const QJsonValue v = readPresentation(legacyPath).value(QStringLiteral("theme"));
        if (std::string(shape.tag) == "legacy-string") {
            check(v.isString() && v.toString() == QStringLiteral("Ocean"),
                  "editing save kept legacy STRING theme 'Ocean' (no silent object rewrite)");
        } else if (std::string(shape.tag) == "legacy-array") {
            check(v.isArray() && v.toArray().size() == 2,
                  "editing save kept legacy ARRAY theme shape");
        } else {
            check(v.isUndefined() || v.isNull(),
                  "editing save did NOT invent a theme in old project with no theme");
        }
    }

    // 7) 直写 saveProject 路径也必须保型（不能绕过 Controller 的 theme 保护）。
    {
        const auto directPath = tempHy("direct-save-legacy");
        QVariantMap patchTheme;
        patchTheme["designerThemeIndex"] = 0;
        {
            ProjectDocumentController seed;
            seed.saveProject(QString::fromStdString(directPath.string()),
                             baseDocumentWithTheme(QStringLiteral("Ocean"), true));
        }
        ProjectDocumentController c;
        check(c.saveProject(QString::fromStdString(directPath.string()),
                            themeOnlyPatch(patchTheme)),
              "direct saveProject wrote unrelated patch");
        const QJsonValue v = readPresentation(directPath).value(QStringLiteral("theme"));
        check(v.isString() && v.toString() == QStringLiteral("Ocean"),
              "direct saveProject kept legacy STRING theme");
    }

    // 8) 非法 designerThemeIndex 不得进入 canonical；合法索引字段级合并保型。
    {
        const auto idxPath = tempHy("theme-index");
        {
            ProjectDocumentController seed;
            seed.saveProject(QString::fromStdString(idxPath.string()), baseDocument());
        }
        ProjectDocumentController c;
        c.beginEditing(c.loadProject(QString::fromStdString(idxPath.string())));
        const int goodRev = c.editingRevision();

        // 没有 themeEdited 意图标记的补丁必须被忽略（旧 QML 无条件携带的情形）。
        c.applyUiProjectionPatch(
            themeOnlyPatch(QVariantMap{{QStringLiteral("designerThemeIndex"), 1}}),
            c.editingRevision());
        c.saveEditingProject(QString::fromStdString(idxPath.string()));
        check(readPresentation(idxPath).value(QStringLiteral("theme")).toObject()
                  .value("designerThemeIndex").toInt() == 0,
              "theme patch without user intent ignored (structured theme)");

        QVariantMap bad;
        bad["designerThemeIndex"] = 7;   // 越界（即使有显式意图也必须拒绝）
        c.applyUiProjectionPatch(themeOnlyPatch(bad, true), c.editingRevision());
        check(c.saveEditingProject(QString::fromStdString(idxPath.string())),
              "save after out-of-range theme index");
        QJsonValue v = readPresentation(idxPath).value(QStringLiteral("theme"));
        check(v.toObject().value("designerThemeIndex").toInt() == 0,
              "out-of-range theme index rejected");

        bad["designerThemeIndex"] = QStringLiteral("1");   // 错误类型
        c.applyUiProjectionPatch(themeOnlyPatch(bad, true), c.editingRevision());
        check(c.saveEditingProject(QString::fromStdString(idxPath.string())),
              "save after string theme index");
        v = readPresentation(idxPath).value(QStringLiteral("theme"));
        check(v.toObject().value("designerThemeIndex").toInt() == 0,
              "wrong-type theme index rejected");

        check(!c.applyUiProjectionPatch(explicitThemeIndexPatch(2), goodRev - 1),
              "stale theme patch rejected");
        check(c.applyUiProjectionPatch(explicitThemeIndexPatch(2), c.editingRevision()),
              "legal theme patch applied");
        check(c.saveEditingProject(QString::fromStdString(idxPath.string())),
              "save after legal theme index");
        const QJsonObject finalTheme = readPresentation(idxPath).value(QStringLiteral("theme")).toObject();
        check(finalTheme.value("designerThemeIndex").toInt() == 2,
              "legal theme index 2 persisted");
        check(finalTheme.value("designerTarget").toString() == QStringLiteral("Designer"),
              "designerTarget preserved by legal theme edit");
    }

    // 9) 中文目录/中文文件名：Windows 下 QString → filesystem::path 必须走宽字符，
    //    否则普通用户把工程放在中文路径会打不开（真实可用性缺陷）。
    {
        const QString cnDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
            + QStringLiteral("/huayan-中文路径-")
            + QUuid::createUuid().toString(QUuid::WithoutBraces);
        check(QDir().mkpath(cnDir), "created Chinese-named temp directory");
        const QString cnPath = cnDir + QStringLiteral("/泵站监控-试用.hy");
        {
            ProjectDocumentController seed;
            check(seed.saveProject(cnPath, baseDocument()), "saved project to Chinese path");
        }
        ProjectDocumentController c;
        const QVariantMap loaded = c.loadProject(cnPath);
        const QString loadedId = loaded.value(QStringLiteral("project")).toMap()
                                     .value(QStringLiteral("projectId")).toString();
        check(!loadedId.isEmpty() && c.lastError().isEmpty()
              && c.beginEditing(loaded),
              "loaded project from Chinese path (wide-char filesystem path)");
        QFile::remove(cnPath);
        QDir().rmdir(cnDir);
    }

    std::cout << (g_failures == 0 ? "PROJECT-SETTINGS-CONTRACT PASS\n"
                                  : "PROJECT-SETTINGS-CONTRACT FAIL\n");
    return g_failures == 0 ? 0 : 1;
}
