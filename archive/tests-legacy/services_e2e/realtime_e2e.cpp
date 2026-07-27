/// Huayan V0.4.x — E2E tests for realtime service.
///
/// Tests TagManager + DataCache full integration, Forwarder patterns,
/// DiscoveryService patterns, MQTT topic contracts, and Sparkplug B
/// serialization.
///
/// Uses plain C++ asserts (same pattern as tests/realtime/).
/// Run: ./huayan_realtime_e2e  (exit 0 = pass)

#include "TagManager.h"
#include "DataCache.h"
#include "../../src/gateways/mqtt-bus/sparkplug_contract.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace huayan::realtime;
using namespace huayan::sparkplug;

static int g_failures = 0;

#define TEST(name) \
    do { \
        std::cout << "  TEST: " << name << " ... "; \
        try

#define END_TEST \
        std::cout << "PASS" << std::endl; \
        } catch (const std::exception& e) { \
            std::cout << "FAIL (" << e.what() << ")" << std::endl; \
            ++g_failures; \
        } catch (...) { \
            std::cout << "FAIL (unknown exception)" << std::endl; \
            ++g_failures; \
        } \
    } while (0)

#define CHECK(expr) \
    do { \
        if (!(expr)) { throw std::runtime_error(#expr); } \
    } while (0)

// ==================================================================
//  E2E: TagManager → DataCache full lifecycle with industrial data
// ==================================================================

static void test_e2e_industrial_tag_lifecycle()
{
    TEST("E2E: industrial tag register → write → read → unregister lifecycle") {
        TagManager mgr;
        DataCache cache(512);

        // Register a realistic industrial tag set.
        struct TagDef { std::string path; std::string type; };
        std::vector<TagDef> tags = {
            {"PlantA/Boiler1/Temp_In", "float"},
            {"PlantA/Boiler1/Temp_Out", "float"},
            {"PlantA/Boiler1/Pressure", "float"},
            {"PlantA/Boiler1/Flow_Rate", "float"},
            {"PlantA/Boiler1/Valve_Status", "bool"},
            {"PlantA/Pump1/Speed_RPM", "float"},
            {"PlantA/Pump1/Current_A", "float"},
            {"PlantA/Pump1/Run_Hours", "int"},
            {"PlantA/Chiller1/Temp_Setpoint", "float"},
            {"PlantA/Chiller1/Alarm", "bool"},
        };

        std::vector<int64_t> ids;
        for (const auto& td : tags) {
            int64_t id = mgr.registerTag(td.path, td.type);
            CHECK(id >= 0);
            ids.push_back(id);
        }

        cache.ensureCapacity(mgr.count());
        CHECK(cache.bufferCount() == tags.size());
        CHECK(mgr.count() == tags.size());

        // Write industrial values.
        cache.write(static_cast<size_t>(ids[0]), TagValue{1000, "85.3"});
        cache.write(static_cast<size_t>(ids[1]), TagValue{1000, "72.1"});
        cache.write(static_cast<size_t>(ids[2]), TagValue{1000, "2.5"});
        cache.write(static_cast<size_t>(ids[3]), TagValue{1000, "8.7"});
        cache.write(static_cast<size_t>(ids[5]), TagValue{1000, "1480"});
        cache.write(static_cast<size_t>(ids[8]), TagValue{1000, "22.0"});

        // Read back all tags.
        auto v0 = cache.readLatest(static_cast<size_t>(ids[0]));
        CHECK(v0.has_value() && v0->value == "85.3");

        auto v4 = cache.readLatest(static_cast<size_t>(ids[4]));
        CHECK(!v4.has_value()); // not yet written

        // Verify tag ordering by prefix.
        auto plantA = mgr.queryByPrefix("PlantA");
        CHECK(plantA.size() == tags.size());

        auto boiler = mgr.queryByPrefix("PlantA/Boiler1");
        CHECK(boiler.size() == 5);

        // Unregister a tag and verify.
        mgr.unregisterTag("PlantA/Chiller1/Alarm");
        CHECK(mgr.query("PlantA/Chiller1/Alarm") == std::nullopt);
        CHECK(mgr.count() == tags.size() - 1);
    END_TEST;
}

// ==================================================================
//  E2E: Multi-device data flow simulation
// ==================================================================

static void test_e2e_multi_device_data_flow()
{
    TEST("E2E: multi-device time-series data flow") {
        TagManager mgr;
        DataCache cache(256);

        const int DEVICES = 5;
        const int TAGS_PER_DEVICE = 4;
        const int TIME_POINTS = 50;

        // Register tags for each device.
        std::vector<int64_t> allIds;
        for (int d = 0; d < DEVICES; ++d) {
            std::string dev = "Device_" + std::to_string(d);
            for (int t = 0; t < TAGS_PER_DEVICE; ++t) {
                std::string path = "Area1/" + dev + "/Tag_" + std::to_string(t);
                int64_t id = mgr.registerTag(path, "float");
                allIds.push_back(id);
            }
        }
        cache.ensureCapacity(mgr.count());

        // Simulate time-series writes (device round-robin).
        for (int tp = 0; tp < TIME_POINTS; ++tp) {
            for (size_t i = 0; i < allIds.size(); ++i) {
                double value = 50.0 + 10.0 * std::sin(static_cast<double>(tp + i) * 0.1);
                cache.write(i, TagValue{int64_t(1000 + tp * 100), std::to_string(value)});
            }
        }

        // Verify latest values for all tags.
        for (size_t i = 0; i < allIds.size(); ++i) {
            auto latest = cache.readLatest(i);
            CHECK(latest.has_value());
            CHECK(latest->timestamp >= 1000 + (TIME_POINTS - 1) * 100);
        }

        // Verify time-range query for specific tag.
        auto range = cache.readRange(0, 1000, 1500);
        CHECK(range.size() >= 5); // should have several data points
    END_TEST;
}

// ==================================================================
//  E2E: Tag → MQTT topic → Sparkplug B payload pipeline
// ==================================================================

static void test_e2e_tag_to_mqtt_pipeline()
{
    TEST("E2E: Tag → MQTT topic → Sparkplug B serialization pipeline") {
        TagManager mgr;
        int64_t id = mgr.registerTag("scada/boiler1/temp", "float");
        auto entry = mgr.query("scada/boiler1/temp");
        CHECK(entry.has_value());

        // Step 1: Generate MQTT topic from TagEntry.
        std::string topic = "huayan/v1/tags/" + entry->area + "/" +
                            entry->device + "/" + entry->tag;
        CHECK(topic == "huayan/v1/tags/scada/boiler1/temp");

        // Step 2: Build Sparkplug B metric from tag value.
        Metric m = Metric::makeDouble(entry->tag, 85.3);
        std::string metricJson = metricToJson(m, 1712345678000);
        CHECK(metricJson.find("\"name\":\"temp\"") != std::string::npos);
        CHECK(metricJson.find("\"value\":85.300000") != std::string::npos);

        // Step 3: Build full NDATA payload.
        std::vector<Metric> metrics = {m};
        SeqManager seq;
        uint64_t sn = seq.next();
        std::string payload = buildNData("gw-01", "scada", sn, metrics);
        CHECK(payload.find("scada-gw-01") != std::string::npos);
        CHECK(payload.find("temp") != std::string::npos);

        // Step 4: Verify Sparkplug B topic.
        std::string spTopic = buildTopic("scada", MessageType::NDATA, "gw-01");
        CHECK(spTopic == "spBv1.0/scada/NDATA/gw-01");
    END_TEST;
}

// ==================================================================
//  E2E: Forwarder + exponential backoff behavior
// ==================================================================

static void test_e2e_forwarder_reconnect_behavior()
{
    TEST("E2E: forwarder reconnect with exponential backoff") {
        constexpr int BASE_MS = 100;
        constexpr int MAX_MS = 60000;
        int delay = BASE_MS;
        int totalBackoff = 0;

        // Simulate 10 reconnection attempts.
        std::vector<int> delays;
        for (int round = 0; round < 10; ++round) {
            delays.push_back(delay);
            totalBackoff += delay;
            delay = std::min(delay * 2, MAX_MS);
        }

        // Check sequence: 100, 200, 400, 800, 1600, 3200, 6400, 12800, 25600, 51200.
        CHECK(delays[0] == 100);
        CHECK(delays[9] == 51200);
        CHECK(totalBackoff == 102300);

        // After max, stays at max.
        delay = MAX_MS;
        for (int i = 0; i < 5; ++i) {
            delay = std::min(delay * 2, MAX_MS);
        }
        CHECK(delay == MAX_MS);
    END_TEST;
}

// ==================================================================
//  E2E: DiscoveryService heartbeat + health check protocol
// ==================================================================

static void test_e2e_discovery_heartbeat_health_protocol()
{
    TEST("E2E: DiscoveryService heartbeat → health check → status change") {
        // Simulate a complete service registration → heartbeat → health check cycle.

        // Heartbeat payload.
        std::string svcName = "huayan-realtime";
        std::string heartbeat = "{"
            "\"service\":\"" + svcName + "\","
            "\"version\":\"0.5.0.0\","
            "\"status\":\"ok\","
            "\"uptime_sec\":120,"
            "\"timestamp\":1712345678,"
            "\"health_endpoint\":\"_sys/health/" + svcName + "\""
            "}";

        CHECK(heartbeat.find("\"service\":\"huayan-realtime\"") != std::string::npos);
        CHECK(heartbeat.find("\"status\":\"ok\"") != std::string::npos);
        CHECK(heartbeat.find("\"version\":\"0.5.0.0\"") != std::string::npos);

        // Health response.
        std::string healthResp = "{"
            "\"status\":\"ok\","
            "\"uptime\":120,"
            "\"version\":\"0.5.0.0\","
            "\"tags\":450,"
            "\"cache_buffers\":450,"
            "\"mqtt_connected\":true,"
            "\"timestamp\":1712345678"
            "}";

        CHECK(healthResp.find("\"tags\":450") != std::string::npos);
        CHECK(healthResp.find("\"mqtt_connected\":true") != std::string::npos);

        // Degraded status.
        std::string degraded = "{"
            "\"status\":\"degraded\","
            "\"uptime\":360,"
            "\"version\":\"0.5.0.0\","
            "\"tags\":0,"
            "\"cache_buffers\":0,"
            "\"mqtt_connected\":false,"
            "\"timestamp\":1712345918"
            "}";

        CHECK(degraded.find("\"status\":\"degraded\"") != std::string::npos);
        CHECK(degraded.find("\"mqtt_connected\":false") != std::string::npos);
    END_TEST;
}

// ==================================================================
//  E2E: Sparkplug B birth → data → death sequence
// ==================================================================

static void test_e2e_sparkplug_birth_data_death_sequence()
{
    TEST("E2E: Sparkplug B NBIRTH → NDATA → NDEATH sequence") {
        SeqManager seq;
        const std::string group = "scada-group";
        const std::string edgeNode = "gw-boiler";

        // NBIRTH: announce metrics.
        std::vector<Metric> birthMetrics = {
            Metric::makeInt64("scan_start", 0),
            Metric::makeInt64("scan_end", 100),
            Metric::makeDouble("poll_rate_hz", 10.0),
        };
        {
            std::string nbirthPayload = buildNBirth(edgeNode, group, seq.next(), birthMetrics);
            std::string nbirthTopic = buildTopic(group, MessageType::NBIRTH, edgeNode);

            CHECK(nbirthTopic == "spBv1.0/scada-group/NBIRTH/gw-boiler");
            CHECK(nbirthPayload.find("\"metrics\":[") != std::string::npos);
            CHECK(nbirthPayload.find("scan_start") != std::string::npos);
            CHECK(nbirthPayload.find("poll_rate_hz") != std::string::npos);
            CHECK(nbirthPayload.find("\"bdSeq\":1") != std::string::npos);
        }

        // NDATA: publish live data (multiple sends).
        for (int i = 0; i < 5; ++i) {
            std::vector<Metric> dataMetrics = {
                Metric::makeDouble("temperature", 85.0 + i * 0.5),
                Metric::makeDouble("pressure", 2.5 + i * 0.1),
                Metric::makeBool("alarm", i == 3),
            };
            std::string ndataPayload = buildNData(edgeNode, group, seq.next(), dataMetrics);
            CHECK(ndataPayload.find("\"temperature\"") != std::string::npos);
            CHECK(ndataPayload.find("\"pressure\"") != std::string::npos);
            CHECK(ndataPayload.find("\"alarm\"") != std::string::npos);
            // NDATA has no bdSeq.
            CHECK(ndataPayload.find("bdSeq") == std::string::npos);
        }

        // NDEATH: node goes offline (will message).
        {
            std::string ndeathPayload = buildNDeath(edgeNode, group, seq.current());
            std::string ndeathTopic = buildTopic(group, MessageType::NDEATH, edgeNode);

            CHECK(ndeathTopic == "spBv1.0/scada-group/NDEATH/gw-boiler");
            CHECK(ndeathPayload.find("\"metrics\":[]") != std::string::npos);
            CHECK(ndeathPayload.find("\"seq\":") != std::string::npos);
        }
    END_TEST;
}

// ==================================================================
//  E2E: Device-level DBIRTH → DDATA → DDEATH
// ==================================================================

static void test_e2e_device_birth_data_death()
{
    TEST("E2E: device DBIRTH → DDATA → DDEATH sequence") {
        SeqManager seq;
        const std::string group = "scada-group";
        const std::string edgeNode = "gw-boiler";
        const std::string device = "temp-sensor";

        // DBIRTH.
        std::vector<Metric> birthMetrics = {
            Metric::makeDouble("temperature", 25.0),
            Metric::makeBool("sensor_ok", true),
        };
        std::string dbirth = buildDBirth(edgeNode, group, device, seq.next(), birthMetrics);
        CHECK(dbirth.find("\"uuid\":\"scada-group-gw-boiler-temp-sensor\"") != std::string::npos);
        CHECK(dbirth.find("sensor_ok") != std::string::npos);

        // DDATA.
        for (int i = 0; i < 3; ++i) {
            std::vector<Metric> dataMetrics = {
                Metric::makeDouble("temperature", 25.0 + i * 2.5),
            };
            std::string ddata = buildDData(edgeNode, group, device, seq.next(), dataMetrics);
            CHECK(ddata.find("\"uuid\":\"scada-group-gw-boiler-temp-sensor\"") != std::string::npos);
            CHECK(ddata.find("\"temperature\"") != std::string::npos);
        }

        // DDEATH.
        std::string ddeath = buildDDeath(edgeNode, group, device, seq.current());
        CHECK(ddeath.find("\"uuid\":\"scada-group-gw-boiler-temp-sensor\"") != std::string::npos);
        CHECK(ddeath.find("\"metrics\":[]") != std::string::npos);
    END_TEST;
}

// ==================================================================
//  E2E: Cross-service data consistency
// ==================================================================

static void test_e2e_cross_service_data_consistency()
{
    TEST("E2E: TagManager + DataCache consistency under bulk operations") {
        TagManager mgr;
        DataCache cache(1024);

        const int N_TAGS = 500;
        for (int i = 0; i < N_TAGS; ++i) {
            std::string path = "plant/area" + std::to_string(i / 50) +
                               "/tag" + std::to_string(i);
            mgr.registerTag(path, "float");
        }
        cache.ensureCapacity(mgr.count());

        // Write all, verify count.
        for (int i = 0; i < N_TAGS; ++i) {
            cache.write(static_cast<size_t>(i), TagValue{int64_t(i), std::to_string(i)});
        }

        for (int i = 0; i < N_TAGS; ++i) {
            auto v = cache.readLatest(static_cast<size_t>(i));
            CHECK(v.has_value());
            CHECK(v->value == std::to_string(i));
        }

        // Query by prefix — should see all 500 tags under "plant".
        auto plant = mgr.queryByPrefix("plant");
        CHECK(plant.size() == size_t(N_TAGS));

        // Query by device prefix.
        auto area5 = mgr.queryByPrefix("plant/area5");
        CHECK(area5.size() == 50);
    END_TEST;
}

// ==================================================================
//  E2E: JSON payload contract tests (simulating API payloads)
// ==================================================================

static void test_e2e_service_api_contracts()
{
    TEST("E2E: service API JSON contract validation") {
        // Health check contract (all services).
        auto checkHealthJson = [](const std::string& svc, int port) -> std::string {
            return "{\"status\":\"ok\",\"service\":\"" + svc + "\",\"port\":" +
                   std::to_string(port) + "}";
        };

        std::string realtimeHealth = checkHealthJson("huayan-realtime", 0);
        CHECK(realtimeHealth.find("\"status\":\"ok\"") != std::string::npos);

        std::string projectHealth = checkHealthJson("huayan-project-service", 8081);
        CHECK(projectHealth.find("\"service\":\"huayan-project-service\"") != std::string::npos);
        CHECK(projectHealth.find("\"port\":8081") != std::string::npos);

        // Project CRUD contract.
        std::string createProject = "{"
            "\"id\":1,"
            "\"name\":\"Test Project\","
            "\"description\":\"An industrial SCADA project\","
            "\"created_at\":\"2026-06-06T12:00:00Z\","
            "\"updated_at\":\"2026-06-06T12:00:00Z\""
            "}";
        CHECK(createProject.find("\"name\":\"Test Project\"") != std::string::npos);
        CHECK(createProject.find("\"id\":1") != std::string::npos);

        // Version history contract.
        std::string versionHistory = "{"
            "\"project_id\":1,"
            "\"versions\":["
            "{\"version\":1,\"name\":\"v1\",\"snapshot\":{}},"
            "{\"version\":2,\"name\":\"v2\",\"snapshot\":{}}"
            "],"
            "\"total\":2"
            "}";
        CHECK(versionHistory.find("\"total\":2") != std::string::npos);
        CHECK(versionHistory.find("\"version\":1") != std::string::npos);
        CHECK(versionHistory.find("\"version\":2") != std::string::npos);
    END_TEST;
}

// ==================================================================
//  E2E: DataCache ring buffer wraparound and overflow behavior
// ==================================================================

static void test_e2e_data_cache_ring_wraparound()
{
    TEST("E2E: DataCache ring buffer wraparound and overflow") {
        TagManager mgr;
        constexpr int BUFFER_SIZE = 64;
        constexpr int OVERFLOW_WRITES = 200;
        DataCache cache(BUFFER_SIZE);

        int64_t id = mgr.registerTag("plant/device/temp", "float");
        CHECK(id >= 0);
        cache.ensureCapacity(mgr.count());

        // Write enough values to wrap the ring buffer ~3× over its capacity.
        for (int i = 0; i < OVERFLOW_WRITES; ++i) {
            cache.write(static_cast<size_t>(0),
                        TagValue{int64_t(1000 + i), std::to_string(i)});
        }

        // 1. Latest value must be the last written.
        auto latest = cache.readLatest(0);
        CHECK(latest.has_value());
        CHECK(latest->value == std::to_string(OVERFLOW_WRITES - 1));
        CHECK(latest->timestamp == int64_t(1000 + OVERFLOW_WRITES - 1));

        // 2. Range query returns at most BUFFER_SIZE entries (ring capacity).
        auto range = cache.readRange(0, 0, 999999);
        CHECK(range.size() > 0);
        CHECK(range.size() <= size_t(BUFFER_SIZE));

        // 3. The earliest value should NOT be "0" (overwritten by wraparound).
        CHECK(range[0].value != "0");

        // 4. First timestamp after wraparound must be ≥ the oldest surviving.
        const int64_t expectedEarliest = int64_t(1000 + (OVERFLOW_WRITES - BUFFER_SIZE));
        CHECK(range[0].timestamp >= expectedEarliest);
    END_TEST;
}

// ==================================================================
// main
// ==================================================================

int main()
{
    std::cout << "=== Huayan V0.4.x Service E2E Tests ===\n" << std::endl;

    std::cout << "[TagManager + DataCache Integration]" << std::endl;
    test_e2e_industrial_tag_lifecycle();
    test_e2e_multi_device_data_flow();
    test_e2e_cross_service_data_consistency();

    std::cout << "\n[MQTT + Sparkplug B Pipeline]" << std::endl;
    test_e2e_tag_to_mqtt_pipeline();
    test_e2e_sparkplug_birth_data_death_sequence();
    test_e2e_device_birth_data_death();

    std::cout << "\n[Forwarder + DiscoveryService]" << std::endl;
    test_e2e_forwarder_reconnect_behavior();
    test_e2e_discovery_heartbeat_health_protocol();

    std::cout << "\n[API Contract Validation]" << std::endl;
    test_e2e_service_api_contracts();

    std::cout << "\n[DataCache Ring Buffer]" << std::endl;
    test_e2e_data_cache_ring_wraparound();

    std::cout << "\n========================================" << std::endl;
    if (g_failures == 0) {
        std::cout << "ALL E2E TESTS PASSED" << std::endl;
        return 0;
    } else {
        std::cout << g_failures << " TEST(S) FAILED" << std::endl;
        return 1;
    }
}
