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
##  @file FakeFeed.hpp

File Description:
##  Signed release feed of a test
\**************************************************************/

#ifndef FAKEFEED_H
    #define FAKEFEED_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "x/suite/update/update.hpp" // x::suite::Fetch, x::suite::FeedSource
    #include <string_view>               // std::string_view
    #include <memory>                    // std::shared_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <map>                       // std::map

//----------------------------------------------------------------//
/* STRUCT */
struct evp_pkey_st; // EVP_PKEY of OpenSSL

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Release feed served from memory and signed with a key made for the test: nothing goes on the network
class FakeFeed {
    private:
        std::shared_ptr<evp_pkey_st> _key;
        std::map<std::string, std::string> _files; // <address, content>
        std::vector<std::string> _requests;

    public:
        // ---------- Pre-Function -------- //
        /* setup */
        void publish(const x::app::Value& feed); // the feed and its signature
        _nodiscard x::app::Value publishAsset(const std::string& name, const std::string& content); // served, gives its entry of the feed

        /* signature */
        _nodiscard std::string sign(std::string_view data) const; // Ed25519, 64 raw bytes
        _nodiscard std::string publicKey(void) const; // PEM

        /* client */
        _nodiscard x::suite::Fetch fetch(void); // records the requests, this object must outlive it
        _nodiscard x::suite::Download download(void); // the same, written to a file
        _nodiscard x::suite::FeedSource source(void) const;

        // ------------ Function ---------- //
        _nodiscard inline const std::vector<std::string>& requests(void) const {return this->_requests;};
        void serve(const std::string& url, std::string content)                {this->_files.insert_or_assign(url, std::move(content));}; // replaces

        // ---------- Constructor --------- //
        FakeFeed(void);
};

} // namespace end

#endif /* FAKEFEED_H */
