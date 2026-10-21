#pragma once

#include "huayan/tagstore/InMemoryTagStore.h"

#include <cstdint>

namespace huayan::tagstore {

/// Canonical, Qt-free in-process demo / test-double Tag store. Seeds the same
/// demo tag set the legacy `MockTagService` exposes (pressure, motor_status,
/// tank_level, ...) behind the standard C++20 application ports, and advances a
/// simple simulation tick. This is the #1020 migration of "MockTagService" into
/// the canonical target layer — no QObject / QString / QVariant.
class MockTagStore : public InMemoryTagStore {
public:
    MockTagStore();

    /// Advance the simulation one tick: mutate demo tag values, refresh quality
    /// axes, and notify subscribers. Mirrors the legacy MockTagService demo
    /// behavior at the canonical application-port level (no Qt).
    void simulateTick();

private:
    void seed();
    std::int64_t m_tick = 0;
};

}  // namespace huayan::tagstore
