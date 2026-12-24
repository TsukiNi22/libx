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
##  @file WlClipboard.cpp

File Description:
##  Wayland clipboard through wl-copy and wl-paste
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/clipboard/backends.hpp"
#include "x/desktop/clipboard/TextWatch.hpp"
#include "x/desktop/clipboard/content.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/doctor/Doctor.hpp"

//----------------------------------------------------------------//
/* DEFINE */

#define TYPES_LIMIT (64 * 1024)
#define WL_TIMEOUT std::chrono::milliseconds(1500)
#define WATCH_PERIOD std::chrono::milliseconds(1000) // each look starts a program

//----------------------------------------------------------------//
/* CLASS */

class WlClipboard final: public x::desktop::IClipboard {
    private:
        const std::size_t _limit;
        x::desktop::TextWatch _watch;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> types(void) override;
        _nodiscard x::desktop::Clip read(std::string_view type, const std::size_t limit) override;
        bool write(std::string_view text) override;
        bool writePicture(std::string_view bytes, std::string_view type) override;
        void watch(std::function<void(const std::string&)> changed) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "wl-clipboard";};

        // ---------- Constructor --------- //
        explicit WlClipboard(const std::size_t limit): _limit{limit} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<std::string> WlClipboard::types(void)
{
    const x::app::CommandResult listed = x::app::run_command("wl-paste", {"--list-types"}, {.timeout = WL_TIMEOUT, .limit = TYPES_LIMIT, .errors = x::app::ErrorOutput::Dropped});
    std::vector<std::string> types;
    std::string_view lines = listed.output;

    if (listed.code != 0) return types; // nothing is copied
    while (!lines.empty()) {
        const std::size_t end = lines.find('\n');
        if (end != 0) types.emplace_back(lines.substr(0, end));
        lines.remove_prefix(end == std::string_view::npos ? lines.size() : end + 1);
    }
    return types;
}

x::desktop::Clip WlClipboard::read(std::string_view type, const std::size_t limit)
{
    const std::string wanted = type == X_CLIPBOARD_TEXT ? std::string("text") : std::string(type); // "text": any of the text types
    x::app::CommandResult pasted = x::app::run_command("wl-paste", {"--no-newline", "--type", wanted}, {.timeout = WL_TIMEOUT, .limit = limit, .errors = x::app::ErrorOutput::Dropped});

    if (pasted.truncated) return {x::desktop::ClipStatus::TooBig, ""};
    if (pasted.code == 0) return {x::desktop::ClipStatus::Ok, std::move(pasted.output)};
    return {pasted.code > 0 ? x::desktop::ClipStatus::Missing : x::desktop::ClipStatus::Failed, ""};
}

bool WlClipboard::write(std::string_view text)
{
    if (text.empty() || text.size() > this->_limit) return false;
    this->_watch.wrote(text);
    const x::app::CommandOptions options = {.input = text, .timeout = WL_TIMEOUT, .errors = x::app::ErrorOutput::Dropped, .capture = false};

    return x::app::run_command("wl-copy", {"--type", "text/plain;charset=utf-8"}, options).code == 0;
}

bool WlClipboard::writePicture(std::string_view bytes, std::string_view type)
{
    if (bytes.empty() || bytes.size() > x::desktop::ContentLimits{}.picture || !type.starts_with("image/")) return false;

    const x::app::CommandOptions options = {.input = bytes, .timeout = WL_TIMEOUT, .errors = x::app::ErrorOutput::Dropped, .capture = false};

    return x::app::run_command("wl-copy", {"--type", std::string(type)}, options).code == 0;
}

void WlClipboard::watch(std::function<void(const std::string&)> changed)
{
    this->_watch.start([this](void) -> std::optional<std::string> {
        const x::desktop::Clip clip = this->read(X_CLIPBOARD_TEXT, this->_limit);
        if (clip.status != x::desktop::ClipStatus::Ok) return std::nullopt;
        return clip.data;
    }, std::move(changed), WATCH_PERIOD, this->_limit);
}

std::unique_ptr<x::desktop::IClipboard> x::desktop::create_wl_clipboard(const x::desktop::ClipboardOptions& options, std::string& error)
{
    if (!x::app::find_program("wl-paste") || !x::app::find_program("wl-copy")) {
        error = "wl-clipboard is not installed (wl-copy, wl-paste)";
        return nullptr;
    }
    return std::make_unique<WlClipboard>(options.limit);
}
