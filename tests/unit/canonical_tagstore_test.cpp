// #1020 — Qt-free test for the canonical in-memory Tag store.
//
// Verifies the concrete store implementing the three standard C++20 application
// ports (ITagQueryService / ITagCommandService / ITagSubscriptionService) behaves
// correctly: define/find/update domain state, and publish/subscribe semantics.
// Links only hy_tagstore + hy_domain + hy_application — no Qt.

#include <huayan/tagstore/InMemoryTagStore.h>

#include <cassert>
#include <iostream>
#include <string>

namespace dom = huayan::domain::tag;
namespace app = huayan::application::tag;

class CanonicalTagStoreCaptureSink : public app::ITagSubscriptionSink {
public:
    void onTagUpdated(const dom::TagSnapshot& snap) override
    {
        ++m_count;
        m_lastId = snap.definition.id.value;
        if (!std::holds_alternative<std::monostate>(snap.value)) {
            m_lastHadValue = true;
        }
    }
    int m_count = 0;
    std::string m_lastId;
    bool m_lastHadValue = false;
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
    huayan::tagstore::InMemoryTagStore store;

    // defineTag rejects empty id; accepts valid definition.
    CHECK(!store.defineTag(dom::TagDefinition{}));
    dom::TagDefinition def;
    def.id = dom::TagId{"pressure"};
    def.name = "出口压力";
    def.dataType = dom::TagDataType::Double;
    CHECK(store.defineTag(def));

    // findById returns the default (unknown / never-observed) state.
    auto found = store.findById("pressure");
    CHECK(found.has_value());
    CHECK(found->definition.id.value == "pressure");
    CHECK(found->sampleQuality == dom::SampleQuality::Unknown);
    CHECK(found->freshness == dom::TagFreshness::NeverObserved);

    // Unknown tag -> nullopt.
    CHECK(!store.findById("does.not.exist").has_value());

    // updateSnapshot replaces state and notifies subscribers.
    CanonicalTagStoreCaptureSink sink;
    store.subscribe(&sink);
    dom::TagSnapshot snap;
    snap.definition = def;
    snap.value = 1.28;
    snap.sampleQuality = dom::SampleQuality::Good;
    snap.freshness = dom::TagFreshness::Fresh;
    snap.connectivity = dom::TagConnectivity::Connected;
    CHECK(store.updateSnapshot(snap));
    CHECK(sink.m_count == 1);
    CHECK(sink.m_lastId == "pressure");
    CHECK(sink.m_lastHadValue);

    auto updated = store.findById("pressure");
    CHECK(updated.has_value());
    CHECK(std::holds_alternative<double>(updated->value));
    CHECK(std::get<double>(updated->value) == 1.28);
    CHECK(updated->sampleQuality == dom::SampleQuality::Good);

    // unsubscribe stops further notifications.
    store.unsubscribe(&sink);
    dom::TagSnapshot snap2 = snap;
    snap2.value = 2.0;
    CHECK(store.updateSnapshot(snap2));
    CHECK(sink.m_count == 1); // unchanged after unsubscribe

    if (g_failures == 0) {
        std::cout << "canonical_tagstore_test: PASS\n";
        return 0;
    }
    std::cerr << "canonical_tagstore_test: " << g_failures << " FAILURE(S)\n";
    return 1;
}
