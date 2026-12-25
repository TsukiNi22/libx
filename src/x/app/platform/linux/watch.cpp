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
##  Changes of files told by inotify
\**************************************************************/

#define _Attribute
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/app/platform/watch.hpp"
#include "x/app/platform/child.hpp"
#include <sys/inotify.h>
#include <system_error>
#include <unistd.h>
#include <poll.h>
#include <cerrno>
#include <array>
#include <map>

static constexpr std::uint32_t WATCHED = IN_CREATE | IN_MOVED_TO | IN_CLOSE_WRITE | IN_MODIFY | IN_DELETE | IN_MOVED_FROM
    | IN_DELETE_SELF | IN_MOVE_SELF | IN_ONLYDIR;

//----------------------------------------------------------------//
/* CLASS */

// A folder watched: all of it, or some files of it
struct Watched {
    std::filesystem::path folder;
    bool all = false;
    bool recursive = false;
    bool asked = false; // given by the caller, not found under one
    std::map<std::string, std::filesystem::path> names; // of the files asked, with the path given
};

class Inotify: public x::app::platform::IWatcher {
    private:
        int _events = -1;
        int _refused = 0; // errno of inotify_init1 when there is no instance left
        utils::encapsulation::Pipe _woken = x::app::platform::new_pipe();
        std::map<int, Watched> _watched;

        // ------------ Function ---------- //
        _nodiscard Watched* add(const std::filesystem::path& folder, std::string& error);
        _nodiscard std::string add_tree(const std::filesystem::path& folder, std::vector<x::app::Change>* found);
        void drop_tree(const std::filesystem::path& folder);
        void event(const struct inotify_event& event, std::vector<x::app::Change>& changes);

    public:
        _nodiscard std::string watch(const std::filesystem::path& path, const bool recursive) override;
        _nodiscard bool wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes) override;
        void wake(void) override;

        // ---------- Constructor --------- //
        Inotify(void);

        // ----------- Destructor --------- //
        ~Inotify() override;
};

//----------------------------------------------------------------//
/* FUNCTION */

Inotify::Inotify(void)
: _events{::inotify_init1(IN_NONBLOCK | IN_CLOEXEC)}
{
    if (this->_events < 0) this->_refused = errno;
}

Inotify::~Inotify()
{
    if (this->_events >= 0) utils::platform::close(this->_events);
}

// The same folder asked twice is one watch
Watched* Inotify::add(const std::filesystem::path& folder, std::string& error)
{
    const int id = (this->_events < 0) ? -1 : ::inotify_add_watch(this->_events, folder.c_str(), WATCHED);

    if (id < 0) {
        const int code = (this->_events < 0) ? this->_refused : errno;
        error = folder.string() + ": " + std::error_code(code, std::generic_category()).message();
        return nullptr;
    }

    Watched& watched = this->_watched[id];
    if (watched.folder.empty()) watched.folder = folder;
    return &watched;
}

// The folders under one, what they hold given to `found` when they appeared meanwhile
std::string Inotify::add_tree(const std::filesystem::path& folder, std::vector<x::app::Change>* found)
{
    std::string error;
    std::error_code failure;
    Watched* watched = this->add(folder, error);

    if (watched == nullptr) return error;
    watched->all = true;
    watched->recursive = true;
    for (std::filesystem::directory_iterator entry(folder, failure), end; !failure && entry != end; entry.increment(failure)) {
        std::error_code unknown;
        if (found != nullptr) found->push_back({.path = entry->path(), .kind = x::app::ChangeKind::Created});
        if (!entry->is_directory(unknown) || entry->is_symlink(unknown)) continue;
        const std::string reason = this->add_tree(entry->path(), found);
        if (error.empty()) error = reason;
    }
    return error;
}

// A folder moved away keeps its watches, under a name that is no longer its own
void Inotify::drop_tree(const std::filesystem::path& folder)
{
    const std::string under = folder.string() + "/";

    std::erase_if(this->_watched, [this, &folder, &under](const std::pair<const int, Watched>& entry) {
        if (entry.second.folder != folder && !entry.second.folder.string().starts_with(under)) return false;
        (void)::inotify_rm_watch(this->_events, entry.first);
        return true;
    });
}

std::string Inotify::watch(const std::filesystem::path& path, const bool recursive)
{
    std::error_code failure;
    std::string error;
    const std::filesystem::file_status status = std::filesystem::status(path, failure);

    if (!std::filesystem::exists(status)) return path.string() + ": no such file or folder";
    if (std::filesystem::is_directory(status)) {
        Watched* watched = this->add(path, error);
        if (watched == nullptr) return error;
        watched->all = true;
        watched->asked = true;
        if (recursive) error = this->add_tree(path, nullptr);
        return error;
    }

    // A file is watched through its folder: one put in its place is seen
    Watched* watched = this->add(path.has_parent_path() ? path.parent_path() : std::filesystem::path("."), error);
    if (watched != nullptr) watched->names[path.filename().string()] = path;
    return error;
}

void Inotify::event(const struct inotify_event& event, std::vector<x::app::Change>& changes)
{
    if ((event.mask & IN_Q_OVERFLOW) != 0) {
        for (const auto &[id, watched]: this->_watched) {
            if (watched.asked) changes.push_back({.path = watched.folder, .kind = x::app::ChangeKind::Rescan});
            for (const auto &[name, path]: watched.names)
                changes.push_back({.path = path, .kind = x::app::ChangeKind::Rescan});
        }
        return;
    }

    const auto found = this->_watched.find(event.wd);
    if (found == this->_watched.end()) return;
    if ((event.mask & IN_IGNORED) != 0) {
        this->_watched.erase(found);
        return;
    }

    const Watched watched = found->second; // a copy: watches are added and dropped here
    if ((event.mask & (IN_DELETE_SELF | IN_MOVE_SELF)) != 0) {
        if (watched.asked) changes.push_back({.path = watched.folder, .kind = x::app::ChangeKind::Removed});
        for (const auto &[name, path]: watched.names)
            changes.push_back({.path = path, .kind = x::app::ChangeKind::Removed});
        if ((event.mask & IN_MOVE_SELF) != 0) this->drop_tree(watched.folder);
        return;
    }
    if (event.len == 0) return;

    const std::string name = event.name;
    const auto alone = watched.names.find(name);
    const std::filesystem::path path = alone != watched.names.end() ? alone->second : watched.folder / name;
    const bool appeared = (event.mask & (IN_CREATE | IN_MOVED_TO)) != 0;
    const bool left = (event.mask & (IN_DELETE | IN_MOVED_FROM)) != 0;

    if (alone == watched.names.end() && !watched.all) return;
    changes.push_back({.path = path, .kind = appeared ? x::app::ChangeKind::Created
        : (left ? x::app::ChangeKind::Removed : x::app::ChangeKind::Modified)});
    if ((event.mask & IN_ISDIR) == 0 || !watched.recursive) return;
    if (appeared) (void)this->add_tree(path, &changes);
    else if (left) this->drop_tree(path);
}

bool Inotify::wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes)
{
    std::array<struct pollfd, 2> ready = {{{this->_woken.getRead(), POLLIN, 0}, {this->_events, POLLIN, 0}}};
    _alignas(struct inotify_event) std::array<char, 16384> buffer;

    if (this->_events < 0) return false;
    if (::poll(ready.data(), ready.size(), timeout.count() < 0 ? -1 : static_cast<int>(timeout.count())) <= 0) return true;
    if (ready[0].revents != 0) return false; // never read: woken for good

    const ssize_t size = utils::platform::read(this->_events, buffer.data(), buffer.size());
    for (ssize_t at = 0; at < size;) {
        const struct inotify_event* event = reinterpret_cast<const struct inotify_event*>(buffer.data() + at);
        this->event(*event, changes);
        at += static_cast<ssize_t>(sizeof(struct inotify_event) + event->len);
    }
    return true;
}

void Inotify::wake(void)
{
    const char byte = 1;

    (void)utils::platform::write(this->_woken.getWrite(), &byte, 1);
}

std::unique_ptr<x::app::platform::IWatcher> x::app::platform::make_watcher(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::make_unique<Inotify>();
}
