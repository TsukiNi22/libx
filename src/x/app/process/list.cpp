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
##  @file list.cpp

File Description:
##  Processes of the machine: their trees, ended, frozen and freed
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/child.hpp"
#include "x/app/process/list.hpp"
#include "x/app/system.hpp"
#include <algorithm>
#include <set>

static constexpr int PAUSE_ROUNDS = 32; // one that cannot be frozen may start others for ever

//----------------------------------------------------------------//
/* FUNCTION */

static const x::app::ProcessInfo* find_process(const std::vector<x::app::ProcessInfo>& all, const long long pid)
{
    const auto found = std::ranges::find(all, pid, &x::app::ProcessInfo::pid);

    return found == all.end() ? nullptr : &*found;
}

// The id of an ended parent is given again: a process older than its parent is not its child
static bool born_of(const x::app::ProcessInfo& child, const x::app::ProcessInfo& parent)
{
    const std::chrono::system_clock::time_point unknown = {};

    if (child.parent != parent.pid || child.pid == parent.pid) return false;
    return child.started == unknown || parent.started == unknown || child.started >= parent.started;
}

// Ended meanwhile, what was asked of it is moot
static bool gone(const long long pid)
{
    return find_process(x::app::processes(), pid) == nullptr;
}

std::vector<x::app::ProcessInfo> x::app::process_tree(const long long pid)
{
    const std::vector<x::app::ProcessInfo> all = x::app::processes();
    const x::app::ProcessInfo* root = find_process(all, pid);
    std::vector<x::app::ProcessInfo> tree;

    if (root == nullptr) return tree;
    tree.push_back(*root);
    for (std::size_t i = 0; i < tree.size(); ++i) {
        const x::app::ProcessInfo parent = tree[i]; // a copy: the tree grows
        for (const x::app::ProcessInfo& process: all)
            if (born_of(process, parent) && find_process(tree, process.pid) == nullptr) tree.push_back(process);
    }
    return tree;
}

std::vector<x::app::ProcessInfo> x::app::ancestors(const long long pid)
{
    const std::vector<x::app::ProcessInfo> all = x::app::processes();
    const x::app::ProcessInfo* current = find_process(all, pid);
    std::vector<x::app::ProcessInfo> found;

    while (current != nullptr) {
        const x::app::ProcessInfo* parent = find_process(all, current->parent);
        if (parent == nullptr || parent->pid == pid || !born_of(*current, *parent) || find_process(found, parent->pid) != nullptr) break;
        found.push_back(*parent);
        current = parent;
    }
    return found;
}

bool x::app::pause_tree(const long long pid)
{
    const long long self = x::app::process_id(); // never frozen: it would not be freed
    std::set<long long> frozen;
    bool done = true;
    bool found = true;

    if (pid <= 1) return false;
    // Listed again until nothing new: some are started while the others are frozen
    for (int round = 0; found && round < PAUSE_ROUNDS; ++round) {
        const std::vector<x::app::ProcessInfo> tree = x::app::process_tree(pid);
        if (tree.empty() && round == 0) return false;
        found = false;
        for (const x::app::ProcessInfo& process: tree) {
            if (process.pid == self || !frozen.insert(process.pid).second) continue;
            found = true;
            if (!x::app::platform::order_process(process.pid, x::app::platform::Order::Pause) && !gone(process.pid)) done = false;
        }
    }
    return done && !found;
}

bool x::app::resume_tree(const long long pid)
{
    const long long self = x::app::process_id();
    bool done = true;

    if (pid <= 1) return false;

    const std::vector<x::app::ProcessInfo> tree = x::app::process_tree(pid);
    for (const x::app::ProcessInfo& process: tree)
        if (process.pid != self && !x::app::platform::order_process(process.pid, x::app::platform::Order::Resume) && !gone(process.pid)) done = false;
    return done && !tree.empty();
}

bool x::app::stop_tree(const long long pid, const bool force)
{
    const long long self = x::app::process_id();
    const x::app::platform::Order order = force ? x::app::platform::Order::Kill : x::app::platform::Order::Ask;
    bool done = true;

    if (pid <= 1 || x::app::process_tree(pid).empty()) return false;
    if (force) (void)x::app::pause_tree(pid); // none starts another while they are ended

    std::vector<x::app::ProcessInfo> tree = x::app::process_tree(pid);
    // The caller last: it lives to reach the others
    (void)std::ranges::stable_partition(tree, [self](const x::app::ProcessInfo& process) {return process.pid != self;});
    for (const x::app::ProcessInfo& process: tree)
        if (!x::app::platform::order_process(process.pid, order) && !gone(process.pid)) done = false;
    return done;
}
