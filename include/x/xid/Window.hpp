/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Window.hpp

File Description:
##  Pairing: the window a computer opens, and what a device does with its code
\**************************************************************/

#ifndef X_XID_WINDOW_H
    #define X_XID_WINDOW_H
    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_XID_PAIR_DOMAIN "xid-pair-v1"
    #define X_XID_WINDOW_SECONDS 120
    #define X_XID_WINDOW_TRIES 5
    #define X_XID_WINDOW_CONNECTIONS 8   // at once, the oldest is dropped
    #define X_XID_CODE_DIGITS 6          // typed, proven by a PAKE only
    #define X_XID_QR_LENGTH 26           // characters of the secret of the QR code (130 bits)

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _cold, _nodiscard
    #include "Identity.hpp"                     // x::xid::Identity
    #include "Rights.hpp"                       // x::xid::Right
    #include "Store.hpp"                        // x::xid::Store
    #include "lists.hpp"                        // x::xid::Scopes
    #include <string_view>                      // std::string_view
    #include <functional>                       // std::function
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::uint16_t
    #include <chrono>                           // std::chrono::seconds, std::chrono::milliseconds
    #include <memory>                           // std::unique_ptr
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class WindowState {
    Open,
    Paired,  // one device got in: the window is used
    Spent,   // every try of the code was used
    Expired,
    Closed,  // by close()
};

enum class PairError {
    None,
    Unreachable,
    WrongCode,
    Refused,        // by the user of the computer, or its key is revoked there
    Closed,         // the window ended
    OtherComputer,  // not the computer the QR code named
    Protocol,       // not a message of this version
};

//----------------------------------------------------------------//
/* STRUCT */
// What the user of the computer is asked. Nothing is stored before the answer
struct PairRequest {
    std::string device; // id
    std::string name;
    x::xid::Scopes wanted;
    std::string address;
    bool typed = false; // with the digits, else the QR code
    std::vector<x::xid::Right> declared; // what the applications of this computer can give, see Rights
};

struct WindowOptions {
    std::string name; // of this computer, "": its host name
    std::string address = "0.0.0.0";
    std::uint16_t port = 0; // 0: any
    std::chrono::seconds life{X_XID_WINDOW_SECONDS};
    int tries = X_XID_WINDOW_TRIES;
};

// Where a device connects to pair
struct PairTarget {
    std::string host; // name or address
    std::uint16_t port = 0;
    std::string code; // the 6 digits, or the secret of the QR code
    std::string id; // of the computer expected (QR code), "": typed
};

struct PairOptions {
    std::string name; // of this device, "": its host name
    x::xid::Scopes wanted;
    // Believe the list of that computer (xid:trust): between computers, asked to the user. Never by default
    bool trust = false;
    std::chrono::milliseconds timeout{std::chrono::seconds{X_XID_WINDOW_SECONDS}}; // the approval included
};

struct PairResult {
    x::xid::PairError error = x::xid::PairError::None;
    std::string host; // id of the computer, "" when it failed
    std::string message; // why, for the user

    _nodiscard inline explicit operator bool(void) const {return this->error == x::xid::PairError::None;};
};

//----------------------------------------------------------------//
/* TYPEDEF */
// The rights given, every one asked for or declared ticked at first; nullopt: refused. Called from a thread of the window
using Approve = std::function<std::optional<x::xid::Scopes>(const x::xid::PairRequest&)>;

//----------------------------------------------------------------//
/* CLASS */

/*
 * One device, X_XID_WINDOW_SECONDS, one use, X_XID_WINDOW_TRIES wrong codes, shared by every client. Opened by
 * the user only, never again by itself; no message of a client ends it
 * Digits: SPAKE2+ (x::security::Pake), bound to the certificate of the connection, both ids, the version and the
 * rights asked for. QR code: 130 bits of its own, proof over the same things. Both sides then sign with their key
 * and nothing is shown or stored before both proved the code
*/
class Window {
    public: // xstyle: ignore CPP-ACCESS-ORDER (Impl is public for the helpers of the .cpp, and declared first)
        struct Impl; // state shared by the threads, defined and used by the .cpp only, whose helpers name it

    private:
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard const std::string& code(void) const; // the digits to show
        // Content of the QR code for this address of the computer
        _nodiscard std::string qr(std::string_view address) const;
        _nodiscard std::uint16_t port(void) const;
        _nodiscard x::xid::WindowState state(void) const;
        _nodiscard std::optional<std::string> paired(void) const; // id of the device which got in
        x::xid::WindowState wait(const std::chrono::milliseconds timeout); // until it is no longer open
        void close(void); // an approval which is pending is void

        // ---------- Constructor --------- //
        // Opens and listens. throws SocketInit, Encryption
        _cold Window(x::xid::Store& store, const x::xid::WindowOptions& options, x::xid::Approve approve);
        Window(const x::xid::Window&) = delete;
        x::xid::Window& operator=(const x::xid::Window&) = delete;

        // ----------- Destructor --------- //
        ~Window(); // closes
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::optional<x::xid::PairTarget> parse_qr(std::string_view text); // "xid:1?a=host:port&h=id&c=secret"
// The device side, blocking: one try, never again by itself. The computer is then named by the list of this device
// (xid:host) and its list received. throws Read, Write, Encryption
_cold _nodiscard x::xid::PairResult pair(x::xid::Store& store, const x::xid::PairTarget& target, const x::xid::PairOptions& options);
_nodiscard std::string_view pair_error_text(const x::xid::PairError error);

} // namespace end

#endif /* X_XID_WINDOW_H */
