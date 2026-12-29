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
##  @file Session.cpp

File Description:
##  Process behind a terminal, shared by several clients
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/pty/Session.hpp"
#include <algorithm>
#include <utility>
#include <vector>

static constexpr std::chrono::milliseconds READ_STEP{50}; // how long a stop request may wait
static constexpr std::size_t READ_SIZE = 65536;

x::term::Session::Session(std::unique_ptr<x::term::IPty> pty, const std::size_t keep, const std::size_t history)
: _pty{std::move(pty)}, _screen{x::term::Size{}, history}, _keep{keep}
{
    if (!this->_pty) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a session needs a terminal");
}

x::term::Session::~Session()
{
    // The reader first: it uses every other member
    if (this->_reader.joinable()) {
        this->_reader.request_stop();
        this->_reader.join();
    }
}

void x::term::Session::start(const x::term::PtyOptions& options)
{
    if (this->_reader.joinable()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "session already started");
    {
        const std::lock_guard lock(this->_mutex);
        this->_screen.resize(options.size);
    }
    this->_pty->start(options);
    this->_reader = std::jthread([this](std::stop_token stop) {this->read_(stop);});
}

std::optional<x::term::SessionHandover> x::term::Session::release(void)
{
    if (!this->_reader.joinable()) return std::nullopt;
    {
        const std::lock_guard lock(this->_mutex);
        if (this->_closed) return std::nullopt; // ended: nothing to hand over
    }

    // The reader first: what it has not read stays in the terminal for the next one
    this->_releasing = true;
    this->_reader.request_stop();
    this->_reader.join();
    this->_releasing = false;
    {
        const std::lock_guard lock(this->_mutex);
        if (this->_closed) return std::nullopt;
    }
    std::optional<x::term::PtyHandover> terminal = this->_pty->release();

    if (!terminal) {
        this->_reader = std::jthread([this](std::stop_token stop) {this->read_(stop);});
        return std::nullopt;
    }
    const std::lock_guard lock(this->_mutex);
    return x::term::SessionHandover{std::move(*terminal), this->_output, this->_screen.replay(), this->_base, this->_screen.size()};
}

bool x::term::Session::adopt(const x::term::SessionHandover& handover)
{
    if (this->_reader.joinable() || !this->_pty->adopt(handover.terminal)) return false;
    {
        const std::lock_guard lock(this->_mutex);

        this->_output = handover.output;
        this->_base = handover.base;
        this->_screen.resize(handover.size);

        // The output gives the history, the drawing what was on the screen: a sequence cut in between is cancelled
        this->_screen.feed(handover.output);
        this->_screen.feed("\x18");
        this->_screen.feed(handover.screen);
        (void)this->_screen.takeReplies(); // asked and answered before
    }
    this->_reader = std::jthread([this](std::stop_token stop) {this->read_(stop);});
    return true;
}

x::term::SessionOutput x::term::Session::read(const std::uint64_t from, const std::chrono::milliseconds wait) const
{
    std::unique_lock<std::mutex> lock(this->_mutex);

    if (wait.count() > 0)
        this->_changed.wait_for(lock, wait, [this, from](void) {return this->_closed || this->_base + this->_output.size() > from;});
    const std::uint64_t end = this->_base + this->_output.size();
    x::term::SessionOutput out;

    out.from = std::clamp(from, this->_base, end);
    out.next = end;
    out.data = this->_output.substr(static_cast<std::size_t>(out.from - this->_base));
    out.closed = this->_closed;
    return out;
}

x::term::SessionOutput x::term::Session::attach(void) const
{
    const std::lock_guard lock(this->_mutex);
    const std::uint64_t end = this->_base + this->_output.size();

    return {end, end, this->_screen.replay(), this->_closed};
}

void x::term::Session::resize(const x::term::Size size)
{
    this->_pty->resize(size);
    const std::lock_guard lock(this->_mutex);
    this->_screen.resize(size);
}

void x::term::Session::inspect(const std::function<void(const x::term::Vt&)>& reader) const
{
    const std::lock_guard lock(this->_mutex);

    reader(this->_screen);
}

void x::term::Session::listen(std::function<void(void)> listener)
{
    const std::lock_guard lock(this->_mutex);

    this->_listener = std::move(listener);
}

void x::term::Session::read_(std::stop_token stop)
{
    std::vector<char> buffer(READ_SIZE);
    std::function<void(void)> listener;
    std::string replies;
    bool ended = false; // the terminal is closed

    while (!stop.stop_requested()) {
        std::size_t size = 0;

        // A terminal that can not be read any more is a closed one
        try {
            size = this->_pty->read(buffer, READ_STEP);
        } catch (const utils::exception::IException&) {
            ended = true;
            break;
        }
        ended = size == x::term::IPty::CLOSED;
        if (ended) break;
        if (size == 0) continue;
        {
            const std::lock_guard lock(this->_mutex);
            const std::string_view bytes(buffer.data(), size);

            // Cut by quarters: the front of the buffer is not moved at each read
            this->_output += bytes;
            if (this->_output.size() > this->_keep + this->_keep / 4) {
                const std::size_t dropped = this->_output.size() - this->_keep;

                this->_output.erase(0, dropped);
                this->_base += dropped;
            }
            this->_screen.feed(bytes);
            replies = this->_screen.takeReplies();
            listener = this->_listener;
        }
        this->_changed.notify_all();

        // The process asked its terminal something: its end is not an error here
        if (!replies.empty()) {
            try {
                this->_pty->write(replies);
            } catch (const utils::exception::IException&) {
                replies.clear();
            }
        }
        if (listener) listener();
    }
    if (!ended && this->_releasing) return;
    {
        const std::lock_guard lock(this->_mutex);
        this->_closed = true;
        listener = this->_listener;
    }
    this->_changed.notify_all();
    if (listener) listener();
}
