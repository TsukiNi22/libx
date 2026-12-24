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
##  @file FakeCompositor.cpp

File Description:
##  Sway or Hyprland answering on a Unix socket
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeCompositor.hpp"
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <utility>
#include <poll.h>

//----------------------------------------------------------------//
/* DEFINE */
#define FAKE_MAGIC "i3-ipc"
#define FAKE_MAGIC_SIZE 6
#define FAKE_HEADER (FAKE_MAGIC_SIZE + 2 * sizeof(std::uint32_t))
#define FAKE_REQUEST_LIMIT (64 * 1024)
#define FAKE_PERIOD 20 // ms between two looks at the stop request

//----------------------------------------------------------------//
/* TOOLS */
static bool receive_all(const int fd, char* data, const std::size_t size)
{
    std::size_t done = 0;

    while (done < size) {
        const ssize_t got = ::recv(fd, data + done, size - done, 0);
        if (got <= 0) return false;
        done += static_cast<std::size_t>(got);
    }
    return true;
}

static void send_all(const int fd, std::string_view data)
{
    while (!data.empty()) {
        const ssize_t written = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
        if (written <= 0) return;
        data.remove_prefix(static_cast<std::size_t>(written));
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

void x::testkit::FakeCompositor::serve_(const int client)
{
    const bool framed = this->_compositor == x::desktop::Compositor::Sway;
    const struct timeval silence = {1, 0};
    std::string request;
    std::uint32_t type = 0;

    (void)::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &silence, sizeof(silence));
    if (framed) {
        char header[FAKE_HEADER];
        std::uint32_t length = 0;

        // A connection closed without a request only checks that the socket is there
        if (!receive_all(client, header, sizeof(header))) return;
        std::memcpy(&length, header + FAKE_MAGIC_SIZE, sizeof(length));
        std::memcpy(&type, header + FAKE_MAGIC_SIZE + sizeof(length), sizeof(type));
        if (length > FAKE_REQUEST_LIMIT) return;
        request.resize(length);
        if (!receive_all(client, request.data(), request.size())) return;
    } else {
        // Like Hyprland: the request is what one read gives
        request.resize(FAKE_REQUEST_LIMIT);
        const ssize_t got = ::recv(client, request.data(), request.size(), 0);
        if (got <= 0) return;
        request.resize(static_cast<std::size_t>(got));
    }

    {
        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_requests.push_back(request);
    }
    const std::string reply = this->_reply ? this->_reply(type, request) : "";
    if (!framed) {
        send_all(client, reply);
        return;
    }

    const std::uint32_t length = static_cast<std::uint32_t>(reply.size());
    std::string answer = FAKE_MAGIC;
    answer.append(reinterpret_cast<const char*>(&length), sizeof(length));
    answer.append(reinterpret_cast<const char*>(&type), sizeof(type));
    send_all(client, answer + reply);
}

x::desktop::Session x::testkit::FakeCompositor::session(void) const
{
    return {x::desktop::DisplayServer::Wayland, this->_compositor, false, this->_socket.string()};
}

std::vector<std::string> x::testkit::FakeCompositor::requests(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return this->_requests;
}

x::testkit::FakeCompositor::FakeCompositor(const x::desktop::Compositor compositor, std::filesystem::path socket, Reply reply)
: _compositor{compositor}, _socket{std::move(socket)}, _reply{std::move(reply)}
{
    const std::string path = this->_socket.string();
    struct sockaddr_un address = {};

    if (compositor != x::desktop::Compositor::Sway && compositor != x::desktop::Compositor::Hyprland)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "FakeCompositor: Sway or Hyprland only");
    if (path.empty() || path.size() >= sizeof(address.sun_path))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "FakeCompositor: bad socket path: " + path);
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, path.c_str(), path.size());

    this->_fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0); // xstyle: ignore LU-SOCKET - libx is the socket layer
    if (this->_fd < 0 || ::bind(this->_fd, reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0 || ::listen(this->_fd, 8) != 0) {
        if (this->_fd >= 0) (void)::close(this->_fd);
        throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "FakeCompositor: can not listen on: " + path);
    }

    this->_thread = std::jthread([this](std::stop_token stoken) {
        while (!stoken.stop_requested()) {
            struct pollfd waited = {this->_fd, POLLIN, 0};
            if (::poll(&waited, 1, FAKE_PERIOD) <= 0) continue;
            const int client = ::accept4(this->_fd, nullptr, nullptr, SOCK_CLOEXEC);
            if (client < 0) continue;
            this->serve_(client);
            (void)::close(client);
        }
    });
}

x::testkit::FakeCompositor::~FakeCompositor()
{
    this->_thread.request_stop();
    if (this->_thread.joinable()) this->_thread.join();
    (void)::close(this->_fd);
    (void)::unlink(this->_socket.string().c_str());
}
