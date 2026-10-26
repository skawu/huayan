// #1020 — Qt-free test for the canonical MockTagStore (test-double).
//
// Verifies the #1020 migration of "MockTagService" into the canonical target
// layer: a Qt-free in-process store seeding the same demo tags the legacy
// MockTagService exposes, driving the standard C++20 application ports. Links
// only hy_tagstore + hy_domain + hy_application — no Qt.

#include <huayan/tagstore/MockTagStore.h>

#include <iostream>
#include <string>

namespace dom = huayan::domain::tag;
namespace app = huayan::application::tag;

class CanonicalMockTagStoreCaptureSink : public app::ITagSubscriptionSink {
public:
    void onTagUpdated(const dom::TagSnapshot& snap) override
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
    huayan::tagstore::MockTagStore store;

    // Seeded demo tags resolve through the canonical query port.
    auto pressure = store.findById("pressure");
    CHECK(pressure.has_value());
    CHECK(std::holds_alternative<double>(pressure->value));
    CHECK(std::get<double>(pressure->value) > 1.0 && std::get<double>(pressure->value) < 1.5);

    auto motor = store.findById("motor_status");
    CHECK(motor.has_value());
    CHECK(std::holds_alternative<std::string>(motor->value));
    CHECK(std::get<std::string>(motor->value) == "运行");

    CHECK(!store.findById("does.not.exist").has_value());

    // Subscription port: ticks notify registered sinks.
    CanonicalMockTagStoreCaptureSink sink;
    store.subscribe(&sink);
    CHECK(sink.m_count == 0);
    store.simulateTick();
    CHECK(sink.m_count >= 1);  // pressure updates every tick

    for (int i = 0; i < 6; ++i) {
        store.simulateTick();
    }
    CHECK(sink.m_count >= 6);

    // After tick 5 the motor_status flips away from "运行".
    auto motorLater = store.findById("motor_status");
    CHECK(motorLater.has_value());
    CHECK(std::get<std::string>(motorLater->value) != "运行");

    if (g_failures == 0) {
        std::cout << "canonical_mocktagstore_test: PASS\n";
        return 0;
    }
    std::cerr << "canonical_mocktagstore_test: " << g_failures << " FAILURE(S)\n";
    return 1;
}
