// #1177 / #3073 跨 OS 进程保存—重启—恢复验证（合并前验证版）。
//
// 设计意图：捕获「同进程内存态掩盖跨进程磁盘往返」与「固定路径残留导致假通过」两类风险。
// 主进程（ctest 直接调用，无 mode 参数）创建唯一 QTemporaryDir，并以 QProcess 派生两个真正独立的
// OS 子进程：（1）save 落盘 .hy 后退出；（2）load 全新进程重新打开并做**严格磁盘 JSON**断言。
// QTemporaryDir 每次运行唯一、自动清理，彻底消除 build 目录里固定路径 .hy 残留造成的假 PASS。
//
// 严格断言（load 子进程同时做两层校验，均须通过）：
//   1) 磁盘原始 JSON（不用 QVariant 擦拭类型）：工程身份 metadata.name、binding id、sourceRef、
//      valueType=="double"、fallback 为 JSON 原生 number（isDouble），值 == 1.28；
//   2) 正式 ProjectDocumentController::loadProject() 恢复：经真实 Controller 反序列化后，工程身份、
//      binding id、sourceRef、valueType 与 fallback 数值类型（QMetaType::Double，非字符串）均一致。
//
// 负例：
//   - 保存失败时加载必须失败（坏路径 / 不可写目录）；
//   - 把磁盘 fallback 由数值 1.28 改为字符串 "1.28" 后，加载必须失败（类型契约被破坏）。
//
// 证据边界：offscreen headless、无可见窗口、不干扰 Human 桌面；不等于真实桌面 GUI 交互。
//
// 使用：HuayanDesignerCrossProcess [selftest|save <path>|load <path>]

#include <QCoreApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QFile>
#include <QDir>
#include <QMetaType>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {

const QString kBindingId = QStringLiteral("bm.value");
const QString kSourceRef = QStringLiteral("pressure");

QVariantMap sampleProjectDocument()
{
    QVariantMap opts;
    opts[QStringLiteral("fallback")] = 1.28;
    opts[QStringLiteral("fallbackValue")] = 1.28;
    opts[QStringLiteral("valueType")] = QStringLiteral("double");

    QVariantMap bm;
    bm[QStringLiteral("id")] = kBindingId;
    bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
    bm[QStringLiteral("sourceRef")] = kSourceRef;
    bm[QStringLiteral("sourcePath")] = QStringLiteral("value");
    bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bm[QStringLiteral("enabled")] = true;
    bm[QStringLiteral("options")] = opts;

    QVariantMap item;
    item[QStringLiteral("id")] = QStringLiteral("w-1");
    item[QStringLiteral("type")] = QStringLiteral("widget");
    item[QStringLiteral("title")] = QStringLiteral("Pump");
    item[QStringLiteral("x")] = 0;
    item[QStringLiteral("y")] = 0;
    item[QStringLiteral("width")] = 320;
    item[QStringLiteral("height")] = 200;
    item[QStringLiteral("bindingModels")] = QVariantList() << bm;
    item[QStringLiteral("bindings")] = QVariantList();
    item[QStringLiteral("designerSourceUri")] = QStringLiteral("app://widget/pump");
    item[QStringLiteral("runtimeSourceUri")] = QStringLiteral("app://widget/pump");

    QVariantMap page;
    page[QStringLiteral("id")] = QStringLiteral("P1");
    page[QStringLiteral("title")] = QStringLiteral("P1");
    page[QStringLiteral("items")] = QVariantList() << item;

    QVariantMap project;
    project[QStringLiteral("name")] = QStringLiteral("xproc");
    project[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    project[QStringLiteral("pages")] = QVariantList() << page;

    QVariantMap document;
    document[QStringLiteral("project")] = project;
    document[QStringLiteral("documentVersion")] = QStringLiteral("1.0.0");
    return document;
}

bool controller_save(const QString& path)
{
    ProjectDocumentController controller;
    const QVariantMap doc = sampleProjectDocument();
    return controller.saveProject(path, doc);
}

// 读磁盘原始 JSON 并做严格断言：工程身份、binding id/sourceRef、valueType 与 fallback 原生数值类型。
// 磁盘真实结构：root.content.presentation.pages[].items[].bindingModels[]；工程身份在 metadata.name。
bool verifyLoadedFile(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("metadata")).toObject()
            .value(QStringLiteral("name")).toString() != QStringLiteral("xproc"))
        return false;   // 工程身份与保存时一致
    const QJsonObject content = root.value(QStringLiteral("content")).toObject();
    const QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
    const QJsonArray pages = presentation.value(QStringLiteral("pages")).toArray();
    for (const QJsonValue& pv : pages) {
        const QJsonArray items = pv.toObject().value(QStringLiteral("items")).toArray();
        for (const QJsonValue& iv : items) {
            const QJsonArray bms = iv.toObject().value(QStringLiteral("bindingModels")).toArray();
            for (const QJsonValue& bv : bms) {
                const QJsonObject bm = bv.toObject();
                if (bm.value(QStringLiteral("targetProperty")).toString() != QStringLiteral("value"))
                    continue;
                if (bm.value(QStringLiteral("id")).toString() != kBindingId)
                    return false;
                if (bm.value(QStringLiteral("sourceRef")).toString() != kSourceRef)
                    return false;
                const QJsonObject opts = bm.value(QStringLiteral("options")).toObject();
                if (opts.value(QStringLiteral("valueType")).toString() != QStringLiteral("double"))
                    return false;
                // 严禁仅靠 toDouble()：必须用 JSON 原生 number 类型判定。
                const QJsonValue fb = opts.value(QStringLiteral("fallback"));
                if (!fb.isDouble() || qAbs(fb.toDouble() - 1.28) >= 1e-9)
                    return false;
                return true;
            }
        }
    }
    return false;
}

// 在正式 Controller 恢复出的 QVariantMap 中定位指定 targetProperty 的 bindingModel。
QVariantMap findBindingModel(const QVariantMap& project, const QString& tp)
{
    const QVariantList pages = project.value(QStringLiteral("pages")).toList();
    for (const QVariant& pv : pages) {
        const QVariantMap page = pv.toMap();
        const QVariantList items = page.value(QStringLiteral("items")).toList();
        for (const QVariant& iv : items) {
            const QVariantMap item = iv.toMap();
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

// 经正式 ProjectDocumentController::loadProject() 恢复后的断言：验证 Controller 反序列化未擦拭数值类型。
// 工程身份、binding id、sourceRef、valueType 与 fallback 数值类型（QMetaType::Double，非字符串）均须一致。
bool verifyLoadedViaController(const QVariantMap& doc)
{
    const QVariantMap project = doc.value(QStringLiteral("project")).toMap();
    if (project.value(QStringLiteral("name")).toString() != QStringLiteral("xproc"))
        return false;   // 工程身份
    const QVariantMap bm = findBindingModel(project, QStringLiteral("value"));
    if (bm.isEmpty()) return false;
    if (bm.value(QStringLiteral("id")).toString() != kBindingId) return false;
    if (bm.value(QStringLiteral("sourceRef")).toString() != kSourceRef) return false;
    const QVariantMap opts = bm.value(QStringLiteral("options")).toMap();
    if (opts.value(QStringLiteral("valueType")).toString() != QStringLiteral("double"))
        return false;
    // 正式 Controller 必须把磁盘数值 1.28 恢复为数值类型，而非把字符串 "1.28" 静默接受为数值。
    const auto isNumeric = [](const QVariant& v) {
        return v.userType() == QMetaType::Double || v.userType() == QMetaType::Float
            || v.userType() == QMetaType::Int || v.userType() == QMetaType::LongLong
            || v.userType() == QMetaType::UInt || v.userType() == QMetaType::ULongLong;
    };
    const QVariant fb = opts.value(QStringLiteral("fallback"));
    const QVariant fbv = opts.value(QStringLiteral("fallbackValue"));
    if (!isNumeric(fb) || !isNumeric(fbv)) return false;
    if (qAbs(fb.toDouble() - 1.28) >= 1e-9) return false;
    if (qAbs(fbv.toDouble() - 1.28) >= 1e-9) return false;
    return true;
}

// 派生子进程并返回其退出码。语义：0=正常成功；1=子进程正常退出且主动应用拒绝（负例期望）；
// -1=启动失败；-2=超时（未在时限内退出）；-3=非正常退出（崩溃/被杀死）。负例必须要求返回码 == 1，
// 启动失败/超时/崩溃都不能算负例通过；正例必须要求返回码 == 0。
int runChild(const QString& selfPath, const QStringList& args, QProcess& proc)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
    proc.setProgram(selfPath);
    proc.setArguments(args);
    proc.setProcessEnvironment(env);
    proc.start();
    if (!proc.waitForStarted(30000)) {
        std::fprintf(stderr, "XPROC child start failed: %s\n",
                     qPrintable(args.join(QLatin1Char(' '))));
        return -1;   // 启动失败
    }
    if (!proc.waitForFinished(30000)) {
        std::fprintf(stderr, "XPROC child timeout (no normal exit): %s\n",
                     qPrintable(args.join(QLatin1Char(' '))));
        return -2;   // 超时：子进程未在时限内退出
    }
    if (proc.exitStatus() != QProcess::NormalExit) {
        std::fprintf(stderr, "XPROC child abnormal exit (crashed): %s\n",
                     qPrintable(args.join(QLatin1Char(' '))));
        return -3;   // 崩溃 / 被信号杀死（非正常退出）
    }
    return proc.exitCode();
}

// 主进程：自包含地派生 save/load 两个独立 OS 子进程，并验证两个负例。返回 0 仅当全部通过。
int selfTest(const QString& selfPath)
{
    QTemporaryDir dir;
    if (!dir.isValid()) {
        std::fprintf(stderr, "XPROC tmpdir invalid\n");
        return 1;
    }
    const QString hy = dir.filePath(QStringLiteral("xproc.hy"));

    // 正例：save 子进程落盘 → load 子进程严格校验恢复。
    QProcess saveProc;
    const int saveRc = runChild(selfPath, QStringList() << QStringLiteral("save") << hy, saveProc);
    if (saveRc != 0) {
        std::fprintf(stdout, "XPROC NEG: save child failed (rc=%d)\n", saveRc);
        return 1;
    }
    QProcess loadProc;
    const int loadRc = runChild(selfPath, QStringList() << QStringLiteral("load") << hy, loadProc);
    if (loadRc != 0) {
        std::fprintf(stdout, "XPROC NEG: load child failed on valid file (rc=%d)\n", loadRc);
        return 1;
    }

    // 负例 B：把磁盘 fallback 由数值 1.28 改为字符串 "1.28" → 加载必须失败。
    {
        QFile f(hy);
        if (!f.open(QIODevice::ReadOnly)) return 1;
        QJsonParseError perr{};
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &perr);
        f.close();
        if (perr.error != QJsonParseError::NoError) return 1;
        QJsonObject root = doc.object();
        QJsonObject content = root.value(QStringLiteral("content")).toObject();
        QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
        QJsonArray pages = presentation.value(QStringLiteral("pages")).toArray();
        QJsonArray items = pages.first().toObject().value(QStringLiteral("items")).toArray();
        QJsonArray bms = items.first().toObject().value(QStringLiteral("bindingModels")).toArray();
        QJsonObject bm = bms.first().toObject();
        QJsonObject opts = bm.value(QStringLiteral("options")).toObject();
        opts.insert(QStringLiteral("fallback"), QStringLiteral("1.28"));   // 数值 → 字符串
        opts.insert(QStringLiteral("fallbackValue"), QStringLiteral("1.28"));
        bm.insert(QStringLiteral("options"), opts);
        bms.replace(0, bm);
        items.first() = items.first().toObject();   // 保持
        // 重建层级
        QJsonObject itemObj = items.first().toObject();
        itemObj.insert(QStringLiteral("bindingModels"), bms);
        items.replace(0, itemObj);
        QJsonObject pageObj = pages.first().toObject();
        pageObj.insert(QStringLiteral("items"), items);
        pages.replace(0, pageObj);
        presentation.insert(QStringLiteral("pages"), pages);
        content.insert(QStringLiteral("presentation"), presentation);
        root.insert(QStringLiteral("content"), content);
        doc.setObject(root);   // 关键：把变异后的 root 写回 doc，否则 toJson 仍输出原文档
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)
                || f.write(doc.toJson()) < 0) return 1;
        f.close();
        QProcess badLoad;
        const int badRc = runChild(selfPath, QStringList() << QStringLiteral("load") << hy, badLoad);
        // 负例必须通过：子进程须正常退出且返回应用拒绝码 1。启动失败/超时/崩溃（-1/-2/-3）不算通过。
        if (badRc != 1) {
            std::fprintf(stdout, "XPROC NEG-B FAIL: string fallback must be rejected with exit code 1 (got rc=%d)\n", badRc);
            return 1;
        }
    }

    // 负例 A：保存到不可写/不存在的目录 → save 失败；随后 load 该路径也必须失败。
    {
        const QString badPath = dir.filePath(QStringLiteral("missing_dir/xproc.hy"));
        QProcess badSave;
        const int bsRc = runChild(selfPath, QStringList() << QStringLiteral("save") << badPath, badSave);
        // 负例必须通过：子进程须正常退出且返回应用拒绝码 1。启动失败/超时/崩溃（-1/-2/-3）不算通过。
        if (bsRc != 1) {
            std::fprintf(stdout, "XPROC NEG-A FAIL: save to bad path must reject with exit code 1 (got rc=%d)\n", bsRc);
            return 1;
        }
        QProcess badLoad;
        const int blRc = runChild(selfPath, QStringList() << QStringLiteral("load") << badPath, badLoad);
        if (blRc != 1) {
            std::fprintf(stdout, "XPROC NEG-A FAIL: load of missing file must reject with exit code 1 (got rc=%d)\n", blRc);
            return 1;
        }
    }

    std::fprintf(stdout, "XPROC SELFTEST OK (positive + 2 negative cases)\n");
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    const QStringList args = ([] (int c, char** v) {
        QStringList l; for (int i = 0; i < c; ++i) l.append(QString::fromUtf8(v[i])); return l;
    })(argc, argv);

    QCoreApplication app(argc, argv);

    // 自编排模式（ctest 默认调用，无 mode 参数）：派生子进程并验证负例。
    if (args.size() <= 1 || args[1] == QStringLiteral("selftest"))
        return selfTest(app.applicationFilePath());

    const QString mode = args[1];
    const QString path = (args.size() >= 3) ? args[2] : QString();

    if (mode == QStringLiteral("save")) {
        const bool ok = controller_save(path);
        std::fprintf(stdout, ok ? "XPROC SAVE OK\n" : "XPROC SAVE FAIL\n");
        return ok ? 0 : 1;
    }
    if (mode == QStringLiteral("load")) {
        // 1) 严格磁盘原始 JSON 原生类型断言（不依赖 Controller 擦拭）。
        const bool rawOk = verifyLoadedFile(path);
        // 2) 正式 ProjectDocumentController::loadProject() 恢复断言（验证 Controller 反序列化）。
        ProjectDocumentController controller;
        const QVariantMap loaded = controller.loadProject(path);
        const bool ctrlOk = verifyLoadedViaController(loaded);
        const bool ok = rawOk && ctrlOk;
        std::fprintf(stdout, ok ? "XPROC LOAD OK\n" : "XPROC LOAD FAIL\n");
        if (!ok)
            std::fprintf(stderr, "XPROC LOAD rawOk=%d ctrlOk=%d\n", rawOk ? 1 : 0, ctrlOk ? 1 : 0);
        return ok ? 0 : 1;
    }
    std::fprintf(stderr, "unknown mode: %s\n", argv[1]);
    return 2;
}
