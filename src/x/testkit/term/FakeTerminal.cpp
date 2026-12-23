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
