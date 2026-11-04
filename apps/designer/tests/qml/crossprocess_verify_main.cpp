// #1177 / #3073 跨 OS 进程保存—重启—恢复验证。
//
// 设计意图：与 Designer.Shell.SaveRestore（同进程内两个 controller 实例模拟重启）互补，
// 本程序由两个**独立 OS 进程**分别执行：先 `save` 落盘 .hy 并退出，再由全新进程 `load`
// 重新打开并断言 typed 绑定被完整恢复。进程边界 + 磁盘 .hy 是唯一的恢复契约，专门捕获
// 「同进程内存态掩盖了跨进程磁盘往返」类假 PASS。
//
// 证据边界：offscreen headless、无可见窗口、不干扰 Human 桌面；不等于真实桌面 GUI 交互。
//
// 使用：HuayanDesignerCrossProcess <save|load> <path.hy>

#include <QCoreApplication>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {

QVariantMap sampleProjectDocument()
{
    QVariantMap opts;
    opts[QStringLiteral("fallback")] = 1.28;
    opts[QStringLiteral("fallbackValue")] = 1.28;
    opts[QStringLiteral("valueType")] = QStringLiteral("double");

    QVariantMap bm;
    bm[QStringLiteral("id")] = QStringLiteral("bm.value");
    bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
    bm[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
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
    project[QStringLiteral("id")] = QStringLiteral("xproc-prj");
    project[QStringLiteral("pages")] = QVariantList() << page;

    QVariantMap document;
    document[QStringLiteral("project")] = project;
    document[QStringLiteral("documentVersion")] = QStringLiteral("1.0.0");
    return document;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s save|load <path>\n", argv[0]);
        return 2;
    }
    const QString mode = QString::fromUtf8(argv[1]);
    const QString path = QString::fromUtf8(argv[2]);

    QCoreApplication app(argc, argv);
    ProjectDocumentController controller;

    if (mode == QStringLiteral("save")) {
        const bool ok = controller.saveProject(path, sampleProjectDocument());
        std::fprintf(stdout, ok ? "XPROC SAVE OK\n" : "XPROC SAVE FAIL\n");
        return ok ? 0 : 1;
    }
    if (mode == QStringLiteral("load")) {
        const QVariantMap loaded = controller.loadProject(path);
        if (loaded.isEmpty()) {
            std::fprintf(stdout, "XPROC LOAD EMPTY (fail-closed)\n");
            return 1;
        }
        const QVariantList pages = loaded.value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        bool found = false;
        bool correctType = false;
        for (const QVariant& p : pages) {
            const QVariantMap pm = p.toMap();
            for (const QVariant& it : pm.value(QStringLiteral("items")).toList()) {
                const QVariantMap im = it.toMap();
                if (im.value(QStringLiteral("id")).toString() != QStringLiteral("w-1"))
                    continue;
                for (const QVariant& b : im.value(QStringLiteral("bindingModels")).toList()) {
                    const QVariantMap bm = b.toMap();
                    if (bm.value(QStringLiteral("targetProperty")).toString() != QStringLiteral("value"))
                        continue;
                    found = true;
                    const QVariantMap o = bm.value(QStringLiteral("options")).toMap();
                    correctType = (o.value(QStringLiteral("valueType")).toString()
                                      == QStringLiteral("double"))
                        && qAbs(o.value(QStringLiteral("fallback")).toDouble() - 1.28) < 1e-9;
                }
            }
        }
        std::fprintf(stdout, "XPROC LOAD found=%d correctType=%d\n", found ? 1 : 0,
                    correctType ? 1 : 0);
        return (found && correctType) ? 0 : 1;
    }
    std::fprintf(stderr, "unknown mode: %s\n", argv[1]);
    return 2;
}
