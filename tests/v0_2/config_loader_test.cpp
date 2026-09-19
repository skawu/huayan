#include <huayan/foundation/config/Config.h>

#include <string>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *what)
{
    if (condition) {
        std::printf("  [PASS] %s\n", what);
    } else {
        std::printf("  [FAIL] %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main()
{
    // 设置测试用环境变量
#ifdef _WIN32
    (void)_putenv_s("HUAYAN_TEST_ROOT", "C:/srv");
    const std::string envRoot = "C:/srv";
#else
    (void)setenv("HUAYAN_TEST_ROOT", "/srv", 1);
    const std::string envRoot = "/srv";
#endif

    const char* json = R"({
        "serviceName": "demo",
        "storageRoot": "${HUAYAN_TEST_ROOT}/projects",
        "logLevel": "info",
        "healthCheckEnabled": true,
        "port": 8080,
        "ratio": 0.75,
        "nested": { "path": "${HUAYAN_TEST_ROOT}/nested" }
    })";

    auto cfg = huayan::foundation::config::Config::loadFromString(json);

    // 原始字符串读取（不展开）
    check(cfg.getString("serviceName") == "demo", "cfg.getString('serviceName') == 'demo'");
    check(cfg.getString("storageRoot") == "${HUAYAN_TEST_ROOT}/projects", "cfg.getString('storageRoot') == '${HUAYAN_TEST_ROOT}/projects'");
    check(cfg.getString("missing", "def") == "def", "cfg.getString('missing', 'def') == 'def'");

    // 环境变量展开
    check(cfg.getStringExpanded("storageRoot") == envRoot + "/projects", "cfg.getStringExpanded('storageRoot') == envRoot + '/projects'");
    check(cfg.getStringExpanded("nested.path") == envRoot + "/nested", "cfg.getStringExpanded('nested.path') == envRoot + '/nested'");

    // 类型化读取
    check(cfg.getBool("healthCheckEnabled") == true, "cfg.getBool('healthCheckEnabled') == true");
    check(cfg.getInt("port") == 8080, "cfg.getInt('port') == 8080");
    check(cfg.getDouble("ratio") == 0.75, "cfg.getDouble('ratio') == 0.75");

    // 默认值与 contains
    check(cfg.contains("serviceName"), "cfg.contains('serviceName')");
    check(!cfg.contains("missing"), "!cfg.contains('missing')");
    check(cfg.getInt("missing", 99) == 99, "cfg.getInt('missing', 99) == 99");
    check(cfg.getBool("missing", true) == true, "cfg.getBool('missing', true) == true");

    // 解析错误应抛异常
    bool threw = false;
    try {
        huayan::foundation::config::Config::loadFromString("{ not valid");
    } catch (const std::exception&) {
        threw = true;
    }
    check(threw, "threw");

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}
