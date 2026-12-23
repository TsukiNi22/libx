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
##  @file content.cpp

File Description:
##  What a clipboard holds: files, a picture or a text
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/clipboard/content.hpp"
#include "x/app/text.hpp"
#include <system_error>
#include <algorithm>
#include <optional>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */

#define URI_LIMIT (1024 * 1024) // a list of copied files: never more
#define NAMED_TYPES 3 // types listed when nothing can be pasted

//----------------------------------------------------------------//
/* TOOLS */

_cold static std::vector<std::string_view> lines_of(std::string_view text)
{
    std::vector<std::string_view> lines;

    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\0')) line.remove_suffix(1);
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

_cold static int hex_of(const char digit)
{
    if (digit >= '0' && digit <= '9') return digit - '0';
    if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
    if (digit >= 'A' && digit <= 'F') return digit - 'A' + 10;
    return -1;
}

// "file:///a%20b", "file://localhost/a" or "file:/a", nullopt when of another computer
_cold static std::optional<std::filesystem::path> local_path(std::string_view uri)
{
    std::u8string decoded;

    if (!uri.starts_with("file:")) return std::nullopt;
    uri.remove_prefix(5);
    if (uri.starts_with("//")) {
        uri.remove_prefix(2);
        const std::size_t slash = uri.find('/');
        const std::string_view host = uri.substr(0, slash);
        if (slash == std::string_view::npos || (!host.empty() && host != "localhost")) return std::nullopt;
        uri.remove_prefix(slash);
    }
    if (!uri.starts_with("/")) return std::nullopt;

    for (std::size_t i = 0; i < uri.size(); ++i) {
        if (uri[i] == '%' && i + 2 < uri.size() && hex_of(uri[i + 1]) >= 0 && hex_of(uri[i + 2]) >= 0) {
            decoded.push_back(static_cast<char8_t>(hex_of(uri[i + 1]) * 16 + hex_of(uri[i + 2])));
            i += 2;
        } else {
            decoded.push_back(static_cast<char8_t>(uri[i]));
        }
    }
    // Windows: "/C:/folder" is "C:/folder"
    if (decoded.size() > 2 && decoded[2] == u8':') decoded.erase(0, 1);
    return std::filesystem::path(decoded);
}

_cold static std::string size_of(const std::size_t bytes)
{
    if (bytes >= 1024 * 1024) return std::format("{} MiB", bytes / (1024 * 1024));
    if (bytes >= 1024) return std::format("{} KiB", bytes / 1024);
    return std::format("{} bytes", bytes);
}

_cold static std::string utf8_of(const std::filesystem::path& path)
{
    const std::u8string text = path.u8string();

    return std::string(text.begin(), text.end());
}

// Files copied in a file manager, true when the list gave the answer
_cold static bool read_files(x::desktop::IClipboard& clipboard, x::desktop::ClipContent& content)
{
    const x::desktop::Clip list = clipboard.read("text/uri-list", URI_LIMIT);
    std::string others;
    std::size_t skipped = 0;

    if (list.status != x::desktop::ClipStatus::Ok) return false;
    for (const std::string_view line: lines_of(list.data)) {
        if (!line.starts_with("file:")) continue;
        const std::optional<std::filesystem::path> path = local_path(line);
        std::error_code failed;
        if (path && std::filesystem::is_regular_file(*path, failed)) {
            content.files.push_back(*path);
        } else {
            if (path) others += (others.empty() ? "" : "\n") + utf8_of(*path);
            ++skipped;
        }
    }
    if (!content.files.empty()) {
        if (skipped > 0) content.why = std::format("{} of the copied cannot be attached (a folder, or gone)", skipped);
        return true;
    }
    if (skipped == 0) return false;
    content.why = others.empty() ? "the copied file is not on this computer (moved or deleted)" : "a folder cannot be attached: its path is pasted";
    content.text = std::move(others);
    return true;
}

// The format as its source gives it, "" = no picture
_cold static std::string picture_type(const std::vector<std::string>& types)
{
    for (const std::string_view wanted: {"image/png", "image/jpeg", "image/webp", "image/gif"})
        if (std::find(types.begin(), types.end(), wanted) != types.end()) return std::string(wanted);
    for (const std::string& type: types)
        if (type.starts_with("image/")) return type;
    return "";
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<std::filesystem::path> x::desktop::parse_uri_list(std::string_view list)
{
    std::vector<std::filesystem::path> paths;

    for (const std::string_view line: lines_of(list))
        if (std::optional<std::filesystem::path> path = local_path(line)) paths.push_back(std::move(*path));
    return paths;
}

x::desktop::ClipContent x::desktop::read_content(x::desktop::IClipboard& clipboard, const x::desktop::ContentLimits& limits)
{
    const std::vector<std::string> types = clipboard.types();
    x::desktop::ClipContent content;

    if (types.empty()) {
        content.why = "the clipboard is empty";
        return content;
    }
    if (std::find(types.begin(), types.end(), "text/uri-list") != types.end() && read_files(clipboard, content)) return content;

    const std::string picture = picture_type(types);
    if (!picture.empty()) {
        x::desktop::Clip image = clipboard.read(picture, limits.picture);
        if (image.status == x::desktop::ClipStatus::TooBig) {
            content.why = "the image of the clipboard is too big (over " + size_of(limits.picture) + ")";
            return content;
        }
        if (image.status == x::desktop::ClipStatus::Ok && !image.data.empty()) {
            content.picture = std::move(image.data);
            content.pictureType = picture;
            return content;
        }
        // A text may still be held beside the picture that failed
        content.why = image.status == x::desktop::ClipStatus::Ok ? "the image of the clipboard is empty" : "the image of the clipboard could not be read";
    }

    const bool textual = std::any_of(types.begin(), types.end(), [](const std::string& type) {
        return type.starts_with("text/") || type == "UTF8_STRING" || type == "STRING" || type == "TEXT";
    });
    if (!textual) {
        if (!content.why.empty()) return content;
        std::string held;
        for (std::size_t i = 0; i < types.size() && i < NAMED_TYPES; ++i)
            held += (held.empty() ? "" : ", ") + types[i];
        content.why = "the clipboard holds " + held + ": not a text, a picture or files";
        return content;
    }

    const x::desktop::Clip text = clipboard.read(X_CLIPBOARD_TEXT, limits.text);
    if (text.status == x::desktop::ClipStatus::TooBig) {
        content.why = "the text of the clipboard is too big (over " + size_of(limits.text) + ")";
    } else if (text.status != x::desktop::ClipStatus::Ok) {
        content.why = "the text of the clipboard could not be read";
    } else {
        content.text = x::app::to_utf8(x::app::to_utf32(text.data));
        content.why = content.text.empty() ? "the clipboard holds an empty text" : "";
    }
    return content;
}
