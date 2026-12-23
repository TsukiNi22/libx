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
##  Loop of a terminal interface: draw, read, dispatch
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/platform/signals.hpp"
#include "x/term/tui/Loop.hpp"
#include <algorithm>
#include <csignal>
#include <array>

void x::term::Loop::run(const Handle& handle, const Draw& draw, const x::term::TerminalModes& modes)
{
    // Whatever happens, the terminal is given back
    struct Guard {
        x::term::Loop& loop;

        ~Guard()
        {
            this->loop._terminal.leave();
            this->loop._running = false;
        }
    };

    if (this->_running.exchange(true)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "loop already running");

    int signal = 0;
    {
        // Destroyed last: a signal is still only noted while the terminal is given back
        const x::term::platform::SignalCatch signals(this->_signals);
        const Guard guard{*this};

        this->_terminal.enter(modes);
        this->_frame.resize(this->_terminal.size());
        this->_renderer.invalidate();
        this->_dirty = true;
        this->_lastInput = std::chrono::steady_clock::now();
        this->_nextTick = this->_lastInput + this->_period;

        while (this->_running && (signal = signals.caught()) == 0) {
            if (this->_dirty.exchange(false)) this->draw_(draw);
            if (!this->step_(handle)) break; // the input is closed
        }
    }
    if (signal != 0) (void)std::raise(signal);
}

void x::term::Loop::every(const std::chrono::milliseconds period, std::function<void(void)> tick)
{
    this->_period = tick ? std::max(period, std::chrono::milliseconds{0}) : std::chrono::milliseconds{0};
    this->_tick = std::move(tick);
    this->_nextTick = std::chrono::steady_clock::now() + this->_period;
}

void x::term::Loop::draw_(const Draw& draw)
{
    this->_frame.clear();
    const std::optional<x::term::Point> cursor = draw(this->_frame);
    this->_renderer.present(this->_frame, cursor);
}

bool x::term::Loop::step_(const Handle& handle)
{
    const x::term::Size size = this->_terminal.size();

    if (!(size == this->_frame.size())) {
        this->_frame.resize(size);
        this->_renderer.invalidate();
        (void)handle(x::term::Resize{size});
        this->_dirty = true;
        return true; // drawn at once
    }

    std::chrono::milliseconds wait = Loop::POLL;
    if (this->_period.count() > 0) {
        const std::chrono::milliseconds left = std::chrono::ceil<std::chrono::milliseconds>(this->_nextTick - std::chrono::steady_clock::now());
        wait = std::clamp(left, std::chrono::milliseconds{0}, Loop::POLL);
    }

    std::array<char, 4096> buffer = {};
    const std::size_t read = this->_terminal.read(buffer, wait);
    if (read == x::term::ITerminal::CLOSED) return false;

    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::vector<x::term::Event> events;
    if (read > 0) {
        this->_lastInput = now;
        events = this->_parser.feed(std::string_view(buffer.data(), read));
        buffer.fill(0); // a typed secret may be there
    } else if (this->_parser.pending() && now - this->_lastInput >= Loop::POLL)
        events = this->_parser.flush();

    for (const x::term::Event& event: events) {
        (void)handle(event);
        this->_dirty = true;
        if (!this->_running) return true; // quit() of the handler
    }
    if (this->_period.count() > 0 && std::chrono::steady_clock::now() >= this->_nextTick) {
        this->_nextTick = std::chrono::steady_clock::now() + this->_period;
        this->_tick();
        this->_dirty = true;
    }
    return true;
}
