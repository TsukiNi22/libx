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
##  @file FakeWindows.cpp

File Description:
##  Windows of a desktop in memory
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeWindows.hpp"
#include <algorithm>
#include <utility>

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::WindowInfo* x::testkit::FakeWindows::find_(const std::uint64_t id)
{
    auto it = std::find_if(this->_windows.begin(), this->_windows.end(), [id](const x::desktop::WindowInfo& window) {return window.id == id;});

    return it == this->_windows.end() ? nullptr : &*it;
}

std::uint64_t x::testkit::FakeWindows::open(x::desktop::WindowInfo window)
{
    window.id = this->_next++;
    this->_windows.push_back(std::move(window));
    return this->_windows.back().id;
}

bool x::testkit::FakeWindows::activate(const std::uint64_t id)
{
    if (this->find_(id) == nullptr) return false;
    this->_active = id;
    return true;
}

bool x::testkit::FakeWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    x::desktop::WindowInfo* window = this->find_(id);

    if (window == nullptr) return false;
    window->frame = frame;
    return true;
}

bool x::testkit::FakeWindows::moveToWorkspace(const std::uint64_t id, const int workspace)
{
    x::desktop::WindowInfo* window = this->find_(id);

    if (window == nullptr || workspace < 1) return false;
    window->workspace = workspace;
    return true;
}

bool x::testkit::FakeWindows::close(const std::uint64_t id)
{
    if (std::erase_if(this->_windows, [id](const x::desktop::WindowInfo& window) {return window.id == id;}) == 0) return false;
    if (this->_active == id) this->_active = 0;
    return true;
}
