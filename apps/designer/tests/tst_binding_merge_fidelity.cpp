// #3073 / #1177 ENG-P0：C++ 合并器字段保真反例测试。
//
// 直接驱动真实 ProjectDocumentController 的 saveProject/loadProject，
// 覆盖「目标文件已存在 → 读回 canonical 基线 → mergeUiEditsIntoCanonicalPresentation
// → foldItemSimpleBindingsIntoBindingModels」合并路径。
//
// 反例（folding 不得丢失/篡改正式 bindingModels 中、而简单 bindings 投影未表达的字段）：
//   * enabled=false            —— folding 不得把它翻转为 true；
//   * 非空 transformExpression —— folding 不得把它清空；
//   * 数值回退值 fallbackValue:0 —— folding 不得丢弃数值型回退；
//   * 稳定绑定 id              —— 重开/再保存不得产生新 id（避免重复模型）；
//   * 未知扩展字段             —— item / binding model 上的非契约字段不得被剥离。
//
// 不依赖 Qt GUI；全部走 C++ canonical 持久化事实源。

#include "projectdocumentcontroller.h"

#include <QFile>
#include <QMetaType>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& what)
{
    if (condition) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cout << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

std::filesystem::path makeTempRoot(const char* tag)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan-3073-") + tag + "-"
           + std::to_string(std::rand()));
    std::filesystem::create_directories(root);
    return root;
}

// 取出重开后的绑定模型（按 widget id + targetProperty）。
QVariantMap findModel(const QVariantMap& loadedProject,
                      const QString& widgetId, const QString& tp)
{
    const QVariantList pages = loadedProject.value(QStringLiteral("pages")).toList();
    for (const QVariant& pv : pages) {
        const QVariantMap page = pv.toMap();
        const QVariantList items = page.value(QStringLiteral("items")).toList();
        for (const QVariant& iv : items) {
            const QVariantMap item = iv.toMap();
            if (item.value(QStringLiteral("id")).toString() != widgetId) continue;
            const QVariantList bms = item.value(QStringLiteral("bindingModels")).toList();
            for (const QVariant& bv : bms) {
                const QVariantMap bm = bv.toMap();
                if (bm.value(QStringLiteral("targetProperty")).toString() == tp)
                    return bm;
            }
        }
    }
    return QVariantMap();
}

// 构造带全部反例字段的 QML 形状 document。
QVariantMap buildDocument()
{
    QVariantMap binding;
    binding[QStringLiteral("id")] = QStringLiteral("metric-pressure-binding-alarmState");
    binding[QStringLiteral("targetProperty")] = QStringLiteral("alarmState");
    binding[QStringLiteral("sourceType")] = QStringLiteral("tag");
    binding[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
    binding[QStringLiteral("sourcePath")] = QStringLiteral("value");
    binding[QStringLiteral("transformExpression")] = QStringLiteral("x * 2");
    binding[QStringLiteral("enabled")] = false;
    QVariantMap opts;
    opts[QStringLiteral("fallbackValue")] = 0.0;       // 数值回退值
    opts[QStringLiteral("valueType")] = QStringLiteral("double");
    binding[QStringLiteral("options")] = opts;
    binding[QStringLiteral("customModelFlag")] = true;  // 未知扩展字段

    QVariantList bindingModels;
    bindingModels.append(binding);

    QVariantMap item;
    item[QStringLiteral("id")] = QStringLiteral("metric-pressure");
    item[QStringLiteral("type")] = QStringLiteral("widget");
    item[QStringLiteral("bindingModels")] = bindingModels;
    // 简单 bindings 投影：只含 bindings 编辑关心的字段，刻意不含 enabled/transform/options
    // （模拟真实「正式模型带这些字段、而简单投影不含」的情形）。
    QVariantList simpleBindings;
    QVariantMap sb;
    sb[QStringLiteral("targetProperty")] = QStringLiteral("alarmState");
    sb[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
    simpleBindings.append(sb);
    item[QStringLiteral("bindings")] = simpleBindings;
    item[QStringLiteral("customItemFlag")] = true;      // 未知扩展字段

    QVariantList items;
    items.append(item);

    // 第二项：全新绑定（无既有正式 bindingModels），仅经简单 bindings 投影建立。
    // 覆盖「无既有模型 → foldItem 新建正式模型」路径：不得因缺 enabled 而误判禁用，
    // 也不得丢失 sourceRef。
    QVariantMap item2;
    item2[QStringLiteral("id")] = QStringLiteral("flow-meter");
    item2[QStringLiteral("type")] = QStringLiteral("widget");
    QVariantList simple2;
    QVariantMap sb2;
    sb2[QStringLiteral("targetProperty")] = QStringLiteral("flow");
    sb2[QStringLiteral("sourceRef")] = QStringLiteral("flow.tag");
    simple2.append(sb2);
    item2[QStringLiteral("bindings")] = simple2;

    items.append(item2);

    QVariantMap page;
    page[QStringLiteral("id")] = QStringLiteral("canvas");
    page[QStringLiteral("title")] = QStringLiteral("Monitor");
    page[QStringLiteral("items")] = items;

    QVariantList pages;
    pages.append(page);

    QVariantMap project;
    project[QStringLiteral("name")] = QStringLiteral("merge-fidelity");
    project[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    project[QStringLiteral("pages")] = pages;

    QVariantMap document;
    document[QStringLiteral("project")] = project;
    document[QStringLiteral("documentVersion")] = QStringLiteral("1.0.0");
    return document;
}

}  // namespace

int main()
{
    std::cout << "== #3073 C++ binding merge field-fidelity ==\n";

    const auto root = makeTempRoot("merge");
    const auto target = root / "merge-fidelity.hy";

    ProjectDocumentController controller;
    const QVariantMap document = buildDocument();

    // 1) 首次保存（目标不存在 → 直接 canonical 落盘）。
    const bool saved1 = controller.saveProject(
        QString::fromStdString(target.string()), document);
    check(saved1, "first saveProject succeeds");
    check(QFile::exists(QString::fromStdString(target.string())),
          "first save produced the target file");

    // 2) 首次保存后重开：字段应当完整。
    {
        const QVariantMap loaded = controller.loadProject(
            QString::fromStdString(target.string()));
        const QVariantMap proj = loaded.value(QStringLiteral("project")).toMap();
        const QVariantMap bm = findModel(proj,
            QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
        check(!bm.isEmpty(), "first reopen: alarmState model present");
        check(bm.value(QStringLiteral("enabled")).toBool() == false,
              "first reopen: enabled=false preserved");
        check(bm.value(QStringLiteral("transformExpression")).toString()
                  == QStringLiteral("x * 2"),
              "first reopen: transformExpression preserved");
        check(qAbs(bm.value(QStringLiteral("options")).toMap()
                  .value(QStringLiteral("fallbackValue")).toDouble()) < 1e-9,
              "first reopen: numeric fallbackValue 0 preserved");
        check(bm.value(QStringLiteral("id")).toString()
                  == QStringLiteral("metric-pressure-binding-alarmState"),
              "first reopen: stable binding id");
        check(bm.value(QStringLiteral("customModelFlag")).toBool() == true,
              "first reopen: unknown model extension flag preserved");
        const QVariantMap item = [&]() -> QVariantMap {
            const QVariantList pages = proj.value(QStringLiteral("pages")).toList();
            for (const QVariant& pv : pages) {
                const QVariantMap p = pv.toMap();
                for (const QVariant& iv : p.value(QStringLiteral("items")).toList()) {
                    const QVariantMap it = iv.toMap();
                    if (it.value(QStringLiteral("id")).toString()
                            == QStringLiteral("metric-pressure")) return it;
                }
            }
            return QVariantMap();
        }();
        check(item.value(QStringLiteral("customItemFlag")).toBool() == true,
              "first reopen: unknown item extension flag preserved");

        // 全新绑定（仅简单投影）：foldItem 新建正式模型，不得误禁、不得丢 sourceRef。
        const QVariantMap newBm = findModel(proj,
            QStringLiteral("flow-meter"), QStringLiteral("flow"));
        check(!newBm.isEmpty(), "first reopen: newly-created formal model exists");
        check(newBm.value(QStringLiteral("sourceRef")).toString()
                  == QStringLiteral("flow.tag"),
              "first reopen: new binding sourceRef preserved");
        check(newBm.value(QStringLiteral("enabled"), QVariant(true)).toBool() == true,
              "first reopen: new binding defaults to enabled (not disabled)");
    }

    // 3) 关键反例：再次保存（目标已存在 → 走基线合并 + foldItem 路径）。
    //    合并必须以 UI 的正式 bindingModels 为准，foldItem 不得篡改/丢弃
    //    正式模型中、而简单 bindings 投影未表达的字段。
    const bool saved2 = controller.saveProject(
        QString::fromStdString(target.string()), document);
    check(saved2, "second saveProject (merge path) succeeds");

    // 4) 合并保存后重开：字段必须仍然完整（不得被 foldItem 翻转/清空/丢弃）。
    {
        const QVariantMap loaded = controller.loadProject(
            QString::fromStdString(target.string()));
        const QVariantMap proj = loaded.value(QStringLiteral("project")).toMap();
        const QVariantMap bm = findModel(proj,
            QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
        check(!bm.isEmpty(), "merge reopen: alarmState model present");
        check(bm.value(QStringLiteral("enabled")).toBool() == false,
              "merge reopen: enabled=false NOT flipped to true");
        check(bm.value(QStringLiteral("transformExpression")).toString()
                  == QStringLiteral("x * 2"),
              "merge reopen: transformExpression NOT cleared");
        check(qAbs(bm.value(QStringLiteral("options")).toMap()
                  .value(QStringLiteral("fallbackValue")).toDouble()) < 1e-9,
              "merge reopen: numeric fallbackValue 0 preserved");
        check(bm.value(QStringLiteral("id")).toString()
                  == QStringLiteral("metric-pressure-binding-alarmState"),
              "merge reopen: stable binding id (no duplicate model)");
        check(bm.value(QStringLiteral("customModelFlag")).toBool() == true,
              "merge reopen: unknown model extension flag preserved");
        const QVariantMap item = [&]() -> QVariantMap {
            const QVariantList pages = proj.value(QStringLiteral("pages")).toList();
            for (const QVariant& pv : pages) {
                const QVariantMap p = pv.toMap();
                for (const QVariant& iv : p.value(QStringLiteral("items")).toList()) {
                    const QVariantMap it = iv.toMap();
                    if (it.value(QStringLiteral("id")).toString()
                            == QStringLiteral("metric-pressure")) return it;
                }
            }
            return QVariantMap();
        }();
        check(item.value(QStringLiteral("customItemFlag")).toBool() == true,
              "merge reopen: unknown item extension flag preserved");

        // 全新绑定（仅简单投影）经合并路径：仍应存在且未误禁、未丢 sourceRef。
        const QVariantMap newBm = findModel(proj,
            QStringLiteral("flow-meter"), QStringLiteral("flow"));
        check(!newBm.isEmpty(), "merge reopen: newly-created formal model exists");
        check(newBm.value(QStringLiteral("sourceRef")).toString()
                  == QStringLiteral("flow.tag"),
              "merge reopen: new binding sourceRef preserved");
        check(newBm.value(QStringLiteral("enabled"), QVariant(true)).toBool() == true,
              "merge reopen: new binding defaults to enabled (not disabled)");
    }

    // 5) #3073 R3 反例：绕过 UI 层，直接向 C++ 保存层注入「正式 valueType 与 fallback 矛盾」
    //    的简单绑定投影。canonical 正式模型的 options.valueType=double 是硬类型事实源；
    //    折叠层不得把字符串/布尔/数组写进 numeric 绑定的 fallback，否则磁盘出现
    //    「valueType=double + fallback="oops"」自相矛盾的数据。
    //    删掉 foldItemSimpleBindingsIntoBindingModels 的类型守卫，下面的断言就会 FAIL。
    {
        const auto typeRoot = makeTempRoot("merge-types");
        const auto typeTarget = typeRoot / "contradiction.hy";
        const QString typePath = QString::fromStdString(typeTarget.string());

        QVariantMap formalOpts;
        formalOpts[QStringLiteral("fallback")] = 1.28;
        formalOpts[QStringLiteral("fallbackValue")] = 1.28;
        formalOpts[QStringLiteral("valueType")] = QStringLiteral("double");
        QVariantMap formal;
        formal[QStringLiteral("id")] = QStringLiteral("bm.numeric");
        formal[QStringLiteral("targetProperty")] = QStringLiteral("value");
        formal[QStringLiteral("sourceType")] = QStringLiteral("tag");
        formal[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
        formal[QStringLiteral("sourcePath")] = QStringLiteral("value");
        formal[QStringLiteral("options")] = formalOpts;

        // 矛盾投影 1：字符串型 fallback 注入 numeric 绑定。
        QVariantMap badString;
        badString[QStringLiteral("targetProperty")] = QStringLiteral("value");
        badString[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
        badString[QStringLiteral("fallbackValue")] = QStringLiteral("oops");
        // 矛盾投影 2：布尔型 fallback 注入 numeric 绑定。
        QVariantMap badBool;
        badBool[QStringLiteral("targetProperty")] = QStringLiteral("value");
        badBool[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
        badBool[QStringLiteral("fallbackValue")] = true;
        // 矛盾投影 3：数组/对象型 fallback 不是合法回退值，任何类型下都不得写入。
        QVariantMap badArray;
        badArray[QStringLiteral("targetProperty")] = QStringLiteral("value");
        badArray[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
        badArray[QStringLiteral("fallbackValue")] = QVariantList() << 1 << 2;

        const QVariantList contradictions = { badString, badBool, badArray };
        for (int i = 0; i < contradictions.size(); ++i) {
            QVariantMap item;
            item[QStringLiteral("id")] = QStringLiteral("metric-pressure");
            item[QStringLiteral("type")] = QStringLiteral("widget");
            item[QStringLiteral("bindingModels")] = QVariantList() << formal;
            item[QStringLiteral("bindings")] = QVariantList() << contradictions.at(i);
            QVariantMap page;
            page[QStringLiteral("id")] = QStringLiteral("canvas");
            page[QStringLiteral("title")] = QStringLiteral("TypeGuard");
            page[QStringLiteral("items")] = QVariantList() << item;
            QVariantMap project;
            project[QStringLiteral("name")] = QStringLiteral("type-guard");
            project[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
            project[QStringLiteral("pages")] = QVariantList() << page;
            QVariantMap document;
            document[QStringLiteral("project")] = project;
            document[QStringLiteral("documentVersion")] = QStringLiteral("1.0.0");

            const bool saved = controller.saveProject(typePath, document);
            const QVariantMap loaded = controller.loadProject(typePath);
            const QVariantMap bm = findModel(loaded.value(QStringLiteral("project")).toMap(),
                QStringLiteral("metric-pressure"), QStringLiteral("value"));
            const QVariantMap opts = bm.value(QStringLiteral("options")).toMap();
            const QVariant fb = opts.value(QStringLiteral("fallback"));
            const QVariant fbMirror = opts.value(QStringLiteral("fallbackValue"));
            const bool numericFallback = (fb.typeId() == QMetaType::Double || fb.typeId() == QMetaType::Int)
                && (fbMirror.typeId() == QMetaType::Double || fbMirror.typeId() == QMetaType::Int);
            check(saved && !bm.isEmpty()
                      && opts.value(QStringLiteral("valueType")).toString() == QStringLiteral("double")
                      && numericFallback && qAbs(fb.toDouble() - 1.28) < 1e-9,
                  "R3 type-guard: contradictory injected fallback #" + std::to_string(i + 1)
                      + " rejected in C++ fold (numeric fallback preserved, no contradictory pair)");
        }
        std::filesystem::remove_all(typeRoot);
    }

    std::filesystem::remove_all(root);

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    return g_failures == 0 ? 0 : 1;
}
