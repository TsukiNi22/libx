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
##  @file Assets.hpp

File Description:
##  Files of a web interface: embedded packs or a folder, with their cache and security headers
\**************************************************************/

#ifndef X_WEB_ASSETS_H
    #define X_WEB_ASSETS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "Pack.hpp"                // x::web::Pack
    #include <x/net/http/Response.hpp> // x::net::Response
    #include <string_view>             // std::string_view
    #include <filesystem>              // std::filesystem::path
    #include <optional>                // std::optional
    #include <atomic>                  // std::atomic
    #include <string>                  // std::string
    #include <vector>                  // std::vector

namespace x::web { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Asset {
    std::string_view mime; // Content-Type
    std::string etag; // empty from a folder
    std::string body;
    bool gzip = false; // body compressed
};

// Answer of an HTTP request, whatever the server
//----------------------------------------------------------------//
/* CLASS */

/*
 * "/" is "/index.html". No "..", no hidden file, no "tests" folder, a symbolic link out of a folder is refused.
 * Set up before serving: find() and answer() are then safe from several threads
*/
class Assets {
    private:
        std::vector<std::pair<std::string, x::web::Pack>> _packs; // <prefix, pack>, the first that has the path wins
        std::optional<std::filesystem::path> _folder; // of the application, instead of its packs
        std::string _policy; // Content-Security-Policy, empty: the one of the server
        std::atomic<bool> _noStore = false;

        static constexpr std::string_view LIBRARY = "/x"; // prefix of the pack of libx

    public:
        // ---------- Pre-Function -------- //
        /* setup */
        void add(const x::web::Pack& pack, std::string prefix = ""); // prefix: "" or "/name"
        void setFolder(const std::filesystem::path& folder); // development: serve this folder, throws InvalidArgument without index.html

        /* files */
        _nodiscard std::optional<x::web::Asset> find(std::string_view path) const;
        _nodiscard std::vector<std::string> paths(void) const; // every served path
        // GET and HEAD: the file with its headers, 304 when `if_none_match` matches, 404, 405
        _nodiscard x::net::Response answer(std::string_view method, std::string_view path, std::string_view if_none_match = "") const;

        // ------------ Function ---------- //
        /* setter */
        inline void addLibrary(void)              {this->add(x::web::library_pack(), std::string(LIBRARY));}; // theme and components of libx under "/x/"
        inline void setPolicy(std::string policy) {this->_policy = std::move(policy);}; // Content-Security-Policy instead of the one of the server
        inline void setNoStore(void) noexcept     {this->_noStore.store(true);}; // after sensitive data was shown: never kept by the browser again

        /* getter */
        _nodiscard inline const std::string& policy(void) const {return this->_policy;};

        // ---------- Constructor --------- //
        Assets() = default;
};

} // namespace end

#endif /* X_WEB_ASSETS_H */
