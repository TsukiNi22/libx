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
##  @file clipboard.cpp

File Description:
##  Pasteboard of macOS
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/clipboard/IClipboard.hpp"
#include "x/desktop/platform/macos/text.hpp"
#include "x/desktop/clipboard/TextWatch.hpp"
#include <ApplicationServices/ApplicationServices.h>
#include <algorithm>
#include <optional>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define WATCH_PERIOD std::chrono::milliseconds(500)

//----------------------------------------------------------------//
/* STRUCT */

struct Flavor {
    std::string_view uti;
    std::string_view type;
};

//----------------------------------------------------------------//
/* TABLE */

static constexpr Flavor FLAVORS[] = {
    {"public.utf8-plain-text", X_CLIPBOARD_TEXT},
    {"public.file-url", "text/uri-list"},
    {"public.png", "image/png"},
    {"public.jpeg", "image/jpeg"},
    {"public.tiff", "image/tiff"},
};

//----------------------------------------------------------------//
/* CLASS */

class MacClipboard final: public x::desktop::IClipboard {
    private:
        std::mutex _lock; // one pasteboard reference
        const std::size_t _limit;
        PasteboardRef _board = nullptr;
        PasteboardRef _watched = nullptr; // its own: the "modified" flag is per reference
        x::desktop::TextWatch _watch;

        // ---------- Pre-Function -------- //
        // Each held flavor, until the function returns false
        template<typename Fn>
        void flavors_(const PasteboardRef board, Fn fn) const;
        _nodiscard std::optional<std::string> data_(const PasteboardRef board, std::string_view type) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> types(void) override;
        _nodiscard x::desktop::Clip read(std::string_view type, const std::size_t limit) override;
        bool write(std::string_view text) override;
        void watch(std::function<void(const std::string&)> changed) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "pasteboard";};

        // ---------- Constructor --------- //
        MacClipboard(const PasteboardRef board, const PasteboardRef watched, const std::size_t limit): _limit{limit}, _board{board}, _watched{watched} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~MacClipboard() override;
};

//----------------------------------------------------------------//
/* FUNCTION */

MacClipboard::~MacClipboard()
{
    this->_watch.stop();
    ::CFRelease(this->_board);
    ::CFRelease(this->_watched);
}

template<typename Fn>
void MacClipboard::flavors_(const PasteboardRef board, Fn fn) const
{
    ItemCount count = 0;
    bool wanted = true;

    if (::PasteboardGetItemCount(board, &count) != noErr) return;
    for (CFIndex i = 1; wanted && i <= static_cast<CFIndex>(count); ++i) {
        PasteboardItemID item = nullptr;
        CFArrayRef held = nullptr;
        if (::PasteboardGetItemIdentifier(board, i, &item) != noErr || ::PasteboardCopyItemFlavors(board, item, &held) != noErr) continue;
        for (CFIndex j = 0; wanted && j < ::CFArrayGetCount(held); ++j)
            wanted = fn(item, static_cast<CFStringRef>(::CFArrayGetValueAtIndex(held, j)));
        ::CFRelease(held);
    }
}

// The bytes of a type, the files of every item as one URI list
std::optional<std::string> MacClipboard::data_(const PasteboardRef board, std::string_view type) const
{
    std::optional<std::string> data;

    this->flavors_(board, [board, type, &data](const PasteboardItemID item, const CFStringRef flavor) {
        const std::string uti = x::desktop::from_cf(flavor);
        CFDataRef value = nullptr;

        if (std::none_of(std::begin(FLAVORS), std::end(FLAVORS), [&](const Flavor& known) {return known.uti == uti && known.type == type;})) return true;
        if (::PasteboardCopyItemFlavorData(board, item, flavor, &value) != noErr) return true;
        const std::string bytes(reinterpret_cast<const char*>(::CFDataGetBytePtr(value)), static_cast<std::size_t>(::CFDataGetLength(value)));
        ::CFRelease(value);
        if (type != "text/uri-list") {
            data = bytes;
            return false;
        }
        if (!data) data = "";
        *data += bytes + "\r\n";
        return true;
    });
    return data;
}

std::vector<std::string> MacClipboard::types(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    std::vector<std::string> types;

    (void)::PasteboardSynchronize(this->_board);
    this->flavors_(this->_board, [&types](const PasteboardItemID item, const CFStringRef flavor) {
        const std::string uti = x::desktop::from_cf(flavor);
        (void)item;
        for (const Flavor& known: FLAVORS)
            if (known.uti == uti && std::find(types.begin(), types.end(), known.type) == types.end()) types.emplace_back(known.type);
        return true;
    });
    return types;
}

x::desktop::Clip MacClipboard::read(std::string_view type, const std::size_t limit)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    (void)::PasteboardSynchronize(this->_board);
    std::optional<std::string> data = this->data_(this->_board, type);
    if (!data) return {x::desktop::ClipStatus::Missing, ""};
    if (data->size() > limit) return {x::desktop::ClipStatus::TooBig, ""};
    return {x::desktop::ClipStatus::Ok, std::move(*data)};
}

bool MacClipboard::write(std::string_view text)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (text.empty() || text.size() > this->_limit) return false;
    this->_watch.wrote(text);
    if (::PasteboardClear(this->_board) != noErr) return false;
    (void)::PasteboardSynchronize(this->_board);

    const CFDataRef data = ::CFDataCreate(nullptr, reinterpret_cast<const UInt8*>(text.data()), static_cast<CFIndex>(text.size()));
    if (data == nullptr) return false;
    const OSStatus status = ::PasteboardPutItemFlavor(this->_board, reinterpret_cast<PasteboardItemID>(1), CFSTR("public.utf8-plain-text"), data, 0);
    ::CFRelease(data);
    return status == noErr;
}

void MacClipboard::watch(std::function<void(const std::string&)> changed)
{
    bool first = true;

    // Stopped before the reference of the watch is used again
    this->_watch.start([this, first](void) mutable -> std::optional<std::string> {
        const bool modified = (::PasteboardSynchronize(this->_watched) & kPasteboardModified) != 0;
        if (!modified && !first) return std::nullopt;
        first = false;
        return this->data_(this->_watched, X_CLIPBOARD_TEXT);
    }, std::move(changed), WATCH_PERIOD, this->_limit);
}

std::unique_ptr<x::desktop::IClipboard> x::desktop::create_clipboard(const x::desktop::ClipboardOptions& options, std::string& error)
{
    PasteboardRef board = nullptr;
    PasteboardRef watched = nullptr;

    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Quartz) {
        error = "no graphical session";
        return nullptr;
    }
    if (::PasteboardCreate(kPasteboardClipboard, &board) != noErr || ::PasteboardCreate(kPasteboardClipboard, &watched) != noErr) {
        if (board != nullptr) ::CFRelease(board);
        error = "the pasteboard cannot be reached";
        return nullptr;
    }
    return std::make_unique<MacClipboard>(board, watched, options.limit);
}
