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
##  @file console.cpp

File Description:
##  The timed yes / no question, the same on every system
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#include "x/term/console.hpp"
#include "x/app/text.hpp"
#include <cstdio>

//----------------------------------------------------------------//
/* DEFINE */

#define ANSWER_LIMIT 16 // more is no yes anyway

static constexpr std::chrono::milliseconds STEP{100};

//----------------------------------------------------------------//
/* TOOLS */

static void show(std::string_view text)
{
    (void)std::fwrite(text.data(), 1, text.size(), stderr);
    (void)std::fflush(stderr);
}

// The line typed before `end`; interrupted: Ctrl+C
static std::optional<std::string> read_line(x::term::RawConsole& console, const std::chrono::steady_clock::time_point end, bool& interrupted)
{
    std::string line;
    std::string typed;

    while (std::chrono::steady_clock::now() < end) {
        if (x::app::wait_stop(std::chrono::milliseconds{0})) return std::nullopt; // asked to stop
        typed.clear();
        if (!console.read(typed, STEP)) return std::nullopt;
        if (typed.starts_with('\x1b')) continue; // an arrow or another key
        for (const char c: typed) {
            if (c == '\r' || c == '\n') return line;
            if (c == '\x04') return std::nullopt;
            if (c == '\x03') {
                interrupted = true;
                return std::nullopt;
            }
            if ((c == '\x7f' || c == '\b') && !line.empty()) {
                line.pop_back();
                show("\b \b");
            } else if (static_cast<unsigned char>(c) >= ' ' && c != '\x7f' && line.size() < ANSWER_LIMIT) {
                line += c;
                show(std::string_view(&c, 1));
            }
        }
    }
    return std::nullopt;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<bool> x::term::ask_yes(std::string_view question, const std::chrono::milliseconds limit)
{
    std::optional<std::string> line;
    bool interrupted = false;

    try {
        x::term::RawConsole console;
        std::string before;

        // A "y" typed ahead must not approve what was not yet asked
        while (console.read(before, std::chrono::milliseconds{0}) && !before.empty()) before.clear();
        show(question);
        show(" [y/N] ");
        line = read_line(console, std::chrono::steady_clock::now() + limit, interrupted);
        show("\r\n");
    } catch (const utils::exception::IException&) {
        return std::nullopt; // no terminal
    }
    if (interrupted) x::app::interrupt(); // the terminal is given back first
    if (!line) return std::nullopt;

    const std::string answer = x::app::lower(*line);
    return answer == "y" || answer == "yes";
}
