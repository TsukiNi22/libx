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
##  @file Window.cpp

File Description:
##  Pairing: the window of a computer and the device which answers it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/pairing/Pake.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/net/socket/TlsStream.hpp"
#include "x/app/system.hpp"
#include "x/xid/Window.hpp"
#include "common.hpp"
#include <condition_variable>
#include <algorithm>
#include <thread>
#include <atomic>
#include <cctype>
#include <list>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_PAIR_APP "xid" // the app a pairing is made by, on both sides
#define X_XID_PAIR_VERSION 1
#define X_XID_PAIR_LIMIT 32768 // bytes of a message of somebody who has not proven the code
#define X_XID_PAIR_WANTED 32   // rights asked at once
#define X_XID_SALT_SIZE 16
#define X_XID_NONCE_SIZE 32
#define X_XID_SLICE std::chrono::milliseconds{100}
#define X_XID_PEER_TIME std::chrono::seconds{10} // to prove the code, and to answer outside of the approval
#define X_XID_QR_ALPHABET "0123456789ABCDEFGHJKMNPQRSTVWXYZ" // Crockford base32

struct x::xid::Window::Impl {
    x::xid::Store& store;
    x::xid::Approve approve;
    std::string name{};
    std::string code{}; // the digits
    std::string secret{}; // of the QR code, "": no Argon2id here
    x::security::Bytes salt{};
    x::security::Bytes key{}; // Argon2id of the secret, once for every client
    x::security::Bytes certificate{}; // sha256 of the one this window shows
    std::unique_ptr<x::net::TlsListener> listener{}; // of the thread once it runs
    std::uint16_t port = 0;
    std::chrono::steady_clock::time_point end{};
    int tries = 0;
    int pending = 0; // typed exchanges under way, their try already counted
    bool used = false; // the code was proven: nobody else gets in
    x::xid::WindowState state = x::xid::WindowState::Open;
    std::optional<std::string> paired{};
    mutable std::mutex lock{};
    std::condition_variable news{};
    std::atomic<bool> closing = false;
    std::thread main{};
};

// One client of the window
struct Client {
    std::atomic<bool> dropped = false; // for a newer one
    std::atomic<bool> proven = false; // never dropped then
    std::atomic<bool> done = false;
    std::thread thread{};
};

// What a device says first
struct Hello {
    std::string certificate;
    std::string id;
    std::string name;
    std::string share; // of the PAKE, "": the QR code
    x::xid::Scopes wanted;
};

//----------------------------------------------------------------//
/* the window */

// Under its lock
_nodiscard static x::xid::WindowState current(const x::xid::Window::Impl& window)
{
    if (window.state == x::xid::WindowState::Open && std::chrono::steady_clock::now() >= window.end) return x::xid::WindowState::Expired;
    return window.state;
}

// Under its lock
_nodiscard static bool takes_code(const x::xid::Window::Impl& window)
{
    return current(window) == x::xid::WindowState::Open && !window.used && window.tries > 0;
}

// Under its lock
static void settle(x::xid::Window::Impl& window, const x::xid::WindowState state)
{
    if (current(window) != x::xid::WindowState::Open) return;
    window.state = state;
    window.news.notify_all();
}

/* one try of the digits: counted before the answer which tells whether it was right */
class Try {
    private:
        x::xid::Window::Impl& _window;
        bool _taken = false;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool take(void)
        {
            const std::lock_guard<std::mutex> guard(this->_window.lock);

            if (!takes_code(this->_window)) return false;
            --this->_window.tries;
            ++this->_window.pending;
            this->_taken = true;
            return true;
        }

        // ---------- Constructor --------- //
        explicit Try(x::xid::Window::Impl& window): _window{window} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~Try()
        {
            if (!this->_taken) return;

            const std::lock_guard<std::mutex> guard(this->_window.lock);

            if (--this->_window.pending == 0 && this->_window.tries <= 0 && !this->_window.used) settle(this->_window, x::xid::WindowState::Spent);
        }
};

//----------------------------------------------------------------//
/* messages */

static void refuse(x::net::TlsStream& stream, std::string_view why)
{
    (void)x::xid::detail::send_frame(stream, x::app::Value{{"error", why}}, X_XID_PEER_TIME);
}

// "": absent, longer than `limit` or not a text
_nodiscard static std::string text_of(const x::app::Value& object, const char* name, const std::size_t limit = X_XID_PAIR_LIMIT)
{
    const x::app::Value::const_iterator found = object.find(name);

    if (found == object.end() || !found->is_string()) return "";

    const std::string& text = found->get_ref<const std::string&>();

    return text.size() <= limit ? text : std::string();
}

// null: absent
_nodiscard static x::app::Value member_of(const x::app::Value& object, const char* name)
{
    const x::app::Value::const_iterator found = object.find(name);

    return found == object.end() ? x::app::Value() : *found;
}

_nodiscard static std::optional<Hello> read_hello(const x::app::Value& message)
{
    const x::app::Value::const_iterator versions = message.find("v");
    const x::app::Value::const_iterator wanted = message.find("want");
    Hello hello;

    if (versions == message.end() || !versions->is_array() || wanted == message.end() || !wanted->is_array()) return std::nullopt;
    if (std::find(versions->begin(), versions->end(), x::app::Value(X_XID_PAIR_VERSION)) == versions->end()) return std::nullopt;
    if (wanted->size() > X_XID_PAIR_WANTED || text_of(message, "nonce").size() != X_XID_NONCE_SIZE * 2) return std::nullopt;
    for (const x::app::Value& scope: *wanted) {
        if (scope.is_string() && x::xid::valid_scope(scope.get_ref<const std::string&>())) hello.wanted.insert(scope.get<std::string>());
    }
    hello.certificate = text_of(message, "cert");
    hello.id = x::xid::device_id(hello.certificate);
    hello.name = x::xid::clean_name(text_of(message, "name"));
    hello.share = text_of(message, "pake");
    if (hello.id.empty() || (message.contains("pake") && hello.share.empty())) return std::nullopt;
    return hello;
}

// What the digits are bound to: the connection, the rights asked and who asks them. Both ids are in the PAKE
_nodiscard static x::security::PakeBinding binding_of(const std::string& certificate, x::app::Value hello,
    const std::string& device, const std::string& host)
{
    hello.erase("pake");

    const x::app::Value context = x::app::Value::array({X_XID_PAIR_DOMAIN, "typed", certificate, X_XID_PAIR_VERSION, hello});

    return {x::xid::detail::canonical_text(context), device, host};
}

_nodiscard static std::string transcript_of(const std::string& certificate, const std::string& nonce, const std::string& salt,
    const x::app::Value& hello)
{
    return x::xid::detail::canonical_text(x::app::Value::array({certificate, nonce, salt, X_XID_PAIR_VERSION, hello}));
}

// Which side proves it knows the code, over what both saw
_nodiscard static std::string proof_of(std::string_view key, std::string_view side, std::string_view transcript)
{
    std::string said(X_XID_PAIR_DOMAIN);

    said += '\0';
    said += side;
    said += '\0';
    said += transcript;
    return x::security::to_hex(x::security::hmac_sha256(key, said));
}

//----------------------------------------------------------------//
/* host side */

// The user is asked, then the device is stored: nothing of it was kept before
static void accept_device(x::xid::Window::Impl& window, x::net::TlsStream& stream, const Hello& hello,
    std::string_view key, const std::string& transcript)
{
    if (window.store.revoked(hello.id)) return refuse(stream, "refused");

    std::optional<x::xid::Scopes> granted;

    try {
        granted = window.approve({hello.id, hello.name, hello.wanted, stream.address(), !hello.share.empty(),
            x::xid::Rights(window.store.folder()).list()});
    } catch (const std::exception&) {
        granted.reset(); // the dialog failed: refused
    }

    std::unique_lock<std::mutex> guard(window.lock);

    if (window.closing || current(window) != x::xid::WindowState::Open) {
        guard.unlock();
        return refuse(stream, "closed");
    }
    if (granted) std::erase_if(*granted, [](const std::string& scope) {return !x::xid::valid_scope(scope);});
    if (!granted || window.store.add(hello.certificate, hello.name, *granted).empty()) {
        guard.unlock();
        return refuse(stream, "refused");
    }
    window.paired = hello.id;
    settle(window, x::xid::WindowState::Paired);
    guard.unlock();

    const std::optional<x::xid::SignedList> own = window.store.document(window.store.identity().id());

    if (!own) return refuse(stream, "protocol");
    (void)x::xid::detail::send_frame(stream, x::app::Value{{"proof", proof_of(key, "host", transcript)},
        {"name", window.name}, {"list", x::xid::list_value(*own)}}, X_XID_PEER_TIME);
}

// hello -> challenge -> answer -> welcome
static void exchange(x::xid::Window::Impl& window, Client& client, x::net::TlsStream& stream)
{
    const std::chrono::steady_clock::time_point deadline = std::min(std::chrono::steady_clock::now() + X_XID_PEER_TIME, window.end);
    const std::function<bool(void)> stop = [&window, &client] {return window.closing.load() || client.dropped.load();};
    std::string buffer;

    while (true) {
        if (stop() || std::chrono::steady_clock::now() >= deadline) return;

        const x::net::Io result = stream.handshake(X_XID_SLICE);

        if (result == x::net::Io::Done) break;
        if (result == x::net::Io::Gone) return;
    }

    const std::optional<x::app::Value> said = x::xid::detail::receive_frame(stream, buffer, deadline, X_XID_PAIR_LIMIT, stop);

    if (!said) return;

    const std::optional<Hello> hello = read_hello(*said);

    // The device shown in TLS is the one which speaks
    if (!hello || x::xid::app_device(stream.peerChain(), X_XID_PAIR_APP) != hello->id) return refuse(stream, "protocol");

    const bool typed = !hello->share.empty();
    const std::string nonce = x::security::to_hex(x::security::random_bytes(X_XID_NONCE_SIZE));
    const std::string salt = x::security::to_hex(window.salt);
    const std::string certificate = x::security::to_hex(window.certificate);
    const std::string transcript = transcript_of(certificate, nonce, salt, *said);
    x::app::Value challenge{{"v", X_XID_PAIR_VERSION}, {"nonce", nonce}, {"salt", salt}};
    std::optional<x::security::PakeHost> pake;
    Try attempt(window);

    if (typed) {
        const std::optional<x::security::Bytes> first = x::security::from_base64(hello->share);

        if (!first) return refuse(stream, "protocol");
        if (!attempt.take()) return refuse(stream, "closed");
        pake.emplace(window.code, binding_of(certificate, *said, hello->id, window.store.identity().id()));

        const std::optional<x::security::Bytes> answer = pake->answer(*first);

        if (!answer) return refuse(stream, "protocol");
        challenge["pake"] = x::security::to_base64(*answer);
    } else if (window.key.empty()) {
        return refuse(stream, "protocol");
    }
    if (!x::xid::detail::send_frame(stream, challenge, X_XID_PEER_TIME)) return;

    const std::optional<x::app::Value> answer = x::xid::detail::receive_frame(stream, buffer, deadline, X_XID_PAIR_LIMIT, stop);

    if (!answer) return;

    const std::string proof = text_of(*answer, "proof");
    x::security::Bytes key = window.key;

    {
        std::unique_lock<std::mutex> guard(window.lock);

        // The try of the digits is already counted: only the window itself has to be still open
        if (current(window) != x::xid::WindowState::Open || window.used || (!typed && window.tries <= 0)) {
            guard.unlock();
            return refuse(stream, "closed");
        }

        bool right = false;

        if (typed) {
            const std::optional<x::security::Bytes> confirmation = x::security::from_base64(proof);

            right = confirmation && pake->confirm(*confirmation);
            if (right) key = pake->key();
        } else {
            right = x::security::constant_equal(proof, proof_of(key, "device", transcript));
            if (!right && --window.tries <= 0 && window.pending == 0) settle(window, x::xid::WindowState::Spent);
        }
        if (!right) {
            guard.unlock();
            return refuse(stream, "wrong code");
        }
        window.used = true;
        client.proven = true;
    }

    const std::optional<x::security::Bytes> signature = x::security::from_hex(text_of(*answer, "signature"));

    try {
        if (signature && x::xid::verify_signature(hello->certificate, X_XID_PAIR_DOMAIN, transcript, *signature)) {
            accept_device(window, stream, *hello, key, transcript);
        } else {
            refuse(stream, "protocol");
        }
    } catch (const std::exception&) {
        refuse(stream, "protocol"); // the lists could not be written
    }

    // Used, whatever came out of it
    const std::lock_guard<std::mutex> guard(window.lock);

    settle(window, x::xid::WindowState::Closed);
}

static void run(x::xid::Window::Impl& window, Client& client, x::net::TlsStream stream)
{
    try {
        exchange(window, client, stream);
    } catch (const std::exception&) {
        // No message of a client ends the window
    }
    client.done = true;
}

static void reap(std::list<Client>& clients)
{
    clients.remove_if([](Client& client) {
        if (!client.done) return false;
        client.thread.join();
        return true;
    });
}

// Still to prove the code
_nodiscard static bool waiting(const Client& client)
{
    return !client.dropped && !client.proven && !client.done;
}

// The oldest one which has not proven the code leaves its place
static void make_room(std::list<Client>& clients)
{
    if (std::count_if(clients.begin(), clients.end(), waiting) < X_XID_WINDOW_CONNECTIONS) return;

    const std::list<Client>::iterator oldest = std::find_if(clients.begin(), clients.end(), waiting);

    if (oldest != clients.end()) oldest->dropped = true;
}

static void serve(x::xid::Window::Impl& window)
{
    std::list<Client> clients;

    while (!window.closing) {
        {
            const std::lock_guard<std::mutex> guard(window.lock);

            if (current(window) != x::xid::WindowState::Open) break;
        }
        reap(clients);

        std::optional<x::net::TlsStream> stream = window.listener->take(X_XID_SLICE);

        if (!stream) continue;
        make_room(clients);
        // Dropped ones need a moment to leave: nobody new meanwhile, when they pile up
        if (clients.size() >= 4 * X_XID_WINDOW_CONNECTIONS) continue;

        Client& client = clients.emplace_back();

        try {
            client.thread = std::thread(run, std::ref(window), std::ref(client), std::move(*stream));
        } catch (const std::system_error&) {
            clients.pop_back();
        }
    }
    window.listener.reset();
    for (Client& client: clients) client.thread.join();
    window.news.notify_all();
}

//----------------------------------------------------------------//
/* codes */

_nodiscard static std::string random_digits(void)
{
    std::string digits;

    while (digits.size() < X_XID_CODE_DIGITS) {
        const unsigned char byte = static_cast<unsigned char>(x::security::random_bytes(1)[0]);

        if (byte < 250) digits += static_cast<char>('0' + byte % 10); // 250 to 255 would favor the first digits
    }
    return digits;
}

_nodiscard static std::string random_secret(void)
{
    const std::string_view alphabet = X_XID_QR_ALPHABET;
    std::string secret;

    for (const char byte: x::security::random_bytes(X_XID_QR_LENGTH)) secret += alphabet[static_cast<unsigned char>(byte) & 31];
    return secret;
}

// As typed by a human: spaces and '-' gone, and the letters Crockford reads as digits
_nodiscard static std::string normal_code(std::string_view text)
{
    std::string code;

    for (const char c: text) {
        char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        if (upper == ' ' || upper == '-') continue;
        if (upper == 'O') upper = '0';
        if (upper == 'I' || upper == 'L') upper = '1';
        code += upper;
    }
    return code;
}

_nodiscard static std::string name_or_host(const std::string& name)
{
    return x::xid::clean_name(name.empty() ? x::app::host_name() : name);
}

//----------------------------------------------------------------//
/* Window */

_nodiscard const std::string& x::xid::Window::code(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->code;
}

_nodiscard std::string x::xid::Window::qr(std::string_view address) const
{
    if (this->_impl->secret.empty()) return "";

    const bool six = address.find(':') != std::string_view::npos;
    std::string text = "xid:1?a=";

    if (six) text += '[';
    text += address;
    if (six) text += ']';
    text += ':' + std::to_string(this->_impl->port) + "&h=" + this->_impl->store.identity().id() + "&c=" + this->_impl->secret;
    return text;
}

_nodiscard std::uint16_t x::xid::Window::port(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->port;
}

_nodiscard x::xid::WindowState x::xid::Window::state(void) const
{
    const std::lock_guard<std::mutex> guard(this->_impl->lock);

    return current(*this->_impl);
}

_nodiscard std::optional<std::string> x::xid::Window::paired(void) const
{
    const std::lock_guard<std::mutex> guard(this->_impl->lock);

    return this->_impl->paired;
}

x::xid::WindowState x::xid::Window::wait(const std::chrono::milliseconds timeout)
{
    Impl& window = *this->_impl;
    std::unique_lock<std::mutex> guard(window.lock);
    const std::chrono::steady_clock::time_point until = std::min(std::chrono::steady_clock::now() + timeout, window.end);

    window.news.wait_until(guard, until, [&window] {return current(window) != x::xid::WindowState::Open;});
    return current(window);
}

void x::xid::Window::close(void)
{
    const std::lock_guard<std::mutex> guard(this->_impl->lock);

    if (current(*this->_impl) != x::xid::WindowState::Open) return;
    this->_impl->closing = true;
    settle(*this->_impl, x::xid::WindowState::Closed);
}

x::xid::Window::Window(x::xid::Store& store, const x::xid::WindowOptions& options, x::xid::Approve approve)
: _impl{new Impl{store, std::move(approve)}}
{
    Impl& window = *this->_impl;
    const x::security::Identity mine = store.identity().app(X_XID_PAIR_APP);

    window.name = name_or_host(options.name);
    window.code = random_digits();
    window.salt = x::security::random_bytes(X_XID_SALT_SIZE);
    if (x::security::argon2id_available()) {
        window.secret = random_secret();
        window.key = x::security::argon2id(window.secret, window.salt);
    }
    window.certificate = x::security::certificate_fingerprint(mine.certificate);
    window.listener = std::make_unique<x::net::TlsListener>(options.address, options.port, mine);
    window.port = window.listener->port();
    window.tries = std::clamp(options.tries, 1, X_XID_WINDOW_TRIES);
    window.end = std::chrono::steady_clock::now() + std::clamp(options.life, std::chrono::seconds{1}, std::chrono::seconds{X_XID_WINDOW_SECONDS});
    window.main = std::thread(serve, std::ref(window));
}

x::xid::Window::~Window()
{
    this->close();
    this->_impl->closing = true;
    this->_impl->main.join();
    x::security::wipe(this->_impl->secret);
    x::security::wipe(this->_impl->key);
    x::security::wipe(this->_impl->code);
}

//----------------------------------------------------------------//
/* device side */

_nodiscard std::optional<x::xid::PairTarget> x::xid::parse_qr(std::string_view text)
{
    constexpr std::string_view head = "xid:1?";
    x::xid::PairTarget target;

    if (!text.starts_with(head) || text.size() > 512) return std::nullopt;
    text.remove_prefix(head.size());
    while (!text.empty()) {
        const std::size_t next = text.find('&');
        const std::string_view field = text.substr(0, next);

        text.remove_prefix(next == std::string_view::npos ? text.size() : next + 1);
        if (field.starts_with("h=")) target.id = field.substr(2);
        if (field.starts_with("c=")) target.code = field.substr(2);
        if (!field.starts_with("a=")) continue;

        const std::size_t colon = field.rfind(':');

        if (colon == std::string_view::npos || colon < 3) return std::nullopt;

        std::string_view host = field.substr(2, colon - 2);
        std::uint32_t port = 0;

        if (host.size() > 2 && host.front() == '[' && host.back() == ']') host = host.substr(1, host.size() - 2);
        for (const char c: field.substr(colon + 1)) {
            if (c < '0' || c > '9' || (port = port * 10 + static_cast<std::uint32_t>(c - '0')) > 65535) return std::nullopt;
        }
        target.host = host;
        target.port = static_cast<std::uint16_t>(port);
    }
    if (target.host.empty() || target.port == 0 || target.id.size() != 64 || target.code.size() != X_XID_QR_LENGTH) return std::nullopt;
    return target;
}

_nodiscard static x::xid::PairResult failed(const x::xid::PairError error, std::string message = "")
{
    if (message.empty()) message = x::xid::pair_error_text(error);
    return {error, "", std::move(message)};
}

// What the computer answered instead of the message expected
_nodiscard static x::xid::PairResult refused_by(const std::optional<x::app::Value>& message)
{
    if (!message) return failed(x::xid::PairError::Unreachable, "The computer stopped answering");

    const std::string why = text_of(*message, "error");

    if (why == "wrong code") return failed(x::xid::PairError::WrongCode);
    if (why == "refused") return failed(x::xid::PairError::Refused);
    if (why == "closed") return failed(x::xid::PairError::Closed);
    return failed(x::xid::PairError::Protocol);
}

_nodiscard x::xid::PairResult x::xid::pair(x::xid::Store& store, const x::xid::PairTarget& target, const x::xid::PairOptions& options)
{
    std::string code = normal_code(target.code);
    const bool typed = code.size() == X_XID_CODE_DIGITS && code.find_first_not_of("0123456789") == std::string::npos;

    if (!typed && (code.size() != X_XID_QR_LENGTH || code.find_first_not_of(X_XID_QR_ALPHABET) != std::string::npos)) {
        return failed(x::xid::PairError::WrongCode, "This is not a code of a pairing");
    }
    if (!typed && !x::security::argon2id_available()) {
        return failed(x::xid::PairError::Protocol, "The QR code needs OpenSSL 3.2: type the digits");
    }

    x::xid::Identity& identity = store.identity();
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + options.timeout;
    const std::chrono::milliseconds peer = std::min<std::chrono::milliseconds>(options.timeout, X_XID_PEER_TIME);
    std::string error;
    std::optional<x::net::TlsStream> stream = x::net::connect_tls_unpinned(target.host, target.port, identity.app(X_XID_PAIR_APP), peer, error);

    if (!stream) return failed(x::xid::PairError::Unreachable, error);

    // Who answers is read from what it shows, before this device says anything
    const std::vector<std::string> chain = stream->peerChain();
    const std::optional<std::string> host = chain.size() == 2 ? x::xid::app_device(chain, X_XID_PAIR_APP) : std::nullopt;

    if (!host || *host == identity.id()) return failed(x::xid::PairError::Protocol, "This is not another computer of xid");
    if (!target.id.empty() && *host != target.id) return failed(x::xid::PairError::OtherComputer);

    const std::string certificate = x::security::to_hex(stream->peer());
    x::app::Value hello{{"v", x::app::Value::array({X_XID_PAIR_VERSION})},
        {"nonce", x::security::to_hex(x::security::random_bytes(X_XID_NONCE_SIZE))},
        {"cert", identity.certificate()}, {"name", name_or_host(options.name)}, {"want", options.wanted}};
    std::optional<x::security::PakeClient> pake;
    std::string buffer;

    if (typed) {
        pake.emplace(code, binding_of(certificate, hello, identity.id(), *host));

        const x::security::Bytes first = pake->start();

        if (first.empty()) return failed(x::xid::PairError::Protocol, std::string(x::security::pake_error_text(pake->error())));
        hello["pake"] = x::security::to_base64(first);
    }
    if (!x::xid::detail::send_frame(*stream, hello, peer)) return failed(x::xid::PairError::Unreachable);

    const std::optional<x::app::Value> challenge = x::xid::detail::receive_frame(*stream, buffer,
        std::chrono::steady_clock::now() + peer, X_XID_PAIR_LIMIT);

    if (!challenge || challenge->contains("error")) return refused_by(challenge);

    const std::string nonce = text_of(*challenge, "nonce");
    const std::string salt_text = text_of(*challenge, "salt");
    const std::optional<x::security::Bytes> salt = x::security::from_hex(salt_text);

    if (member_of(*challenge, "v") != X_XID_PAIR_VERSION || nonce.size() != X_XID_NONCE_SIZE * 2
        || !salt || salt->size() != X_XID_SALT_SIZE) return failed(x::xid::PairError::Protocol);

    const std::string transcript = transcript_of(certificate, nonce, salt_text, hello);
    x::security::Bytes key;
    x::app::Value answer = x::app::Value::object();

    if (typed) {
        const std::optional<x::security::Bytes> share = x::security::from_base64(text_of(*challenge, "pake"));
        const std::optional<x::security::Bytes> confirmation = share ? pake->finish(*share) : std::nullopt;

        if (!confirmation) return failed(x::xid::PairError::WrongCode);
        key = pake->key();
        answer["proof"] = x::security::to_base64(*confirmation);
    } else {
        key = x::security::argon2id(code, *salt);
        answer["proof"] = proof_of(key, "device", transcript);
    }
    x::security::wipe(code);
    answer["signature"] = x::security::to_hex(identity.sign(X_XID_PAIR_DOMAIN, transcript));
    if (!x::xid::detail::send_frame(*stream, answer, peer)) return failed(x::xid::PairError::Unreachable);

    // The user of the computer is asked meanwhile
    const std::optional<x::app::Value> welcome = x::xid::detail::receive_frame(*stream, buffer, end, X_XID_FRAME_MAX);

    if (!welcome || welcome->contains("error")) return refused_by(welcome);
    if (!x::security::constant_equal(text_of(*welcome, "proof"), proof_of(key, "host", transcript))) {
        return failed(x::xid::PairError::Protocol, "The computer did not prove the code");
    }

    const std::optional<x::xid::SignedList> document = x::xid::list_from(member_of(*welcome, "list"));
    const std::optional<x::xid::List> list = document ? x::xid::open_list(*document, chain.back()) : std::nullopt;

    if (!list || list->issuer != *host) return failed(x::xid::PairError::Protocol, "The list of the computer is not sound");

    x::xid::Scopes scopes{X_XID_SCOPE_HOST};

    if (options.trust) scopes.insert(X_XID_SCOPE_TRUST);
    if (store.add(chain.back(), x::xid::clean_name(text_of(*welcome, "name")), scopes).empty()) {
        return failed(x::xid::PairError::Refused, "The key of this computer is revoked here");
    }
    if (options.trust) (void)store.accept(*document);
    return {x::xid::PairError::None, *host, ""};
}

_nodiscard std::string_view x::xid::pair_error_text(const x::xid::PairError error)
{
    switch (error) {
        case x::xid::PairError::None: return "Paired";
        case x::xid::PairError::Unreachable: return "The computer could not be reached";
        case x::xid::PairError::WrongCode: return "Wrong code";
        case x::xid::PairError::Refused: return "Refused by the computer";
        case x::xid::PairError::Closed: return "The pairing window of the computer is closed";
        case x::xid::PairError::OtherComputer: return "This is not the computer of the QR code";
        case x::xid::PairError::Protocol: break;
    }
    return "The computer does not speak this version of the pairing";
}
