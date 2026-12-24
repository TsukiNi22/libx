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
##  @file files.hpp

File Description:
##  Private folders, bounded reads and atomic writes
\**************************************************************/

#ifndef X_APP_FILES_H
    #define X_APP_FILES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Access {
    Private, // 0600: the user only
    Shared,  // 0644
};

// A symbolic link (Windows: a reparse point) where a file or a folder is expected
enum class Links {
    Followed,
    Refused, // an error, and what belongs to another account too: for a folder others can write near (/tmp)
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Parents included; the folder itself becomes 0700. Throws Write: not a folder, a link or a foreign owner when refused
void make_private_folder(const std::filesystem::path& folder, const x::app::Links links = x::app::Links::Followed);

// nullopt: no such file. Throws Read: unreadable, or larger than `limit` bytes
_nodiscard std::optional<std::string> read_file(const std::filesystem::path& file, const std::size_t limit = 64 * 1024 * 1024);

// Atomic: `to` is replaced by `from`, of the same file system. Throws Write
void move_file(const std::filesystem::path& from, const std::filesystem::path& to);
// Atomic: a reader sees the old or the new content, never a part of it. Missing folders are created. A link is
// followed (the file it names is written) or refused. Private on Windows: the access list allows the user only
void write_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access = x::app::Access::Private,
    const x::app::Links links = x::app::Links::Followed); // throws Write

/*
 * A name Windows takes for a device whatever its folder and extension (con, nul, com1, lpt1...): a file
 * written under it loses its content. To be checked on every system, files travel
*/
_nodiscard bool device_name(std::string_view name);

} // namespace end

#endif /* X_APP_FILES_H */
