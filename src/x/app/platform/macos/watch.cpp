/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file watch.cpp

File Description:
##  Changes of files found by looking at intervals
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/watch.hpp"
#include <condition_variable>
#include <mutex>
#include <map>

static constexpr std::chrono::milliseconds INTERVAL(500);

//----------------------------------------------------------------//
/* CLASS */

// Its time of writing and its size, what tells a change
using Look = std::pair<std::filesystem::file_time_type, std::uintmax_t>;
using Looks = std::map<std::filesystem::path, Look>;

struct Root {
    std::filesystem::path path;
    bool recursive = false;
    Looks looks;
};

class Polling: public x::app::platform::IWatcher {
    private:
        std::vector<Root> _roots;
        std::chrono::steady_clock::time_point _looked = std::chrono::steady_clock::now();
        std::condition_variable _wakes;
        std::mutex _lock;
        bool _woken = false;

    public:
        // ------------ Function ---------- //
        _nodiscard std::string watch(const std::filesystem::path& path, const bool recursive) override;
        _nodiscard bool wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes) override;
        void wake(void) override;
};

//----------------------------------------------------------------//
/* FUNCTION */

static void add_look(Looks& looks, const std::filesystem::path& path)
{
    std::error_code failure;
    const bool folder = std::filesystem::is_directory(path, failure);
    const std::filesystem::file_time_type written = std::filesystem::last_write_time(path, failure);

    if (failure) return; // gone
    // A folder is there or not: what it holds tells the rest
    looks[path] = folder ? Look{} : Look{written, std::filesystem::file_size(path, failure)};
}

static Looks look(const Root& root)
{
    Looks looks;
    std::error_code failure;
    const std::filesystem::directory_options options = std::filesystem::directory_options::skip_permission_denied;

    if (!std::filesystem::is_directory(root.path, failure)) {
        add_look(looks, root.path);
    } else if (root.recursive) {
        for (std::filesystem::recursive_directory_iterator entry(root.path, options, failure), end; !failure && entry != end; entry.increment(failure))
            add_look(looks, entry->path());
    } else {
        for (std::filesystem::directory_iterator entry(root.path, options, failure), end; !failure && entry != end; entry.increment(failure))
            add_look(looks, entry->path());
    }
    return looks;
}

std::string Polling::watch(const std::filesystem::path& path, const bool recursive)
{
    std::error_code failure;
    Root root = {.path = path, .recursive = recursive, .looks = {}};

    if (!std::filesystem::exists(path, failure)) return path.string() + ": no such file or folder";
    root.looks = look(root);
    this->_roots.push_back(std::move(root));
    return "";
}

bool Polling::wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes)
{
    const std::chrono::steady_clock::time_point end = timeout.count() < 0 ? std::chrono::steady_clock::time_point::max()
        : std::chrono::steady_clock::now() + timeout;
    const std::size_t before = changes.size();
    std::unique_lock<std::mutex> held(this->_lock);

    while (true) {
        if (this->_wakes.wait_until(held, std::min(end, this->_looked + INTERVAL), [this] {return this->_woken;})) return false;
        if (std::chrono::steady_clock::now() >= this->_looked + INTERVAL) {
            this->_looked = std::chrono::steady_clock::now();
            for (Root& root: this->_roots) {
                Looks now = look(root);
                for (const auto &[path, seen]: now) {
                    const auto old = root.looks.find(path);
                    if (old == root.looks.end()) changes.push_back({.path = path, .kind = x::app::ChangeKind::Created});
                    else if (old->second != seen) changes.push_back({.path = path, .kind = x::app::ChangeKind::Modified});
                }
                for (const auto &[path, seen]: root.looks)
                    if (!now.contains(path)) changes.push_back({.path = path, .kind = x::app::ChangeKind::Removed});
                root.looks = std::move(now);
            }
        }
        if (changes.size() > before || std::chrono::steady_clock::now() >= end) return true;
    }
}

void Polling::wake(void)
{
    {
        const std::lock_guard<std::mutex> held(this->_lock);
        this->_woken = true;
    }
    this->_wakes.notify_all();
}

std::unique_ptr<x::app::platform::IWatcher> x::app::platform::make_watcher(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::make_unique<Polling>();
}
