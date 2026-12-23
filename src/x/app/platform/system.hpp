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
##  @file system.hpp

File Description:
##  Calls of the system behind x::app, one version per platform
\**************************************************************/

#ifndef X_APP_PLATFORM_SYSTEM_H
    #define X_APP_PLATFORM_SYSTEM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "x/app/paths/files.hpp" // x::app::Access
    #include <string_view>           // std::string_view
    #include <filesystem>            // std::filesystem::path
    #include <optional>              // std::optional
    #include <cstdint>               // std::intptr_t
    #include <string>                // std::string
    #include <ctime>                 // std::tm, std::time_t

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
void set_environment(const std::string& name, const std::optional<std::string>& value); // nullopt: removed

/* folders */
_nodiscard std::filesystem::path home(void);
_nodiscard std::filesystem::path executable(void);
_nodiscard std::filesystem::path system_folder(const x::app::platform::Folder folder, const std::string& app);

/* files */
void write_new_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access); // flushed to disk, fails if it exists
void replace_file(const std::filesystem::path& from, const std::filesystem::path& to);

/* process */
_nodiscard long long process_id(void);
_nodiscard std::string host_name(void);
_nodiscard std::tm local_time(const std::time_t time);

/* lock */
_nodiscard std::intptr_t lock_file(const std::filesystem::path& file, std::string_view content); // -1: held by another
void unlock_file(const std::intptr_t handle);

} // namespace end

#endif /* X_APP_PLATFORM_SYSTEM_H */
