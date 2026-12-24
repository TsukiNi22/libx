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
##  @file X11Clipboard.cpp

File Description:
##  X11 clipboard: a thread that owns it and watches it
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/clipboard/backends.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include <X11/extensions/Xfixes.h>
#include <condition_variable>
#include <optional>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <thread>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define IDLE_PERIOD 500 // milliseconds
#define WRITE_TIMEOUT std::chrono::milliseconds(1000)

//----------------------------------------------------------------//
/* STRUCT */

struct XFixesLibrary {
    utils::encapsulation::SharedObject object{"libXfixes.so.3"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    decltype(&::XFixesQueryExtension) query = load<decltype(&::XFixesQueryExtension)>("XFixesQueryExtension");
    decltype(&::XFixesSelectSelectionInput) select = load<decltype(&::XFixesSelectSelectionInput)>("XFixesSelectSelectionInput");
};

struct SelectionAtoms {
    Atom clipboard = 0;
    Atom targets = 0;
    Atom utf8 = 0;
    Atom plain = 0;
    Atom plainUtf8 = 0;
};

//----------------------------------------------------------------//
/* CLASS */

class X11Clipboard final: public x::desktop::IClipboard {
    private:
        const std::unique_ptr<x::desktop::X11Display> _display; // of the thread only
        const std::unique_ptr<XFixesLibrary> _fixes;
        const std::size_t _limit;
        std::mutex _writing; // one write() at a time
        std::mutex _lock;
        std::condition_variable _applied;
        std::function<void(const std::string&)> _changed;
        std::optional<std::string> _next; // to own
        std::optional<std::string> _owned; // ours, served to the other programs
        bool _accepted = false; // the last write
        SelectionAtoms _atoms;
        Window _window = 0;
        int _event = 0; // of XFixes
        int _wake[2] = {-1, -1};
        std::jthread _thread; // last: stopped before what it uses dies

        // ---------- Pre-Function -------- //
        void wake_(void) const;
        void apply_(void); // the text of write()
        void serve_(const XSelectionRequestEvent& request);
        void handle_(XEvent& event);
        void run_(std::stop_token stoken);
        _nodiscard std::optional<std::string> owned_(void);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> types(void) override;
        _nodiscard x::desktop::Clip read(std::string_view type, const std::size_t limit) override;
        bool write(std::string_view text) override;
        void watch(std::function<void(const std::string&)> changed) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "x11";};

        // ---------- Constructor --------- //
        X11Clipboard(std::unique_ptr<x::desktop::X11Display> display, std::unique_ptr<XFixesLibrary> fixes, const int event, const int (&wake)[2], const std::size_t limit);

        // ----------- Destructor --------- //
        ~X11Clipboard() override;
};

//----------------------------------------------------------------//
/* FUNCTION */

X11Clipboard::X11Clipboard(std::unique_ptr<x::desktop::X11Display> display, std::unique_ptr<XFixesLibrary> fixes, const int event, const int (&wake)[2], const std::size_t limit)
: _display{std::move(display)}, _fixes{std::move(fixes)}, _limit{limit}, _event{event}, _wake{wake[0], wake[1]}
{
    const x::desktop::X11Library& x = this->_display->x();

    this->_atoms = {this->_display->atom("CLIPBOARD"), this->_display->atom("TARGETS"), this->_display->atom("UTF8_STRING"),
        this->_display->atom("text/plain"), this->_display->atom("text/plain;charset=utf-8")};
    this->_window = x.createSimpleWindow(this->_display->get(), this->_display->root(), 0, 0, 1, 1, 0, 0, 0);
    this->_fixes->select(this->_display->get(), this->_window, this->_atoms.clipboard, XFixesSetSelectionOwnerNotifyMask);
    (void)x.flush(this->_display->get());
    this->_thread = std::jthread([this](std::stop_token stoken) {this->run_(stoken);});
}

X11Clipboard::~X11Clipboard()
{
    (void)this->_thread.request_stop();
    this->wake_();
    this->_thread.join();
    (void)this->_display->x().destroyWindow(this->_display->get(), this->_window);
    (void)::close(this->_wake[0]);
    (void)::close(this->_wake[1]);
}

void X11Clipboard::wake_(void) const
{
    const char byte = 0;

    (void)!::write(this->_wake[1], &byte, 1); // full pipe: already awake
}

void X11Clipboard::apply_(void)
{
    std::unique_lock<std::mutex> lock(this->_lock);
    const x::desktop::X11Library& x = this->_display->x();

    if (!this->_next) return;
    this->_owned = std::move(this->_next);
    this->_next.reset();
    (void)x.setSelectionOwner(this->_display->get(), this->_atoms.clipboard, this->_window, CurrentTime);
    this->_accepted = x.getSelectionOwner(this->_display->get(), this->_atoms.clipboard) == this->_window;
    if (!this->_accepted) this->_owned.reset();
    this->_applied.notify_all();
}

void X11Clipboard::serve_(const XSelectionRequestEvent& request)
{
    const x::desktop::X11Library& x = this->_display->x();
    const Atom property = request.property != 0 ? request.property : request.target;
    const std::optional<std::string> owned = this->owned_();
    XEvent answer = {};

    answer.xselection.type = SelectionNotify;
    answer.xselection.requestor = request.requestor;
    answer.xselection.selection = request.selection;
    answer.xselection.target = request.target;
    answer.xselection.property = 0; // refused
    answer.xselection.time = request.time;

    if (owned && request.target == this->_atoms.targets) {
        const Atom targets[] = {this->_atoms.targets, this->_atoms.utf8, XA_STRING, this->_atoms.plain, this->_atoms.plainUtf8};
        (void)x.changeProperty(this->_display->get(), request.requestor, property, XA_ATOM, 32, PropModeReplace,
            reinterpret_cast<const unsigned char*>(targets), 5);
        answer.xselection.property = property;
    } else if (owned && (request.target == this->_atoms.utf8 || request.target == XA_STRING
        || request.target == this->_atoms.plain || request.target == this->_atoms.plainUtf8)) {
        (void)x.changeProperty(this->_display->get(), request.requestor, property, request.target, 8, PropModeReplace,
            reinterpret_cast<const unsigned char*>(owned->data()), static_cast<int>(owned->size()));
        answer.xselection.property = property;
    }
    (void)x.sendEvent(this->_display->get(), request.requestor, False, 0, &answer);
    (void)x.flush(this->_display->get());
}

void X11Clipboard::handle_(XEvent& event)
{
    if (event.type == SelectionRequest) {
        this->serve_(event.xselectionrequest);
    } else if (event.type == SelectionClear) {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_owned.reset();
    } else if (event.type == this->_event + XFixesSelectionNotify) {
        const XFixesSelectionNotifyEvent& notify = reinterpret_cast<const XFixesSelectionNotifyEvent&>(event);
        std::function<void(const std::string&)> changed;
        {
            std::lock_guard<std::mutex> lock(this->_lock);
            changed = this->_changed;
        }
        // Ours: given to write(), never told back
        if (!changed || notify.owner == 0 || notify.owner == this->_window) return;
        const x::desktop::Clip text = x::desktop::x11_request(X_CLIPBOARD_TEXT, this->_limit);
        if (text.status == x::desktop::ClipStatus::Ok && !text.data.empty()) changed(text.data);
    }
}

void X11Clipboard::run_(std::stop_token stoken)
{
    const x::desktop::X11Library& x = this->_display->x();
    XEvent event = {};

    while (!stoken.stop_requested() && !this->_display->isBroken()) {
        this->apply_();
        while (!this->_display->isBroken() && x.pending(this->_display->get()) > 0) {
            (void)x.nextEvent(this->_display->get(), &event);
            this->handle_(event);
        }

        struct pollfd fds[2] = {{ConnectionNumber(this->_display->get()), POLLIN, 0}, {this->_wake[0], POLLIN, 0}};
        (void)::poll(fds, 2, IDLE_PERIOD);
        char bytes[16];
        while (::read(this->_wake[0], bytes, sizeof(bytes)) > 0);
    }
}

std::optional<std::string> X11Clipboard::owned_(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    return this->_owned;
}

std::vector<std::string> X11Clipboard::types(void)
{
    // Ours: no round trip, the thread that answers may be the one asking
    if (this->owned_()) return {"UTF8_STRING", "STRING", "text/plain", "text/plain;charset=utf-8"};
    return x::desktop::x11_targets();
}

x::desktop::Clip X11Clipboard::read(std::string_view type, const std::size_t limit)
{
    const std::optional<std::string> owned = this->owned_();

    if (!owned) return x::desktop::x11_request(type, limit);
    if (type != X_CLIPBOARD_TEXT && type != "UTF8_STRING" && type != "STRING" && type != "text/plain;charset=utf-8") return {x::desktop::ClipStatus::Missing, ""};
    if (owned->size() > limit) return {x::desktop::ClipStatus::TooBig, ""};
    return {x::desktop::ClipStatus::Ok, *owned};
}

bool X11Clipboard::write(std::string_view text)
{
    std::unique_lock<std::mutex> writing(this->_writing, std::defer_lock);
    const bool ownThread = std::this_thread::get_id() == this->_thread.get_id(); // from the callback of watch()

    if (text.empty() || text.size() > this->_limit || this->_display->isBroken()) return false;
    if (!ownThread) writing.lock();
    {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_next = std::string(text);
    }
    if (ownThread) {
        this->apply_();
        return this->_accepted;
    }
    this->wake_();

    std::unique_lock<std::mutex> lock(this->_lock);
    if (!this->_applied.wait_for(lock, WRITE_TIMEOUT, [this](void) {return !this->_next;})) return false;
    return this->_accepted;
}

void X11Clipboard::watch(std::function<void(const std::string&)> changed)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    this->_changed = std::move(changed);
}

std::unique_ptr<x::desktop::IClipboard> x::desktop::create_x11_clipboard(const x::desktop::ClipboardOptions& options, std::string& error)
{
    std::unique_ptr<x::desktop::X11Display> display = std::make_unique<x::desktop::X11Display>(error);
    std::unique_ptr<XFixesLibrary> fixes;
    int wake[2] = {-1, -1};
    int event = 0;
    int ignored = 0;

    if (!display->isOpen()) return nullptr;
    try {
        fixes = std::make_unique<XFixesLibrary>();
    } catch (const utils::exception::IException& e) {
        error = "libXfixes is not installed";
        return nullptr;
    }
    if (fixes->query(display->get(), &event, &ignored) == 0) {
        error = "XFixes extension missing";
        return nullptr;
    }
    if (::pipe2(wake, O_NONBLOCK | O_CLOEXEC) != 0) { // xstyle: ignore LU-SYSCALL - needs O_CLOEXEC / O_NONBLOCK at creation
        error = "no pipe for the clipboard thread";
        return nullptr;
    }
    return std::make_unique<X11Clipboard>(std::move(display), std::move(fixes), event, wake, options.limit);
}
