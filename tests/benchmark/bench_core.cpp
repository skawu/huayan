/// Huayan V0.5.x — Performance benchmarks.
///
/// Measures throughput and latency of core Runtime services:
///  1. Tag write throughput (single + batch)
///  2. Tag read throughput
///  3. DataBridge snapshot throughput
///  4. BindingEngine refresh latency
///  5. TrendService sample + query throughput
///  6. Serialization (QJson) throughput
///
/// Uses plain C++ with <chrono> timing + simple asserts.
/// Run standalone:  ./huayan_benchmark

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/bindingengine.h"
#include "core/services/impl/memorytrendservice.h"

// ── Timer helper ───────────────────────────────────────────────────

using Clock = std::chrono::high_resolution_clock;
using Ms = std::chrono::microseconds;

struct BenchResult {
    std::string name;
    size_t iterations;
    double totalMs;
    double avgUs;
    double throughputPerSec;

    void print() const {
        std::cout << "  " << name << ":\n"
                  << "    iterations=" << iterations
                  << "  total=" << std::fixed << std::setprecision(3)
                  << totalMs << "ms"
                  << "  avg=" << avgUs << "us"
                  << "  throughput=" << throughputPerSec << "/s\n";
    }
};

template <typename F>
BenchResult measure(const std::string &name, size_t iters, F &&fn) {
    auto start = Clock::now();
    for (size_t i = 0; i < iters; ++i) {
        fn();
    }
    auto end = Clock::now();
    double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
    double avgUs = (totalMs * 1000.0) / iters;
    double tps = (totalMs > 0) ? (iters / (totalMs / 1000.0)) : 0.0;
    return {name, iters, totalMs, avgUs, tps};
}

// ── Main ───────────────────────────────────────────────────────────

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // #1020：基准改测 canonical TagServiceAdapter + InMemoryTagStore(单一
    // canonical ITagService 实现),取代已退役的 legacy MockTagService。
    huayan::tagstore::InMemoryTagStore tagStore;
    TagServiceAdapter    tagService(tagStore, tagStore, nullptr);
    RuntimeDataBridge  bridge(&tagService);
    BindingEngine      bindingEngine;
    bindingEngine.setDataBridge(&bridge);
    MemoryTrendService trendService(&tagService);

    // Register tags.
    for (int i = 0; i < 1000; ++i) {
        std::ostringstream oss;
        oss << "bench.tag." << i;
        tagService.registerTag(QString::fromStdString(oss.str()), "double");
    }

    // ──────────────────────────────────────────────────────────
    //  Benchmark 1: Tag write throughput (single)
    // ──────────────────────────────────────────────────────────

    const size_t N_WRITE = 100000;
    auto r1 = measure("Tag write (single)", N_WRITE, [&] {
        tagService.updateTagValue("bench.tag.0", 42.0);
    });
    r1.print();

    // ──────────────────────────────────────────────────────────
    //  Benchmark 2: Tag write throughput (batch of 1000)
    // ──────────────────────────────────────────────────────────

    std::vector<QString> batchTags;
    for (int i = 0; i < 1000; ++i)
        batchTags.push_back(QString("bench.tag.%1").arg(i));

    const size_t N_BATCH = 1000;
    auto r2 = measure("Tag write (batch 1000)", N_BATCH, [&] {
        for (const auto &t : batchTags)
            tagService.updateTagValue(t, 99.0);
    });
    r2.print();

    // ──────────────────────────────────────────────────────────
    //  Benchmark 3: Tag read throughput
    // ──────────────────────────────────────────────────────────

    tagService.updateTagValue("bench.tag.0", 42.0);
    auto r3 = measure("Tag read (single)", N_WRITE, [&] {
        volatile auto v = bridge.getTagValue("bench.tag.0");
        (void)v;
    });
    r3.print();

    // ──────────────────────────────────────────────────────────
    //  Benchmark 4: DataBridge snapshot (1000 tags)
    // ──────────────────────────────────────────────────────────

    const size_t N_SNAP = 5000;
    auto r4 = measure("Bridge snapshot (1000 tags)", N_SNAP, [&] {
        volatile auto snap = bridge.snapshot();
        (void)snap;
    });
    r4.print();

    // ──────────────────────────────────────────────────────────
    //  Benchmark 5: BindingEngine refresh (single binding)
    // ──────────────────────────────────────────────────────────

    tagService.updateTagValue("bench.tag.0", 42.0);
    QObject target;
    bindingEngine.registerBinding(
        QVariantMap{{"bindingId", "bench_bind"},
                    {"tagName", "bench.tag.0"},
                    {"property", "value"},
                    {"sourcePath", "value"}},
        &target);

    const size_t N_REFRESH = 50000;
    auto r5 = measure("BindingEngine refresh", N_REFRESH, [&] {
        bindingEngine.refreshBinding("bench_bind");
    });
    r5.print();

    bindingEngine.unregisterBindingsForObject(&target);

    // ──────────────────────────────────────────────────────────
    //  Benchmark 6: TrendService sampleTick + query
    // ──────────────────────────────────────────────────────────

    TrendConfig cfg;
    cfg.id = "bench_trend";
    cfg.tagName = "bench.tag.0";
    cfg.sampleIntervalMs = 0;
    cfg.maxSamples = 100000;
    trendService.addTrendConfig(cfg);

    const size_t N_SAMPLE = 50000;
    auto r6 = measure("TrendService sampleTick", N_SAMPLE, [&] {
        trendService.sampleTick();
    });
    r6.print();

    auto now = QDateTime::currentDateTime();
    const size_t N_QUERY = 1000;
    auto r7 = measure("TrendService queryHistory", N_QUERY, [&] {
        volatile auto d = trendService.queryHistory("bench.tag.0",
                                                     now.addSecs(-60),
                                                     now.addSecs(60));
        (void)d;
    });
    r7.print();

    trendService.removeTrendConfig("bench_trend");

    // ──────────────────────────────────────────────────────────
    //  Benchmark 7: QJson serialization (1000 tag snapshot)
    // ──────────────────────────────────────────────────────────

    auto snap = bridge.snapshot();
    auto doc = QJsonDocument::fromVariant(snap);
    QByteArray json = doc.toJson(QJsonDocument::Compact);

    const size_t N_SERIAL = 5000;
    auto r8 = measure("QJson serialize (1000 tags)", N_SERIAL, [&] {
        auto d = QJsonDocument::fromVariant(snap);
        volatile auto j = d.toJson(QJsonDocument::Compact);
        (void)j;
    });
    r8.print();

    // ──────────────────────────────────────────────────────────
    //  Summary
    // ──────────────────────────────────────────────────────────

    std::cout << "\n--- Benchmark summary ---\n";
    bool allOk = true;

    // Sanity checks (not pass/fail, just informational thresholds).
    if (r1.avgUs > 50.0) {
        std::cout << "  WARN: tag write avg > 50us (" << r1.avgUs << "us)\n";
    }
    if (r5.avgUs > 100.0) {
        std::cout << "  WARN: binding refresh avg > 100us (" << r5.avgUs << "us)\n";
    }
    if (r6.avgUs > 200.0) {
        std::cout << "  WARN: trend sample avg > 200us (" << r6.avgUs << "us)\n";
    }

    // Hard failure: snapshot must contain 1000 tags.
    if (snap.size() < 1000) {
        std::cerr << "  FAIL: snapshot has only " << snap.size() << " tags (expected >=1000)\n";
        allOk = false;
    }

    if (!allOk) {
        std::cerr << "Benchmarks: FAILED\n";
        return 1;
    }

    std::cout << "Benchmarks: PASSED\n";
    return 0;
}
