#include <huayan/foundation/config/Config.h>

#include <cassert>
#include <string>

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
    assert(cfg.getString("serviceName") == "demo");
    assert(cfg.getString("storageRoot") == "${HUAYAN_TEST_ROOT}/projects");
    assert(cfg.getString("missing", "def") == "def");

    // 环境变量展开
    assert(cfg.getStringExpanded("storageRoot") == envRoot + "/projects");
    assert(cfg.getStringExpanded("nested.path") == envRoot + "/nested");

    // 类型化读取
    assert(cfg.getBool("healthCheckEnabled") == true);
    assert(cfg.getInt("port") == 8080);
    assert(cfg.getDouble("ratio") == 0.75);

    // 默认值与 contains
    assert(cfg.contains("serviceName"));
    assert(!cfg.contains("missing"));
    assert(cfg.getInt("missing", 99) == 99);
    assert(cfg.getBool("missing", true) == true);

    // 解析错误应抛异常
    bool threw = false;
    try {
        huayan::foundation::config::Config::loadFromString("{ not valid");
    } catch (const std::exception&) {
        threw = true;
    }
    assert(threw);

    return 0;
}
