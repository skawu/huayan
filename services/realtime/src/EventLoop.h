#pragma once
/// Huayan V0.4.0.0 — Single-threaded event loop.
///
/// Uses epoll + timerfd on Linux for efficient I/O multiplexing.
/// The MQTT client library (paho-mqtt-cpp) runs its own internal I/O thread;
/// this loop handles timer callbacks and keeps the process alive.

#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <chrono>

namespace huayan {
namespace realtime {

struct TimerEntry {
    int id;
    int fd;           // timerfd
    int intervalMs;
    std::function<void()> callback;
};

class EventLoop {
public:
    EventLoop();
    ~EventLoop();

    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    /// Add a repeating timer. Returns timer ID (>= 0) or -1 on error.
    int addTimer(int intervalMs, std::function<void()> callback);

    /// Remove a timer by ID.
    void removeTimer(int id);

    /// Run the event loop (blocks until stop() is called).
    void run();

    /// Signal the loop to stop after the current iteration.
    void stop();

    bool isRunning() const { return running_.load(std::memory_order_acquire); }

private:
    void processTimers();

    int epollFd_;
    int eventFd_;       // eventfd for wakeup
    std::atomic<bool> running_{false};
    std::mutex mutex_;
    std::map<int, TimerEntry> timers_;   // keyed by timer fd
    int nextTimerId_ = 0;
};

} // namespace realtime
} // namespace huayan
