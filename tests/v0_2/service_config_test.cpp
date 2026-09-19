#include <huayan/foundation/config/ServiceConfig.h>

#include <cstdlib>
#include <string>
#ifdef _WIN32
#include <process.h>
#define HUAYAN_SETENV(n, v) _putenv_s(n, v)
#else
#define HUAYAN_SETENV(n, v) setenv(n, v, 1)
#endif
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


namespace {

void setTestEnvironment(const char* name, const char* value)
{
#ifdef _WIN32
    const int result = _putenv_s(name, value);
#else
    const int result = setenv(name, value, 1);
#endif
    check(result == 0, "result == 0");
}

} // namespace

int main()
{
    using huayan::foundation::config::ServiceConfigProvider;

    // 未设置 HUAYAN_CONFIG_FILE 时退化为纯环境变量行为
    setTestEnvironment("HUAYAN_TEST_SVC_STR", "from-env");
    setTestEnvironment("HUAYAN_TEST_SVC_INT", "42");
    setTestEnvironment("HUAYAN_TEST_SVC_BOOL", "true");

    {
        ServiceConfigProvider p;
        check(p.get("svc.str", "HUAYAN_TEST_SVC_STR", "def") == "from-env", "p.get('svc.str', 'HUAYAN_TEST_SVC_STR', 'def') == 'from-env'");
        check(p.getInt("svc.int", "HUAYAN_TEST_SVC_INT", 0) == 42, "p.getInt('svc.int', 'HUAYAN_TEST_SVC_INT', 0) == 42");
        check(p.getBool("svc.bool", "HUAYAN_TEST_SVC_BOOL", false) == true, "p.getBool('svc.bool', 'HUAYAN_TEST_SVC_BOOL', false) == true");
        // 默认值（环境变量未设置）
        check(p.get("svc.missing", "HUAYAN_TEST_SVC_MISSING", "fallback") == "fallback", "p.get('svc.missing', 'HUAYAN_TEST_SVC_MISSING', 'fallback') == 'fallback'");
        check(p.getInt("svc.missing", "HUAYAN_TEST_SVC_MISSING_I", 7) == 7, "p.getInt('svc.missing', 'HUAYAN_TEST_SVC_MISSING_I', 7) == 7");
        check(p.getBool("svc.missing", "HUAYAN_TEST_SVC_MISSING_B", true) == true, "p.getBool('svc.missing', 'HUAYAN_TEST_SVC_MISSING_B', true) == true");
    }

    // 非法数字保留默认
    setTestEnvironment("HUAYAN_TEST_SVC_BADINT", "not-a-number");
    {
        ServiceConfigProvider p;
        check(p.getInt("svc.int", "HUAYAN_TEST_SVC_BADINT", 99) == 99, "p.getInt('svc.int', 'HUAYAN_TEST_SVC_BADINT', 99) == 99");
    }

    // 命令行解析
    {
        const char* argv[] = {"svc", "--health-check"};
        auto cli = huayan::foundation::config::parseServiceCli(2, const_cast<char**>(argv));
        check(cli.healthCheck, "cli.healthCheck");
        check(!cli.printConfig, "!cli.printConfig");
    }
    {
        const char* argv[] = {"svc", "--print-config"};
        auto cli = huayan::foundation::config::parseServiceCli(2, const_cast<char**>(argv));
        check(!cli.healthCheck, "!cli.healthCheck");
        check(cli.printConfig, "cli.printConfig");
    }

    if (g_failures == 0) {
        std::printf("== ALL PASS ==\n");
        return 0;
    }
    std::printf("== FAILURES: %d ==\n", g_failures);
    return 1;
}
