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
#include <iostream>
#include <string>
#include <fstream>

using namespace huayan::realtime;

// Global for signal handler.
static EventLoop* g_eventLoop = nullptr;

static void signalHandler(int /*sig*/)
{
    if (g_eventLoop) g_eventLoop->stop();
}

static void printUsage(const char* prog)
{
    std::cerr << "Usage: " << prog << " [OPTIONS]\n"
              << "  --broker   URI    MQTT broker URI (default: tcp://localhost:1883)\n"
              << "  --data-dir PATH   Data directory (default: ./data)\n"
              << "  --help            Show this help\n";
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
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    // ── Ensure data directory exists ────────────────────────────
    std::error_code ec;
    std::filesystem::create_directories(dataDir, ec);
    if (ec) {
        std::cerr << "Failed to create data directory '" << dataDir << "': "
                  << ec.message() << std::endl;
        return 1;
    }

    std::cout << "╔══════════════════════════════════════════════╗\n"
              << "║  Huayan Real-time Data Service  V0.4.0.0    ║\n"
              << "╠══════════════════════════════════════════════╣\n"
              << "║  Broker  : " << brokerUri;
    for (size_t pad = brokerUri.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Data Dir: " << dataDir;
    for (size_t pad = dataDir.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "╚══════════════════════════════════════════════╝\n" << std::endl;

    // ── Core components ─────────────────────────────────────────
    TagManager tagManager;
    DataCache dataCache(1024); // 1024 entries per tag ring buffer

    // Register a few demo tags for development.
    tagManager.registerTag("plant1/boiler1/temperature", "float");
    tagManager.registerTag("plant1/boiler1/pressure", "float");
    tagManager.registerTag("plant1/boiler1/status", "bool");
    tagManager.registerTag("plant1/pump1/flow_rate", "float");
    tagManager.registerTag("plant1/pump1/runtime", "int");
    std::cout << "[Main] Registered " << tagManager.count() << " demo tags." << std::endl;

    // Ensure DataCache has enough buffers.
    dataCache.ensureCapacity(tagManager.count());

    // ── Forwarder ───────────────────────────────────────────────
    Forwarder forwarder(brokerUri, "huayan-realtime-01");

    // Incoming messages: write to DataCache.
    forwarder.setMessageCallback([&](const std::string& topic, const std::string& payload) {
        std::cout << "[Main] RX " << topic << " => " << payload << std::endl;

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
                    std::cerr << "[Main] Write error: " << e.what() << std::endl;
                }
            } else {
                std::cerr << "[Main] Unknown tag path: " << tagPath << std::endl;
            }
        }
    });

    // Connection status.
    forwarder.setConnectionCallback([&](bool connected) {
        if (connected) {
            std::cout << "[Main] MQTT connected. Subscribing to tag topics..." << std::endl;
            forwarder.subscribe("huayan/v1/tags/#", 1);
        }
    });

    if (!forwarder.connect()) {
        std::cerr << "[Main] Failed to connect to MQTT broker. "
                  << "Check that a broker is running at " << brokerUri << std::endl;
        // Don't exit — the service can still function without MQTT for local testing.
    }

    // ── Service Discovery (V0.5.0.0) ────────────────────────────
    DiscoveryService discovery(brokerUri,
                               "huayan-realtime-discovery",
                               "huayan-realtime",
                               "0.5.0.0");

    // Custom health callback: include tag count and cache stats.
    discovery.setHealthCallback([&]() -> std::string {
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        std::string status = forwarder.isConnected() ? "ok" : "degraded";
        return "{\"status\":\"" + status + "\","
               "\"uptime\":" + std::to_string(discovery.uptimeSec()) + ","
               "\"version\":\"0.5.0.0\","
               "\"tags\":" + std::to_string(tagManager.count()) + ","
               "\"cache_buffers\":" + std::to_string(dataCache.bufferCount()) + ","
               "\"mqtt_connected\":" + (forwarder.isConnected() ? "true" : "false") + ","
               "\"timestamp\":" + std::to_string(now) + "}";
    });

    // Connect with retry (max 5 attempts, 3s apart).
    if (!discovery.connect(5, 3000)) {
        std::cerr << "[Main] Discovery service failed to connect to MQTT broker. "
                  << "Heartbeat and health check will be unavailable." << std::endl;
    }

    // ── Event Loop ──────────────────────────────────────────────
    EventLoop eventLoop;
    g_eventLoop = &eventLoop;

    // Periodic status report every 30 seconds.
    eventLoop.addTimer(30000, [&]() {
        std::cout << "[Status] Tags: " << tagManager.count()
                  << " | Cache buffers: " << dataCache.bufferCount()
                  << " | MQTT: " << (forwarder.isConnected() ? "connected" : "disconnected")
                  << std::endl;

        // Publish discovery heartbeat (V0.5.0.0).
        if (discovery.isConnected()) {
            discovery.publishHeartbeat();
        }
    });

    // Handle SIGINT/SIGTERM.
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    std::cout << "[Main] Starting event loop..." << std::endl;
    eventLoop.run();

    // ── Shutdown ────────────────────────────────────────────────
    std::cout << "[Main] Shutting down..." << std::endl;
    forwarder.disconnect();
    g_eventLoop = nullptr;

    std::cout << "[Main] Done." << std::endl;
    return 0;
}
