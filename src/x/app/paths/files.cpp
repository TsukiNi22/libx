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
##  @file files.cpp

File Description:
##  Files written at once, private folders and moves
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <system_error>
#include <algorithm>
#include <fstream>
#include <atomic>
#include <array>

void x::app::make_private_folder(const std::filesystem::path& folder, const x::app::Links links)
{
    std::error_code error;

    (void)std::filesystem::create_directories(folder, error);
    if (error || !std::filesystem::is_directory(folder, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "folder " + folder.string());
    x::app::platform::private_folder(folder, links);
}

std::optional<std::string> x::app::read_file(const std::filesystem::path& file, const std::size_t limit)
{
    std::error_code error;
    const std::filesystem::file_status status = std::filesystem::status(file, error);

    if (status.type() == std::filesystem::file_type::not_found) return std::nullopt;
    if (!std::filesystem::is_regular_file(status))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "not a file: " + file.string());

    std::ifstream stream(file, std::ios::binary);
    std::string content;
    char buffer[65536];

    if (!stream) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot open " + file.string());
    while (stream) {
        stream.read(buffer, sizeof(buffer));
        content.append(buffer, static_cast<std::size_t>(stream.gcount()));
        if (content.size() > limit) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "too large: " + file.string());
    }
    if (stream.bad()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, file.string());
    return content;
}

// The file behind a chain of links, existing or not: a linked settings file stays a link
static std::filesystem::path link_target(std::filesystem::path file)
{
    std::error_code error;

    for (int depth = 0; depth < 32; ++depth) {
        if (!std::filesystem::is_symlink(file, error)) return file;
        const std::filesystem::path next = std::filesystem::read_symlink(file, error);
        if (error) break;
        file = next.is_absolute() ? next : file.parent_path() / next;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "broken or looping link: " + file.string());
}

void x::app::move_file(const std::filesystem::path& from, const std::filesystem::path& to) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    x::app::platform::replace_file(from, to);
}

void x::app::write_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access, const x::app::Links links)
{
    static std::atomic<unsigned int> counter = 0;

    // A link set after this is replaced by the rename, never followed
    if (links == x::app::Links::Refused) x::app::platform::refuse_link(file);

    const std::filesystem::path target = links == x::app::Links::Refused ? file : link_target(file);
    std::filesystem::path temporary = target;
    std::error_code error;

    if (target.has_parent_path()) (void)std::filesystem::create_directories(target.parent_path(), error);
    temporary += ".tmp." + std::to_string(x::app::process_id()) + "." + std::to_string(counter++);
    (void)std::filesystem::remove(temporary, error); // left by a killed process with the same pid
    x::app::platform::write_new_file(temporary, content, access);
    try {
        x::app::platform::replace_file(temporary, target);
    } catch (const utils::exception::IException&) {
        (void)std::filesystem::remove(temporary, error);
        throw;
    }
}

bool x::app::device_name(std::string_view name)
{
    static constexpr std::array<std::string_view, 7> devices = {"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$", "CLOCK$"};
    static constexpr std::array<std::string_view, 3> raised = {"\xC2\xB9", "\xC2\xB2", "\xC2\xB3"}; // "¹²³" count as digits
    const std::size_t folder = name.find_last_of("/\\");

    if (folder != std::string_view::npos) name.remove_prefix(folder + 1);

    // "con.txt", "con:" and "con .log" name the console too
    std::string stem(name.substr(0, name.find_first_of(".:")));
    while (!stem.empty() && stem.back() == ' ')
        stem.pop_back();
    for (char& c: stem)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (std::ranges::find(devices, stem) != devices.end()) return true;
    if (!stem.starts_with("COM") && !stem.starts_with("LPT")) return false;

    const std::string_view number = std::string_view(stem).substr(3);
    if (number.size() == 1) return number.front() >= '0' && number.front() <= '9';
    return std::ranges::find(raised, number) != raised.end();
}
