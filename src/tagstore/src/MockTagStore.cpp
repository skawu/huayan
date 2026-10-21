#include "huayan/tagstore/MockTagStore.h"

#include <huayan/domain/tag/Tag.h>

#include <cmath>
#include <string>

namespace huayan::tagstore {

namespace {

void seedOne(InMemoryTagStore& store,
             const char* id,
             const char* name,
             domain::tag::TagDataType type,
             const domain::tag::TagValue& value)
{
    domain::tag::TagDefinition def;
    def.id = domain::tag::TagId{id};
    def.name = name;
    def.dataType = type;
    store.defineTag(def);

    domain::tag::TagSnapshot snap;
    snap.definition = def;
    snap.value = value;
    snap.sampleQuality = domain::tag::SampleQuality::Good;
    snap.freshness = domain::tag::TagFreshness::Fresh;
    snap.connectivity = domain::tag::TagConnectivity::Connected;
    store.updateSnapshot(snap);
}

}  // namespace

MockTagStore::MockTagStore()
{
    seed();
}

void MockTagStore::seed()
{
    seedOne(*this, "pressure", "出口压力", domain::tag::TagDataType::Double, 1.28);
    seedOne(*this, "motor_status", "电机状态", domain::tag::TagDataType::String, std::string{"运行"});
    seedOne(*this, "tank_level", "储罐液位", domain::tag::TagDataType::Double, 65.0);
}

void MockTagStore::simulateTick()
{
    ++m_tick;

    auto pressure = findById("pressure");
    if (pressure) {
        domain::tag::TagSnapshot snap = *pressure;
        snap.value = 1.28 + 0.1 * std::sin(static_cast<double>(m_tick) * 0.5);
        snap.sampleQuality = domain::tag::SampleQuality::Good;
        snap.freshness = domain::tag::TagFreshness::Fresh;
        snap.connectivity = domain::tag::TagConnectivity::Connected;
        updateSnapshot(snap);  // notifies subscribers
    }

    if (m_tick % 5 == 0) {
        auto motor = findById("motor_status");
        if (motor) {
            domain::tag::TagSnapshot snap = *motor;
            const bool fault = (m_tick % 10 == 0);
            snap.value = std::string{fault ? "故障" : "停止"};
            snap.sampleQuality = fault ? domain::tag::SampleQuality::Bad : domain::tag::SampleQuality::Good;
            updateSnapshot(snap);
        }
    }
}

}  // namespace huayan::tagstore
