/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Loop.cpp

File Description:
##  One thread serving sockets and timers
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/system.hpp"
#include "x/net/socket/Socket.hpp"
#include "x/net/loop/Loop.hpp"
#include <algorithm>
#include <thread>
#include <future>
#include <atomic>
#include <vector>
#include <mutex>
#include <map>

using Callback = std::shared_ptr<std::function<void(const x::net::Ready&)>>;
using Task = std::function<void(void)>;

struct x::net::Loop::Impl {
    struct Watch {
        Callback callback;
        std::size_t generation = 0; // the descriptor may be closed and reused during a turn
        bool write = false;
    };

    struct Timer {
        std::chrono::steady_clock::time_point due;
        std::chrono::milliseconds period{0}; // 0 = once
        std::shared_ptr<Task> task;
    };

    std::map<int, Watch> watches;
    std::map<std::size_t, Timer> timers;
    std::vector<Task> posted;
    std::size_t generation = 0;
    std::size_t timer = 0;
    x::net::Socket wake; // a datagram to itself ends the wait
    std::uint16_t wakePort = 0;
    std::thread thread;
    std::atomic<std::thread::id> id{};
    std::mutex lock; // posted and running
    bool running = false;
    std::atomic<bool> stopping = false;

    void signal(void)
    {
        const std::uint8_t loopback[4] = {127, 0, 0, 1};

        (void)this->wake.sendTo(x::net::IpAddress::fromBytes(loopback, true), this->wakePort, "w");
    };

    void drain(void)
    {
        std::string data;
        x::net::Peer from;

        while (this->wake.receiveFrom(data, from, 16) == x::net::Io::Done);
    };

    // A callback that throws doesn't stop the others
    static void guarded(const Task& task)
    {
        try {
            task();
        } catch (const std::exception&) {
            return; // utils::exception::IException included
        }
    };

    void run_posted(void)
    {
        std::vector<Task> tasks;

        {
            const std::lock_guard guard(this->lock);

            tasks.swap(this->posted);
        }
        for (const Task& task: tasks) guarded(task);
    };

    int run_timers(void)
    {
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        std::vector<std::size_t> due;

        for (const auto &[key, entry]: this->timers)
            if (entry.due <= now) due.push_back(key);
        for (const std::size_t key: due) {
            const auto it = this->timers.find(key);

            if (it == this->timers.end()) continue; // cancelled by a previous one

            const std::shared_ptr<Task> task = it->second.task;

            if (it->second.period.count() > 0) it->second.due = now + it->second.period;
            else this->timers.erase(it);
            guarded(*task);
        }

        // Time to wait until the next one, -1 = none
        int wait = -1;

        for (const auto &[_, entry]: this->timers) {
            const long long left = std::chrono::ceil<std::chrono::milliseconds>(entry.due - std::chrono::steady_clock::now()).count();
            const int bounded = static_cast<int>(std::clamp<long long>(left, 0, 60000));

            if (wait < 0 || bounded < wait) wait = bounded;
        }
        return wait;
    };

    void run(void)
    {
        std::vector<pollfd> descriptors;
        std::vector<std::size_t> generations;

        this->id = std::this_thread::get_id();
        while (!this->stopping) {
            this->run_posted();

            const int wait = this->run_timers();

            if (this->stopping) break;
            descriptors.assign(1, pollfd{});
            descriptors[0].fd = this->wake.fd();
            descriptors[0].events = POLLIN;
            generations.assign(1, 0);
            for (const auto &[fd, watch]: this->watches) {
                pollfd entry{};

                entry.fd = fd;
                entry.events = static_cast<short>(watch.write ? POLLIN | POLLOUT : POLLIN);
                descriptors.push_back(entry);
                generations.push_back(watch.generation);
            }
            if (utils::platform::poll(descriptors.data(), static_cast<nfds_t>(descriptors.size()), wait) <= 0) continue;
            if (descriptors[0].revents) this->drain();
            for (std::size_t i = 1; i < descriptors.size() && !this->stopping; ++i) {
                const short events = descriptors[i].revents;

                if (!events) continue;

                const auto it = this->watches.find(static_cast<int>(descriptors[i].fd));

                if (it == this->watches.end() || it->second.generation != generations[i]) continue;

                const Callback callback = it->second.callback; // it may remove itself
                const x::net::Ready ready{(events & POLLIN) != 0, (events & POLLOUT) != 0, (events & (POLLERR | POLLHUP | POLLNVAL)) != 0};

                guarded([&] {(*callback)(ready);});
            }
        }

        // The tasks never run are dropped: whoever waits on one is released
        std::vector<Task> dropped;

        {
            const std::lock_guard guard(this->lock);

            this->running = false;
            dropped.swap(this->posted);
        }
        this->id = std::thread::id{};
    };
};

void x::net::Loop::watch(const int fd, std::function<void(const x::net::Ready&)> callback)
{
    this->_impl->watches[fd] = {std::make_shared<std::function<void(const x::net::Ready&)>>(std::move(callback)), ++this->_impl->generation, false};
}

void x::net::Loop::wantWrite(const int fd, const bool wanted)
{
    const auto it = this->_impl->watches.find(fd);

    if (it != this->_impl->watches.end()) it->second.write = wanted;
}

void x::net::Loop::unwatch(const int fd) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->watches.erase(fd);
}

std::size_t x::net::Loop::after(const std::chrono::milliseconds delay, std::function<void(void)> task)
{
    this->_impl->timers[++this->_impl->timer] = {std::chrono::steady_clock::now() + delay, std::chrono::milliseconds(0), std::make_shared<Task>(std::move(task))};
    return this->_impl->timer;
}

std::size_t x::net::Loop::every(const std::chrono::milliseconds period, std::function<void(void)> task)
{
    const std::chrono::milliseconds step = std::max(period, std::chrono::milliseconds(1));

    this->_impl->timers[++this->_impl->timer] = {std::chrono::steady_clock::now() + step, step, std::make_shared<Task>(std::move(task))};
    return this->_impl->timer;
}

void x::net::Loop::cancel(const std::size_t id) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->timers.erase(id);
}

void x::net::Loop::post(std::function<void(void)> task)
{
    {
        const std::lock_guard guard(this->_impl->lock);

        this->_impl->posted.push_back(std::move(task));
    }
    this->_impl->signal();
}

void x::net::Loop::invoke(const std::function<void(void)>& task)
{
    std::unique_lock guard(this->_impl->lock);

    if (!this->_impl->running || this->inside()) {
        guard.unlock();
        task();
        return;
    }

    const std::shared_ptr<std::promise<void>> done = std::make_shared<std::promise<void>>();
    std::future<void> result = done->get_future();

    this->_impl->posted.push_back([&task, done] {
        try {
            task();
            done->set_value();
        } catch (...) {
            done->set_exception(std::current_exception());
        }
    });
    guard.unlock();
    this->_impl->signal();
    result.get(); // broken promise: the loop stopped meanwhile
}

_nodiscard bool x::net::Loop::inside(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->id.load() == std::this_thread::get_id();
}

void x::net::Loop::start(void)
{
    const std::lock_guard guard(this->_impl->lock);

    if (this->_impl->running || this->_impl->thread.joinable()) return;
    this->_impl->running = true;
    this->_impl->stopping = false;
    this->_impl->thread = std::thread([impl = this->_impl.get()] {impl->run();});
}

void x::net::Loop::stop(void)
{
    this->_impl->stopping = true;
    this->_impl->signal();
    if (this->_impl->thread.joinable() && !this->inside()) this->_impl->thread.join();
}

x::net::Loop::Loop(void)
: _impl{std::make_unique<Impl>()}
{
    this->_impl->wake = x::net::Socket::udp("127.0.0.1", 0);
    this->_impl->wakePort = this->_impl->wake.port();
}

x::net::Loop::~Loop()
{
    this->stop();

    // The callbacks own connections: released while the loop still answers unwatch() and cancel()
    std::map<int, Impl::Watch> watches;
    std::map<std::size_t, Impl::Timer> timers;

    watches.swap(this->_impl->watches);
    timers.swap(this->_impl->timers);
}
