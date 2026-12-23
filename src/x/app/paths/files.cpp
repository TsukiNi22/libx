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
#include <fstream>
#include <atomic>

void x::app::make_private_folder(const std::filesystem::path& folder)
{
    std::error_code error;

    (void)std::filesystem::create_directories(folder, error);
    if (error || !std::filesystem::is_directory(folder, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "folder " + folder.string());
    std::filesystem::permissions(folder, std::filesystem::perms::owner_all, error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, folder.string() + ": " + error.message());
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

void x::app::write_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access)
{
    static std::atomic<unsigned int> counter = 0;
    const std::filesystem::path target = link_target(file);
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
