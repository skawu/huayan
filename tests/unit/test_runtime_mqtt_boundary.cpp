/// Huayan 运行时 MQTT 边界扫描测试（Issue #1187）。
///
/// 两条硬边界：
///   1. src/adapters/** 不得依赖 Qt / QML；
///   2. apps/runtime/** 不得出现 paho-mqtt-cpp（mqtt/async_client.h、mqtt::*）
///      或 paho C 协议头，MQTT 会话只能存在于 Adapter 层。

#include <QtTest>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool isSourceFile(const fs::path &path)
{
    const std::string ext = path.extension().string();
    return ext == ".h" || ext == ".hpp" || ext == ".cpp" || ext == ".cc";
}

std::string readAll(const fs::path &path)
{
    std::ifstream stream(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

std::vector<fs::path> collectSources(const fs::path &root)
{
    std::vector<fs::path> result;
    if (!fs::exists(root)) {
        return result;
    }
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && isSourceFile(entry.path())) {
            result.push_back(entry.path());
        }
    }
    return result;
}

QString describe(const fs::path &path, const char *token)
{
    return QStringLiteral("%1 中出现被禁止的标记 \"%2\"")
        .arg(QString::fromStdString(path.string()), QString::fromLatin1(token));
}

} // namespace

class TestRuntimeMqttBoundary : public QObject {
    Q_OBJECT

private slots:
    void adaptersMustNotDependOnQt();
    void runtimeMustNotUsePahoMqttCpp();
    void adapterSourcesExist();
};

void TestRuntimeMqttBoundary::adapterSourcesExist()
{
    const fs::path adapters = fs::path(HUAYAN_SOURCE_DIR) / "src" / "adapters" / "mqtt";
    QVERIFY2(fs::exists(adapters), "src/adapters/mqtt 必须存在：MQTT 会话归属 Adapter 层");
    QVERIFY(!collectSources(adapters).empty());
}

void TestRuntimeMqttBoundary::adaptersMustNotDependOnQt()
{
    static const char *forbidden[] = {
        "#include <Q",
        "#include <Qt",
        "Q_OBJECT",
        "QObject",
        "QQmlEngine",
        "QQuick",
    };

    const fs::path adapters = fs::path(HUAYAN_SOURCE_DIR) / "src" / "adapters";
    const std::vector<fs::path> files = collectSources(adapters);
    QVERIFY(!files.empty());

    for (const fs::path &file : files) {
        const std::string text = readAll(file);
        for (const char *token : forbidden) {
            QVERIFY2(text.find(token) == std::string::npos,
                     qPrintable(describe(file, token)));
        }
    }
}

void TestRuntimeMqttBoundary::runtimeMustNotUsePahoMqttCpp()
{
    static const char *forbidden[] = {
        "mqtt/async_client.h",
        "mqtt/callback.h",
        "mqtt/connect_options.h",
        "paho-mqtt-cpp",
        "mqtt::async_client",
        "mqtt::callback",
        "mqtt::connect_options",
        "mqtt::exception",
        "MQTTAsync.h",
        "MQTTClient.h",
    };

    const fs::path runtime = fs::path(HUAYAN_SOURCE_DIR) / "apps" / "runtime";
    const std::vector<fs::path> files = collectSources(runtime);
    QVERIFY(!files.empty());

    for (const fs::path &file : files) {
        const std::string text = readAll(file);
        for (const char *token : forbidden) {
            QVERIFY2(text.find(token) == std::string::npos,
                     qPrintable(describe(file, token)));
        }
    }
}

QTEST_GUILESS_MAIN(TestRuntimeMqttBoundary)
#include "test_runtime_mqtt_boundary.moc"
