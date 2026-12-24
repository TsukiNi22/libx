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
##  @file Browser.cpp

File Description:
##  Life of a browser: start, stop, tabs and events
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/random.hpp"
#include "x/eyes/browser/launch.hpp"
#include "x/eyes/browser/Impl.hpp"
#include "x/app/environment.hpp"
#include <system_error>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_POLL std::chrono::milliseconds(50)
#define X_EYES_LEAVE std::chrono::milliseconds(3000) // given to the browser to close

void x::eyes::Mailbox::post(x::eyes::BrowserEvent event)
{
    const std::lock_guard<std::mutex> lock{this->mutex};

    if (!this->listener || this->events.size() >= 1024) return;
    this->events.push_back(std::move(event));
    this->arrived.notify_one();
}

static void deliver(const std::shared_ptr<x::eyes::Mailbox> mailbox)
{
    std::unique_lock<std::mutex> lock{mailbox->mutex};

    while (true) {
        mailbox->arrived.wait(lock, [&mailbox] {return mailbox->leaving || !mailbox->events.empty();});
        if (mailbox->leaving) return;

        const x::eyes::BrowserEvent event = std::move(mailbox->events.front());
        const std::function<void(const x::eyes::BrowserEvent&)> listener = mailbox->listener;

        mailbox->events.pop_front();
        lock.unlock();
        try {
            if (listener) listener(event);
        } catch (const std::exception&) {
            // of the listener: the next events are still told
        }
        lock.lock();
    }
}

bool x::eyes::Browser::Impl::fail(std::string reason)
{
    const std::lock_guard<std::mutex> lock{this->mutex};

    this->error = std::move(reason);
    return false;
}

std::shared_ptr<x::eyes::BrowserSession> x::eyes::Browser::Impl::use(const bool action)
{
    const std::lock_guard<std::mutex> lock{this->mutex};

    if (action && this->frozen) {
        this->error = "Stopped by the user.";
        return nullptr;
    }
    if (!this->session || this->lost) {
        this->error = "The browser is not running";
        return nullptr;
    }
    return this->session;
}

// Stops what runs, `life` held
static void leave(x::eyes::Browser::Impl& impl)
{
    std::shared_ptr<x::eyes::BrowserSession> run;
    std::error_code code;

    impl.stopping = true;
    {
        const std::lock_guard<std::mutex> lock{impl.mutex};

        run.swap(impl.session);
    }
    if (run) {
        if (run->channel.isOpen()) run->driver->stop();

        const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + X_EYES_LEAVE;

        while (impl.process && impl.process->running() && std::chrono::steady_clock::now() < end) std::this_thread::sleep_for(X_EYES_POLL);
        run->channel.close();
    }
    if (impl.process) {
        impl.process->killTree();
        static_cast<void>(impl.process->wait());
        impl.process.reset();
    }
    if (impl.fresh && !impl.profile.empty()) {
        // A child of the browser may still write there for a moment
        for (int attempt = 0; attempt < 20; attempt++) {
            std::filesystem::remove_all(impl.profile, code);
            if (!code) break;
            std::this_thread::sleep_for(X_EYES_POLL);
        }
    }
    impl.fresh = false;
    impl.profile.clear();
}

_nodiscard static bool launch(x::eyes::Browser::Impl& impl)
{
    const x::eyes::BrowserOptions& options = impl.options;
    const bool firefox = options.kind == x::eyes::BrowserKind::Firefox;
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + options.timeout;

    if (!options.hidden && !x::app::has_display()) return impl.fail("No display: a window cannot be shown");

    const std::optional<std::filesystem::path> program = x::eyes::find_browser(options.kind, options.program);

    if (!program) {
        return impl.fail(firefox ? "Firefox not found: install the package \"firefox\""
            : "Chromium not found: install the package \"chromium\"");
    }

    impl.fresh = options.profile.empty();
    impl.profile = impl.fresh ? std::filesystem::temp_directory_path() / ("x-eyes-" + x::security::random_id())
        : std::filesystem::absolute(options.profile);

    const std::filesystem::path downloads = options.downloads.empty() ? impl.profile / "downloads"
        : std::filesystem::absolute(options.downloads);
    std::string error;

    if (!x::eyes::prepare_profile(options.kind, impl.profile, downloads, error)) return impl.fail(error);

    x::app::CommandOptions command;
    const std::u8string path = program->u8string();

    command.capture = false;
    command.errors = x::app::ErrorOutput::Dropped;
    command.tree = true;
    command.channel = !firefox; // Chromium is driven there
    impl.process = std::make_shared<x::app::Command>(std::string{path.begin(), path.end()},
        x::eyes::browser_arguments(options.kind, impl.profile, options.hidden, impl.fresh), command);

    std::optional<std::uint16_t> port;

    // Chromium reads its channel when it is ready: the first call waits
    while (firefox && !(port = x::eyes::read_port(impl.profile))) {
        if (!impl.process->running()) return impl.fail("The browser ended at once");
        if (std::chrono::steady_clock::now() >= end) return impl.fail("The browser did not listen in time");
        std::this_thread::sleep_for(X_EYES_POLL);
    }

    const std::shared_ptr<x::eyes::BrowserSession> run = std::make_shared<x::eyes::BrowserSession>();
    const std::shared_ptr<x::eyes::Mailbox> mailbox = impl.mailbox;
    x::eyes::Driver::Emit emit = [mailbox](x::eyes::BrowserEvent event) {mailbox->post(std::move(event));};
    x::eyes::Driver* driver = nullptr;
    x::eyes::Browser::Impl* state = &impl;

    run->driver = firefox ? x::eyes::make_bidi_driver(run->channel, options.timeout, std::move(emit))
        : x::eyes::make_cdp_driver(run->channel, options.timeout, std::move(emit));
    driver = run->driver.get();
    run->channel.onEvent([driver](const std::string& method, const x::app::Value& params, const std::string& session) {
        driver->event(method, params, session);
    });
    run->channel.onClosed([state, mailbox] {
        if (state->stopping) return;
        state->lost = true;
        mailbox->post({x::eyes::BrowserEventKind::Stopped, "", ""});
    });
    if (!firefox) run->channel.attach(impl.process);
    else if (!run->channel.connect(*port, "/session", options.timeout, error)) return impl.fail("The browser is not reached: " + error);
    // Firefox takes one session: taken by another first, this one is refused and the browser killed
    if (!driver->attach(downloads, error)) {
        if (!firefox && !run->channel.isOpen()) return impl.fail("The browser ended at once");
        return impl.fail("The browser refused the session: " + error);
    }

    const std::lock_guard<std::mutex> lock{impl.mutex};

    impl.session = run;
    impl.error.clear();
    return true;
}

bool x::eyes::Browser::start(void)
{
    Impl& impl = *this->_impl;
    const std::lock_guard<std::mutex> life{impl.life};
    bool started = false;

    if (this->running()) return true;
    leave(impl); // what remains of a browser lost
    impl.stopping = false;
    impl.lost = false;
    try {
        started = launch(impl);
    } catch (const utils::exception::IException& failure) {
        impl.fail(failure.what());
    } catch (const std::exception& failure) {
        impl.fail(failure.what());
    }
    if (!started) leave(impl);
    return started;
}

void x::eyes::Browser::stop(void)
{
    Impl& impl = *this->_impl;
    const std::lock_guard<std::mutex> life{impl.life};

    try {
        leave(impl);
    } catch (const utils::exception::IException& failure) {
        impl.fail(failure.what());
    } catch (const std::exception& failure) {
        impl.fail(failure.what());
    }
}

bool x::eyes::Browser::running(void) const
{
    const std::lock_guard<std::mutex> lock{this->_impl->mutex};

    return this->_impl->session && !this->_impl->lost;
}

std::string x::eyes::Browser::error(void) const
{
    const std::lock_guard<std::mutex> lock{this->_impl->mutex};

    return this->_impl->error;
}

std::string x::eyes::Browser::newWindow(const bool isolated)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return {};

    const std::string tab = run->driver->newWindow(isolated, error);

    if (tab.empty()) this->_impl->fail(error.empty() ? "The window was not opened" : error);
    return tab;
}

bool x::eyes::Browser::close(std::string_view tab)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;
    if (run->driver->close(std::string{tab}, error)) return true;
    return this->_impl->fail(error);
}

std::vector<x::eyes::Tab> x::eyes::Browser::tabs(void)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(false);
    std::string error;

    if (!run) return {};

    std::optional<std::vector<x::eyes::Tab>> open = run->driver->tabs(error);

    if (!open) {
        this->_impl->fail(error);
        return {};
    }
    return std::move(*open);
}

bool x::eyes::Browser::open(std::string_view tab, std::string_view url)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;
    if (run->driver->navigate(std::string{tab}, std::string{url}, error)) return true;
    return this->_impl->fail(error);
}

void x::eyes::Browser::freeze(const bool frozen) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->frozen = frozen;
}

void x::eyes::Browser::onEvent(std::function<void(const x::eyes::BrowserEvent&)> listener)
{
    const std::lock_guard<std::mutex> lock{this->_impl->mailbox->mutex};

    this->_impl->mailbox->listener = std::move(listener);
}

x::eyes::Browser::Browser(x::eyes::BrowserOptions options): _impl{std::make_unique<Impl>()}
{
    this->_impl->options = std::move(options);
    this->_impl->mailbox = std::make_shared<x::eyes::Mailbox>();
    this->_impl->events = std::thread(deliver, this->_impl->mailbox);
}

x::eyes::Browser::~Browser()
{
    this->stop();
    {
        const std::lock_guard<std::mutex> lock{this->_impl->mailbox->mutex};

        this->_impl->mailbox->leaving = true;
        this->_impl->mailbox->arrived.notify_all();
    }
    // Destroyed by its own listener: the thread ends by itself
    if (this->_impl->events.get_id() == std::this_thread::get_id()) this->_impl->events.detach();
    else this->_impl->events.join();
}
