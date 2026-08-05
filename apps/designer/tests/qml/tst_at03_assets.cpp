#include <QGuiApplication>
#include <QtQuickTest>
#include <QDir>
#include <QByteArray>

// AT-03 QML 原语与状态矩阵测试（QtQuickTest）。
// 通过 qrc 导入 Huayan.Designer.Assets 模块，验证 HyIcon / HyAssetLoader /
// HyIndustrialGlyph / HySemanticState 的导入、状态矩阵与非颜色提示。

int main(int argc, char** argv)
{
    // 将 qrc 根加入 QML 导入路径，使 Huayan.Designer.Assets 模块（位于
    // qrc:/Huayan/Designer/Assets）可被 QtQuickTest 引擎解析。
    qputenv("QML2_IMPORT_PATH", "qrc:/");
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HuayanDesigner.At03Assets.Test"));

    // 本 Qt 6.8 的 quick_test_main 签名为
    //   int quick_test_main(int, char**, const char* name, const char* sourceDir)
    // name 决定扫描的测试文件名（tst_<name>.qml）；sourceDir 取当前工作目录
    // （CMake 将 WORKING_DIRECTORY 指向 tests/qml/at03，其中含 tst_at03_assets.qml）。
    return quick_test_main(argc, argv, "at03_assets", ".");
}
