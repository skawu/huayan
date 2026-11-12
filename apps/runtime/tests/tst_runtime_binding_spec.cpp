// tst_runtime_binding_spec.cpp
//
// #1177 / PR #3077：Runtime 绑定规约构造的无头语义测试（QJSEngine，无需 GUI）。
// 验证点：
//  1) 结构化绑定的 transformExpression 必须穿过 buildBindingSpec 保留（旧错：被
//     normalizeBinding 剥离后于 registerBindings 读取归一化对象 → 静默丢失，落入
//     C++ 引擎分支，场景侧转换不执行）。输入 2、表达式 "value * 10" 预期 20。
//  2) sourcePath 必须保留（对照既有修复路径）。
//  3) convertBindingValue 宽松转换不得悄悄把 "false"→true、非法数字→NaN、
//     空串/null→0 进入真实显示；非法/质量缺失应回退（undefined）而非静默错误值。
//
// 本测试加载 BindingSpecBuilder.js（与 HyRuntimeScene.qml 同源的纯函数模块），
// 直接调用其 buildBindingSpec / convertBindingValue，断言真实代码路径的契约。

#include <QCoreApplication>
#include <QJSEngine>
#include <QJSValue>
#include <QFile>
#include <QTextStream>
#include <QString>
#include <cmath>
#include <cstdio>

#ifndef HUAYAN_BINDING_SPEC_JS_FALLBACK
#define HUAYAN_BINDING_SPEC_JS_FALLBACK ""
#endif

static int g_failures = 0;

static void check(bool cond, const char* msg)
{
    if (cond) {
        std::printf("PASS: %s\n", msg);
    } else {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

static QString loadJsSource(QCoreApplication& app, QString& usedPath)
{
    QString primary = "qrc:/apps/runtime/qml/app/BindingSpecBuilder.js";
    if (app.arguments().size() > 1) {
        primary = app.arguments().at(1);
    }
    QFile f(primary);
    if (!f.exists() && primary.startsWith("qrc:/") && strlen(HUAYAN_BINDING_SPEC_JS_FALLBACK) > 0) {
        f.setFileName(QString::fromUtf8(HUAYAN_BINDING_SPEC_JS_FALLBACK));
    }
    if (!f.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "cannot open BindingSpecBuilder.js at %s\n",
                     qPrintable(f.fileName()));
        return QString();
    }
    usedPath = f.fileName();
    return QTextStream(&f).readAll();
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    QString usedPath;
    const QString src = loadJsSource(app, usedPath);
    if (src.isEmpty()) {
        return 2;
    }

    QJSEngine engine;
    QJSValue evalResult = engine.evaluate(src, usedPath);
    if (evalResult.isError()) {
        std::fprintf(stderr, "evaluate BindingSpecBuilder.js error: %s\n",
                     qPrintable(evalResult.toString()));
        return 2;
    }

    QJSValue global = engine.globalObject();
    if (!global.hasProperty("buildBindingSpec") || !global.hasProperty("convertBindingValue")) {
        std::fprintf(stderr, "BindingSpecBuilder.js missing expected functions\n");
        return 2;
    }

    // ── 1) 结构化绑定 transformExpression 保真（核心红/绿）──────────────────────
    QJSValue entry = engine.newObject();
    entry.setProperty("tag", "pressure");
    entry.setProperty("sourcePath", "engineeringValue");
    entry.setProperty("transformExpression", "value * 10");
    entry.setProperty("fromStructuredModel", true);
    entry.setProperty("modelId", "m1");
    entry.setProperty("targetProperty", "value");

    QJSValue componentMeta = engine.newObject();
    QJSValue bindable = engine.newObject();
    bindable.setProperty("value", "double");
    componentMeta.setProperty("bindableProperties", bindable);

    QJSValueList buildArgs;
    buildArgs << entry << QJSValue("value") << componentMeta;
    QJSValue spec = global.property("buildBindingSpec").call(buildArgs);
    if (spec.isError()) {
        std::fprintf(stderr, "buildBindingSpec error: %s\n", qPrintable(spec.toString()));
        return 2;
    }

    const QString te = spec.property("transformExpression").toString();
    check(te == "value * 10",
          "structured transformExpression survives buildBindingSpec (not silently dropped)");

    const QString sp = spec.property("sourcePath").toString();
    check(sp == "engineeringValue", "sourcePath survives buildBindingSpec");

    // 应用保留的表达式：输入 2 预期 20（仅测试侧验证 end-to-end 意图，非产品执行路径）
    if (!te.isEmpty()) {
        QJSValue fn = engine.evaluate("(function(value){ return (" + te + "); })");
        if (fn.isError()) {
            check(false, "preserved transform must be a valid expression");
        } else {
            QJSValue applied = fn.call(QJSValueList() << QJSValue(2.0));
            const bool ok = !applied.isError() && !std::isnan(applied.toNumber());
            check(ok && std::fabs(applied.toNumber() - 20.0) < 1e-9,
                  "preserved transform applies: input 2 -> 20");
        }
    } else {
        // 表达式被丢弃时，端到端应用必然失败——由上方 transformExpression 断言覆盖
        check(false, "preserved transform applies: input 2 -> 20 (transform was dropped)");
    }

    // ── 3) convertBindingValue 宽松转换负例（不得静默错误值）────────────────────
    QJSValue cbv = global.property("convertBindingValue");

    // "false" 字符串必须映射为布尔 false，而非 Boolean("false")=true
    QJSValue r1 = cbv.call(QJSValueList() << QJSValue("false") << QJSValue("bool"));
    check(r1.toBool() == false,
          "convertBindingValue('false','bool') == false (not Boolean('false')=true)");

    // 非法数字不得静默成 NaN：返回 undefined 交由质量门/fallback，而非污染显示。
    QJSValue r2 = cbv.call(QJSValueList() << QJSValue("not-a-number") << QJSValue("number"));
    check(r2.isUndefined(),
          "convertBindingValue('not-a-number','number') returns undefined, not silent NaN");

    // 空串 / null 不得静默成 0：返回 undefined 交由质量门/fallback。
    QJSValue r3 = cbv.call(QJSValueList() << QJSValue("") << QJSValue("number"));
    check(r3.isUndefined(),
          "convertBindingValue('','number') returns undefined, not silent 0");

    QJSValue r4 = cbv.call(QJSValueList() << QJSValue(QJSValue::NullValue) << QJSValue("number"));
    check(r4.isUndefined(),
          "convertBindingValue(null,'number') returns undefined, not silent 0");

    // 合法数字与布尔仍正确
    QJSValue r5 = cbv.call(QJSValueList() << QJSValue("42") << QJSValue("number"));
    check(r5.toNumber() == 42.0, "convertBindingValue('42','number') == 42");
    QJSValue r6 = cbv.call(QJSValueList() << QJSValue("true") << QJSValue("bool"));
    check(r6.toBool() == true, "convertBindingValue('true','bool') == true");

    // ── 4) buildBindingSpec 失效语义：缺失源 / 非可绑定属性 必须 fail-closed ──
    // 4a) 无源 tag 的绑定条目 → null（缺失源不得静默生成绑定，落入错误执行分支）
    QJSValue noTag = engine.newObject();
    noTag.setProperty("sourcePath", "value");
    noTag.setProperty("targetProperty", "value");
    QJSValueList argsNoTag;
    argsNoTag << noTag << QJSValue("value") << componentMeta;
    QJSValue specNoTag = global.property("buildBindingSpec").call(argsNoTag);
    check(specNoTag.isNull(),
          "buildBindingSpec with no tag -> null (missing source fails closed)");

    // 4b) 绑定到组件未暴露的属性 → null（非可绑定/phantom 属性不得生成绑定；
    //     对齐条款③：组件仅接受其真实暴露的属性，禁止静默 phantom 绑定）
    QJSValue phantom = engine.newObject();
    phantom.setProperty("tag", "pressure");
    phantom.setProperty("sourcePath", "value");
    phantom.setProperty("targetProperty", "nonexistentProp");
    QJSValueList argsPhantom;
    argsPhantom << phantom << QJSValue("nonexistentProp") << componentMeta;
    QJSValue specPhantom = global.property("buildBindingSpec").call(argsPhantom);
    check(specPhantom.isNull(),
          "buildBindingSpec to non-bindable property -> null (no phantom binding)");

    // 4c) 空串作 bool 不得静默成 true/false：返回 undefined 交由质量门/fallback
    QJSValue r7 = cbv.call(QJSValueList() << QJSValue("") << QJSValue("bool"));
    check(r7.isUndefined(),
          "convertBindingValue('','bool') returns undefined, not silent true/false");

    if (g_failures == 0) {
        std::printf("ALL BINDING-SPEC CHECKS PASSED\n");
        return 0;
    }
    std::fprintf(stderr, "%d BINDING-SPEC CHECK(S) FAILED\n", g_failures);
    return 1;
}
