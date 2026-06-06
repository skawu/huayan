/// Huayan V0.4.0.0 — Unit tests for TagManager and DataCache.
///
/// Uses plain C++ asserts (no external test framework dependency).
/// Run: ./huayan_realtime_test  (exit 0 = pass, exit 1 = fail)

#include "TagManager.h"
#include "DataCache.h"

#include <cassert>
#include <chrono>
#include <iostream>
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

    // DataCache tests.
    std::cout << "\n[DataCache]" << std::endl;
    test_cache_write_read_latest();
    test_cache_read_nonexistent();
    test_cache_out_of_range_throws();
    test_cache_ring_buffer_wraparound();
    test_cache_time_range_query();
    test_cache_independent_buffers();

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
