// #1020 — Qt-free canonical Tag layer test.
//
// Exercises the standard C++20 target layer (huayan::domain::tag +
// huayan::application::tag) WITHOUT any Qt dependency, proving the public
// backend interfaces are standard C++20 and that the domain state / application
// port contracts behave as specified. This is the "no-Qt backend build +
// subscription/quality/error path tests pass" acceptance slice for #1020.
//
// Links only hy_domain + hy_application (header-only, cxx_std_20). No QObject,
// QString, QVariant, or QtTest. A minimal assert-runner keeps it dependency-free.

#include <huayan/domain/tag/Tag.h>
#include <huayan/application/tag/TagService.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

namespace dom = huayan::domain::tag;
namespace app = huayan::application::tag;

// In-test stub implementing the canonical subscription port so we can verify
// publish/subscribe semantics without any concrete runtime service.
class StubSubscription : public app::ITagSubscriptionService {
public:
    void subscribe(app::ITagSubscriptionSink *sink) override
    {
        if (std::find(m_sinks.begin(), m_sinks.end(), sink) == m_sinks.end()) {
            m_sinks.push_back(sink);
        }
    }
    void unsubscribe(app::ITagSubscriptionSink *sink) override
    {
        auto it = std::find(m_sinks.begin(), m_sinks.end(), sink);
        if (it != m_sinks.end()) {
            m_sinks.erase(it);
        }
    }
    void publish(std::span<const dom::TagSnapshot> snapshots) override
    {
        for (auto *sink : m_sinks) {
            for (const auto &snap : snapshots) {
                sink->onTagUpdated(snap);
            }
        }
    }
    int sinkCount() const { return static_cast<int>(m_sinks.size()); }

private:
    std::vector<app::ITagSubscriptionSink *> m_sinks;
};

class RecordingSink : public app::ITagSubscriptionSink {
public:
    void onTagUpdated(const dom::TagSnapshot &snap) override
    {
        ++m_count;
        m_lastId = snap.definition.id.value;
    }
    int m_count = 0;
    std::string m_lastId;
};

static int g_failures = 0;

#define CHECK(cond)                                                                     \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            std::cerr << "FAIL: " #cond " @ line " << __LINE__ << "\n";                 \
            ++g_failures;                                                               \
        }                                                                               \
    } while (0)

int main()
{
    // ── domain: value variant + type compatibility ──
    dom::TagValue numeric = 12.5;
    CHECK(std::holds_alternative<double>(numeric));
    CHECK(dom::isValueCompatible(dom::TagDataType::Double, numeric));
    CHECK(!dom::isValueCompatible(dom::TagDataType::Int64, numeric));

    dom::TagValue text = std::string("运行");
    CHECK(std::holds_alternative<std::string>(text));
    CHECK(dom::isValueCompatible(dom::TagDataType::String, text));

    dom::TagValue empty = std::monostate{};
    CHECK(dom::isValueCompatible(dom::TagDataType::Double, empty));

    // ── domain: canonical enum string forms ──
    CHECK(dom::toString(dom::SampleQuality::Good) == "good");
    CHECK(dom::toString(dom::SampleQuality::Uncertain) == "uncertain");
    CHECK(dom::toString(dom::SampleQuality::Bad) == "bad");
    CHECK(dom::toString(dom::TagFreshness::NeverObserved) == "never-observed");
    CHECK(dom::toString(dom::TagFreshness::Fresh) == "fresh");
    CHECK(dom::toString(dom::TagConnectivity::Connected) == "connected");
    CHECK(dom::toString(dom::TagConnectivity::Disconnected) == "disconnected");

    // ── domain: effective sample quality collapses freshness/connectivity ──
    CHECK(dom::effectiveSampleQuality(dom::SampleQuality::Good,
                                      dom::TagFreshness::Stale,
                                      dom::TagConnectivity::Connected)
          == dom::SampleQuality::Unknown);
    CHECK(dom::effectiveSampleQuality(dom::SampleQuality::Good,
                                      dom::TagFreshness::Fresh,
                                      dom::TagConnectivity::Connected)
          == dom::SampleQuality::Good);
    CHECK(dom::effectiveSampleQuality(dom::SampleQuality::Good,
                                      dom::TagFreshness::Fresh,
                                      dom::TagConnectivity::Disconnected)
          == dom::SampleQuality::Unknown);
    CHECK(dom::effectiveSampleQuality(dom::SampleQuality::Bad,
                                      dom::TagFreshness::NeverObserved,
                                      dom::TagConnectivity::Error)
          == dom::SampleQuality::Unknown);

    // ── domain: snapshot carries independent quality axes ──
    dom::TagSnapshot snap;
    snap.definition.id = dom::TagId{"pressure"};
    snap.definition.name = "出口压力";
    snap.definition.dataType = dom::TagDataType::Double;
    snap.value = 1.28;
    snap.sampleQuality = dom::SampleQuality::Good;
    snap.freshness = dom::TagFreshness::Fresh;
    snap.connectivity = dom::TagConnectivity::Connected;
    CHECK(snap.definition.id.value == "pressure");
    CHECK(std::holds_alternative<double>(snap.value));

    // ── application: subscription port semantics (subscribe/publish/unsubscribe) ──
    StubSubscription sub;
    RecordingSink sinkA;
    RecordingSink sinkB;
    CHECK(sub.sinkCount() == 0);

    sub.subscribe(&sinkA);
    sub.subscribe(&sinkB);
    CHECK(sub.sinkCount() == 2);

    const std::array<dom::TagSnapshot, 1> batch = {snap};
    sub.publish(batch);
    CHECK(sinkA.m_count == 1);
    CHECK(sinkB.m_count == 1);
    CHECK(sinkA.m_lastId == "pressure");

    sub.unsubscribe(&sinkA);
    CHECK(sub.sinkCount() == 1);
    sub.publish(batch);
    CHECK(sinkA.m_count == 1); // unchanged after unsubscribe
    CHECK(sinkB.m_count == 2);

    // ── application: query/command ports are overridable interfaces ──
    static_assert(std::is_abstract_v<app::ITagQueryService>,
                  "ITagQueryService must remain a pure interface");
    static_assert(std::is_abstract_v<app::ITagCommandService>,
                  "ITagCommandService must remain a pure interface");

    if (g_failures == 0) {
        std::cout << "canonical_tag_test: PASS\n";
        return 0;
    }
    std::cerr << "canonical_tag_test: " << g_failures << " FAILURE(S)\n";
    return 1;
}
