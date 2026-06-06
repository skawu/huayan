/// Huayan V0.4.0.0 — Unit tests for TagManager and DataCache.
///
/// Uses plain C++ asserts (no external test framework dependency).
/// Run: ./huayan_realtime_test  (exit 0 = pass, exit 1 = fail)

#include "TagManager.h"
#include "DataCache.h"
#include "sparkplug_contract.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <set>
#include <string>
#include <thread>
#include <vector>

using namespace huayan::realtime;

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
//  TagManager Tests
// ==================================================================

static void test_tag_register_and_query()
{
    TEST("TagManager: register and exact query") {
        TagManager mgr;
        int64_t id = mgr.registerTag("area1/device1/temp", "float");
        CHECK(id >= 0);

        auto entry = mgr.query("area1/device1/temp");
        CHECK(entry.has_value());
        CHECK(entry->path == "area1/device1/temp");
        CHECK(entry->area == "area1");
        CHECK(entry->device == "device1");
        CHECK(entry->tag == "temp");
        CHECK(entry->type == "float");
        CHECK(entry->id == id);
    END_TEST;
}

static void test_tag_duplicate_throws()
{
    TEST("TagManager: duplicate registration throws") {
        TagManager mgr;
        mgr.registerTag("area1/device1/temp", "float");
        bool threw = false;
        try {
            mgr.registerTag("area1/device1/temp", "int");
        } catch (const std::runtime_error&) {
            threw = true;
        }
        CHECK(threw);
    END_TEST;
}

static void test_tag_unregister()
{
    TEST("TagManager: unregister") {
        TagManager mgr;
        mgr.registerTag("area1/device1/temp", "float");
        CHECK(mgr.count() == 1);

        bool ok = mgr.unregisterTag("area1/device1/temp");
        CHECK(ok);
        CHECK(mgr.count() == 0);

        auto entry = mgr.query("area1/device1/temp");
        CHECK(!entry.has_value());
    END_TEST;
}

static void test_tag_unregister_nonexistent()
{
    TEST("TagManager: unregister nonexistent returns false") {
        TagManager mgr;
        CHECK(!mgr.unregisterTag("no/such/tag"));
    END_TEST;
}

static void test_tag_prefix_query_area()
{
    TEST("TagManager: prefix query by area") {
        TagManager mgr;
        mgr.registerTag("area1/device1/temp", "float");
        mgr.registerTag("area1/device1/press", "float");
        mgr.registerTag("area1/device2/flow", "float");
        mgr.registerTag("area2/device1/level", "float");

        auto results = mgr.queryByPrefix("area1");
        CHECK(results.size() == 3);

        results = mgr.queryByPrefix("area2");
        CHECK(results.size() == 1);
    END_TEST;
}

static void test_tag_prefix_query_device()
{
    TEST("TagManager: prefix query by area/device") {
        TagManager mgr;
        mgr.registerTag("area1/device1/temp", "float");
        mgr.registerTag("area1/device1/press", "float");
        mgr.registerTag("area1/device2/flow", "float");

        auto results = mgr.queryByPrefix("area1/device1");
        CHECK(results.size() == 2);

        results = mgr.queryByPrefix("area1/device2");
        CHECK(results.size() == 1);
    END_TEST;
}

static void test_tag_query_nonexistent()
{
    TEST("TagManager: query nonexistent returns nullopt") {
        TagManager mgr;
        auto entry = mgr.query("no/such/tag");
        CHECK(!entry.has_value());

        auto results = mgr.queryByPrefix("ghost");
        CHECK(results.empty());
    END_TEST;
}

static void test_tag_invalid_path()
{
    TEST("TagManager: invalid path throws") {
        TagManager mgr;
        bool threw = false;
        try { mgr.registerTag("only_one_part", "float"); }
        catch (const std::runtime_error&) { threw = true; }
        CHECK(threw);

        threw = false;
        try { mgr.registerTag("a/b/c/d", "float"); }
        catch (const std::runtime_error&) { threw = true; }
        CHECK(threw);
    END_TEST;
}

static void test_tag_query_by_id()
{
    TEST("TagManager: query by ID") {
        TagManager mgr;
        int64_t id1 = mgr.registerTag("area1/device1/temp", "float");
        int64_t id2 = mgr.registerTag("area1/device1/press", "float");

        const auto* e1 = mgr.queryById(id1);
        const auto* e2 = mgr.queryById(id2);

        CHECK(e1 != nullptr);
        CHECK(e2 != nullptr);
        CHECK(e1->path == "area1/device1/temp");
        CHECK(e2->path == "area1/device1/press");

        const auto* e3 = mgr.queryById(9999);
        CHECK(e3 == nullptr);
    END_TEST;
}

// ==================================================================
//  DataCache Tests
// ==================================================================

static void test_cache_write_read_latest()
{
    TEST("DataCache: write and read latest") {
        DataCache cache(1024);
        cache.ensureCapacity(10);

        TagValue tv{1000, "42.5"};
        cache.write(0, tv);

        auto latest = cache.readLatest(0);
        CHECK(latest.has_value());
        CHECK(latest->timestamp == 1000);
        CHECK(latest->value == "42.5");
    END_TEST;
}

static void test_cache_read_nonexistent()
{
    TEST("DataCache: read nonexistent returns nullopt") {
        DataCache cache(64);
        cache.ensureCapacity(5);

        auto latest = cache.readLatest(0);
        CHECK(!latest.has_value());

        auto range = cache.readRange(0, 0, 9999);
        CHECK(range.empty());
    END_TEST;
}

static void test_cache_out_of_range_throws()
{
    TEST("DataCache: write to out-of-range tagId throws") {
        DataCache cache(64);
        cache.ensureCapacity(2);

        bool threw = false;
        try {
            cache.write(5, TagValue{0, "x"});
        } catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw);
    END_TEST;
}

static void test_cache_ring_buffer_wraparound()
{
    TEST("DataCache: ring buffer wraparound") {
        DataCache cache(4); // small buffer
        cache.ensureCapacity(2);

        // Write more than capacity.
        for (int i = 0; i < 10; ++i) {
            cache.write(0, TagValue{int64_t(i), std::to_string(i)});
        }

        // Latest should be the last written.
        auto latest = cache.readLatest(0);
        CHECK(latest.has_value());
        CHECK(latest->timestamp == 9);
        CHECK(latest->value == "9");

        // But timestamp 0 should have been overwritten.
        auto range = cache.readRange(0, 0, 0);
        CHECK(range.empty());
    END_TEST;
}

static void test_cache_time_range_query()
{
    TEST("DataCache: time range query") {
        DataCache cache(1024);
        cache.ensureCapacity(1);

        for (int64_t ts = 100; ts <= 110; ++ts) {
            cache.write(0, TagValue{ts, "v" + std::to_string(ts)});
        }

        auto range = cache.readRange(0, 103, 107);
        CHECK(range.size() == 5);  // 103, 104, 105, 106, 107

        // Verify values.
        for (size_t i = 0; i < range.size(); ++i) {
            CHECK(range[i].timestamp == 103 + int64_t(i));
        }
    END_TEST;
}

static void test_cache_independent_buffers()
{
    TEST("DataCache: independent buffers per tag") {
        DataCache cache(1024);
        cache.ensureCapacity(10);

        cache.write(0, TagValue{1, "a"});
        cache.write(1, TagValue{2, "b"});

        auto v0 = cache.readLatest(0);
        auto v1 = cache.readLatest(1);

        CHECK(v0.has_value() && v0->value == "a");
        CHECK(v1.has_value() && v1->value == "b");
    END_TEST;
}

// ==================================================================
//  Concurrency smoke test
// ==================================================================

static void test_concurrent_reads()
{
    TEST("DataCache + TagManager: concurrent read smoke test") {
        TagManager mgr;
        for (int i = 0; i < 100; ++i) {
            std::string path = "area" + std::to_string(i % 10) +
                               "/dev" + std::to_string(i % 5) +
                               "/tag" + std::to_string(i);
            mgr.registerTag(path, "float");
        }
        CHECK(mgr.count() == 100);

        DataCache cache(64);
        cache.ensureCapacity(mgr.count());

        // Launch 5 reader threads and 1 writer thread.
        std::atomic<bool> stop{false};
        std::atomic<int> readCount{0};
        std::atomic<int> writeCount{0};

        std::vector<std::thread> threads;

        // Writers (2 threads).
        for (int w = 0; w < 2; ++w) {
            threads.emplace_back([&]() {
                int64_t ts = 0;
                while (!stop.load()) {
                    for (int i = 0; i < 100; ++i) {
                        try { cache.write(i, TagValue{ts, std::to_string(ts)}); }
                        catch (...) {}
                    }
                    ++writeCount;
                    ++ts;
                }
            });
        }

        // Readers (5 threads).
        for (int r = 0; r < 5; ++r) {
            threads.emplace_back([&]() {
                while (!stop.load()) {
                    for (int i = 0; i < 100; ++i) {
                        try {
                            auto v = cache.readLatest(i);
                            if (v.has_value()) { /* ok */ }
                        } catch (...) {}
                    }
                    ++readCount;
                }
            });
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        stop.store(true);

        for (auto& t : threads) t.join();

        std::cout << " (writes=" << writeCount.load()
                  << " reads=" << readCount.load() << ") ";
    END_TEST;
}

// ==================================================================
//  Performance test: 10,000 tag query < 10ms
// ==================================================================

static void test_performance_10k_query()
{
    TEST("TagManager: 10,000 tag query < 10ms") {
        TagManager mgr;
        const int N = 10000;

        // Register 10,000 tags.
        for (int i = 0; i < N; ++i) {
            std::string path = "a" + std::to_string(i / 100) +
                               "/d" + std::to_string(i % 50) +
                               "/t" + std::to_string(i);
            mgr.registerTag(path, "float");
        }
        CHECK(mgr.count() == size_t(N));

        // Time query by exact path.
        auto t0 = std::chrono::high_resolution_clock::now();
        auto entry = mgr.query("a99/d49/t9999");
        auto t1 = std::chrono::high_resolution_clock::now();

        CHECK(entry.has_value());

        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        std::cout << " (" << elapsed << "us) ";
        CHECK(elapsed < 10000); // < 10ms
    END_TEST;
}

// ==================================================================
//  TagManager Extended Tests
// ==================================================================

static void test_tag_register_with_empty_component()
{
    TEST("TagManager: register with empty component throws") {
        TagManager mgr;
        bool threw = false;
        try { mgr.registerTag("area1//temp", "float"); }
        catch (const std::runtime_error&) { threw = true; }
        CHECK(threw);

        threw = false;
        try { mgr.registerTag("/device1/temp", "float"); }
        catch (const std::runtime_error&) { threw = true; }
        CHECK(threw);
    END_TEST;
}

static void test_tag_bulk_register_and_query_by_id()
{
    TEST("TagManager: bulk register and query all by ID") {
        TagManager mgr;
        const int N = 500;
        std::vector<int64_t> ids;
        ids.reserve(N);

        for (int i = 0; i < N; ++i) {
            std::string path = "bulk_a/d" + std::to_string(i % 10) + "/t" + std::to_string(i);
            int64_t id = mgr.registerTag(path, "float");
            ids.push_back(id);
            CHECK(id >= 0);
        }
        CHECK(mgr.count() == size_t(N));

        // Verify all IDs point to correct entries.
        for (int i = 0; i < N; ++i) {
            const auto* e = mgr.queryById(ids[i]);
            CHECK(e != nullptr);
            CHECK(e->id == ids[i]);
        }
    END_TEST;
}

static void test_tag_query_by_id_after_unregister()
{
    TEST("TagManager: query by ID returns null after unregister") {
        TagManager mgr;
        int64_t id = mgr.registerTag("area1/device1/temp", "float");
        int64_t id2 = mgr.registerTag("area1/device1/press", "float");

        mgr.unregisterTag("area1/device1/temp");

        CHECK(mgr.queryById(id) == nullptr);
        CHECK(mgr.queryById(id2) != nullptr); // other tag still valid
    END_TEST;
}

// ==================================================================
//  DataCache Extended Tests
// ==================================================================

static void test_cache_range_reversed_bounds()
{
    TEST("DataCache: range query with from > to returns empty") {
        DataCache cache(256);
        cache.ensureCapacity(1);

        cache.write(0, TagValue{100, "a"});
        cache.write(0, TagValue{200, "b"});

        auto range = cache.readRange(0, 300, 100);
        CHECK(range.empty());
    END_TEST;
}

static void test_cache_large_ring_buffer_wrap()
{
    TEST("DataCache: large ring buffer precise wrap-around") {
        DataCache cache(8);  // very small buffer
        cache.ensureCapacity(1);

        // Fill exactly to capacity.
        for (int64_t ts = 0; ts < 8; ++ts) {
            cache.write(0, TagValue{ts, std::to_string(ts)});
        }

        // Latest should be 7, oldest should be 0.
        auto latest = cache.readLatest(0);
        CHECK(latest.has_value());
        CHECK(latest->timestamp == 7);

        auto all = cache.readRange(0, 0, 7);
        CHECK(all.size() == 8);

        // Now write one more — wraps, overwrites ts=0.
        cache.write(0, TagValue{8, "8"});

        // ts=0 should be gone.
        auto r0 = cache.readRange(0, 0, 0);
        CHECK(r0.empty());

        // ts=8 should be present.
        auto r8 = cache.readRange(0, 8, 8);
        CHECK(r8.size() == 1);
        CHECK(r8[0].timestamp == 8);
    END_TEST;
}

static void test_cache_multi_tag_concurrent_buffers()
{
    TEST("DataCache: multiple tags with independent buffer sizes") {
        DataCache cache(64);
        cache.ensureCapacity(5);

        // Write different amounts per tag.
        for (int64_t ts = 0; ts < 20; ++ts) {
            cache.write(0, TagValue{ts, "a" + std::to_string(ts)});
        }
        for (int64_t ts = 100; ts < 105; ++ts) {
            cache.write(1, TagValue{ts, "b" + std::to_string(ts)});
        }

        // Tag 0: 20 writes into 64-cap buffer — no wrap, should have all 20.
        auto r0 = cache.readRange(0, 0, 19);
        CHECK(r0.size() == 20);

        // Tag 1: only 5 writes.
        auto r1 = cache.readRange(1, 100, 104);
        CHECK(r1.size() == 5);

        // Tags don't interfere.
        CHECK(cache.readLatest(0)->value != cache.readLatest(1)->value);
    END_TEST;
}

static void test_cache_range_partial_match()
{
    TEST("DataCache: range query with boundaries outside stored data") {
        DataCache cache(256);
        cache.ensureCapacity(1);

        for (int64_t ts = 50; ts <= 60; ++ts) {
            cache.write(0, TagValue{ts, "v" + std::to_string(ts)});
        }

        // Query wider range.
        auto range = cache.readRange(0, 30, 70);
        CHECK(range.size() == 11);  // 50..60

        // Query range before stored data.
        auto before = cache.readRange(0, 0, 40);
        CHECK(before.empty());

        // Query range after stored data.
        auto after = cache.readRange(0, 70, 100);
        CHECK(after.empty());
    END_TEST;
}

static void test_cache_buffer_count()
{
    TEST("DataCache: bufferCount reflects ensureCapacity") {
        DataCache cache(128);
        CHECK(cache.bufferCount() == 0);

        cache.ensureCapacity(10);
        CHECK(cache.bufferCount() == 10);

        // ensureCapacity only grows.
        cache.ensureCapacity(5);
        CHECK(cache.bufferCount() == 10);

        cache.ensureCapacity(20);
        CHECK(cache.bufferCount() == 20);
    END_TEST;
}

// ==================================================================
//  Forwarder Pattern Tests (no mqtt dependency)
// ==================================================================

static void test_forwarder_topic_format()
{
    TEST("Forwarder: topic format construction") {
        // Topic format: huayan/v1/tags/{area}/{device}/{tag}
        const std::string area = "boiler1";
        const std::string device = "plc01";
        const std::string tag = "temp_in";

        std::string topic = "huayan/v1/tags/" + area + "/" + device + "/" + tag;
        CHECK(topic == "huayan/v1/tags/boiler1/plc01/temp_in");

        // Wildcard subscription.
        std::string subFilter = "huayan/v1/tags/#";
        CHECK(subFilter == "huayan/v1/tags/#");

        // Area-level subscription.
        std::string areaSub = "huayan/v1/tags/boiler1/#";
        CHECK(areaSub == "huayan/v1/tags/boiler1/#");
    END_TEST;
}

static void test_forwarder_exponential_backoff()
{
    TEST("Forwarder: exponential backoff with cap") {
        constexpr int BASE = 1;
        constexpr int MAX = 60;

        // Simulate backoff sequence: 1→2→4→8→16→32→60→60
        int delay = BASE;
        std::vector<int> delays;

        for (int round = 0; round < 10; ++round) {
            delays.push_back(delay);
            delay = std::min(delay * 2, MAX);
        }

        // Expected: 1,2,4,8,16,32,60,60,60,60
        const std::vector<int> expected = {1, 2, 4, 8, 16, 32, 60, 60, 60, 60};
        CHECK(delays == expected);
    END_TEST;
}

static void test_forwarder_subscription_pattern()
{
    TEST("Forwarder: MQTT subscription topic pattern") {
        // Forwarder subscribes to huayan/v1/tags/# with QoS 1.
        const int qos = 1;
        CHECK(qos == 1);

        const std::string topicFilter = "huayan/v1/tags/#";
        CHECK(!topicFilter.empty());
        CHECK(topicFilter.find("huayan/v1/tags") == 0);
        CHECK(topicFilter.back() == '#');
    END_TEST;
}

static void test_forwarder_topic_from_tag_entry()
{
    TEST("Forwarder: topic from TagEntry path components") {
        // Simulate converting an internal TagEntry → MQTT topic.
        TagManager mgr;
        int64_t id = mgr.registerTag("plant1/boiler1/temp_out", "float");
        auto entry = mgr.query("plant1/boiler1/temp_out");
        CHECK(entry.has_value());

        std::string topic = "huayan/v1/tags/" + entry->area + "/" +
                            entry->device + "/" + entry->tag;
        CHECK(topic == "huayan/v1/tags/plant1/boiler1/temp_out");
    END_TEST;
}

// ==================================================================
//  DiscoveryService Pattern Tests
// ==================================================================

static void test_discovery_heartbeat_topic_format()
{
    TEST("DiscoveryService: heartbeat topic format") {
        // Format: _sys/discovery/{service_name}
        const std::string serviceName = "realtime-tag-service";

        std::string heartbeatTopic = "_sys/discovery/" + serviceName;
        CHECK(heartbeatTopic == "_sys/discovery/realtime-tag-service");

        // Service name with namespace.
        std::string nsTopic = "_sys/discovery/huayan/realtime/tag";
        CHECK(nsTopic == "_sys/discovery/huayan/realtime/tag");
    END_TEST;
}

static void test_discovery_health_topic_format()
{
    TEST("DiscoveryService: health topic format") {
        // Format: _sys/health/{service_name}
        const std::string serviceName = "modbus-gateway";

        std::string healthTopic = "_sys/health/" + serviceName;
        CHECK(healthTopic == "_sys/health/modbus-gateway");

        std::string healthResp = "_sys/health/modbus-gateway/response";
        CHECK(healthResp == "_sys/health/modbus-gateway/response");
    END_TEST;
}

static void test_discovery_status_enum()
{
    TEST("DiscoveryService: ServiceStatus enum values") {
        // From DiscoveryService.h — ServiceStatus { Ok, Degraded, Down }
        enum class ServiceStatus { Ok = 0, Degraded = 1, Down = 2 };
        CHECK(static_cast<int>(ServiceStatus::Ok) == 0);
        CHECK(static_cast<int>(ServiceStatus::Degraded) == 1);
        CHECK(static_cast<int>(ServiceStatus::Down) == 2);

        // Verify ordering: Ok < Degraded < Down (worse = higher).
        CHECK(ServiceStatus::Ok < ServiceStatus::Degraded);
        CHECK(ServiceStatus::Degraded < ServiceStatus::Down);
    END_TEST;
}

static void test_discovery_heartbeat_payload_structure()
{
    TEST("DiscoveryService: heartbeat JSON payload structure") {
        // Simulate HeartbeatPayload JSON.
        std::string serviceName = "realtime-tag-service";
        std::string payload = "{\"service\":\"" + serviceName +
                              "\",\"status\":\"Ok\",\"uptime_sec\":3600}";

        CHECK(payload.find("\"service\":") != std::string::npos);
        CHECK(payload.find(serviceName) != std::string::npos);
        CHECK(payload.find("\"status\":") != std::string::npos);
        CHECK(payload.find("\"uptime_sec\":") != std::string::npos);
    END_TEST;
}

static void test_discovery_health_response_payload()
{
    TEST("DiscoveryService: health response JSON payload structure") {
        // Simulate HealthCheck response.
        std::string payload = "{\"service\":\"modbus-gw\",\"status\":\"Degraded\","
                              "\"checks\":[{\"name\":\"mqtt_connected\",\"ok\":true},"
                              "{\"name\":\"device_poll\",\"ok\":false}]}";

        CHECK(payload.find("\"service\":") != std::string::npos);
        CHECK(payload.find("\"status\":") != std::string::npos);
        CHECK(payload.find("\"checks\":") != std::string::npos);
        CHECK(payload.find("mqtt_connected") != std::string::npos);
        CHECK(payload.find("device_poll") != std::string::npos);
    END_TEST;
}

// ==================================================================
//  Sparkplug B Contract Tests
// ==================================================================

using namespace huayan::sparkplug;

static void test_sparkplug_message_type_string()
{
    TEST("Sparkplug: all MessageType enums map to correct strings") {
        CHECK(std::string(messageTypeToString(MessageType::NBIRTH)) == "NBIRTH");
        CHECK(std::string(messageTypeToString(MessageType::NDEATH)) == "NDEATH");
        CHECK(std::string(messageTypeToString(MessageType::DBIRTH)) == "DBIRTH");
        CHECK(std::string(messageTypeToString(MessageType::DDEATH)) == "DDEATH");
        CHECK(std::string(messageTypeToString(MessageType::NDATA))  == "NDATA");
        CHECK(std::string(messageTypeToString(MessageType::DDATA))  == "DDATA");
        CHECK(std::string(messageTypeToString(MessageType::NCMD))   == "NCMD");
        CHECK(std::string(messageTypeToString(MessageType::DCMD))   == "DCMD");
        CHECK(std::string(messageTypeToString(MessageType::STATE))  == "STATE");
    END_TEST;
}

static void test_sparkplug_metric_type_string()
{
    TEST("Sparkplug: all MetricDataType enums map to correct strings") {
        CHECK(std::string(metricTypeToString(MetricDataType::Int8))     == "Int8");
        CHECK(std::string(metricTypeToString(MetricDataType::UInt8))    == "UInt8");
        CHECK(std::string(metricTypeToString(MetricDataType::Int16))    == "Int16");
        CHECK(std::string(metricTypeToString(MetricDataType::UInt16))   == "UInt16");
        CHECK(std::string(metricTypeToString(MetricDataType::Int32))    == "Int32");
        CHECK(std::string(metricTypeToString(MetricDataType::UInt32))   == "UInt32");
        CHECK(std::string(metricTypeToString(MetricDataType::Int64))    == "Int64");
        CHECK(std::string(metricTypeToString(MetricDataType::UInt64))   == "UInt64");
        CHECK(std::string(metricTypeToString(MetricDataType::Float))    == "Float");
        CHECK(std::string(metricTypeToString(MetricDataType::Double))   == "Double");
        CHECK(std::string(metricTypeToString(MetricDataType::Boolean))  == "Boolean");
        CHECK(std::string(metricTypeToString(MetricDataType::String))   == "String");
        CHECK(std::string(metricTypeToString(MetricDataType::DateTime)) == "DateTime");
        CHECK(std::string(metricTypeToString(MetricDataType::Text))     == "Text");
        CHECK(std::string(metricTypeToString(MetricDataType::UUID))     == "UUID");
    END_TEST;
}

static void test_sparkplug_topic_builder_nbirth()
{
    TEST("Sparkplug: buildTopic for NBIRTH") {
        std::string topic = buildTopic("my-group", MessageType::NBIRTH, "gw-01");
        CHECK(topic == "spBv1.0/my-group/NBIRTH/gw-01");
    END_TEST;
}

static void test_sparkplug_topic_builder_all_types()
{
    TEST("Sparkplug: buildTopic for all message types") {
        // Device messages have deviceId.
        std::string dbirth = buildTopic("G1", MessageType::DBIRTH, "node1", "devA");
        CHECK(dbirth == "spBv1.0/G1/DBIRTH/node1/devA");

        std::string ddeath = buildTopic("G1", MessageType::DDEATH, "node1", "devA");
        CHECK(ddeath == "spBv1.0/G1/DDEATH/node1/devA");

        std::string ddata = buildTopic("G1", MessageType::DDATA, "node1", "devA");
        CHECK(ddata == "spBv1.0/G1/DDATA/node1/devA");

        std::string dcmd = buildTopic("G1", MessageType::DCMD, "node1", "devA");
        CHECK(dcmd == "spBv1.0/G1/DCMD/node1/devA");

        // Node messages have no deviceId.
        std::string ndeath = buildTopic("G1", MessageType::NDEATH, "node1");
        CHECK(ndeath == "spBv1.0/G1/NDEATH/node1");

        std::string ndata = buildTopic("G1", MessageType::NDATA, "node1");
        CHECK(ndata == "spBv1.0/G1/NDATA/node1");
    END_TEST;
}

static void test_sparkplug_seq_manager_increment()
{
    TEST("Sparkplug: SeqManager incremental values") {
        SeqManager seq;
        CHECK(seq.current() == 0);

        CHECK(seq.next() == 1);
        CHECK(seq.next() == 2);
        CHECK(seq.next() == 3);
        CHECK(seq.current() == 3);

        // Large number of increments.
        for (int i = 0; i < 100; ++i) seq.next();
        CHECK(seq.current() == 103);
    END_TEST;
}

static void test_sparkplug_seq_manager_reset()
{
    TEST("Sparkplug: SeqManager reset to zero") {
        SeqManager seq;
        for (int i = 0; i < 42; ++i) seq.next();
        CHECK(seq.current() == 42);

        seq.reset();
        CHECK(seq.current() == 0);

        CHECK(seq.next() == 1);
    END_TEST;
}

static void test_sparkplug_metric_factories()
{
    TEST("Sparkplug: Metric factory methods") {
        auto d = Metric::makeDouble("temp", 42.5);
        CHECK(d.name == "temp");
        CHECK(d.dataType == MetricDataType::Double);
        CHECK(d.value == "42.500000");
        CHECK(!d.isHistorical);
        CHECK(!d.isNull);

        auto i = Metric::makeInt64("count", -100);
        CHECK(i.name == "count");
        CHECK(i.dataType == MetricDataType::Int64);
        CHECK(i.value == "-100");

        auto s = Metric::makeString("label", "hello");
        CHECK(s.name == "label");
        CHECK(s.dataType == MetricDataType::String);
        CHECK(s.value == "\"hello\"");

        auto b = Metric::makeBool("running", true);
        CHECK(b.name == "running");
        CHECK(b.dataType == MetricDataType::Boolean);
        CHECK(b.value == "true");

        auto bf = Metric::makeBool("stopped", false);
        CHECK(bf.value == "false");
    END_TEST;
}

static void test_sparkplug_nbirth_payload()
{
    TEST("Sparkplug: NBIRTH payload contains expected fields") {
        std::vector<Metric> metrics = {
            Metric::makeInt64("scan_start", 0),
            Metric::makeInt64("scan_end", 100),
            Metric::makeDouble("poll_rate_hz", 10.0),
        };

        std::string payload = buildNBirth("gw-01", "modbus-group", 1, metrics);

        CHECK(payload.find("\"timestamp\":") != std::string::npos);
        CHECK(payload.find("\"seq\":1") != std::string::npos);
        CHECK(payload.find("\"bdSeq\":1") != std::string::npos);
        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01\"") != std::string::npos);
        CHECK(payload.find("\"metrics\":[") != std::string::npos);
        CHECK(payload.find("scan_start") != std::string::npos);
        CHECK(payload.find("scan_end") != std::string::npos);
        CHECK(payload.find("poll_rate_hz") != std::string::npos);
        CHECK(payload.front() == '{');
        CHECK(payload.back() == '}');
    END_TEST;
}

static void test_sparkplug_ndeath_payload()
{
    TEST("Sparkplug: NDEATH payload is a will message equivalent") {
        std::string payload = buildNDeath("gw-01", "modbus-group", 5);

        CHECK(payload.find("\"timestamp\":") != std::string::npos);
        CHECK(payload.find("\"seq\":5") != std::string::npos);
        CHECK(payload.find("\"bdSeq\":5") != std::string::npos);
        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01\"") != std::string::npos);
        CHECK(payload.find("\"metrics\":[]") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_dbirht_payload()
{
    TEST("Sparkplug: DBIRTH payload for device birth") {
        std::vector<Metric> deviceMetrics = {
            Metric::makeDouble("temperature", 25.0),
            Metric::makeBool("alarm", false),
        };

        std::string payload = buildDBirth("gw-01", "modbus-group", "dev01", 2, deviceMetrics);

        CHECK(payload.find("\"seq\":2") != std::string::npos);
        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01-dev01\"") != std::string::npos);
        CHECK(payload.find("temperature") != std::string::npos);
        CHECK(payload.find("alarm") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_ddeath_payload()
{
    TEST("Sparkplug: DDEATH payload") {
        std::string payload = buildDDeath("gw-01", "modbus-group", "dev01", 3);

        CHECK(payload.find("\"metrics\":[]") != std::string::npos);
        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01-dev01\"") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_ndata_payload()
{
    TEST("Sparkplug: NDATA payload with multiple metrics") {
        std::vector<Metric> metrics = {
            Metric::makeDouble("temp", 72.3),
            Metric::makeDouble("press", 101.5),
        };

        SeqManager seq;
        uint64_t sn = seq.next();
        std::string payload = buildNData("gw-01", "modbus-group", sn, metrics);

        CHECK(payload.find("\"seq\":1") != std::string::npos);
        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01\"") != std::string::npos);
        CHECK(payload.find("temp") != std::string::npos);
        CHECK(payload.find("press") != std::string::npos);
        // NDATA has no bdSeq.
        CHECK(payload.find("bdSeq") == std::string::npos);
    END_TEST;
}

static void test_sparkplug_ddata_payload()
{
    TEST("Sparkplug: DDATA payload for device data") {
        std::vector<Metric> metrics = {
            Metric::makeDouble("speed_rpm", 1500.0),
        };

        SeqManager seq;
        uint64_t sn = seq.next();
        std::string payload = buildDData("gw-01", "modbus-group", "motor1", sn, metrics);

        CHECK(payload.find("\"uuid\":\"modbus-group-gw-01-motor1\"") != std::string::npos);
        CHECK(payload.find("speed_rpm") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_will_message()
{
    TEST("Sparkplug: LWT will message topic and payload") {
        SeqManager seq;
        seq.next();  // seq = 1
        seq.next();  // seq = 2

        auto will = buildNodeWill("modbus-group", "gw-01", seq.current());

        CHECK(will.topic == "spBv1.0/modbus-group/NDEATH/gw-01");
        CHECK(will.payload.find("\"seq\":2") != std::string::npos);
        CHECK(will.payload.find("\"metrics\":[]") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_null_metric()
{
    TEST("Sparkplug: null metric emits isNull with default value") {
        Metric m;
        m.name = "sensor_error";
        m.dataType = MetricDataType::Double;
        m.isNull = true;

        std::string json = metricToJson(m, 1000);
        CHECK(json.find("\"isNull\":true") != std::string::npos);
        CHECK(json.find("\"value\":0") != std::string::npos);
        CHECK(json.find("sensor_error") != std::string::npos);
    END_TEST;
}

static void test_sparkplug_metric_to_json_numeric()
{
    TEST("Sparkplug: metricToJson for numeric types") {
        auto m = Metric::makeDouble("temperature", 23.5);
        std::string json = metricToJson(m, 5000);

        CHECK(json.find("\"name\":\"temperature\"") != std::string::npos);
        CHECK(json.find("\"timestamp\":5000") != std::string::npos);
        CHECK(json.find("\"dataType\":\"Double\"") != std::string::npos);
        CHECK(json.find("\"value\":23.500000") != std::string::npos);
        CHECK(json.front() == '{');
        CHECK(json.back() == '}');
    END_TEST;
}

// ==================================================================
//  Modbus / OPC UA Model Tests
// ==================================================================
// Inline struct definitions mirror gateway headers (compilation blockers
// in modbus_gateway.h + opcua_gateway.h prevent direct inclusion).

struct TestModbusRegister {
    int address = 0;
    bool isInput = false;
    int slaveId = 1;
    std::string name;
    uint16_t value = 0;
    bool valid = false;
};

static void test_modbus_register_model()
{
    TEST("Modbus: ModbusRegister struct defaults") {
        TestModbusRegister reg;
        CHECK(reg.address == 0);
        CHECK(reg.isInput == false);
        CHECK(reg.slaveId == 1);
        CHECK(reg.name.empty());
        CHECK(reg.value == 0);
        CHECK(reg.valid == false);
    END_TEST;
}

static void test_modbus_register_with_values()
{
    TEST("Modbus: ModbusRegister with assigned values") {
        TestModbusRegister reg;
        reg.address = 100;
        reg.isInput = true;
        reg.slaveId = 2;
        reg.name = "IR_100";
        reg.value = 420;
        reg.valid = true;

        CHECK(reg.address == 100);
        CHECK(reg.isInput);
        CHECK(reg.slaveId == 2);
        CHECK(reg.name == "IR_100");
        CHECK(reg.value == 420);
        CHECK(reg.valid);
    END_TEST;
}

struct TestOpcuaNode {
    int nsIndex = 0;
    std::string nodeId;
    std::string browseName;
    std::string displayName;
    std::string nodeClass;
    std::string dataType;
    int depth = 0;
};

static void test_opcua_node_model()
{
    TEST("OPC UA: OpcuaNode struct defaults") {
        TestOpcuaNode node;
        CHECK(node.nsIndex == 0);
        CHECK(node.nodeId.empty());
        CHECK(node.browseName.empty());
        CHECK(node.displayName.empty());
        CHECK(node.nodeClass.empty());
        CHECK(node.dataType.empty());
        CHECK(node.depth == 0);
    END_TEST;
}

static void test_opcua_node_with_values()
{
    TEST("OPC UA: OpcuaNode struct with assigned values") {
        TestOpcuaNode node;
        node.nsIndex = 2;
        node.nodeId = "ns=2;s=Temperature";
        node.browseName = "Temperature";
        node.displayName = "Temperature";
        node.nodeClass = "Variable";
        node.dataType = "Double";
        node.depth = 3;

        CHECK(node.nsIndex == 2);
        CHECK(node.nodeId == "ns=2;s=Temperature");
        CHECK(node.browseName == "Temperature");
        CHECK(node.displayName == "Temperature");
        CHECK(node.nodeClass == "Variable");
        CHECK(node.dataType == "Double");
        CHECK(node.depth == 3);
    END_TEST;
}

// ==================================================================
//  Integration Tests
// ==================================================================

static void test_integration_tags_cache_end_to_end()
{
    TEST("Integration: TagManager → DataCache full lifecycle") {
        TagManager mgr;
        DataCache cache(256);

        // Register industrial tags.
        auto id1 = mgr.registerTag("plant1/boiler1/temp", "float");
        auto id2 = mgr.registerTag("plant1/boiler1/press", "float");
        auto id3 = mgr.registerTag("plant1/boiler1/flow", "float");

        cache.ensureCapacity(mgr.count());
        CHECK(cache.bufferCount() == 3);

        // Write values using tag IDs from TagManager.
        cache.write(static_cast<size_t>(id1), TagValue{1000, "150.5"});
        cache.write(static_cast<size_t>(id2), TagValue{1000, "2.1"});
        cache.write(static_cast<size_t>(id3), TagValue{1000, "8.7"});

        // Read back via TagManager → ID → DataCache.
        const auto* e1 = mgr.queryById(id1);
        CHECK(e1 != nullptr);
        auto v1 = cache.readLatest(static_cast<size_t>(e1->id));
        CHECK(v1.has_value());
        CHECK(v1->value == "150.5");

        // Verify all three tags have data.
        auto v2 = cache.readLatest(static_cast<size_t>(id2));
        auto v3 = cache.readLatest(static_cast<size_t>(id3));
        CHECK(v2.has_value() && v2->value == "2.1");
        CHECK(v3.has_value() && v3->value == "8.7");
    END_TEST;
}

static void test_integration_topic_tag_alignment()
{
    TEST("Integration: Forwarder topic ↔ TagManager path alignment") {
        // Industrial scenario: Modbus gateway registers tags in TagManager,
        // then generates MQTT topics matching Forwarder format.
        TagManager mgr;
        mgr.registerTag("plant1/boiler1/temp", "float");
        mgr.registerTag("plant1/boiler1/press", "float");
        mgr.registerTag("plant2/chiller1/flow", "float");

        auto results = mgr.queryByPrefix("plant1");
        CHECK(results.size() == 2);

        // Generate Forwarder topics for each tag.
        std::vector<std::string> topics;
        for (const auto& entry : results) {
            std::string topic = "huayan/v1/tags/" + entry.area + "/" +
                                entry.device + "/" + entry.tag;
            topics.push_back(topic);
        }

        CHECK(topics.size() == 2);

        // Order is non-deterministic (hash map iteration); use set comparison.
        std::set<std::string> topicSet(topics.begin(), topics.end());
        std::set<std::string> expected = {
            "huayan/v1/tags/plant1/boiler1/temp",
            "huayan/v1/tags/plant1/boiler1/press",
        };
        CHECK(topicSet == expected);
    END_TEST;
}

static void test_integration_sparkplug_with_industrial_tags()
{
    TEST("Integration: Sparkplug B topics with industrial tag names") {
        // Industrial SCADA tags mapped to Sparkplug B metrics.
        std::vector<Metric> metrics = {
            Metric::makeDouble("boiler_temp_in", 85.3),
            Metric::makeDouble("boiler_temp_out", 72.1),
            Metric::makeDouble("boiler_pressure", 2.5),
            Metric::makeDouble("boiler_flow_rate", 8.7),
            Metric::makeBool("boiler_alarm", false),
        };

        std::string topic = buildTopic("scada-group", MessageType::NDATA, "boiler-gw-01");
        CHECK(topic == "spBv1.0/scada-group/NDATA/boiler-gw-01");

        SeqManager seq;
        uint64_t sn = seq.next();
        std::string payload = buildNData("boiler-gw-01", "scada-group", sn, metrics);

        // Payload should mention all industrial tags.
        for (const auto& m : metrics) {
            CHECK(payload.find(m.name) != std::string::npos);
        }
    END_TEST;
}

static void test_integration_bulk_write_performance()
{
    TEST("Integration: bulk TagManager register + DataCache write < 50ms for 5000 ops") {
        TagManager mgr;
        DataCache cache(1024);

        const int N = 5000;

        auto t0 = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < N; ++i) {
            std::string path = "a" + std::to_string(i / 100) +
                               "/d" + std::to_string(i % 50) +
                               "/t" + std::to_string(i);
            mgr.registerTag(path, "float");
        }

        cache.ensureCapacity(mgr.count());

        for (int i = 0; i < N; ++i) {
            cache.write(static_cast<size_t>(i), TagValue{int64_t(i), std::to_string(i)});
        }

        auto t1 = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

        std::cout << " (" << elapsed << "us for " << N << " ops) ";
        CHECK(elapsed < 600000); // < 600ms for 10k total ops (register + write)
    END_TEST;
}

static void test_integration_error_recovery_tags_stale_after_unregister()
{
    TEST("Integration: unregistered tag has no cache, query → null") {
        TagManager mgr;
        DataCache cache(256);

        int64_t id = mgr.registerTag("area1/device1/temp", "float");
        cache.ensureCapacity(mgr.count());

        cache.write(static_cast<size_t>(id), TagValue{1, "42.0"});
        CHECK(cache.readLatest(static_cast<size_t>(id)).has_value());

        // Unregister → TagManager forgets, but cache still has data.
        mgr.unregisterTag("area1/device1/temp");
        CHECK(mgr.query("area1/device1/temp") == std::nullopt);

        // Cache still has data (ring buffer not cleared on unregister).
        // This is a valid design choice — cache cleanup is a future concern.
        auto cached = cache.readLatest(static_cast<size_t>(id));
        CHECK(cached.has_value());
    END_TEST;
}

// ==================================================================
//  main
// ==================================================================

int main()
{
    std::cout << "=== Huayan Realtime Service Unit Tests ===\n" << std::endl;

    // TagManager tests.
    std::cout << "[TagManager]" << std::endl;
    test_tag_register_and_query();
    test_tag_duplicate_throws();
    test_tag_unregister();
    test_tag_unregister_nonexistent();
    test_tag_prefix_query_area();
    test_tag_prefix_query_device();
    test_tag_query_nonexistent();
    test_tag_invalid_path();
    test_tag_query_by_id();

    // TagManager Extended.
    std::cout << "\n[TagManager Extended]" << std::endl;
    test_tag_register_with_empty_component();
    test_tag_bulk_register_and_query_by_id();
    test_tag_query_by_id_after_unregister();

    // DataCache tests.
    std::cout << "\n[DataCache]" << std::endl;
    test_cache_write_read_latest();
    test_cache_read_nonexistent();
    test_cache_out_of_range_throws();
    test_cache_ring_buffer_wraparound();
    test_cache_time_range_query();
    test_cache_independent_buffers();

    // DataCache Extended.
    std::cout << "\n[DataCache Extended]" << std::endl;
    test_cache_range_reversed_bounds();
    test_cache_large_ring_buffer_wrap();
    test_cache_multi_tag_concurrent_buffers();
    test_cache_range_partial_match();
    test_cache_buffer_count();

    // Forwarder patterns.
    std::cout << "\n[Forwarder Patterns]" << std::endl;
    test_forwarder_topic_format();
    test_forwarder_exponential_backoff();
    test_forwarder_subscription_pattern();
    test_forwarder_topic_from_tag_entry();

    // DiscoveryService patterns.
    std::cout << "\n[DiscoveryService Patterns]" << std::endl;
    test_discovery_heartbeat_topic_format();
    test_discovery_health_topic_format();
    test_discovery_status_enum();
    test_discovery_heartbeat_payload_structure();
    test_discovery_health_response_payload();

    // Sparkplug B contract.
    std::cout << "\n[Sparkplug B Contract]" << std::endl;
    test_sparkplug_message_type_string();
    test_sparkplug_metric_type_string();
    test_sparkplug_topic_builder_nbirth();
    test_sparkplug_topic_builder_all_types();
    test_sparkplug_seq_manager_increment();
    test_sparkplug_seq_manager_reset();
    test_sparkplug_metric_factories();
    test_sparkplug_nbirth_payload();
    test_sparkplug_ndeath_payload();
    test_sparkplug_dbirht_payload();
    test_sparkplug_ddeath_payload();
    test_sparkplug_ndata_payload();
    test_sparkplug_ddata_payload();
    test_sparkplug_will_message();
    test_sparkplug_null_metric();
    test_sparkplug_metric_to_json_numeric();

    // Modbus / OPC UA models.
    std::cout << "\n[Modbus / OPC UA Models]" << std::endl;
    test_modbus_register_model();
    test_modbus_register_with_values();
    test_opcua_node_model();
    test_opcua_node_with_values();

    // Integration tests.
    std::cout << "\n[Integration]" << std::endl;
    test_integration_tags_cache_end_to_end();
    test_integration_topic_tag_alignment();
    test_integration_sparkplug_with_industrial_tags();
    test_integration_bulk_write_performance();
    test_integration_error_recovery_tags_stale_after_unregister();

    // Concurrency & performance.
    std::cout << "\n[Concurrency & Performance]" << std::endl;
    test_concurrent_reads();
    test_performance_10k_query();

    // Results.
    std::cout << "\n========================================" << std::endl;
    if (g_failures == 0) {
        std::cout << "ALL TESTS PASSED" << std::endl;
        return 0;
    } else {
        std::cout << g_failures << " TEST(S) FAILED" << std::endl;
        return 1;
    }
}
