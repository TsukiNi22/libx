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
##  @file FakeInjector.cpp

File Description:
##  Injector writing what it is asked in a journal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeInjector.hpp"
#include <format>

//----------------------------------------------------------------//
/* FUNCTION */

void x::testkit::FakeInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    if (this->_frozen) return;
    if (down) this->_buttons.insert(button);
    else this->_buttons.erase(button);
    this->_journal.push_back(std::format("button {} {}", static_cast<int>(button), down ? "down" : "up"));
}

void x::testkit::FakeInjector::key(std::string_view code, const bool down)
{
    if (this->_frozen) return;
    if (down) this->_keys.emplace(code);
    else this->_keys.erase(std::string(code));
    this->_journal.push_back(std::format("key {} {}", code, down ? "down" : "up"));
}

bool x::testkit::FakeInjector::freeze(const bool frozen)
{
    if (frozen) this->releaseAll();
    this->_frozen = frozen;
    return true;
}

void x::testkit::FakeInjector::releaseAll(void)
{
    for (const std::string& code: this->_keys)
        this->_journal.push_back(std::format("key {} up", code));
    for (const x::desktop::MouseButton button: this->_buttons)
        this->_journal.push_back(std::format("button {} up", static_cast<int>(button)));
    this->_keys.clear();
    this->_buttons.clear();
}
