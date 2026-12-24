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
##  @file Secret.cpp

File Description:
##  A secret kept on its own pages and wiped
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/privilege/Secret.hpp"
#include "x/app/platform/system.hpp"
#include <utility>
#include <cstring>

//----------------------------------------------------------------//
/* FUNCTION */

// Written through a volatile pointer: not removed by the compiler as a write never read
static void erase(void* data, std::size_t size) noexcept
{
    volatile char* byte = static_cast<volatile char*>(data);

    while (size > 0)
        byte[--size] = 0;
}

x::app::Secret x::app::Secret::take(std::string& text, const x::app::SecretMode mode)
{
    x::app::Secret secret(text.size(), mode);

    if (!text.empty()) std::memcpy(secret._data, text.data(), text.size());
    text.resize(text.capacity()); // what a longer text left there too
    erase(text.data(), text.size());
    text.clear();
    return secret;
}

void x::app::Secret::wipe(void) noexcept
{
    if (this->_data != nullptr) {
        erase(this->_data, this->_room);
        x::app::platform::free_secret_pages(this->_data, this->_room);
    }
    this->_data = nullptr;
    this->_size = 0;
    this->_room = 0;
}

x::app::Secret& x::app::Secret::operator=(Secret&& other) noexcept
{
    if (this == &other) return *this;
    this->wipe();
    this->_data = std::exchange(other._data, nullptr);
    this->_size = std::exchange(other._size, 0);
    this->_room = std::exchange(other._room, 0);
    return *this;
}

x::app::Secret::Secret(const std::size_t size, const x::app::SecretMode mode)
{
    const bool strict = mode == x::app::SecretMode::Strict;

    if (size == 0) return;
    this->_data = x::app::platform::secret_pages(size, this->_room, strict);
    if (this->_data == nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
        strict ? "No memory for a secret, or it cannot be locked" : "No memory for a secret");
    this->_size = size;
}

x::app::Secret::Secret(Secret&& other) noexcept
: _data{std::exchange(other._data, nullptr)}, _size{std::exchange(other._size, 0)}, _room{std::exchange(other._room, 0)}
{}

x::app::Secret::~Secret()
{
    this->wipe();
}
