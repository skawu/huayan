#include "EventLoop.h"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#include <unistd.h>

namespace huayan {
namespace realtime {

EventLoop::EventLoop()
{
    epollFd_ = epoll_create1(EPOLL_CLOEXEC);
    if (epollFd_ < 0) {
        throw std::runtime_error(std::string("epoll_create1 failed: ") + strerror(errno));
    }

    eventFd_ = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (eventFd_ < 0) {
        close(epollFd_);
        throw std::runtime_error(std::string("eventfd failed: ") + strerror(errno));
    }

    // Register eventfd for wakeup.
    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = eventFd_;
    if (epoll_ctl(epollFd_, EPOLL_CTL_ADD, eventFd_, &ev) < 0) {
        close(eventFd_);
        close(epollFd_);
        throw std::runtime_error(std::string("epoll_ctl add eventfd failed: ") + strerror(errno));
    }
}

EventLoop::~EventLoop()
{
    stop();

    // Close all timer fds.
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [fd, entry] : timers_) {
        epoll_ctl(epollFd_, EPOLL_CTL_DEL, fd, nullptr);
        close(fd);
    }
    timers_.clear();

    close(eventFd_);
    close(epollFd_);
}

int EventLoop::addTimer(int intervalMs, std::function<void()> callback)
{
    if (intervalMs <= 0) return -1;

    int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK);
    if (tfd < 0) return -1;

    // Configure timer: fire after intervalMs, then repeat every intervalMs.
    struct itimerspec its{};
    its.it_value.tv_sec = intervalMs / 1000;
    its.it_value.tv_nsec = (intervalMs % 1000) * 1000000L;
    its.it_interval.tv_sec = intervalMs / 1000;
    its.it_interval.tv_nsec = (intervalMs % 1000) * 1000000L;

    if (timerfd_settime(tfd, 0, &its, nullptr) < 0) {
        close(tfd);
        return -1;
    }

    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = tfd;
    if (epoll_ctl(epollFd_, EPOLL_CTL_ADD, tfd, &ev) < 0) {
        close(tfd);
        return -1;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    int id = nextTimerId_++;
    timers_[tfd] = {id, tfd, intervalMs, std::move(callback)};
    return id;
}

void EventLoop::removeTimer(int id)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = timers_.begin(); it != timers_.end(); ++it) {
        if (it->second.id == id) {
            epoll_ctl(epollFd_, EPOLL_CTL_DEL, it->first, nullptr);
            close(it->first);
            timers_.erase(it);
            return;
        }
    }
}

void EventLoop::run()
{
    running_.store(true, std::memory_order_release);

    constexpr int MAX_EVENTS = 64;
    epoll_event events[MAX_EVENTS];

    while (running_.load(std::memory_order_acquire)) {
        int nfds = epoll_wait(epollFd_, events, MAX_EVENTS, 1000 /* 1s timeout */);
        if (nfds < 0) {
            if (errno == EINTR) continue;
            break;
        }

        for (int i = 0; i < nfds; ++i) {
            int fd = events[i].data.fd;

            if (fd == eventFd_) {
                // Wakeup signal — drain the eventfd.
                uint64_t val;
                read(eventFd_, &val, sizeof(val));
                continue;
            }

            // Timer fd: drain and invoke callback.
            uint64_t expirations;
            read(fd, &expirations, sizeof(expirations));

            std::function<void()> cb;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                auto it = timers_.find(fd);
                if (it != timers_.end()) {
                    cb = it->second.callback;
                }
            }
            if (cb) cb();
        }
    }
}

void EventLoop::stop()
{
    if (!running_.exchange(false, std::memory_order_acq_rel))
        return;

    // Wake up epoll_wait.
    uint64_t val = 1;
    write(eventFd_, &val, sizeof(val));
}

} // namespace realtime
} // namespace huayan
