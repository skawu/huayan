/// Huayan V0.4.0.0 — Real-time Data Service entry point.
///
/// Standalone C++20 microservice. No Qt dependency.
/// Command line:
///   huayan_realtime_service --broker tcp://host:port --data-dir /path
/// Defaults: broker = tcp://localhost:1883, data-dir = ./data

#include "DataCache.h"
#include "DiscoveryService.h"
#include "EventLoop.h"
#include "Forwarder.h"
#include "TagManager.h"

#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <fstream>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

using namespace huayan::realtime;

// Global for signal handler.
static EventLoop* g_eventLoop = nullptr;

static void signalHandler(int /*sig*/)
{
    if (g_eventLoop) g_eventLoop->stop();
}

static void printUsage(const char* prog)
{
    auto log = spdlog::get("realtime");
    if (!log) {
        spdlog::error("Usage: {} [OPTIONS]\n"
                      "  --broker   URI    MQTT broker URI (default: tcp://localhost:1883)\n"
                      "  --data-dir PATH   Data directory (default: ./data)\n"
                      "  --help            Show this help", prog);
    } else {
        log->info("Usage: {} [OPTIONS]\n"
                  "  --broker   URI    MQTT broker URI (default: tcp://localhost:1883)\n"
                  "  --data-dir PATH   Data directory (default: ./data)\n"
                  "  --help            Show this help", prog);
    }
}

int main(int argc, char* argv[])
{
    std::string brokerUri = "tcp://localhost:1883";
    std::string dataDir = "./data";

    // ── Parse CLI args (manual, no external dependency) ─────────
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
        if (arg == "--broker" && i + 1 < argc) {
            brokerUri = argv[++i];
        } else if (arg == "--data-dir" && i + 1 < argc) {
            dataDir = argv[++i];
        } else {
            auto log = spdlog::get("realtime");
            if (log) log->error("Unknown option: {}", arg);
            else spdlog::error("Unknown option: {}", arg);
            printUsage(argv[0]);
            return 1;
        }
    }

    // ── Setup structured logging ─────────────────────────────────
    auto logger = spdlog::stdout_color_mt("realtime");
    if (logger) {
        logger->set_pattern(
            "{\"timestamp\":\"%Y-%m-%dT%H:%M:%S.%eZ\","
            "\"level\":\"%^%l%$\","
            "\"logger\":\"%n\","
            "\"message\":\"%v\","
            "\"service\":\"huayan-realtime\","
            "\"version\":\"0.8.0.0\"}");
        logger->set_level(spdlog::level::trace);
    }

    auto log = spdlog::get("realtime");

    // ── Ensure data directory exists ────────────────────────────
    std::error_code ec;
    std::filesystem::create_directories(dataDir, ec);
    if (ec) {
        if (log) log->error("Failed to create data directory '{}': {}", dataDir, ec.message());
        else spdlog::error("Failed to create data directory '{}': {}", dataDir, ec.message());
        return 1;
    }

    if (log) {
        log->info("╔══════════════════════════════════════════════╗");
        log->info("║  Huayan Real-time Data Service  V0.4.0.0    ║");
        log->info("╠══════════════════════════════════════════════╣");
        log->info("║  Broker  : {}", brokerUri);
        log->info("║  Data Dir: {}", dataDir);
        log->info("╚══════════════════════════════════════════════╝");
    }

    // ── Core components ─────────────────────────────────────────
    TagManager tagManager;
    DataCache dataCache(1024); // 1024 entries per tag ring buffer

    // Register a few demo tags for development.
    tagManager.registerTag("plant1/boiler1/temperature", "float");
    tagManager.registerTag("plant1/boiler1/pressure", "float");
    tagManager.registerTag("plant1/boiler1/status", "bool");
    tagManager.registerTag("plant1/pump1/flow_rate", "float");
    tagManager.registerTag("plant1/pump1/runtime", "int");
    if (log) log->info("Registered {} demo tags.", tagManager.count());

    // Ensure DataCache has enough buffers.
    dataCache.ensureCapacity(tagManager.count());

    // ── Forwarder ───────────────────────────────────────────────
    Forwarder forwarder(brokerUri, "huayan-realtime-01");

    // Incoming messages: write to DataCache.
    forwarder.setMessageCallback([&](const std::string& topic, const std::string& payload) {
        if (log) log->info("RX {} => {}", topic, payload);

        // Extract tag path from topic: "huayan/v1/tags/{area}/{device}/{tag}"
        const std::string prefix = "huayan/v1/tags/";
        if (topic.size() > prefix.size() && topic.compare(0, prefix.size(), prefix) == 0) {
            std::string tagPath = topic.substr(prefix.size());
            auto entry = tagManager.query(tagPath);
            if (entry) {
                // Simple: store raw JSON as value, use current time as timestamp.
                auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                TagValue tv{now, payload};
                try {
                    dataCache.write(entry->id, tv);
                } catch (const std::exception& e) {
                    if (log) log->error("Write error: {}", e.what());
                }
            } else {
                if (log) log->warn("Unknown tag path: {}", tagPath);
            }
        }
    });

    // Connection status.
    forwarder.setConnectionCallback([&](bool connected) {
        if (connected) {
            if (log) log->info("MQTT connected. Subscribing to tag topics...");
            forwarder.subscribe("huayan/v1/tags/#", 1);
        }
    });

    if (!forwarder.connect()) {
        if (log) log->error("Failed to connect to MQTT broker. "
                            "Check that a broker is running at {}", brokerUri);
        // Don't exit — the service can still function without MQTT for local testing.
    }

    // ── Service Discovery (V0.5.0.0) ────────────────────────────
    DiscoveryService discovery(brokerUri,
                               "huayan-realtime-discovery",
                               "huayan-realtime",
                               "0.5.0.0");

    // Custom health callback: include tag count, cache stats, and dependency info.
    discovery.setHealthCallback([&]() -> std::string {
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        return "{\"status\":\"ok\","
               "\"uptime\":" + std::to_string(discovery.uptimeSec()) + ","
               "\"version\":\"0.5.0.0\","
               "\"tags\":" + std::to_string(tagManager.count()) + ","
               "\"cache_buffers\":" + std::to_string(dataCache.bufferCount()) + ","
               "\"dependencies\":{"
               "\"mqtt\":{\"connected\":" + (forwarder.isConnected() ? "true" : "false") + "}"
               "},"
               "\"timestamp\":" + std::to_string(now) + "}";
    });

    // Connect with retry (max 5 attempts, 3s apart).
    if (!discovery.connect(5, 3000)) {
        if (log) log->error("Discovery service failed to connect to MQTT broker. "
                            "Heartbeat and health check will be unavailable.");
    }

    // ── Event Loop ──────────────────────────────────────────────
    EventLoop eventLoop;
    g_eventLoop = &eventLoop;

    // Periodic status report every 30 seconds.
    eventLoop.addTimer(30000, [&]() {
        if (log) {
            log->info("Status — Tags: {} | Cache buffers: {} | MQTT: {}",
                      tagManager.count(),
                      dataCache.bufferCount(),
                      forwarder.isConnected() ? "connected" : "disconnected");
        }

        // Publish discovery heartbeat (V0.5.0.0).
        if (discovery.isConnected()) {
            discovery.publishHeartbeat();
        }
    });

    // Handle SIGINT/SIGTERM.
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    if (log) log->info("Starting event loop...");
    eventLoop.run();

    // ── Shutdown ────────────────────────────────────────────────
    if (log) log->info("Shutting down...");
    forwarder.disconnect();
    g_eventLoop = nullptr;

    if (log) log->info("Done.");
    spdlog::drop("realtime");
    return 0;
}
