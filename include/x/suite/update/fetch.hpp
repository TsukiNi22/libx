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
##  @file fetch.hpp

File Description:
##  How the update check downloads: replaceable, the curl of the system by default
\**************************************************************/

#ifndef X_SUITE_FETCH_H
    #define X_SUITE_FETCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <functional>       // std::function
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint64_t
    #include <cstddef>          // std::size_t
    #include <chrono>           // std::chrono::milliseconds
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// Content of the address, nullopt: not reachable or larger than `limit` bytes
using Fetch = std::function<std::optional<std::string>(const std::string& url, const std::size_t limit)>;
// The same written to `file` without being held in memory. false: not reachable or larger than `limit` bytes
using Download = std::function<bool(const std::string& url, const std::filesystem::path& file, const std::uint64_t limit)>;

//----------------------------------------------------------------//
/* STRUCT */
struct CurlOptions {
    std::string curl = "curl";
    std::chrono::milliseconds timeout = std::chrono::minutes(5); // of one download
    // "Name: value", given to curl on its standard input: a token never shows in the process list
    // Sent with every address fetched, redirections included (curl keeps Authorization and Cookie to the first host)
    std::vector<std::string> headers = {};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The curl of the system (certificates and proxy of the computer), https only, redirections included
// Throws InvalidArgument: a header which is not "Name: value" on one line, or more than 4096 bytes of them
_nodiscard x::suite::Fetch curl_fetch(const x::suite::CurlOptions& options = {});
_nodiscard x::suite::Download curl_download(const x::suite::CurlOptions& options = {});

} // namespace end

#endif /* X_SUITE_FETCH_H */
