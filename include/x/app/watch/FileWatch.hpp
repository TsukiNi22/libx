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
##  @file FileWatch.hpp

File Description:
##  Changes of files and folders, told in groups
\**************************************************************/

#ifndef X_APP_FILEWATCH_H
    #define X_APP_FILEWATCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <functional>       // std::function
    #include <chrono>           // std::chrono::milliseconds
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class ChangeKind {
    Created, // or moved there
    Modified,
    Removed, // or moved away
    Rescan, // changes were lost under `path`: read it again
};

//----------------------------------------------------------------//
/* STRUCT */
struct Change {
    std::filesystem::path path;
    x::app::ChangeKind kind = x::app::ChangeKind::Modified;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Files and folders watched until the destructor. The handler runs on a thread of the watch, with the changes of
 * `group` together, each path once. A file replaced atomically (write_file) stays watched
*/
class FileWatch {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        using Handler = std::function<void(const std::vector<x::app::Change>&)>;

        // ---------- Pre-Function -------- //
        _nodiscard const std::string& error(void) const; // "" = every path is watched

        // ---------- Constructor --------- //
        // A folder: what is in it, its subfolders too with `recursive`. A missing path is in error(), never thrown
        FileWatch(std::vector<std::filesystem::path> paths, const bool recursive, x::app::FileWatch::Handler changed,
            const std::chrono::milliseconds group = std::chrono::milliseconds(200));

        // ----------- Destructor --------- //
        ~FileWatch(); // no handler runs after it
};

} // namespace end

#endif /* X_APP_FILEWATCH_H */
