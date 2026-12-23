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
##  Files readable beyond their owner
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"

_nodiscard static bool exposed(const std::filesystem::path& path)
{
    constexpr std::filesystem::perms others = std::filesystem::perms::group_all | std::filesystem::perms::others_all;
    std::error_code error;
    const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);

    // A link has no permissions of its own
    if (error || status.type() == std::filesystem::file_type::symlink) return false;
    return (status.permissions() & others) != std::filesystem::perms::none;
}

_nodiscard std::vector<std::filesystem::path> x::testkit::exposed_files(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> found;
    std::error_code error;

    if (exposed(folder)) found.push_back(folder);
    for (const std::filesystem::directory_entry& entry: std::filesystem::recursive_directory_iterator(folder, error)) {
        if (exposed(entry.path())) found.push_back(entry.path());
    }
    return found;
}
