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
##  @file socket.cpp

File Description:
##  Definition of the UnixStream's methods
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/socket.hpp"
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

//----------------------------------------------------------------//
/* DEFINE */

#define SILENCE_LIMIT 2 // seconds without a byte before giving up
#define ANSWER_LIMIT (16 * 1024 * 1024) // bytes of an answer

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::UnixStream::UnixStream(const std::string& path)
{
    const struct timeval silence = {SILENCE_LIMIT, 0};
    struct sockaddr_un address = {};

    if (path.empty() || path.size() >= sizeof(address.sun_path)) return;
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, path.c_str(), path.size());

    this->_fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0); // xstyle: ignore LU-SOCKET - libx is the socket layer
    if (this->_fd < 0) return;
    (void)::setsockopt(this->_fd, SOL_SOCKET, SO_RCVTIMEO, &silence, sizeof(silence));
    (void)::setsockopt(this->_fd, SOL_SOCKET, SO_SNDTIMEO, &silence, sizeof(silence));
    if (::connect(this->_fd, reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0) {
        (void)::close(this->_fd);
        this->_fd = -1;
    }
}

x::desktop::UnixStream::~UnixStream() noexcept
{
    if (this->_fd >= 0) (void)::close(this->_fd);
}

bool x::desktop::UnixStream::send(std::string_view data)
{
    while (!data.empty()) {
        const ssize_t written = ::send(this->_fd, data.data(), data.size(), MSG_NOSIGNAL);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        data.remove_prefix(static_cast<std::size_t>(written));
    }
    return true;
}

std::optional<std::string> x::desktop::UnixStream::read(const std::size_t size)
{
    std::string data;
    std::size_t done = 0;

    if (size > ANSWER_LIMIT) return std::nullopt;
    data.resize(size);
    while (done < size) {
        const ssize_t got = ::recv(this->_fd, data.data() + done, size - done, 0);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) return std::nullopt;
        done += static_cast<std::size_t>(got);
    }
    return data;
}

std::optional<std::string> x::desktop::UnixStream::readAll(void)
{
    std::string data;
    char buffer[4096];

    while (data.size() <= ANSWER_LIMIT) {
        const ssize_t got = ::recv(this->_fd, buffer, sizeof(buffer), 0);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) return std::nullopt;
        if (got == 0) return data;
        data.append(buffer, static_cast<std::size_t>(got));
    }
    return std::nullopt;
}
