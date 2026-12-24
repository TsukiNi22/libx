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
##  @file FileWatch.cpp

File Description:
##  Changes of files and folders, grouped and told on a thread
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/watch/FileWatch.hpp"
#include "x/app/platform/watch.hpp"
#include <algorithm>
#include <thread>
#include <atomic>
#include <map>

struct x::app::FileWatch::Impl {
    std::unique_ptr<x::app::platform::IWatcher> watcher;
    x::app::FileWatch::Handler changed;
    std::chrono::milliseconds group;
    std::map<std::filesystem::path, bool> files; // watched one by one: true while they exist
    std::string error;
    std::atomic<bool> stopping = false;
    std::thread thread;

    void run(void);
    void deliver(const std::vector<x::app::Change>& raw);
};

//----------------------------------------------------------------//
/* FUNCTION */

void x::app::FileWatch::Impl::run(void)
{
    std::vector<x::app::Change> raw;

    while (!this->stopping) {
        if (!this->watcher->wait(std::chrono::milliseconds(-1), raw)) return;
        if (raw.empty()) continue;

        // What comes with the first change is told with it
        const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + this->group;
        for (std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now(); now < end; now = std::chrono::steady_clock::now())
            if (!this->watcher->wait(std::chrono::ceil<std::chrono::milliseconds>(end - now), raw)) return;
        this->deliver(raw);
        raw.clear();
    }
}

// Each path once, told by what it was at first and what is there now
void x::app::FileWatch::Impl::deliver(const std::vector<x::app::Change>& raw)
{
    std::vector<x::app::Change> firsts;
    std::map<std::filesystem::path, std::size_t> seen;
    std::vector<x::app::Change> told;

    for (const x::app::Change& change: raw) {
        const auto [at, added] = seen.try_emplace(change.path, firsts.size());
        if (added) firsts.push_back(change);
        else if (change.kind == x::app::ChangeKind::Rescan) firsts[at->second].kind = x::app::ChangeKind::Rescan;
    }
    for (const x::app::Change& change: firsts) {
        std::error_code error;
        const bool exists = std::filesystem::exists(std::filesystem::symlink_status(change.path, error));
        const auto file = this->files.find(change.path);
        // A file watched alone and replaced is the same one for the caller
        const bool created = file != this->files.end() ? !file->second : change.kind == x::app::ChangeKind::Created;

        if (file != this->files.end()) file->second = exists;
        if (change.kind == x::app::ChangeKind::Rescan) told.push_back(change);
        else if (exists) told.push_back({.path = change.path, .kind = created ? x::app::ChangeKind::Created : x::app::ChangeKind::Modified});
        else if (!created) told.push_back({.path = change.path, .kind = x::app::ChangeKind::Removed}); // else made and gone
    }
    if (told.empty() || this->stopping) return;
    try {
        this->changed(told);
    } catch (...) {} // the watch goes on
}

const std::string& x::app::FileWatch::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (pimpl: Impl is private to this file)
{
    return this->_impl->error;
}

x::app::FileWatch::FileWatch(std::vector<std::filesystem::path> paths, const bool recursive, x::app::FileWatch::Handler changed, const std::chrono::milliseconds group)
: _impl{std::make_unique<Impl>()}
{
    this->_impl->watcher = x::app::platform::make_watcher();
    this->_impl->changed = std::move(changed);
    this->_impl->group = group;
    for (const std::filesystem::path& path: paths) {
        const std::string reason = this->_impl->watcher->watch(path, recursive);
        std::error_code error;
        if (!reason.empty()) this->_impl->error += (this->_impl->error.empty() ? "" : "; ") + reason;
        else if (!std::filesystem::is_directory(path, error)) this->_impl->files[path] = true;
    }
    if (this->_impl->changed) this->_impl->thread = std::thread(&Impl::run, this->_impl.get());
}

x::app::FileWatch::~FileWatch()
{
    this->_impl->stopping = true;
    this->_impl->watcher->wake();
    if (this->_impl->thread.joinable()) this->_impl->thread.join();
}
