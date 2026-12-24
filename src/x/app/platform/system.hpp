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
##  @file system.hpp

File Description:
##  Calls of the system behind x::app, one version per platform
\**************************************************************/

#ifndef X_APP_PLATFORM_SYSTEM_H
    #define X_APP_PLATFORM_SYSTEM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/process/Command.hpp" // x::app::DetachedOptions
    #include "x/app/paths/files.hpp"     // x::app::Access
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <optional>                  // std::optional
    #include <cstddef>                   // std::byte, std::size_t
    #include <cstdint>                   // std::intptr_t
    #include <chrono>                    // std::chrono::milliseconds
    #include <string>                    // std::string
    #include <ctime>                     // std::tm, std::time_t

// Internal: what differs between the systems (platform/linux, platform/windows)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Folder {
    Config,
    Data,
    State,
    Cache,
    Runtime,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* environment */
_nodiscard std::optional<std::filesystem::path> environment_path(const std::string& name); // set and not empty

/* folders */
_nodiscard std::filesystem::path home(void);
_nodiscard std::filesystem::path executable(void);
_nodiscard std::filesystem::path system_folder(const x::app::platform::Folder folder, const std::string& app);

/* files */
void write_new_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access); // flushed to disk, fails if it exists
void replace_file(const std::filesystem::path& from, const std::filesystem::path& to);
void private_folder(const std::filesystem::path& folder, const x::app::Links links); // rights of an existing one, throws Write
void refuse_link(const std::filesystem::path& file); // throws Write: a link, or a file of another account. Missing: nothing

/* programs run */
void close_on_exec(const int fd); // not given to a child, beside what is duplicated for it
_nodiscard int null_output(void); // descriptor of the null device
_nodiscard int memory_input(std::string_view content); // a file in memory at its start, -1: the system has none
_nodiscard bool has_exited(const long long pid); // of a child, which is not reaped
_nodiscard bool readable(const int fd, const std::chrono::milliseconds wait); // bytes, or the end, before `wait` is over
_nodiscard long long detach(const std::string& path, const std::vector<std::string>& args, const x::app::DetachedOptions& options); // its pid, throws Process
void hold_interrupts(const bool held); // Ctrl+C left to the program run, then given back
/* secrets */
// Zeros, `room` gets the bytes of the pages; kept out of the swap and of a core dump when allowed (strict: or nullptr,
// and Linux: not given to a forked process). nullptr: no memory
_nodiscard std::byte* secret_pages(const std::size_t size, std::size_t& room, const bool strict);
void free_secret_pages(std::byte* data, const std::size_t room) noexcept; // wiped by the caller
/* services */
_nodiscard std::string_view service_absent(void); // why there is none, on the systems without systemd
/* desktop */
_nodiscard bool open_with_desktop(const std::string& url); // false: nothing opens one

/* lock */
_nodiscard std::intptr_t lock_file(const std::filesystem::path& file, std::string_view content); // -1: held by another
void unlock_file(const std::intptr_t handle);

} // namespace end

#endif /* X_APP_PLATFORM_SYSTEM_H */
