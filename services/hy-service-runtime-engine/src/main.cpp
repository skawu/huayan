#include <huayan/domain/runtime/RuntimeModels.h>
#include "RuntimeRepository.h"
#include "RuntimeServiceImpl.h"
#include "RuntimePackageOperatorCli.h"
#include <huayan/foundation/config/ServiceConfig.h>
#include "schema_wiring.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace {
std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }
struct ServiceConfig {
    std::string serviceName{"hy-service-runtime-engine"};
    std::string runtimeRoot{"/userdata/huayan/runtime/engine"};
    std::string instanceRoot{"/userdata/huayan/runtime/engine/instances"};
    std::string contextRoot{"/userdata/huayan/runtime/engine/contexts"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-engine"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.runtimeRoot = provider.get("runtime.engine.runtimeRoot",
        "HUAYAN_RUNTIME_ENGINE_ROOT", c.runtimeRoot);
    c.instanceRoot = provider.get("runtime.engine.instanceRoot",
        "HUAYAN_RUNTIME_ENGINE_INSTANCE_ROOT", c.instanceRoot);
    c.contextRoot = provider.get("runtime.engine.contextRoot",
        "HUAYAN_RUNTIME_ENGINE_CONTEXT_ROOT", c.contextRoot);
    c.tempRoot = provider.get("runtime.engine.tempRoot",
        "HUAYAN_RUNTIME_ENGINE_TEMP_ROOT", c.tempRoot);
    c.logLevel = provider.get("runtime.engine.logLevel",
        "HUAYAN_RUNTIME_ENGINE_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "runtimeRoot=" << c.runtimeRoot << '\n'
              << "instanceRoot=" << c.instanceRoot << '\n'
              << "contextRoot=" << c.contextRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "healthCheckEnabled=" << (c.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    // One-shot package/environment actions do not launch the long-lived service
    // and never pretend that activation alone starts industrial execution.
    if (argc > 1 && std::string_view(argv[1]) == "runtime-package") {
#ifdef _WIN32
        // Windows CRT narrow argv is encoded using the process ANSI code
        // page, not guaranteed UTF-8. QProcess supplies a Unicode command
        // line; reconstruct UTF-8 arguments explicitly so fs::u8path in
        // RuntimePackageOperatorCli safely handles Chinese workstation names
        // and non-ASCII RuntimePackage directory names.
        int wideArgc = 0;
        LPWSTR* wideArgv = CommandLineToArgvW(GetCommandLineW(), &wideArgc);
        if (!wideArgv || wideArgc < 2) {
            if (wideArgv) LocalFree(wideArgv);
            std::cerr << "status=invalid_unicode_arguments\\n";
            return 2;
        }
        std::vector<std::string> utf8Args;
        utf8Args.reserve(static_cast<std::size_t>(wideArgc));
        for (int i = 0; i < wideArgc; ++i) {
            const int bytes = WideCharToMultiByte(
                CP_UTF8, WC_ERR_INVALID_CHARS, wideArgv[i], -1,
                nullptr, 0, nullptr, nullptr);
            if (bytes <= 0) {
                LocalFree(wideArgv);
                std::cerr << "status=invalid_unicode_arguments\\n";
                return 2;
            }
            std::string encoded(static_cast<std::size_t>(bytes), '\\0');
            if (WideCharToMultiByte(
                    CP_UTF8, WC_ERR_INVALID_CHARS, wideArgv[i], -1,
                    encoded.data(), bytes, nullptr, nullptr) != bytes) {
                LocalFree(wideArgv);
                std::cerr << "status=invalid_unicode_arguments\\n";
                return 2;
            }
            encoded.pop_back(); // the UTF-8 terminator belongs to argv storage
            utf8Args.push_back(std::move(encoded));
        }
        LocalFree(wideArgv);
        std::vector<char*> utf8Argv;
        utf8Argv.reserve(utf8Args.size());
        for (auto& value : utf8Args)
            utf8Argv.push_back(value.data());
        return huayan::service::runtimeengine::runRuntimePackageOperator(
            static_cast<int>(utf8Argv.size()), utf8Argv.data());
#else
        return huayan::service::runtimeengine::runRuntimePackageOperator(argc, argv);
#endif
    }
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);
    try {
        auto cfg = loadConfig();
        if (cli.printConfig) {
            printConfig(cfg);
            return 0;
        }
        if (cli.healthCheck) {
            std::cout << cfg.serviceName << " health=ready\n";
            return 0;
        }

        auto repo = std::make_shared<huayan::infrastructure::runtime::RuntimeRepository>(
            cfg.instanceRoot, cfg.contextRoot);
        auto svc  = std::make_shared<huayan::infrastructure::runtime::RuntimeServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
    huayan::service::runtimeengine::runSchemaWiringSelfCheck();
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-runtime-engine failed: " << ex.what() << '\n';
        return 1;
    }
}
