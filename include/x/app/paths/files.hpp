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

//----------------------------------------------------------------//
/* PROTOTYPE */

// Parents included; the folder itself becomes 0700
void make_private_folder(const std::filesystem::path& folder);

// nullopt: no such file. Throws Read: unreadable, or larger than `limit` bytes
_nodiscard std::optional<std::string> read_file(const std::filesystem::path& file, const std::size_t limit = 64 * 1024 * 1024);

// Atomic: `to` is replaced by `from`, of the same file system. Throws Write
void move_file(const std::filesystem::path& from, const std::filesystem::path& to);
// Atomic: a reader sees the old or the new content, never a part of it. A symbolic link is followed,
// missing folders are created. Throws Write
void write_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access = x::app::Access::Private);

} // namespace end

#endif /* X_APP_FILES_H */
