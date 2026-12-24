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
##  @file local.cpp

File Description:
##  The MCP server of a running application, on a local socket
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/list.hpp"
#include "x/net/socket/Local.hpp"
#include "x/app/paths/Paths.hpp"
#include "x/app/paths/files.hpp"
#include "x/net/loop/Loop.hpp"
#include "x/app/system.hpp"
#include "x/mcp/local.hpp"
#include <system_error>
#include <streambuf>
#include <algorithm>
#include <charconv>
#include <istream>
#include <ostream>
#include <thread>
#include <atomic>
#include <cctype>
#include <list>

//----------------------------------------------------------------//
/* DEFINE */
#define X_MCP_FOLDER "libx-mcp"              // runtime folder shared by the applications
#define X_MCP_SOCKET_NAME 32                 // characters of the application in the file of its socket
#define X_MCP_CLIENTS 16                     // at once, the next ones are closed
#define X_MCP_POLL std::chrono::milliseconds(100)   // to see that the service stops
#define X_MCP_SEND std::chrono::milliseconds(10000) // left to a client to read an answer

/* ------------------------------- Streams of one client ------------------------------- */

namespace { // namespace start

// What x::mcp::Server reads: ends when the client leaves or the service stops
class ClientInput: public std::streambuf {
    private:
        x::net::LocalStream& _stream;
        const std::atomic<bool>& _stopping;
        const std::atomic<bool>& _lost;
        std::string _data;

    protected:
        int_type underflow(void) override
        {
            this->_data.clear();
            while (this->_data.empty()) {
                if (this->_stopping.load() || this->_lost.load() || !this->_stream.receive(this->_data, X_MCP_POLL))
                    return traits_type::eof();
            }
            this->setg(this->_data.data(), this->_data.data(), this->_data.data() + this->_data.size());
            return traits_type::to_int_type(this->_data.front());
        };

    public:
        ClientInput(x::net::LocalStream& stream, const std::atomic<bool>& stopping, const std::atomic<bool>& lost)
        : _stream{stream}, _stopping{stopping}, _lost{lost} { /* Nothing */ };
};

// What x::mcp::Server writes, sent at each flush (one message); it is called by one thread at a time
class ClientOutput: public std::streambuf {
    private:
        x::net::LocalStream& _stream;
        std::atomic<bool>& _lost;
        std::string _message;

    protected:
        int_type overflow(int_type c) override
        {
            if (!traits_type::eq_int_type(c, traits_type::eof())) this->_message.push_back(traits_type::to_char_type(c));
            return traits_type::not_eof(c);
        };

        std::streamsize xsputn(const char* data, std::streamsize size) override
        {
            this->_message.append(data, static_cast<std::size_t>(size));
            return size;
        };

        int sync(void) override
        {
            // A client that does not read is left, not waited for at each message
            if (!this->_lost.load() && (!this->_stream.send(this->_message) || !this->_stream.drain(X_MCP_SEND)))
                this->_lost.store(true);
            this->_message.clear();
            return this->_lost.load() ? -1 : 0;
        };

    public:
        ClientOutput(x::net::LocalStream& stream, std::atomic<bool>& lost)
        : _stream{stream}, _lost{lost} { /* Nothing */ };
};

// One client being served
struct Client {
    std::atomic<bool> done = false;
    std::jthread thread;
};

} // namespace end

/* ------------------------------- Files ------------------------------- */

_nodiscard static std::filesystem::path folder_of(const std::filesystem::path& runtime)
{
    return runtime.empty() ? x::app::Paths(X_MCP_FOLDER).runtime() : runtime;
}

// "<name>-<process>.sock", short enough for the path of a local socket
_nodiscard static std::string socket_name(const std::string& application)
{
    std::string name = application.substr(0, X_MCP_SOCKET_NAME);

    for (char& c: name) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-') c = '_';
    }
    return (name.empty() ? std::string("app") : name) + "-" + std::to_string(x::app::process_id()) + ".sock";
}

_nodiscard static std::optional<x::mcp::RunningApp> app_of(const std::filesystem::path& file)
{
    const std::string stem = file.stem().string();
    const std::size_t dash = stem.rfind('-');
    long long pid = 0;

    if (file.extension() != ".sock" || dash == std::string::npos || dash == 0) return std::nullopt;

    const char* end = stem.data() + stem.size();
    const std::from_chars_result result = std::from_chars(stem.data() + dash + 1, end, pid);

    if (result.ec != std::errc() || result.ptr != end || pid <= 0) return std::nullopt;
    return x::mcp::RunningApp{stem.substr(0, dash), pid, file};
}

// A socket file, never a file holding something nor a folder
static void remove_left(const std::filesystem::path& file)
{
    std::error_code error;
    const std::filesystem::file_status status = std::filesystem::symlink_status(file, error);

    if (error || std::filesystem::is_directory(status)) return;
    if (std::filesystem::is_regular_file(status) && std::filesystem::file_size(file, error) > 0) return;
    std::filesystem::remove(file, error);
}

/* ------------------------------- Service ------------------------------- */

struct x::mcp::LocalService::Impl {
    x::mcp::ServerInfo info;
    x::mcp::Registry& registry;
    x::mcp::Policy policy;
    std::unique_ptr<x::net::LocalListener> listener;
    std::atomic<bool> stopping = false;
    std::list<Client> clients{}; // of the thread of the loop, until it is stopped
    x::net::Loop loop{};

    void accept(void)
    {
        std::optional<x::net::LocalStream> stream = this->listener->accept();

        if (!stream) return;
        this->clients.remove_if([](const Client& client) {return client.done.load();});
        if (this->clients.size() >= X_MCP_CLIENTS) return; // closed with the stream

        Client& client = this->clients.emplace_back();

        client.thread = std::jthread([this, &client, stream = std::move(*stream)](void) mutable {
            this->serve(stream);
            client.done.store(true);
        });
    };

    void serve(x::net::LocalStream& stream)
    {
        try {
            std::atomic<bool> lost = false;
            ClientInput incoming(stream, this->stopping, lost);
            ClientOutput outgoing(stream, lost);
            std::istream input(&incoming);
            std::ostream output(&outgoing);
            x::mcp::Server server(this->info, this->registry, this->policy);

            server.serve(input, output);
        } catch (const std::exception&) {
            // This client is closed, the application and the other clients go on
        }
    };
};

x::mcp::LocalService::LocalService(x::mcp::ServerInfo info, x::mcp::Registry& registry, x::mcp::Policy policy, std::filesystem::path runtime)
: _impl{new x::mcp::LocalService::Impl{std::move(info), registry, std::move(policy), nullptr}}
{
    const std::filesystem::path folder = folder_of(runtime);
    x::mcp::LocalService::Impl* impl = this->_impl.get();

    // The same user only: a private folder, then the socket refuses the peers of another account
    x::app::make_private_folder(folder, x::app::Links::Refused);
    impl->listener = std::make_unique<x::net::LocalListener>(folder / socket_name(impl->info.name));
    impl->loop.watch(impl->listener->fd(), [impl](const x::net::Ready&) {impl->accept();});
    impl->loop.start();
}

x::mcp::LocalService::~LocalService()
{
    this->_impl->loop.stop(); // no more client is taken
    this->_impl->stopping.store(true);
    this->_impl->clients.clear(); // joined, their calls cancelled
}

_nodiscard std::vector<x::mcp::RunningApp> x::mcp::running_apps(const std::filesystem::path& runtime)
{
    std::vector<x::mcp::RunningApp> apps;
    std::vector<std::filesystem::path> left;
    std::error_code error;

    for (std::filesystem::directory_iterator entry(folder_of(runtime), error), end; !error && entry != end; entry.increment(error)) {
        const std::optional<x::mcp::RunningApp> app = app_of(entry->path());

        if (!app) continue;
        try {
            if (x::net::connect_local(app->socket)) apps.push_back(*app);
            else left.push_back(app->socket);
        } catch (const utils::exception::IException&) {
            continue; // a path too long for a socket: not one of ours
        }
    }

    // A silent socket is removed only when its program is gone
    if (!left.empty()) {
        const std::vector<x::app::ProcessInfo> alive = x::app::processes();

        for (const std::filesystem::path& file: left) {
            const long long pid = app_of(file)->pid;

            if (!alive.empty() && std::none_of(alive.begin(), alive.end(), [pid](const x::app::ProcessInfo& one) {return one.pid == pid;}))
                remove_left(file);
        }
    }
    std::sort(apps.begin(), apps.end(), [](const x::mcp::RunningApp& a, const x::mcp::RunningApp& b) {
        return a.name != b.name ? a.name < b.name : a.pid < b.pid;
    });
    return apps;
}
