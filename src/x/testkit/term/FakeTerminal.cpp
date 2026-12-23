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
##  @file FakeTerminal.cpp

File Description:
##  Terminal in memory
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/testkit/term/FakeTerminal.hpp>
#include <algorithm>

void x::testkit::FakeTerminal::enter(const x::term::TerminalModes& modes)
{
    this->_modes = modes;
    ++this->_entered;
}

void x::testkit::FakeTerminal::leave(void) noexcept
{
    if (this->_left < this->_entered) ++this->_left;
}

x::term::Size x::testkit::FakeTerminal::size(void) const
{
    return this->_screen.size();
}

std::size_t x::testkit::FakeTerminal::read(std::span<char> out, _unused const std::chrono::milliseconds timeout)
{
    if (this->_input.empty()) return x::term::ITerminal::CLOSED;
    std::string& chunk = this->_input.front();
    const std::size_t size = std::min(out.size(), chunk.size());

    std::copy_n(chunk.begin(), size, out.begin());
    chunk.erase(0, size);
    if (chunk.empty()) this->_input.pop_front();
    return size;
}

void x::testkit::FakeTerminal::write(std::string_view bytes)
{
    this->_output += bytes;
    this->_screen.feed(bytes);
}

void x::testkit::FakeTerminal::type(std::string_view bytes)
{
    if (!bytes.empty()) this->_input.emplace_back(bytes);
}

void x::testkit::FakeTerminal::idle(void)
{
    this->_input.emplace_back();
}

void x::testkit::FakeTerminal::resize(const x::term::Size size)
{
    this->_screen.resize(size);
}
